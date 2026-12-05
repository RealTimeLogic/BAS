/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 Barracuda Embedded Web-Server
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: FileZipReader.h 7038 2026-11-30 20:47:21Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2003
 *
 *   This software is copyrighted by and is the sole property of Real
 *   Time Logic LLC.  All rights, title, ownership, or other interests in
 *   the software remain the property of Real Time Logic LLC. This
 *   software may only be used in accordance with the terms and
 *   conditions stipulated in the corresponding license agreement under
 *   which the software has been supplied. Any unauthorized use,
 *   duplication, transmission, distribution, or disclosure of this
 *   software is expressly forbidden.
 *
 *   This Copyright notice may not be removed or modified without prior
 *   written consent of Real Time Logic LLC.
 *
 *   Real Time Logic LLC. reserves the right to modify this software
 *   without notice.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */
#ifndef __FileZipReader_h
#define __FileZipReader_h

#include <ZipFileIterator.h>
#include <BaFile.h>

/** Example code that shows you how to write a ZipReader interface for
the ZipIo class.
@ingroup IO

This example code shows you how to write a ZipReader driver object.
The ZipIo class uses the ZipReader driver object when reading Zip-data
from a Zip-File. See class ZipIo for more information.

This example code uses the file system for reading the Zip-File.
The constructor opens the Zip-File and method "diskRead", see code,  uses
the Posix function fseek for setting the file pointer to the requested
offset position and function fread for reading the actual data.

 */
typedef struct FileZipReader
#ifdef __cplusplus
: public ZipReader
{
   /** The ZipReader constructor opens the Zip-File for reading.
       You must call CspReader::isValid, which informs you if the constructor
       successfully opened the Zip-File for reading.
       \param pathName is the path and name to the Zip-File.
   */
   FileZipReader(const char* pathName);
      
   /** The destructor closes the file connection.
    */
   ~FileZipReader();

   private:
#else
{
   ZipReader reader;
#endif
      U32 currentOffset;
      ResIntfPtr fp;
} FileZipReader;

#ifdef __cplusplus
extern "C" {
#endif
void FileZipReader_constructor(FileZipReader* o,
                                     const char* pathName);
void FileZipReader_destructor(FileZipReader* o);
#ifdef __cplusplus
}
inline FileZipReader::FileZipReader(const char* pathName) {
   FileZipReader_constructor(this, pathName); }
inline FileZipReader::~FileZipReader() {
   FileZipReader_destructor(this); }
#endif


#endif
