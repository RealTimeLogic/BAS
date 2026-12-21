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
 *   $Id: CspCompile.cpp 7231 2026-12-20 02:36:26Z wini $
 *
 *   COPYRIGHT:  Real Time Logic, 2002 - 2026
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

/* Compile a C Server Page (CSP) into a data file for CspLink. When the page
 * contains embedded code, also generate the C or C++ request handler. */

#include "CspCompile.hpp"
#include "BaServerLib.h"
#include <BaMimeTypes.h>
#include <assert.h>
#include <list> 
#include <fstream>
#include <string.h>
#ifdef USE_Compress
#include <sys/wait.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#endif

#include <HttpCfg.h> /* htonl */

/* Find the last path separator so the output name can be built from the filename. */
char* splitPath(char* path)
{
#ifdef FIX_PATH
   char *ref = path + strlen(path) - 1;
   while(ref != path)
   {
      if(*ref == '/' || *ref == '\\')
         return ref;
      ref--;
   }
   return 0;
#else
   return strrchr(path, '/');
#endif
}


/* Stop compilation when the page buffer cannot be allocated. */
void
errMem()
{
   std::cerr << "Go and buy more RAM!\n";
   exit(1);
}

/* A fragment of a page that contributes statements to the request handler. */
class Section
{
   public:
      /* Write the handler statements for this part of the page. */
      virtual void emit(std::ostream& out)=0;
};


/* A CSP code block or expression copied into the generated C or C++ handler. */
class CodeSection : public Section
{
   public:
      /* Keep the embedded code and its source location for compiler diagnostics. */
      CodeSection(const char* start, const char* end, std::string& inputName,
                  int startLineNo, bool noLineDirective) :
         _block(start, end), _inputName(inputName), _startLineNo(startLineNo),
         _noLineDirective(noLineDirective), _isExpression(false) {
      }
      virtual void emit(std::ostream& out);
      /* Mark this block as an expression whose value is written to the response. */
      void setIsExpression() { _isExpression = true; }
   private:
      std::string _block;
      std::string& _inputName;
      int _startLineNo;
      bool _noLineDirective;
      bool _isExpression;
};


/* Emit the source line directive and either the page code or a call that prints its
 * value. */
void
CodeSection::emit(std::ostream& out)
{
   if(_noLineDirective)
      out << "/* ";
   out << "#line " << _startLineNo <<  " \"" << _inputName << "\"";
   if(_noLineDirective)
      out << " */";
   out << "\n";
   if(_isExpression)
   {
      bool isFmt = false;
      const char* block = _block.c_str();
      while(isspace(*block)) block++;
      if(*block == '"')
      {
         const char* endFmt = block+1;
         while(*endFmt)
         {
            if(*endFmt == '"')
               break;
            else if(*endFmt == '%')
               isFmt = true;
            endFmt++;
         }
         if(!endFmt)
         {
            std::cerr << "No matching \" starting at line "
                      << _startLineNo << std::endl;
         }
         if(isFmt)
         {
            std::string fmt(block, endFmt+1);
            out << i3 << "HttpResponse_printf(response, "
                << fmt.c_str()
                << ", "
                << (endFmt+1)
                << ");\n";
            return;
         }
      }
      out << i3 << "HttpResponse_printf(response, \"%s\","
          << block
          << ");\n";
   }
   else
      out << _block.c_str() << "\n";
}


/* A literal section served from the linked page data. */
class HtmlSection : public Section
{
   public:
      /* Save the literal HTML and its index in the page data. */
      HtmlSection(const char* start, const char* end, int position) :
         _block(start, end), _position(position) {
      }
      virtual void emit(std::ostream& out);
      void emitInit(std::ostream& out);
      /* Return the number of bytes to copy into the page data file. */
      U32 getSize() const { return _block.size(); }
      /* Expose the literal HTML bytes for the data-file writer. */
      const void* getData() const { return _block.c_str(); }
   private:
      std::string _block;
      int _position;
};


/* Emit a response write that reads this HTML block from the linked CSP data. */
void
HtmlSection::emit(std::ostream& out)
{
   out << i3 << "if(httpWriteSection(this->data, response, this->blocks[" << _position
       << "].offset, this->blocks["<< _position << "].size)) goto L_epilogue;\n";
}

/* Emit the offset and byte count the runtime needs to read this block. */
void
HtmlSection::emitInit(std::ostream& out)
{
   out << i3 << "this->blocks["<<_position<<"].offset = b"<<_position<<";\n"
       << i3 << "this->blocks["<<_position<<"].size = "<<_block.size()<<";\n";
}


typedef std::list<Section*> SectionList;
typedef std::list<HtmlSection*> HtmlSectionList;


#ifdef __CYGWIN__
#define _WIN32
#endif

#ifndef _WIN32
#define _inputName2 _inputName
#endif

/* Split a CSP page into literal HTML and embedded code, then generate its handler. */
class ProcessDynamicHtml
{
   public:
      ProcessDynamicHtml(std::string name,
                         std::string hashName,
                         std::string inputName,
                         std::string outputName,
                         bool genCplusplus,
                         bool noLineDirective,
                         const char* data);
      /* Return the number of literal blocks to record in the page header. */
      U32 getNoOfBlocks() const { return _htmlSectList.size(); }
      /* Start iteration over literal blocks in page order. */
      HtmlSectionList::const_iterator getFirstBlock() const { 
         return _htmlSectList.begin(); }
      /* Return the end iterator for the page data writer. */
      HtmlSectionList::const_iterator getLastBlock() const { 
         return _htmlSectList.end(); }

   private:
      void emitFuncDynArgs(bool addType);
      void emitInitFunct(bool addType, bool isPrototype = false);
      int checkSectType(const char* type, const char** start,
                        const char* end, CodeSection** sect);
      void eatWhiteSpace(const char** ptr);
      bool isWhiteSpace(const char* start, const char* end);

      void countLines(const char* start, const char* end);
      void parse(const char* data);

      std::string _name;
      std::string _hashName;
      std::string _inputName;
#ifdef _WIN32
      std::string _inputName2;
#endif
      std::ofstream _out;
      bool _genCplusplus;
      bool _noLineDirective;
      CodeSection* _globalSect;
      CodeSection* _defSect;
      CodeSection* _initSect;
      CodeSection* _destroySect;
      CodeSection* _prologSect;
      CodeSection* _epilogueSect;
      SectionList _sectList;
      HtmlSectionList _htmlSectList;
      int _lineNo;
};


/* Write the offset parameters for the literal blocks, optionally including their C
 * types. */
void
ProcessDynamicHtml::emitFuncDynArgs(bool addType)
{
   for(size_t i = 0 ; i < _htmlSectList.size() ; i++)
   {
      if(i != 0)
         _out << ", ";
      if(addType)
         _out << "U32 ";
      _out << "b" << i;
   }
}


/* Write the C or C++ initializer signature, or its argument list at a call site. */
void
ProcessDynamicHtml::emitInitFunct(bool addType, bool isPrototype)
{
   if(_genCplusplus)
   {
      if(addType)
         _out << "void ";
      if( ! isPrototype )
         _out << _hashName << "::";
      _out << "init_(";
   }
   else if(addType)
      _out << "static void " << _hashName << "_init_(" << _hashName <<"* this,";
   else
      _out << _hashName << "_init_(this,";
   _out << (addType ? "U32" : "") << " nameOffset";
   if(_htmlSectList.size() != 0)
   {
      _out << ", ";
      emitFuncDynArgs(true);
   }
   _out << ")";
}


/* Match a section prefix and save its code. A named section may appear only once. */
int
ProcessDynamicHtml::checkSectType(const char* type, const char** start,
                                  const char* end, CodeSection** sect)
{
   if(type && baStrnCaseCmp(type, *start, strlen(type)))
      return -1;
   if(type)
      *start = *start + strlen(type);
   eatWhiteSpace(start);
   
   if(*sect)
   {
      std::cerr << _inputName << " line: " << _lineNo
                << ". Can have no more than 1 \""
                << type << "\" section\n";
      exit(1);
   }
   *sect = new CodeSection(*start,end,_inputName2,_lineNo,_noLineDirective);
   return 0;
}


/* Advance past whitespace and keep the source line number in sync. */
void
ProcessDynamicHtml::eatWhiteSpace(const char** ptr)
{
   while(isspace(**ptr))
   {
      if(**ptr == '\n')
         _lineNo++;
      (*ptr)++;
   }
}


/* Check whether a stretch of literal HTML contains only whitespace. */
bool
ProcessDynamicHtml::isWhiteSpace(const char* start, const char* end)
{
   while(end > start)
   {
      if( !isspace(*start) )
         return false;
      start++;
   }
   return true;
}


/* Count newlines in the consumed text for the next source line directive. */
void
ProcessDynamicHtml::countLines(const char* start, const char* end)
{
   assert(end > start);
   while(end > start)
   {
      if(*start == '\n')
         _lineNo++;
      start++;
   }
}


/* Split the page into literal HTML, inline code, expressions and named sections. */
void
ProcessDynamicHtml::parse(const char* data)
{

   const char* start = data;
   int noOfHtmlSection = 0;
   while(*start)
   {
      const char* end = strstr(start, "<%");
      if(start != end)
      {
         bool endOfFile = false;
         if(!end)
         {
            end = start + strlen(start);
            endOfFile = true;
         }
         countLines(start, end);
         if( !isWhiteSpace(start, end) )
         {
            HtmlSection* sect = new HtmlSection(start, end, noOfHtmlSection++);
            _htmlSectList.push_back(sect);
            _sectList.push_back(sect);
         }
         if(endOfFile) return;
      }
      start = end+2;
      end = strstr(start, "%>");
      const char* test = strstr(start, "<%");
      if(!end || (test && test< end))
      {
         std::cerr << _inputName  << " line: " << _lineNo
                   <<". Unterminated '<%'\n";
         exit(1);
      }
      CodeSection* sect=0;
      if(checkSectType("g", &start, end, &_globalSect))
         if(checkSectType("!!", &start, end, &_initSect))
            if(checkSectType("!", &start, end, &_defSect))
               if(checkSectType("d", &start, end, &_destroySect))
                  if(checkSectType("p", &start, end, &_prologSect))
                     if(checkSectType("e", &start, end, &_epilogueSect))
                     {
                        if(!checkSectType("=", &start, end, &sect))
                           sect->setIsExpression();
                        else if(checkSectType(0, &start, end, &sect))
                           assert(0);
                        _sectList.push_back(sect);
                     }
      countLines(start, end);
      start = end + 2;
   }
}


/* Parse one dynamic page and write the C or C++ code that serves it. */
ProcessDynamicHtml::ProcessDynamicHtml(std::string name,
                                       std::string hashName,
                                       std::string inputName,
                                       std::string outputName,
                                       bool genCplusplus,
                                       bool noLineDirective,
                                       const char* data) :
   _name(name),
   _hashName(hashName),
   _inputName(inputName),
   _out((std::string(outputName + (genCplusplus ? ".cpp" : ".c"))).c_str(),
        std::ios::out),
   _genCplusplus(genCplusplus),
   _noLineDirective(noLineDirective),
   _globalSect(0),
   _defSect(0),
   _initSect(0),
   _destroySect(0),
   _prologSect(0),
   _epilogueSect(0),
   _lineNo(1)
{
#ifdef _WIN32
   // Use forward slashes in generated #line filenames so a backslash cannot escape a character.
   std::string::iterator fix;
   for(fix = _inputName.begin(); fix != _inputName.end() ; fix++)
   {
      if((*fix) == '\\')
         _inputName2 += "/";
      else
         _inputName2 += (*fix);
   }
#endif

   parse(data);

   _out << "#include <CspRunTm.h>\n";

   if(_globalSect)
      _globalSect->emit(_out);

   // Declare the page object and its block table.
   if(_genCplusplus)
      _out << "struct " << _hashName << ": public HttpPage {\n";
   else
      _out << "typedef struct " << _hashName << "{\n";
   if(_genCplusplus)
   {
      _out << i3;
      emitInitFunct(true, true);
      _out << ";\n";
      _out << i3 << "void cspDestroy();\n";
      _out << i3 <<
         "void service(HttpRequest* request, HttpResponse* response);\n";
   }
   if( ! _genCplusplus )
      _out << i3 << "HttpPage page;\n";
   _out << i3 << "CspReader* data;\n";
   if(_htmlSectList.size() != 0)
      _out << i3 << "HttpDiskBlock blocks["<<_htmlSectList.size()<<"];\n";
   if(_defSect)
      _defSect->emit(_out);
   _out << "} ";
   if( ! _genCplusplus )
      _out << _hashName;
   _out << ";\n";


   _out << "typedef union";
   _out << "{";
   _out << "struct " << _hashName << "* b1;";
   _out << "char b2[sizeof("<< _hashName <<") + " << _name.size()+1 << "];";
   _out << "} T" << _hashName << ";\n";
   _out << "static T" << _hashName << " " << _hashName << "_buf;\n\n";



   // Emit the cleanup hook for the page.
   if(_genCplusplus)
      _out << "void " << _hashName << "::cspDestroy()\n{\n";
   else
      _out <<  "static void " << _hashName << "_cspDestroy("
           << _hashName << "* this)\n{\n";
   if(_destroySect)
      _destroySect->emit(_out);
   _out << "}\n\n\n";


   // Emit the handler that runs the page code.
   if(_genCplusplus)
      _out << "void " << _hashName << "::service(";
   else
      _out << "static void " << _hashName << "_service_(" << _hashName
           <<"* this, ";
   _out << "HttpRequest* request, HttpResponse* response)\n{\n";

   if(_genCplusplus)
      _out << i3 << "if(!request) { cspDestroy(); return; }\n";
   else
   {
      _out << i3 << "if(!request) { "
           << _hashName << "_cspDestroy(this); return; }\n{\n";
   }

   if(_prologSect)
      _prologSect->emit(_out);
   // Keep the shared cleanup label reachable even when a page has no HTML.
   _out << i3 << "if(cspCheckCondition(request, response)) goto L_epilogue;\n{\n";

   SectionList::iterator iter;
   for(iter = _sectList.begin() ; iter != _sectList.end() ; iter++)
      (*iter)->emit(_out);
   _out <<  "}\nL_epilogue:\n";
   if(_epilogueSect)
      _epilogueSect->emit(_out);
   _out << ";\n";
   if(!_genCplusplus) _out << "}\n";

   _out << "}\n\n";

   // Adapt the handler to the HttpPage callback signature.
   TypeCast t(_hashName+"*", "&"+ _hashName + "_buf");
   _out << "static void " << _hashName << "_service(HttpPage* o,"
        << "HttpRequest* request, HttpResponse* response)\n{\n";
   if(_genCplusplus)
      _out << i3 << t << "->service(";
   else
      _out << i3 <<  _hashName << "_service_(" << t << ", ";
   _out << "request, response);\n}\n\n";

   // Initialize the page with offsets supplied by CspLink.
   emitInitFunct(true);   
   _out << "\n{\n";
   _out << i3 << "HttpDynamicMemPage_loadAndInit((HttpPage*)&"
        << _hashName << "_buf, this->data, sizeof("<<_hashName<<"), "
        << _hashName << "_service, nameOffset, "<< _name.size()+1<<");\n";
   HtmlSectionList::iterator hIter;
   for(hIter = _htmlSectList.begin() ; hIter != _htmlSectList.end() ; hIter++)
      (*hIter)->emitInit(_out);
   if(_initSect)
      _initSect->emit(_out);
   _out << "}\n\n";

   // Register the initialized page under its parent directory.

   _out << "#ifdef __cplusplus\nextern \"C\"\n#endif\n"
        << "void __" << _hashName
        << "_consructor(HttpDir* dir, CspReader* data, U32 nameOffset, ";
   if(_htmlSectList.size() == 0)
      _out << " U32 notUsed";
   else
      emitFuncDynArgs(true);
   _out << ")\n{\n";
   _out << i3 << t << "->data = data;\n";
   if(_genCplusplus)
      _out << i3 << t << "->init_(";
   else
      _out << i3 << _hashName <<"_init_(" << t << ", ";
   _out << "nameOffset";
   if(_htmlSectList.size() != 0)
   {
      _out << ", ";
      emitFuncDynArgs(false);
   }
   _out << ");\n";
   _out << i3 << "HttpDir_insertPage(dir, (HttpPage*)&" << _hashName
        << "_buf);\n";
   _out << "}\n";

   // CspLink reads a first block even when the page contains only code.
   if(_htmlSectList.size() == 0)
   {
      const char dummySection[] = {0};
      _htmlSectList.push_back(new HtmlSection(dummySection, dummySection, 0));
   }

}



/* Read compiler options before the input and output filenames. */
class ParseOptions
{
   public:
      ParseOptions(int& argc, char** argv[]);
      static void printHelpAndExit();

      bool _cplusplusFlag;
      bool _compress;
      bool _noLine;
      bool _output;
      const char* _outputName;
      const char* _pathFlag;

   private:
      enum FlagId { TNoFlag, Tcplusplus, TCompress, Tpath, TNoline, TOutput };
      struct Flag
      {
            const char *name;
            FlagId flagId;
      };
      FlagId findFlag(const char* param);
      static const Flag flags[];
};


const ParseOptions::Flag ParseOptions::flags[] = {
   { "--cplusplus",               ParseOptions::Tcplusplus },
   { "--compress",                ParseOptions::TCompress },
   { "--path",                    ParseOptions::Tpath },
   { "--noline",                  ParseOptions::TNoline},
   { "--output",                  ParseOptions::TOutput}
}; 


/* Look up a compiler option and return TNoFlag at the first positional argument. */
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


/* Read compiler options and leave the remaining filenames in argc and argv. */
ParseOptions::ParseOptions(int& argc, char** argv[]) :
   _cplusplusFlag(false),
   _compress(false),
   _noLine(false),
   _output(false),
   _outputName(0),
   _pathFlag(0)
{
   char** myArgv = *argv;
   for(int i = 1 ; i < argc ; i++)
   {
      switch(findFlag(myArgv[i]))
      {
         case Tcplusplus:
            _cplusplusFlag = true;
            break;
         case TCompress:
            _compress = true;
            break;
         case Tpath:
            i++;
            _pathFlag = myArgv[i];
            break;
         case TNoline:
            _noLine=true;
            break;
         case TOutput:
            i++;
            _output=true;
            _outputName = myArgv[i];
            break;
         default:
            argc -= i;
            (*argv) += i;
            return;
      }
   }
}


/* Print the supported input and output options and exit with a failure status. */
void
ParseOptions::printHelpAndExit()
{
   std::cerr << "Usage: cspCompile [flags] [outdir] infile\n";
   std::cerr << "Flags:\n";
   std::cerr << "  --cplusplus     Generate C++ code\n";
   std::cerr << "  --compress      Compress using gzip\n";
   std::cerr << "  --path path     strip path from infile\n";
   std::cerr << "  --noline        Suppress #line directives\n";
   std::cerr << "  --output name   Output name. Used by CspMakeGen\n\n";
   std::cerr << "  Use --output filename | outdir\n";
   exit(1);
}


#ifdef USE_Compress
/* Run gzip on a static asset and return its compressed bytes and byte count. */
char*
compress(const char* fileName, U32* size)
{
   FILE* fp = tmpfile();
   if(!fp)
   {
      perror("cspCompile: tmpfile");
      exit(1);
   }
   int fd=fileno(fp);
   if(fd < 0)
   {
      perror("cspCompile: fileno(fd)");
      exit(1);
   }
   pid_t pid = fork();
   if(pid < 0)
   {
      perror("cspCompile: fork");
      exit(1);
   }
   if(pid == 0)
   {
      if(dup2(fd, STDOUT_FILENO) < 0)
      {
         perror("cspCompile: dup2");
         _exit(1);
      }
      execlp("gzip", "gzip",
             "-n", // Omit the source filename and timestamp.
             "-c", // Write compressed bytes to stdout.
             "--", fileName, static_cast<char*>(0));
      perror("cspCompile child: execlp returned");
      _exit(1);
   }
   int status;
   if(pid != waitpid(pid, &status, 0))
   {
      perror("cspCompile: waitpid");
      exit(1);
   }
   if(!WIFEXITED(status) || WEXITSTATUS(status) != 0)
   {
      std::cerr << "gzip failed for " << fileName << std::endl;
      exit(1);
   }
   struct stat info;
   if(fstat(fd, &info) != 0 || fseek(fp, 0, SEEK_SET) != 0)
   {
      perror("cspCompile: cannot read gzip output");
      exit(1);
   }
   *size = static_cast<U32>(info.st_size);
   if(info.st_size <= 0 || static_cast<off_t>(*size) != info.st_size)
   {
      std::cerr << "Invalid gzip output size for " << fileName << std::endl;
      exit(1);
   }
   char* data = (char*)malloc(*size);
   if(!data)
      errMem();
   if(fread(data, 1, *size, fp) != *size)
   {
      std::cerr << "Cannot read gzip output for " << fileName << std::endl;
      exit(1);
   }
   fclose(fp);
   return data;
}
#endif


/* Report a fatal BAS error at its source location and stop the compiler. */
BA_API void baFatalEf(BaFatalErrorCodes ecode1, unsigned int ecode2,
                      const char* file, int line)
{
   fprintf(stderr,"Fatal err: %d %d: %s:%d\n",ecode1,ecode2,file,line);
   exit(1);
}

/* Compile one asset into CSP data and emit a request handler for dynamic HTML. */
int
main(int argc, char* argv[])
{
   cspCompileTypeIntegrityCheck();
   ParseOptions options(argc, &argv);

   if(  ! ((options._output == true && argc == 1) ||
           (options._output == false && argc == 2))  )
   {
      ParseOptions::printHelpAndExit();
   }

   Stat statOut(argv[0]);
   if(options._output == false && !statOut.isDir())
   {
      std::cerr << argv[0] << " is not a directory\n";
      exit(1);
   }

      char* inputName = argv[options._output ? 0 : 1];
      Stat statIn(inputName);
      if(!statIn.isFile())
      {
         std::cerr << inputName << " is not a file\n";
         ParseOptions::printHelpAndExit();
      }
      FILE* infp = fopen(inputName, "rb");
      if(!infp)
      {
         std::cerr << " Cannot open " << inputName << ". File is protected\n";
         exit(1);
      }
      char* data = (char*)malloc(statIn.getSize()+1);
      if(!data)
         errMem();
      if(fread(data, statIn.getSize(), 1, infp) != 1)
      {
         perror("fread");
         exit(1);
      }
      data[statIn.getSize()]=0;

      char* ref = splitPath(inputName);
      const char* dot = strrchr(ref ? ref + 1 : inputName, '.');
      const char* ext = dot ? dot + 1 : "";
      const char* mimeType = httpFindMime(ext);
      std::string mime;
      if(mimeType)
      {
         mime = mimeType;
      }
      else if(strcmp(ext, "shtml") != 0)
      {
         std::cerr << "Error, unknown mime type: " << inputName << std::endl;
         exit(1);
      }


      std::string name = ref ? ref+1 : inputName;
      std::string path = ref ? std::string(inputName, ref - inputName) : "";
      if(options._pathFlag)
      {
         if(path.find_first_of(options._pathFlag, 0) == std::string::npos)
         {
            std::cerr << "path " << options._pathFlag << " not matching "
                      << path.c_str() << std::endl;
            exit(0);
         }
         char* ref = splitPath((char*)options._pathFlag);
         path = (ref && ref[1] == 0) ?
            path.erase(0, strlen(options._pathFlag)) :
            path.erase(0, strlen(options._pathFlag)+1);
      }
#ifdef FIX_PATH
      char* fix = strdup(path.c_str());
      for(int i = 0 ; fix[i] ; i++)
         if(fix[i] == '\\')
            fix[i] = '/';
      path = fix;
      free(fix);
#endif
      std::string hashName = name + computeKey(path.c_str());
      
      ref = splitPath(argv[0]);
      std::string outputName = options._output ? options._outputName :
         (ref && ref[1] == 0 ?
          std::string(argv[0]) + name :
          std::string(argv[0]) + std::string(PATH_SEP) + name) ;
      std::string datName = outputName + std::string(".dat");

      FILE* datfp = fopen(datName.c_str(), "wb");
      if(!datfp)
      {
         std::cerr << "Cannot open " << datName.c_str() << std::endl;
         exit(1);
      }

      // A filename may contain characters that cannot appear in a C identifier.
      hashName = convert2CLabel(hashName);

      if( !strncmp(mime.c_str(),"text/html",9) && strstr(data, "<%"))
      {
         /* +--------------------+
          * | HttpDiskPage       |
          * |   n HttpDiskBlocks |
          * +--------------------+
          * | path\0             |
          * +--------------------+
          * | name\0             |
          * +--------------------+
          * | hashName\0         |
          * +--------------------+
          * | n payload blocks   |
          * +--------------------+
          */

         /* Give the handler and its data file the same symbol suffix so a
          * mismatched pair fails at link time. */
         char buf[5];
         sprintf(buf, "%X", static_cast<unsigned int>(time(0) & 0xFFFF));
         hashName += buf;
         ProcessDynamicHtml p(name, hashName, inputName, outputName,
                              options._cplusplusFlag,
                              options._noLine,
                              data);
         U32 pageSize = sizeof(HttpDiskPage) +
            sizeof(HttpDiskBlock) * (p.getNoOfBlocks()-1);
         HttpDiskPage* page = (HttpDiskPage*)malloc(pageSize);
         if(!page) errMem();
         page->magicNo = baHtonl(HTTP_MAGIC_NO);
         page->isDynamic = 1;
         page->noOfBlocks = baHtonl(p.getNoOfBlocks());
         U32 offset = pageSize + path.size() + 1 + name.size() + 1 +
            hashName.size() + 1;
         HtmlSectionList::const_iterator iter = p.getFirstBlock();
         U32 i;
         for(i = 0 ; iter != p.getLastBlock() ; i++, iter++)
         {
            page->blocks[i].offset = baHtonl(offset);
            page->blocks[i].size = baHtonl((*iter)->getSize());
            offset += (*iter)->getSize();
            offset += 4; // Leave room for the block signature.
         }
         assert(i == p.getNoOfBlocks());
         fwrite(page, pageSize, 1, datfp);
         fwrite(path.c_str(), path.size() + 1, 1, datfp);
         fwrite(name.c_str(), name.size() + 1, 1, datfp);
         fwrite(hashName.c_str(), hashName.size() + 1, 1, datfp);
         for(iter = p.getFirstBlock() ; iter != p.getLastBlock() ; iter++)
         {
            fwrite(&page->magicNo, 4, 1, datfp);
            fwrite((*iter)->getData(), (*iter)->getSize(), 1, datfp);
         }
      }
      else
      {
         /* +--------------------+
          * | HttpDiskPage       |
          * +--------------------+
          * | path\0             |
          * +--------------------+
          * | name\0             |
          * +--------------------+
          * | hashName\0         |
          * +--------------------+
          * | mime\0             |
          * +--------------------+
          * | payload data       |
          * +--------------------+
          */
         HttpDiskPage page;
         page.magicNo = baHtonl(HTTP_MAGIC_NO);
#ifdef USE_Compress
         U32 size;
         if(options._compress)
         {
            free(data);
            page.noOfBlocks = baHtonl(1);
            data = compress(inputName, &size);
         }
         else
         {
            size = statIn.getSize();
            page.noOfBlocks = 0;
         }
#else
         if(options._compress)
         {
            fprintf(stderr, "Program not compiled with USE_Compress\n");
            exit(1);
         }
         page.noOfBlocks = 0;
         U32 size = statIn.getSize();
#endif
         page.isDynamic = 0;
         U32 offset = sizeof(HttpDiskPage) + path.size() + 1 + name.size() + 1 +
            hashName.size() + 1 + mime.size() + 1;
         page.blocks[0].offset = baHtonl(offset);
         page.blocks[0].size = baHtonl(size);
         fwrite(&page, sizeof(HttpDiskPage), 1, datfp);
         fwrite(path.c_str(), path.size() + 1, 1, datfp);
         fwrite(name.c_str(), name.size() + 1, 1, datfp);
         fwrite(hashName.c_str(), hashName.size() + 1, 1, datfp);
         fwrite(mime.c_str(), mime.size() + 1, 1, datfp);
         fwrite(&page.magicNo, 4, 1, datfp);
         fwrite(data, size, 1, datfp);
      }
      fclose(infp);
      fclose(datfp);
   return 0;
}
