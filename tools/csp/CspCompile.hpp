/*
 *     ____             _________                __                _     
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__  
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/  
 *                                                       /____/          
 *
 *                  Barracuda Embedded Web-Server
 *
 ****************************************************************************
 *
 *   $Id: CspCompile.hpp 7080 2026-12-03 19:45:48Z wini $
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

/* Shared filesystem and code-generation helpers for CspCompile and CspLink. */

#ifndef __httpCompile_hpp
#define __httpCompile_hpp

#include "CspCompileCommon.h"

#include <time.h>
#include <sys/stat.h>
#include <iostream>
#include <string>
#include <stdio.h>

#if defined(_WIN32) || defined(__CYGWIN32__)
#define FIX_PATH
#endif

#ifdef _WIN32
#define PATH_SEP "\\"
#else
#define PATH_SEP "/"
#endif

#ifdef _WIN32
#define S_ISDIR(st_mode) _S_IFDIR & st_mode
#endif
struct Stat
{
      enum Type { IsDir, IsFile };
      /* Read the filesystem metadata once for the compiler's input checks. */
      Stat(const char* name)
      {
         if(stat(name, &statBuf))
         {
            std::cerr << "Unable to stat " << name << std::endl;
            exit(1);
         }
         if(S_ISDIR(statBuf.st_mode)) 
            type = IsDir;
         else
            type = IsFile;
      }
      /* Return true for a directory input. */
      bool isDir() { return type == IsDir; }
      /* Return true for an input classified as a file. */
      bool isFile() { return type == IsFile; }
      /* Return the modification time reported by stat. */
      time_t getTime() { return statBuf.st_mtime; }
      /* Return the file size in bytes as reported by stat. */
      size_t getSize() { return statBuf.st_size; }
   private:
      struct stat statBuf;
      Type type;
};

/* Sum the path bytes and format the result as a hexadecimal suffix for generated
 * names. */
inline std::string
computeKey(const char* path)
{
   U32 key;
   for(key = 0 ; *path ; path++)
      key += *path;
   char buf[10];
   sprintf(buf, "%X", key);
   return buf;
}

/* Replace nonalphanumeric characters with underscores for use in generated C
 * identifiers. */
inline std::string convert2CLabel(std::string str)
{
   char* strRef = (char*)str.c_str();
   char* s = strRef;
   while(*s)
   {
      if(!isalnum(*s))
         *s = '_';
      s++;
   }
   return std::string(strRef);
}

class TypeCast
{
  friend std::ostream& operator << (std::ostream& os, const TypeCast& t);

public:
   /* Keep a type and an expression together for the generated C cast. */
   TypeCast(std::string type, std::string name) : _type(type), _name(name) {}
private:
   std::string _type;
   std::string _name;
};

/* Write a parenthesized C cast to the generated source. */
inline std::ostream& operator << (std::ostream& os, const TypeCast& t)
{
   return os << "((" << t._type.c_str() << ")" << t._name.c_str() << ")";
}

/* Indent a generated statement by one level. */
inline std::ostream& i3(std::ostream& os) { return os << "   "; }
/* Indent a generated statement by two levels. */
inline std::ostream& i6(std::ostream& os) { return os << "      "; }


#endif /* __httpCompile_hpp */
