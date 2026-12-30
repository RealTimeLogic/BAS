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
 *   $Id: RecIoIter.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2008
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */
#ifndef _RecIoIter_h
#define _RecIoIter_h

#include <IoIntf.h>
#include <BaServerLib.h>

struct RecIoIter;

typedef int (*RecIoIter_OnResponse)(
   struct RecIoIter* o, const char* from, const char* to, IoStat* st);
typedef int (*RecIoIter_OnErr)(
   struct RecIoIter* o, const char* name, int err, const char* errMsg);

typedef struct RecIoIter
{
      IoStat st;
      AllocatorIntf* alloc;
      IoIntf* io;
      RecIoIter_OnResponse onResponseFp;
      RecIoIter_OnErr onErrFp;
      int recCounter;
} RecIoIter;

#define RecIoIter_constructor( \
o, allocMA, ioMA, onResponseFpMA, onErrFpMA) do { \
   (o)->alloc=allocMA; \
   (o)->io=ioMA; \
   (o)->onResponseFp=onResponseFpMA; \
   (o)->onErrFp=onErrFpMA; \
   (o)->recCounter=0; \
} while(0)   


BA_API int RecIoIter_doResource(RecIoIter* o,const char* from,const char* to);

#endif
