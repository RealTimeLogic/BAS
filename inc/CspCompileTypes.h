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
 *   $Id: CspCompileTypes.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2002
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */
#ifndef __CspCompileTypes_h
#define __CspCompileTypes_h

#include "TargConfig.h"

#define HTTP_MAGIC_NO 0x12345678

typedef struct HttpDiskBlock
{
      U32 offset;
      U32 size;
} HttpDiskBlock;

typedef struct HttpDiskPage
{
      U32 magicNo;
      U32 isDynamic;
      U32 noOfBlocks;
      HttpDiskBlock blocks[1];
} HttpDiskPage;


#endif /* __CspCompileTypes_h */
