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
 *   $Id: ThreadLibArch.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2011
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

#ifndef ThreadLib_hpp
#define ThreadLib_hpp

#include <TargConfig.h>
#include <time.h>

#define BA_OS_CHECK

#if defined(NDEBUG) && !defined(BA_OS_CHECK)
#define Thread_ce(x) x
#else
#ifdef __cplusplus
extern "C" {
#endif
BA_API void Thread_cef(Error status, const char* file, int line);
#ifdef __cplusplus
}
#endif
#define Thread_ce(x) Thread_cef(x, __FILE__, __LINE__)
#endif


typedef struct ThreadMutexBase
{
      Value tid; /* Lock owner */
      LocalMutex mutex;
} ThreadMutexBase;

#define ThreadMutex_constructor(o) \
  Thread_ce(CreateLocalMutex(&(o)->mutex))

#define ThreadMutex_destructor(o) \
  Thread_ce(CloseLocalMutex((o)->mutex))

#define ThreadMutex_set(o) do {\
   Thread_ce(WaitForLocalMutex((o)->mutex));\
   Thread_ce(GetTaskUniqueId(CurrentTask(), &(o)->tid));\
} while(0)

#define ThreadMutex_release(o) do{\
   (o)->tid=0;\
   Thread_ce(ReleaseLocalMutex((o)->mutex));\
} while(0)

#ifdef __cplusplus
extern "C" {
#endif
int ThreadMutex_isOwner(ThreadMutex* o);
#ifdef __cplusplus
}
#endif



typedef struct {
  Semaphore sem;
} ThreadSemaphoreBase;

#define ThreadSemaphore_constructor(o) Thread_ce(CreateSemaphore(0, &(o)->sem))
#define ThreadSemaphore_destructor(o) Thread_ce(CloseSemaphore((o)->sem))
#define ThreadSemaphore_wait(o) Thread_ce(WaitForSemaphore((o)->sem))
#define ThreadSemaphore_signal(o) Thread_ce(ReleaseSemaphore((o)->sem))




typedef struct ThreadBase
{
      Task task;
      Thread_Run runnable;
} ThreadBase;



#define Thread_sleep(milliseconds) usleep(1000*milliseconds)
#define Thread_start(o) Thread_ce(RunTask((o)->task))
#define Thread_destructor(o) Thread_ce(CommonCloseTask((o)->task))

#ifdef __cplusplus
extern "C" {
#endif
BA_API void Thread_constructor(
   ThreadBase* o, Thread_Run r, ThreadPriority priority, int stackSize);
#ifdef __cplusplus
}
#endif


#endif
