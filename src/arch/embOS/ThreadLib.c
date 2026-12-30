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
 *   COPYRIGHT:  Real Time Logic LLC, 2004 - 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */
#include <time.h> /* For some strange reason: compile error if not included */
#include <ThreadLib.h>
#include <HttpTrace.h>

void
Thread_constructor(Thread* o, Thread_Run r, ThreadPriority tp, int stackSize)
{
   unsigned char prio;

   prio = OS_GetPriority(OS_GetpCurrentTask());
   switch (tp)
   {
      case ThreadPrioLowest:  prio += 2; break;
      case ThreadPrioLow:     prio += 1; break;
      case ThreadPrioNormal:  prio += 0; break;
      case ThreadPrioHigh:    prio -= 1; break;
      case ThreadPrioHighest: prio -= 2; break;
   }

   o->stack = baMalloc(sizeof(int) * ((stackSize + sizeof(int) - 1) / sizeof(int)));
   if(o->stack == NULL)
   {
      TRPR(("Thread::Thread, stack creation failed"));
      return;
   }
   OS_EnterRegion();
   OS_CreateTaskEx(&(o)->task, "BAS", prio, (void(*)(void*))r, o->stack, stackSize, 0, (void*)o);
   OS_Suspend(&(o)->task);
   OS_LeaveRegion();
}


BaTime
baGetUnixTime(void)
{
   return (U32)OS_GetTime32() / 1000;  /* one tick each ms */
}


U32
baGetMsClock(void)
{
   return (U32)OS_GetTime32();  
}
