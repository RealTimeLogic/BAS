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
 *
 *   $Id: Main.c 5594 2024-12-12 16:18:11Z wini $
 *
 *   COPYRIGHT:  Real Time Logic, 2026
 *               https://realtimelogic.com
 *
 *   The copyright to the program herein is the property of
 *   Real Time Logic. The program may be used or copied only
 *   with the written permission from Real Time Logic or
 *   in accordance with the terms and conditions stipulated in
 *   the agreement under which the program has been supplied.
 ****************************************************************************
 *
 */


/*
  This file contains the main entry point for HLOS builds. You must
  replace this code with a thread/task in an embedded system.
*/

#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <direct.h>
#define chdir _chdir
#elif !__CODEWARRIOR__
#include <unistd.h>
#endif
#include <BaServerLib.h>
#include<string.h>
#include <sys/stat.h>

extern void hostInit(void);
extern void barracuda(void);
#if BA_ALLOCATOR == BA_ALLOCATOR_DLMALLOC
extern void init_dlmalloc(char* heapstart, char* heapend);
#endif

#ifndef CHANGE_2_OBJ_DIR
#if defined(BA_WINDOWS) || defined(BA_POSIX)
#define CHANGE_2_OBJ_DIR 1
#else
#define CHANGE_2_OBJ_DIR 0
#endif
#endif


/* Changes the current directory to the object directory.

   Changing the directory to the object directory is not required, but
   it simplifies using the examples on a host operating system. When
   using the DiskIo, the example programs are designed to run from the
   object directory and will fail if run from another directory.
*/
#if CHANGE_2_OBJ_DIR
static void
change2ObjDir(const char* argv0)
{
   struct stat st;
#ifdef _WIN32
   char* path=0;
#else
   (void)argv0;
#endif
   const char* cpath="../obj";
   if( ! stat(cpath,&st) )
   {
      const char* cpath2="../obj/debug";
      if( ! stat(cpath2,&st) ) cpath = cpath2;
   }
   else
   {
      cpath="../obj";
      if( ! stat(cpath,&st) )
      {
         const char* cpath2="../obj/debug";
         if( ! stat(cpath2,&st) ) cpath = cpath2;
      }
      else
      {
#ifdef _WIN32
         char* ptr;
         cpath=0;
         path = baStrdup(argv0);
         ptr = strrchr(path, '\\');
         if(ptr)
         {
            *ptr=0;
            if( ! stat(path,&st) ) cpath=path;
         }
#else
         cpath=0;
#endif
      }
   }
   if(cpath)
      printf("Changing directory to: %s%s\n",cpath,chdir(cpath) ? " FAILED!!!" : "");
   else
      printf("Warning: cannot find the object directory\n");
#ifdef _WIN32
   if(path) baFree(path);
#endif
}
#else
#define change2ObjDir(argv) (void)argv
#endif

#if BA_ALLOCATOR == BA_ALLOCATOR_DLMALLOC
static void memExhausted(void)
{
   printf("WARNING: memory low\n");
}
#endif

int
main(int argc, char* argv[])
{
#if BA_ALLOCATOR == BA_ALLOCATOR_DLMALLOC
   static char poolBuf[3 * 1024 * 1024];
   init_dlmalloc(poolBuf, poolBuf + sizeof(poolBuf));
   dlmalloc_setExhaustedCB(memExhausted);
#endif
   (void)argc;

   change2ObjDir(argv[0]);

   hostInit(); /* See HostInit.c */
   barracuda(); /* See barracuda.c. Never returns */
   return 0; /* Remove compiler warning */
}
