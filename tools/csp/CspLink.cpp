/*
 *     ____             _________                __                _     
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__  
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/  
 *                                                       /____/          
 *
 *                  Barracuda Embedded Web-Server 
 ****************************************************************************
 *            PROGRAM MODULE
 *
 *   $Id: CspLink.cpp 7082 2026-12-03 20:21:49Z wini $
 *
 *   COPYRIGHT:  Real Time Logic, 2004 - 2026
 *
 *   This software is copyrighted by and is the sole property of Real
 *   Time Logic LLC.  All rights, title, ownership, or other interests in
 *   the software remain the property of Real Time Logic LLC.  This
 *   software may only be used in accordance with the terms and
 *   conditions stipulated in the corresponding license agreement under
 *   which the software has been supplied.  Any unauthorized use,
 *   duplication, transmission, distribution, or disclosure of this
 *   software is expressly forbidden.
 *                                                                        
 *   This Copyright notice may not be removed or modified without prior
 *   written consent of Real Time Logic LLC.
 *                                                                         
 *   Real Time Logic LLC. reserves the right to modify this software
 *   without notice.
 *
 *               http://www.realtimelogic.com
 ****************************************************************************
 *
 */

/* Link the data files produced by CspCompile into one CSP image and generate
 * the C initializer that mounts its pages in the server directory tree. */

#include "CspCompile.hpp"
#include <list> 
#include <fstream>
#include <assert.h>
#include <string.h>
#include <HttpCfg.h>


const U32 magicNo = baHtonl(HTTP_MAGIC_NO);

/* Read a complete field or payload from a compiled page, or report the
 * input filename and stop linking. */
static void
readPageData(FILE* input, const char* fileName, void* data, size_t size)
{
   if(fread(data, 1, size, input) != size)
   {
      std::cerr << fileName
                << (ferror(input) ? ": read error\n" : ": unexpected end of file\n");
      exit(1);
   }
}

class Directory;

class GeneratorInterface
{
   public:
      /* Write the forward declarations needed by this node. */
      virtual void emitDeclaration(std::ostream& out)=0;
      /* Write the statements that install this node in the server directory tree. */
      virtual void emitBody(std::ostream& out)=0;
      /* Append payload bytes and return the next available offset. */
      virtual U32 computeOffset(FILE* dOut, U32 offset)=0;
      /* Identify a page when walking a tree that contains both pages and directories. */
      virtual bool isPage()=0;
      /* Return the name used in the virtual filesystem. */
      virtual std::string& getName()=0;
      /* Return the identifier used by the generated C source. */
      virtual std::string& getHashName()=0;
      /* Assign identifiers in this subtree and return the next unused number. */
      virtual U32 createHashName(U32 id)=0;
      /* Find or create the requested directory below this node. */
      virtual Directory* createDir(const char* relPath)=0;
};

typedef std::list<GeneratorInterface*> GeneratorInterfaceList;



class Directory : public GeneratorInterface
{
   public:
      /* Create the unnamed root that receives all pages in the linked image. */
      Directory() : _hashName("__httpRootDir") {}
      /* Record the URL component for a directory below the root. */
      Directory(std::string& name) :
         _name(name) {}
      /* Attach a page or subdirectory for later traversal in input order. */
      void addChild(GeneratorInterface* child) { _list.push_back(child); }

      virtual void emitDeclaration(std::ostream& out);
      virtual void emitBody(std::ostream& out);
      virtual U32 computeOffset(FILE* dOut, U32 offset);
      /* Identify this node as a directory when generating registration code. */
      virtual bool isPage() { return false; }
      /* Return the directory name used to match components in a URL path. */
      virtual std::string& getName() { return _name; }
      /* Return the C identifier of the generated directory initializer. */
      virtual std::string& getHashName() { return _hashName; }
      virtual U32 createHashName(U32 id);
      virtual Directory* createDir(const char* relPath);
   private:
      
      void emitFunction(std::ostream& out);

      GeneratorInterfaceList _list;
      std::string _name, _hashName;
};

/* Write the signature shared by the directory initializer and its forward
 * declaration. */
void
Directory::emitFunction(std::ostream& out)
{
   out << "static void " << _hashName << "(HttpDir* parent, CspReader* data)";
}


/* Declare this initializer and the page or directory symbols it uses. */
void
Directory::emitDeclaration(std::ostream& out)
{
   emitFunction(out);
   out << ";\n";
   GeneratorInterfaceList::iterator iter;
   for(iter = _list.begin() ; iter != _list.end() ; iter++)
         (*iter)->emitDeclaration(out);

}


/* Emit the code that registers this directory and its children under the supplied
 * parent. */
void Directory::emitBody(std::ostream& out)
{
   out << std::endl;
   emitFunction(out);
   out << "\n{\n";
   if(_name.size())
   {
      out << i3 << "HttpDir* currDir = HttpDir_createOrGet(parent, "
          << "\"" << _name << "\""
          <<");\n";
   }
   else
   {
      out << i3 << "HttpDir* currDir = parent;\n";
   }
   GeneratorInterfaceList::iterator iter;
   for(iter = _list.begin() ; iter != _list.end() ; iter++)
   {
      if((*iter)->isPage())
         (*iter)->emitBody(out);
      else
         out << i3 << (*iter)->getHashName() << "(currDir, data);\n";
   }
   out << "}\n";
   for(iter = _list.begin() ; iter != _list.end() ; iter++)
   {
      if((*iter)->isPage() == false)
         (*iter)->emitBody(out);
   }
}



/* Append the children's payloads and return the next free offset in the linked data. */
U32
Directory::computeOffset(FILE* dOut, U32 offset)
{
   GeneratorInterfaceList::iterator iter;
   for(iter = _list.begin() ; iter != _list.end() ; iter++)
      offset = (*iter)->computeOffset(dOut, offset);
   return offset;
}


/* Assign directory initializer names using a running index and return the next
 * index. */
U32
Directory::createHashName(U32 id)
{
   char buf[10];
   if(_name.size()) // The root already has a fixed initializer name.
   {
      sprintf(buf, "%X", id++);
      _hashName = _name + buf;
   }
   GeneratorInterfaceList::iterator iter;
   for(iter = _list.begin() ; iter != _list.end() ; iter++)
      id = (*iter)->createHashName(id);
   return id;
}


/* Find or create each directory component in the slash-separated relative path. */
Directory*
Directory::createDir(const char* relPath)
{
   if(*relPath == 0)
      return this;
   const char* ref = strchr(relPath, '/');
   std::string name = ref ?
      std::string(relPath, ref - relPath) : std::string(relPath);

   GeneratorInterfaceList::iterator iter;
   for(iter = _list.begin() ; iter != _list.end() ; iter++)
   {
      if((*iter)->getName() == name)
      {
         if(!ref)
            return (Directory*)*iter;
         return (*iter)->createDir(ref+1);
      }
   }
   Directory* dir = new Directory(name);
   addChild(dir);
   if(!ref)
      return dir;
   return dir->createDir(ref+1);
}


class Page : public GeneratorInterface
{
   public:
      virtual void emitDeclaration(std::ostream& out);
      virtual void emitBody(std::ostream& out);
      virtual U32 computeOffset(FILE* dOut, U32 offset);
      /* Identify this node as a page when generating directory initialization code. */
      virtual bool isPage() { return true; }
      /* Return the filename used to register this page with its parent. */
      virtual std::string& getName() { return _name; }
      /* Return the symbol name used to connect this page to its compiled code. */
      virtual std::string& getHashName() { return _hashName; }
      /* Pass the directory index through unchanged. CspCompile already named the
       * page. */
      virtual U32 createHashName(U32 id) { return id; }
      virtual Directory* createDir(const char* relPath);

      inline void* operator new(size_t, void *place);
      /* Remember the input file and payload location for the later data-copy pass. */
      Page(const char* inDataFileName, U32 offsetInDataFile, bool isDynamic,
           U32 noOfBlocks) :
         _inDataFileName(inDataFileName),
         _offsetInDataFile(offsetInDataFile),
         _isDynamic(isDynamic),
         _noOfBlocks(noOfBlocks) {}
      /* Record the byte count of a payload block read from the page header. */
      void setBlockSize(U32 pos, U32 size) { _blocks[pos].size = size; }
      /* Keep the page filename separately from its directory path. */
      void setName(std::string& name) { _name = name; }
      /* Save the compiler-generated name that identifies this page in C code. */
      void setHashName(std::string& hashName) { _hashName = hashName; }
      /* Keep the content type used when registering a static page. */
      void setMime(std::string& mime) { _mime = mime; }
      /* Record where the runtime can read the filename in the linked data. */
      void setNameOffset(U32 nameOffset) { _nameOffset = nameOffset; }
      /* Record where the runtime can read the MIME type in the linked data. */
      void setMimeOffset(U32 mimeOffset) { _mimeOffset = mimeOffset; }

   private:
      const char* _inDataFileName;
      U32 _offsetInDataFile;
      
      std::string _name;
      std::string _hashName;
      std::string _mime;
      U32 _nameOffset;
      U32 _mimeOffset;
      bool _isDynamic;
      U32 _noOfBlocks;
      HttpDiskBlock _blocks[1];
};


/* Construct a page in caller-allocated storage sized for its block table. */
void*
Page::operator new(size_t size, void *place)
{ 
   if(!place)
   {
      std::cerr << "ERROR failed allocating " << size << " bytes:\n"
         " You do not have enough RAM. Go and buy more RAM!\n";
      exit(1);
   }
   return place;
}


/* Declare the dynamic constructor or reserve storage for a static page. */
void
Page::emitDeclaration(std::ostream& out)
{
   if(_isDynamic)
   {
      out << "extern\n#ifdef __cplusplus\n\"C\"\n#endif\n void __"<<_hashName
          << "_consructor(HttpDir* dir, CspReader* data, U32 nameOffset";
      for(U32 i = 0 ; i < _noOfBlocks ; i++)
         out << ", U32 b" << i;
      out << ");\n";
   }
   else
   {
      out << "static char _" << _hashName << "[sizeof(HttpStaticMemPage) + ";
      out << _name.size()+1 << "];\n";
   }
}



/* Emit the call that attaches this page to its directory at startup. */
void
Page::emitBody(std::ostream& out)
{
   out << std::endl;
   TypeCast t("HttpStaticMemPage*", "_"+_hashName);
   if(_isDynamic)
   {
      out << i3 << "__"<<_hashName << "_consructor(currDir, data, " << _nameOffset;
      for(U32 i = 0 ; i < _noOfBlocks ; i++)
         out << ", " << _blocks[i].offset;
      out << ");\n";
   }
   else
   {
      out << i3 << "HttpStaticMemPage_loadAndInit("
          << t << ", data, _cspCompileTime, "
          << _nameOffset << ", " << _name.size()+1 << ", "
          << _mimeOffset << ", " << _mime.size()+1 << ", "
          << _blocks[0].offset << ", " << _blocks[0].size
          << (_noOfBlocks == 0 ? ", FALSE" : ", TRUE") << ", currDir);\n";
   }
}


/* Copy each payload block into the linked data and record its new offset. */
U32
Page::computeOffset(FILE* dOut, U32 offset)
{
   FILE* dIn = ::fopen(_inDataFileName, "rb");
   if(!dIn || fseek(dIn, _offsetInDataFile, SEEK_SET) != 0)
   {
      std::cerr << "Cannot read page data from " << _inDataFileName << std::endl;
      exit(1);
   }
   U32 loopCnt = _noOfBlocks ? _noOfBlocks : 1;
   for(U32 i = 0 ; i < loopCnt ; i++)
   {
      U32 signature;
      readPageData(dIn, _inDataFileName, &signature, sizeof(signature));
      if(signature != magicNo)
      {
         std::cerr << _inDataFileName << ": invalid block signature\n";
         exit(1);
      }
      fwrite(&magicNo, 4, 1, dOut);
      offset += 4;
      _blocks[i].offset = offset;
      offset += _blocks[i].size;
      if(_blocks[i].size != 0)
      {
         void* data = malloc(_blocks[i].size);
         if(!data)
         {
            std::cerr << "Cannot allocate " << _blocks[i].size
                      << " bytes for " << _inDataFileName << std::endl;
            exit(1);
         }
         readPageData(dIn, _inDataFileName, data, _blocks[i].size);
         if(fwrite(data, _blocks[i].size, 1, dOut) != 1)
         {
            std::cerr << "Failed when copying "
                      << _inDataFileName << std::endl;
            exit(1);
         }
         free(data);
      }
   }
   ::fclose(dIn);
   return offset;
}


/* Reject a path that would require creating a directory beneath a page. */
Directory*
Page::createDir(const char*)
{
   assert(0);
   abort();
   return 0;
}


class ParseOptions
{
   public:
      ParseOptions(int& argc, char** argv[]);
      static void printHelpAndExit();

      const char* _coutputFlag;
      const char* _doutputFlag;
      const char* _initFlag;

   private:
      enum FlagId { TNoFlag, Tcoutput, Tdoutput, Tinit };
      struct Flag
      {
            const char *name;
            FlagId flagId;
      };
      FlagId findFlag(const char* param);
      static const Flag flags[];
};


const ParseOptions::Flag ParseOptions::flags[] = {
   { "--coutput",                 ParseOptions::Tcoutput },
   { "--doutput",                 ParseOptions::Tdoutput },
   { "--init",                    ParseOptions::Tinit }
}; 


/* Look up an output or initializer option before the list of page files. */
ParseOptions::FlagId
ParseOptions::findFlag(const char* param)
{
   for(size_t i = 0 ; i < sizeof(flags) / sizeof(flags[0]) ; i++)
   {
      if(strcmp(flags[i].name, param) == 0)
      {
         return flags[i].flagId;
      }
   }
   return TNoFlag;
} 

/* Read the linker options and leave argc and argv pointing at the input files. */
ParseOptions::ParseOptions(int& argc, char** argv[]) :
   _coutputFlag(0),
   _doutputFlag(0),
   _initFlag("httpInitGeneratedCode")
{
   int i;
   char** myArgv = *argv;
   for(i = 1 ; i < argc ; i++)
   {
      switch(findFlag(myArgv[i]))
      {
         case Tcoutput:
            i++;
            _coutputFlag = myArgv[i];
            break;
         case Tdoutput:
            i++;
            _doutputFlag = myArgv[i];
            break;
         case Tinit:
            i++;
            _initFlag = myArgv[i];
            break;
         default:
            argc -= i;
            (*argv) += i;
            return;
      }
   }
   argc -= i;
   (*argv) += i;
   return;
}
 


/* Print linker usage and exit with a failure status. */
void
ParseOptions::printHelpAndExit()
{
   std::cerr << "Usage: cspLink [flags] inputfiles\n";
   std::cerr << "Flags:\n";
   std::cerr << "  --coutput filename       default name is CspPages.c\n";
   std::cerr << "  --doutput filename       default name is CspPages.dat\n";
   std::cerr << "  --init    functionName   default name is httpInitGeneratedCode\n";
   exit(1);
}




class FILEiter
{
   public:
      /* Open the first input file and keep the remaining names for iteration. */
      FILEiter(int argc, char* argv[]) : _argc(argc), _argv(argv),
         _n(0), _fp(0) { open(); }
      /* Close the current input if iteration stops before the last file. */
      ~FILEiter() { if(_fp) ::fclose(_fp); }
      /* Return the name of the current input for diagnostics and later payload
       * reads. */
      const char* name() { return _argv[_n]; }
      /* Borrow the current input stream until the iterator advances or is destroyed. */
      FILE* operator*() { return _fp; }
      FILE* operator++();
   private:
      void open();
      int _argc;
      char** _argv;
      int _n;
      FILE* _fp;
};


/* Close the previous stream and open the selected page data file. */
void
FILEiter::open()
{
   if(_fp)
      ::fclose(_fp);
   _fp = ::fopen(_argv[_n], "rb");
   if(!_fp)
   {
      std::cerr << "Unable to open " << _argv[_n] << std::endl;
      ::perror("fopen");
      ::exit(1);
   }
}


/* Advance to the next file, returning null after closing the last one. */
FILE*
FILEiter::operator++()
{
   if(++_n >= _argc)
   {
      if(_fp)
      {
         ::fclose(_fp);
         _fp = 0;
      }
      return 0;
   }
   open();
   return _fp;
}


/* Read the page headers, build the directory tree and append names and MIME types to
 * the output. */
U32
populateFileSystem(int argc, char* argv[], Directory& root,
                   FILE* dOut, U32 dOutOffset)
{
   if(argc == 0) return dOutOffset;
   FILEiter iter(argc, argv);
   while(*iter)
   {
      HttpDiskPage diskPage;
      readPageData(*iter, iter.name(), &diskPage, sizeof(diskPage));
      diskPage.magicNo = baNtohl(diskPage.magicNo);
      diskPage.noOfBlocks = baNtohl(diskPage.noOfBlocks);
      diskPage.blocks[0].offset = baNtohl(diskPage.blocks[0].offset);
      diskPage.blocks[0].size = baNtohl(diskPage.blocks[0].size);
      if(diskPage.magicNo != HTTP_MAGIC_NO)
      {
         std::cerr << iter.name() << " is corrupt\n";
         exit(1);
      }
      Page* page;
      if(diskPage.isDynamic)
      {
         page = new(
            malloc(sizeof(Page) + sizeof(HttpDiskBlock) *
                   (diskPage.noOfBlocks))
            ) Page(iter.name(), diskPage.blocks[0].offset, true,
                   diskPage.noOfBlocks);

         for(U32 i = 1 ; i < diskPage.noOfBlocks ; i++)
         {
            HttpDiskBlock block;
            readPageData(*iter, iter.name(), &block, sizeof(block));
            page->setBlockSize(i, baNtohl(block.size));
         }
      }
      else // If a static page
      {
         page = new(malloc(sizeof(Page)))
            Page(iter.name(), diskPage.blocks[0].offset, false,
                 diskPage.noOfBlocks);
      }
      page->setBlockSize(0, diskPage.blocks[0].size);
      std::string names[4];
      // A static page also stores its MIME type after the path, name and symbol.
      for(int i = 0 ; i < (diskPage.isDynamic ? 3 : 4) ; i++)
      {
         for(;;)
         {     
            char c;
            readPageData(*iter, iter.name(), &c, sizeof(c));
            if(c == 0)
               break;
            names[i] += c;
         }
      }
      
      page->setName(names[1]);
      page->setHashName(names[2]);
      page->setMime(names[3]);
      Directory* dir = root.createDir(names[0].c_str());
      dir->addChild(page);
      fwrite(&magicNo, 4, 1, dOut);
      dOutOffset += 4;
      page->setNameOffset(dOutOffset);
      fwrite(names[1].c_str(), names[1].size()+1, 1, dOut);
      dOutOffset += (names[1].size()+1);
      if(diskPage.noOfBlocks < 2) // If a static page.
      {
         fwrite(&magicNo, 4, 1, dOut);
         dOutOffset += 4;
         page->setMimeOffset(dOutOffset);
         fwrite(names[3].c_str(), names[3].size()+1, 1, dOut);
         dOutOffset += (names[3].size()+1);
      }
      ++iter;
   }
   return dOutOffset;
}

/* Report a fatal BAS error at its source location and stop the linker. */
BA_API void baFatalEf(BaFatalErrorCodes ecode1, unsigned int ecode2,
                      const char* file, int line)
{
   fprintf(stderr,"Fatal err: %d %d: %s:%d\n",ecode1,ecode2,file,line);
   exit(1);
}

/* Combine compiled pages into a data image and generate its C registration function. */
int
main(int argc, char* argv[])
{
   cspCompileTypeIntegrityCheck();

   if(argc < 2) ParseOptions::printHelpAndExit();
   ParseOptions options(argc, &argv);

   const char* cOutFile = options._coutputFlag ?
      options._coutputFlag : "CspPages.c";
   std::ofstream cOut(cOutFile, std::ios::out);

   const char* dOutFile = options._doutputFlag ?
      options._doutputFlag : "CspPages.dat";
   FILE* dOut = fopen(dOutFile, "wb");
   if(!dOut)
   {
      std::cerr << "Unable to open " << dOutFile << std::endl;
      exit(1);
   }
   
   time_t now = time(0);
   cOut << "#include <CspRunTm.h>\n";
   cOut << "static U32 _cspCompileTime;\n";

   U32 nNow = baHtonl(now);
   fwrite(&magicNo, 4, 1, dOut);
   fwrite(&nNow, 4, 1, dOut);
   U32 dOutOffset=8;

   Directory root;
   dOutOffset = populateFileSystem(argc, argv, root, dOut, dOutOffset);
   root.createHashName(0);
   dOutOffset = root.computeOffset(dOut, dOutOffset);
   root.emitDeclaration(cOut);
   root.emitBody(cOut);

   // Give the public initializer C linkage when a caller builds the output as C++.
   cOut << "#ifdef __cplusplus\nextern \"C\"\n#endif\n";

   cOut << "void " << options._initFlag << "(HttpDir* parent, CspReader* reader)\n";
   cOut << "{\n";
   cOut << i3 << "U32 time;\n";
   cOut << i3 << "if( !CspReader_isValid(reader) )\n";
   cOut << i3 << "   baFatalE(FE_INVALID_CSPREADER, 0);\n";
   cOut << i3 << "cspCompileTypeIntegrityCheck();\n";
   cOut << i3 << "_cspCompileTime = " << now << ";\n";
   cOut << i3 << "CspReader_read(reader, &time, 4, 4, TRUE);\n";
   cOut << i3 << "baAssert(baNtohl(time) == _cspCompileTime);\n";
   cOut << i3 << "__httpRootDir(parent, reader);\n";
   cOut << "}\n";

   return 0;
}
