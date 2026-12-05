-- Generate GNU Make rules for compiling and linking C Server Pages.
-- Copyright (c) Real Time Logic, 2006 - 2026.

local flags -- Collected command line flags


do
   if os.getenv"CYGWINPATH" then
      -- Convert a drive-qualified dependency to Cygwin spelling.
      local function _cygPath(p)
         return p:gsub("^(%a)(:/)", "/cygdrive/%1/")
      end
      cygPath=_cygPath
   else
      -- Native Make accepts the path supplied by xlua.
      local function doNothing(p)
         return p
      end
      cygPath=doNothing
   end
end

-- Use forward slashes in compiler arguments on both hosts.
local function unixPath(p)
   return p:gsub("\\","/")
end


-- Yield the containing directory and filename for each file below curPath.
function recDirIter(curPath)
   local name
   local co
   local doDir
   -- Suspend at each file so the caller can process entries one at a time.
   function doDir(path)
      curPath=path
      for file,dir in os.files(path) do
         local st = os.stat(dir..file)
         if st then
            if st.isdir then
               if string.sub(file,1,1) ~= '.' then -- Skip ., .., and hidden
                  doDir(dir..file)
                  curPath=path
               end
            else
               name=file
               coroutine.yield()
            end
         end
      end
   end

   -- Clear the iterator state once the last directory has been visited.
   co = coroutine.create(
     function()
        doDir(curPath)
        name=nil
        curPath=nil
        coroutine.yield()
     end
  )

   -- Resume the traversal for each iteration of the caller's for loop.
   return function()
      coroutine.resume(co)
      return curPath, name
   end
end


-- Print the command syntax and exit with the supplied status.
function usage(eCode)
   print "Generate CSP makefile"
   print "Usage: CspMakeGen [flags] mkname files"
   print "Flags:"
   print "  --cplusplus           Generate C++. Default is C."
   print "  --init functionName   CspLink Command: default name is httpInitGeneratedCode"
   print "                        See CspLink for more info."
   print "  --noline              CspCompile Command: Suppress #line directives"
   print "  --short               Make CspCompile produce DOS 8.3 compatible names"
   print "  --add code            Insert into makefile, such as include directives"
   print "  --lib name            Set library name. Default is $(LIBNAME)"
   print "\nmkname is makfile output file name (path + name)."
   print "The output makefile name is 'Makefile' if mkname is a directory."
   print "\n'files' is a list of directories and or files."
   print "A file can be a combination of path:file, where path is the top"
   print "directory added to the virtual file system."
   os.exit(eCode)
end

-- Print a diagnostic and end makefile generation.
function printError(msg)
   print(msg)
   os.exit(eCode)
end

-- Sum the directory bytes before the trailing separator and format the sum in hex.
function computeKey(path)
   if(path == nil or string.len(path) == 0) then
      return "0"
   end
   local key=0
   if string.sub(path,1,1) == '/' then
      path = string.sub(path,1)
   end
   local n = 1
   while n < string.len(path) do
      key = key + string.byte(path,n)
      n = n + 1
   end
   return string.format("%X", key)
end

local fileCounter=1
-- Choose a numbered short name or a filename qualified by its directory checksum.
function getHashName(path, name)
   if flags.short then
      local hashName = "_c"..fileCounter
      fileCounter = fileCounter +1
      return hashName
   end
   return name..computeKey(path)
end

-- Split off the filename, defaulting to the current directory for a bare name.
function splitPathname(path)
  local p,f=string.match(path,"(.+[/\\])(.-)$")
  if p then
     return p, f
  end
  return "./", path
end

-- Resolve the input before recording it as a Make prerequisite.
function getAbsPath(rpath)
   return os.fullpath(rpath)
end

-- Collect options and leave the output name and page inputs in arg.
function extractFlags()
   local dtFlags={lib=true; init=true; add=true;} -- flags with data
   local flags={help=true; cplusplus=true; short=true; compress=true;
      noline=true;}
   local selFlags={lib = "$(LIBNAME)"}
   local newarg={}; j= 0
   for k,v in ipairs(arg) do
      if string.byte(v, 1) == 45 then
         if string.byte(v, 2) ~= 45 then
            printError("Unknown flag: "..v)
         end
         local flag = string.sub(v, 3)
         if flags[flag] then
            selFlags[flag]=true
         elseif dtFlags[flag] then
            selFlags[flag] = arg[k+1]
            table.remove(arg,k+1)
         else
            printError("Unknown flag: "..v)
         end
      else
         j=j+1
         newarg[j]=v
      end
   end
   arg=newarg
   if selFlags.init == nil then
      selFlags.init="CspPages"
   else
      selFlags.initFunc=true
   end
   return selFlags
end

local i=0
local files = {}

local fileFilter={htm=true; shtm=true; html=true; shtml=true;}
-- Record eligible HTML files and flag those that need a generated request handler.
function addFile(rootDir,path,name)
   local s,e=string.find(name, "%.%w*$");
   if string.find(path, ".*[/\\]$") == nil then -- path must end with / or \
      path = path.."/"
   end
   -- rootDir cannot end with / or \
   if string.find(rootDir, ".*[/\\]$") then
      rootDir = string.sub(rootDir, 1, -2)
   end
   if s and fileFilter[string.sub(name,s+1,e)] then
      local n = {rootDir=rootDir or ""}
      local fp = assert(io.open(path..name))
      local f = fp:read("*all")
      fp:close()
      if string.find(f, "<%%") then
         n.isDynamic=true
      else
         n.isDynamic=false
      end
      if(path == '.') then
         n.name=name
      else
         n.name=unixPath(path..name)
      end
      n.hashName = getHashName(path,name)
      i = i + 1
      files[i]=n
   else
      print("Skipping "..path..name)
   end
end


-- The output name and at least one input must remain after option parsing.
if #arg < 2 then usage(1) end
flags = extractFlags()
if #arg < 2 then usage(1) end

local mkname = arg[1]
table.remove(arg,1)

-- Resolve each input relative to its optional virtual filesystem root.
for k,v in ipairs(arg) do
   local rootDir=nil
   local pathname
   rootDir, pathname = string.match(v, "^(..[^:]*):([^:]+)$")
   if rootDir then
     pathname = rootDir  .. "/" .. pathname
   else
     pathname = v
   end
   local st = os.stat(pathname)
   if st==nil then printError(pathname..":  No such file or directory") end
   if st.isdir then
      if rootDir==nil then
         rootDir = pathname
      end
      rootDir = getAbsPath(rootDir)
      for path,name in recDirIter(st.name) do
         addFile(rootDir,path,name)
      end
   else
      path,name = splitPathname(pathname)
      if rootDir==nil then
         rootDir = path
      end
      addFile(getAbsPath(rootDir),getAbsPath(path),name)
   end
end


-- Accept either a makefile name or a directory in which to create Makefile.
local f = io.open(mkname, "wb")
if f == nil then
   f = io.open(mkname.."/Makefile", "wb")
   if f == nil then
      printError("Cannot open: "+mkname)
   end
end




if flags.add then
   f:write(flags.add..'\n\n')
end
f:write("XODIR = $(ODIR)/\n")

-- Link the page data into one image and emit the directory initializer.
f:write"# Emit instructions for linking all 'dat' files with CspLink\n"
f:write(string.format("all: $(XODIR)%s.dat $(XODIR)%s\n",
                      flags.init,flags.lib))
f:write(string.format("$(XODIR)%s.dat: ",flags.init))
for k,v in next,files do
   f:write(string.format("$(XODIR)%s.dat ", v.hashName))
end
f:write("\n\t$(BINDIR)CspLink ")
f:write(string.format("--coutput $(XODIR)%s.c ",flags.init))
f:write(string.format("--doutput $(XODIR)%s.dat ",flags.init))
if flags.initFunc then
   f:write(string.format("--init %s ",flags.init))
end
for k,v in next,files do
   f:write(string.format("$(XODIR)%s.dat ", v.hashName))
end
f:write("\n\n")

-- Compile each page separately so Make can rebuild a changed input.
f:write"# Emit instructions for CspCompile\n"
for k,v in next,files do
   local datName = v.hashName..'.dat'
   f:write('$(XODIR)'..datName..': '..cygPath(v.name)..'\n')
   f:write('\t$(BINDIR)CspCompile ')
   if flags.noline then
      f:write('--noline ')
   end
   if flags.cplusplus then
      f:write('--cplusplus ')
   end
   if flags.compress then
      f:write('--compress ')
   end
   f:write('--path '..unixPath(v.rootDir)..' ')
   f:write(string.format(' --output $(XODIR)%s %s\n', v.hashName, v.name))
end

-- Archive the initializer and dynamic page objects.
f:write(string.format('\n$(XODIR)%s: $(XODIR)%s$(O) ',flags.lib,flags.init))
for k,v in next,files do
   if v.isDynamic then
      f:write('$(XODIR)'..v.hashName..'$(O) ')
   end
end
f:write(string.format('\n\t$(AR) $(ARFLAGS)$(AROFT)$(XODIR)%s $(XODIR)%s$(O) ',
                      flags.lib,flags.init))
for k,v in next,files do
   if v.isDynamic then
      f:write('$(XODIR)'..v.hashName..'$(O) ')
   end
end
f:write(string.format('\n\t$(RANLIB) $(XODIR)%s\n\n',flags.lib))

-- Compile the initializer as C and the handlers in the requested language.
if flags.cplusplus then
   ext = '.cpp'
   comp = '$(CXX) '
else
   ext = '.c'
   comp = '$(CC) '
end
f:write(string.format('$(XODIR)%s$(O): $(XODIR)%s.c\n',flags.init,flags.init))
f:write(string.format('\t$(CC) $(COMPFLAGS)$(XODIR)%s$(O) $(XODIR)%s.c\n',
                      flags.init, flags.init))
for k,v in next,files do
   if v.isDynamic then
      f:write('$(XODIR)'..v.hashName..'$(O): $(XODIR)'..v.hashName..ext)
      f:write('\n\t'..comp..' $(COMPFLAGS)$(XODIR)'..v.hashName..'$(O) '..
                    '$(XODIR)'..v.hashName..ext..'\n')
   end
end
f:close();
