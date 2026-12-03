/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 Barracuda Application Server
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: resources.c 7073 2026-12-03 03:25:01Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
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

/* VM resources are linked into the executable for host and cross builds. */
#include <barracuda.h>
#define STATIC static
#include "vm-data.h"
#undef STATIC

static int readZip(CspReader* reader, void* data, U32 offset, U32 size, int blockStart)
{
   (void)reader;
   (void)blockStart;
   if(offset > sizeof(bytes) || size > sizeof(bytes) - offset)
   {
      return -1;
   }
   memcpy(data, bytes + offset, size);
   return 0;
}

ZipReader* xluaResources(void)
{
   static ZipReader reader;
   ZipReader_constructor(&reader, readZip, sizeof(bytes));
   CspReader_setIsValid(&reader);
   return &reader;
}
