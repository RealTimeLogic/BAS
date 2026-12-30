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
 *   COPYRIGHT:  Real Time Logic LLC, 2015 - 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */



#include <ThreadLib.h>
#include <string.h>

#if configUSE_TIMERS != 1
#error configUSE_TIMERS must be enabled
#endif

#ifdef ESP_PLATFORM

void
_baClckGettime(BaTimeEx* spec)
{
   struct timespec t;
   clock_gettime(CLOCK_REALTIME, &t);
   spec->sec=t.tv_sec;
   spec->nsec=t.tv_nsec;
   spec->offset=0;
}

#else /* not ESP */

static U32 unixTime;

static void secTimerCallback(TimerHandle_t notUsed)
{
   (void)notUsed;
   unixTime++;
}

void baSetUnixTime(BaTime time)
{
   static int started=0;
   unixTime = time;
   if(!started)
   {
      started=1;

      xTimerStart(xTimerCreate("BAS-tick",
                   1000 / portTICK_PERIOD_MS,
                   pdTRUE,
                   0,
                   secTimerCallback),0);
   }
}

BaTime baGetUnixTime(void)
{
   return unixTime;
}
#endif /* not ESP_PLATFORM */


unsigned int baGetMsClock()
{
   return xTaskGetTickCount() * portTICK_PERIOD_MS;
}


void ThreadSemaphore_wait(ThreadSemaphore* o)
{
   if(o->waitTask)
   {
      baAssert(xTaskGetCurrentTaskHandle() == o->waitTask);
   }
   else
   {
      o->waitTask = xTaskGetCurrentTaskHandle();
   }
   if(o->preWaitCount <= 0)
   {
      ulTaskNotifyTake( pdTRUE, portMAX_DELAY );
   }
   o->preWaitCount--;
}


void ThreadSemaphore_signal(ThreadSemaphore* o)
{
   o->preWaitCount++;
   if(o->waitTask)
   {
      xTaskNotifyGive(o->waitTask);
   }
}

void ThreadSemaphore_signal_from_isr(ThreadSemaphore* o)
{
   o->preWaitCount++;
   if(o->waitTask)
   {
      vTaskNotifyGiveFromISR(o->waitTask, NULL);
   }
}

static void
Thread_threadStart(void* thread)
{
   while(xSemaphoreTake(((Thread*)thread)->sem, portMAX_DELAY) != pdTRUE);
   vSemaphoreDelete(((Thread*)thread)->sem);
   ((Thread*)thread)->runnable((Thread*)thread);
   Thread_destructor((Thread*)thread);
   baAssert(0);
}


void Thread_destructor(ThreadBase* o)
{
   TaskHandle_t tid = o->tid;
   if(tid)
   {
      o->tid=0;
      vTaskDelete(tid);
   }
}


#if BA_ENABLE_THREAD_NAMES
void
_Thread_constructor(ThreadBase* o, Thread_Run r, ThreadPriority priority,
                    int stackSize, const char* taskName)
#else
void
Thread_constructor(
   ThreadBase* o, Thread_Run r, ThreadPriority priority, int stackSize)
#endif
{
   UBaseType_t taskPrio=4;
   
#if BA_ENABLE_THREAD_NAMES
   for(;;)
   {
      const char* ptr = strchr(taskName, '/');
      if(!ptr)
         break;
      taskName=ptr+1;
   }
#else
   const char* taskName = "BAS";
#endif
    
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
   
   o->sem=xSemaphoreCreateBinary();
   if(!o->sem)
      baFatalE(FE_THREAD_LIB,__LINE__);
   o->tid=0;
   o->runnable = r;

#ifndef ESP_PLATFORM
   /* ESP-IDF takes bytes. This 32-bit FreeRTOS port takes stack words. */
   stackSize /= 4;
#endif
   TST_OK(xTaskCreate(Thread_threadStart, taskName, stackSize, o,
                      taskPrio, &o->tid));
   if(!o->tid)
      baFatalE(FE_THREAD_LIB,__LINE__);
}
