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
 *   $Id: resources.c 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

/* Expose the ZIP embedded by the xlua build as a read-only source of Lua modules. */
#include <barracuda.h>
#define STATIC static
#include "vm-data.h"
#undef STATIC

/* Copy a byte range from the embedded ZIP. Return -1 if the range exceeds the array. */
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

/* Initialize and return the process-owned ZIP reader used to mount the Lua
 * resources. */
ZipReader* xluaResources(void)
{
   static ZipReader reader;
   ZipReader_constructor(&reader, readZip, sizeof(bytes));
   CspReader_setIsValid(&reader);
   return &reader;
}
