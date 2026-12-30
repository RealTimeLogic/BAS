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
 *   COPYRIGHT:  Real Time Logic LLC, 2004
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


#ifdef NDEBUG
#define Thread_ce(x) x
#else
#ifdef __cplusplus
extern "C" {
#endif
void Thread_cef(BOOLEAN ok, const char* file, int line);
#ifdef __cplusplus
}
#endif
#define Thread_ce(x) Thread_cef(x, __FILE__, __LINE__)
#endif


struct ThreadSemaphoreBase;
struct ThreadMutexBase;

typedef struct ThreadSemaphoreBase
{
      SCB_PTR sem;
} ThreadSemaphoreBase;

#define ThreadSemaphore_constructor(o) do {    \
      (o)->sem=smx_SemCreate(0,0,0);           \
      baAssert((o)->sem);                      \
} while(0)
#define ThreadSemaphore_destructor(o) Thread_ce(smx_SemDelete(&(o)->sem))
#define ThreadSemaphore_wait(o) Thread_ce(smx_SemTest((o)->sem,SMX_TMO_INF))
#define ThreadSemaphore_signal(o) Thread_ce(smx_SemSignal((o)->sem)) 





typedef struct ThreadMutexBase
{
   TCB_PTR tid;
   MUCB_PTR mutex;
} ThreadMutexBase;


#define ThreadMutex_constructor(o)  do {      \
   (o)->mutex = smx_MutexCreate(1,0,0);       \
   baAssert((o)->mutex);                      \
} while(0)

#define ThreadMutex_destructor(o) Thread_ce(smx_MutexDelete(&(o)->mutex))

#define ThreadMutex_set(o) do {                                 \
      Thread_ce(smx_MutexGet((o)->mutex,SMX_TMO_INF));          \
      (o)->tid=sb_OS_TASK_GET_CURRENT();                        \
   } while(0)

#define ThreadMutex_release(o) do{              \
      (o)->tid=0;                               \
      Thread_ce(smx_MutexRelease((o)->mutex));  \
   } while(0)

#define ThreadMutex_isOwner(o) sb_OS_TASK_IS_CURRENT((o)->tid)



typedef struct ThreadBase
{
      Thread_Run runnable;
      TCB_PTR task;
} ThreadBase;

#define Thread_destructor(o)

#ifdef __cplusplus
extern "C" {
#endif
void Thread_constructor(
   ThreadBase* o, Thread_Run r, ThreadPriority priority, int stackSize);
void Thread_start(ThreadBase* o);
#ifdef __cplusplus
}
#endif

#define Thread_sleep(milliseconds) sb_OS_WAIT_MSEC_MT(milliseconds)


#endif
