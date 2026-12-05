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
 *   $Id: ThreadLib.c 7038 2026-11-30 20:47:21Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2004 - 2026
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



#include <ThreadLib.h>

#ifndef NDEBUG
void
Thread_cef(BOOLEAN ok, const char* file, int line)
{
   if(!ok)
   {
      baFatalEf(FE_THREAD_LIB, smx_ct->err, file, line);
   }
}
#endif


static u32 __unixTimeBase;
void baSetUnixTime(u32 time)
{
   __unixTimeBase = time;
}
BaTime baGetUnixTime(void)
{
   return (BaTime)sb_OS_STIME_GET() + (BaTime)__unixTimeBase;
}

u32 baGetClock()
{
   return sb_OS_STIME_GET();
}



static void
Thread_threadStart(void)
{
   TCB_PTR task = sb_OS_TASK_GET_CURRENT();
   Thread* thread = (Thread*)task->thisptr;
   thread->runnable(thread);
   sb_OS_TASK_DELETE(&task);
   baAssert(0);
}


void
Thread_constructor(
   ThreadBase* o, Thread_Run r, ThreadPriority priority, int stackSize)
{
   u8 taskPrio = sb_OS_TASK_GET_CURRENT()->pri;
   o->runnable = r;
   switch(priority)
   {
      case ThreadPrioLowest:  taskPrio -= 2; break;
      case ThreadPrioLow:     taskPrio -= 1; break;
      case ThreadPrioNormal:                 break;
      case ThreadPrioHigh:    taskPrio += 1; break;
      case ThreadPrioHighest: taskPrio += 2; break;
      default:
         baAssert(0);
   }
   o->task=smx_TaskCreate(Thread_threadStart,taskPrio,stackSize,SMX_FL_NONE,0);
   if(!o->task)
      baFatalE(FE_THREAD_LIB,smx_errno);
   o->task->thisptr=o;
}


void
Thread_start(ThreadBase* o)
{
   smx_TaskStart(o->task);
}
