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
 *   $Id: ThreadLib.c 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2002 - 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

#ifndef BA_LIB
#define BA_LIB 1
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif


#include <windows.h>
#include <ThreadLib.h>
#include <process.h>
#include <errno.h>
#include <BaErrorCodes.h>

void
_baClckGettime(BaTimeEx* spec)
{
   FILETIME ft;
   ULARGE_INTEGER wintime;
   GetSystemTimeAsFileTime(&ft);
   wintime.LowPart  = ft.dwLowDateTime;
   wintime.HighPart = ft.dwHighDateTime;
   wintime.QuadPart -= 116444736000000000i64;  /* 1jan1601 to 1jan1970 */
   spec->sec = wintime.QuadPart / 10000000i64; /* seconds */
   spec->nsec = wintime.QuadPart % 10000000i64 *100; /* nano-seconds */
   spec->offset=0;
}


static unsigned __stdcall Thread_threadStart(void* self)
{
   Thread* thread = (Thread*)self;
   thread->runnable(thread);
   return 0;
}

BA_API void
Thread_constructor(
   Thread* o, Thread_Run r, ThreadPriority priority, int stackSize)
{
  unsigned threadid;
  HANDLE h;
  int prioNT;

  switch(priority) {
    case ThreadPrioLowest:  prioNT = THREAD_PRIORITY_LOWEST; break;
    case ThreadPrioLow:     prioNT = THREAD_PRIORITY_BELOW_NORMAL; break;
    case ThreadPrioNormal:  prioNT = THREAD_PRIORITY_NORMAL; break;
    case ThreadPrioHigh:    prioNT = THREAD_PRIORITY_ABOVE_NORMAL; break;
    case ThreadPrioHighest: prioNT = THREAD_PRIORITY_HIGHEST; break;
    default: baAssert(0); prioNT = THREAD_PRIORITY_NORMAL; break;
  }

  h = (HANDLE) _beginthreadex(NULL, stackSize, Thread_threadStart, o,
                     CREATE_SUSPENDED, &threadid);

  if (h && h != (HANDLE)-1) {
    if (prioNT != THREAD_PRIORITY_NORMAL)
      SetThreadPriority(h, prioNT);

    o->id = h;      /* unfortunate name clash */
    o->runnable = r;
  }
  else {
    o->id = (HANDLE)-1;
    o->runnable = NULL;
    baFatalE(FE_THREAD_LIB, errno);
  }
}


BA_API void Thread_destructor(Thread* o)
{
  if (o->id && o->id != (HANDLE)-1) {
    CloseHandle(o->id);
    o->id = (HANDLE)-1;
  }
}
