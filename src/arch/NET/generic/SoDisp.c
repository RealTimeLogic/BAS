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
 *   $Id: SoDisp.c 7202 2026-12-16 19:37:27Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2002 - 2026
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

#ifndef BA_LIB
#define BA_LIB 1
#endif

#define sodisp_c 1

#ifdef __cplusplus
#error Cannot compile any Barracuda code in C++ mode
#endif

#include <HttpServer.h>
#include <HttpTrace.h>
#include <stddef.h>
#include <stdlib.h>

#ifndef BA_FD_SET
#define BA_FD_SET FD_SET
#define BA_FD_ZERO FD_ZERO
#define BA_FD_ISSET FD_ISSET
#define baFdSet fd_set
#endif


/*
  Failure to perform a non blocking connect is signaled via readfds
  for POSIX select, however, Windows uses a non standard mechanism and
  signals this via exceptfds.
  NON_BLOCK_CON_EX -> Non Blocking Connect failures signaled via Exceptfds
*/
#ifdef BA_WINDOWS
#define NON_BLOCK_CON_EX
#endif

#include <SoDispWakeup.ch>

#if BA_SODISP_WAKE_FD && !defined(BA_SODISP_ADD_FD)
#ifndef BA_SODISP_FD_LIMIT
#define BA_SODISP_FD_LIMIT FD_SETSIZE
#endif
static int
SoDisp_addWakeFd(int fd, baFdSet* set, int* high)
{
   if(fd < 0 || fd >= BA_SODISP_FD_LIMIT)
      return 0;
   BA_FD_SET(fd, set);
   if(fd > *high)
      *high = fd;
   if(!*high)
      *high = 1; /* Descriptor zero can be the only monitored descriptor. */
   return 1;
}
#define BA_SODISP_ADD_FD(fd,set,high) SoDisp_addWakeFd(fd,set,&(high))
#endif

extern UserDefinedErrHandler barracudaUserDefinedErrHandler;


BA_API void
baFatalEf(BaFatalErrorCodes ecode1, unsigned int ecode2,
            const char* file, int line)
{
   static int recursiveCall=0;
#ifdef HTTP_TRACE
   if( ! recursiveCall )
   {
      recursiveCall=1;
      HttpTrace_printf(0,"Fatal error detected in Barracuda.\n"
                       "E1 = %d, E2=%d\n"
                       "%s, line %d\n",
                       ecode1, ecode2,
                       file, line);
      HttpTrace_flush();
   }
#endif
   if(barracudaUserDefinedErrHandler)
      (*barracudaUserDefinedErrHandler)(ecode1, ecode2, file, line);
   else
   {
      for(;;) Thread_sleep(100000);
   }
   recursiveCall=0;
}




#define link2Con(l) \
 (SoDispCon*)((U8*)l-offsetof(SoDispCon,dispatcherLink))


#define SoDispCon_add2SockSet(o, sockSet, highSockDesc) do { \
   int s = (o)->httpSocket.hndl; \
   BA_FD_SET(s, &(sockSet)); \
   if(s > highSockDesc) \
      highSockDesc = s; \
} while(0)


/* Wait 'tmo' for socket 'read' activity.
   Returns 0 on pending data and -1 on timeout.
*/
static int
SoDispCon_rtmo(HttpSocket* sock, int tmo)
{
#ifdef HttpSocket_waitRead
   return HttpSocket_waitRead(sock, tmo);
#else
   baFdSet recSet;
   struct timeval tv;
   int highSockDesc=(int)sock->hndl;
   tv.tv_sec = tmo / 1000;
   tv.tv_usec = (tmo % 1000) * 1000;
   BA_FD_ZERO(&recSet);
   BA_FD_SET(sock->hndl, &recSet);
   return socketSelect(highSockDesc+1, &recSet, 0, 0, &tv) > 0 ? 0 : -1;
#endif
}


/* Called with the supplied mutex held, or with exclusive ownership when
   no mutex is supplied. The caller's termination flag survives destruction
   of o while the mutex is released. Never inspect o before checking it.
   Returns 0 if no data, >0 if data and <0 on error.
*/
int
SoDispCon_platReadData(SoDispCon* o, ThreadMutex* m, BaBool* isTerminated,
                       void* data, int len)
{
   int status;
   int timeout=(int)o->rtmo * 50;
   SoDisp* disp=0;
   HttpSocket sock=o->httpSocket;
   if(m && !ThreadMutex_isOwner(m))
      m=0;
   o->rtmo=0;
   if(timeout && SoDispCon_recEvActive(o))
   {
      disp=SoDispCon_getDispatcher(o);
      SoDisp_deactivateRec(disp, o);
   }
   if(m) ThreadMutex_release(m);
   if(timeout && SoDispCon_rtmo(&sock, timeout))
      status=E_TIMEOUT;
   else
      HttpSocket_recv(&sock,data,len,&status);
   if(m)
   {
      ThreadMutex_set(m);
      if(*isTerminated)
         return E_SOCKET_READ_FAILED;
   }
   if(status >= 0 || status == E_TIMEOUT)
   {
      if(disp && SoDispCon_dispatcherHasCon(o) && SoDispCon_isValid(o) &&
         !SoDispCon_recEvActive(o))
         SoDisp_activateRec(disp, o);
      if(status == E_TIMEOUT)
         return status;
   }
   if( ! SoDispCon_isNonBlocking(o) )
      SoDispCon_clearSocketHasNonBlockData(o);
   if(status < 0)
   {
      SoDispCon_closeCon(o);
      return E_SOCKET_READ_FAILED;
   }
   /* status=len, which can be zero if a non blocking socket.
    */
   return status;
}


BA_API void
SoDisp_constructor(SoDisp* o, ThreadMutex* mutex)
{
   memset(o, 0, sizeof(SoDisp));
   o->mutex = mutex;
   DoubleList_constructor(&o->conList);
   DoubleList_constructor(&o->pendingList);
   o->defaultPollDelay = o->pollDelay = BA_SODISP_POLL_DELAY;
   o->doExit = FALSE;
}


static void
SoDisp_moveFromPending2ConList(SoDisp* o)
{
   while( ! DoubleList_isEmpty(&o->pendingList) )
   {
      DoubleLink* l = DoubleList_removeFirst(&o->pendingList);
      DoubleList_insertLast(&o->conList, l);
   }
}


BA_API void
SoDisp_newCon(SoDisp* o, struct SoDispCon* con)
{
   (void)o; /* not used */
   DoubleLink_constructor(&con->dispatcherLink);
}

BA_API void
SoDisp_addConnection(SoDisp* o, SoDispCon* con)
{
   (void)o; /* not used */
   baAssert(!SoDispCon_dispatcherHasCon(con));
   SoDispCon_setDispatcherHasCon(con);
}


BA_API void
SoDisp_activateRec(SoDisp* o, SoDispCon* con)
{

#if defined(FD_SETSIZE) && defined(BA_POSIX)
   if(con->httpSocket.hndl > FD_SETSIZE)
   {
      baFatalE(FE_SOCKET,FD_SETSIZE);
   }
#endif

   baAssert(!SoDispCon_recEvActive(con));
   SoDispCon_setRecEvActive(con);
   if( ! SoDispCon_sendEvActive(con) )
   {
      if( ! DoubleList_isInList(&o->pendingList, &con->dispatcherLink) )
         DoubleList_insertLast(&o->pendingList, &con->dispatcherLink);
   }
   SoDisp_wake(o);
}


void
SoDisp_deactivateRec(SoDisp* o, SoDispCon* con)
{
   baAssert(SoDispCon_recEvActive(con));
   baAssert(DoubleLink_isLinked(&con->dispatcherLink));
   SoDispCon_setRecEvInactive(con);
   if( ! SoDispCon_sendEvActive(con) )
   {
      if(&con->dispatcherLink == o->curL)
      {
         o->curL = DoubleListEnumerator_nextElement(&o->iter);
      }
      DoubleLink_unlink(&con->dispatcherLink);
   }
}


#if BA_HAVE_SOCKET_WRITE_EVENTS
void
SoDisp_activateSend(SoDisp* o, SoDispCon* con)
{
   baAssert(SoDispCon_isValid(con));
   baAssert(!SoDispCon_sendEvActive(con));
   SoDispCon_setSendEvActive(con);
   if( ! SoDispCon_recEvActive(con) )
   {
      if( ! DoubleList_isInList(&o->pendingList, &con->dispatcherLink) )
         DoubleList_insertLast(&o->pendingList, &con->dispatcherLink);
   }
   SoDisp_wake(o);
}


void
SoDisp_deactivateSend(SoDisp* o, SoDispCon* con)
{
   baAssert(SoDispCon_sendEvActive(con));
   baAssert(DoubleLink_isLinked(&con->dispatcherLink));
   SoDispCon_setSendEvInactive(con);
   if( ! SoDispCon_recEvActive(con) )
   {
      if(&con->dispatcherLink == o->curL)
      {
         o->curL = DoubleListEnumerator_nextElement(&o->iter);
      }
      DoubleLink_unlink(&con->dispatcherLink);
   }
}
#endif

void
SoDisp_removeConnection(SoDisp* o, SoDispCon* con)
{
   (void)o; /* not used */
   baAssert(SoDispCon_dispatcherHasCon(con));
   baAssert(!SoDispCon_recEvActive(con));
   baAssert(!SoDispCon_sendEvActive(con));
   SoDispCon_clearDispatcherHasCon(con);
}

void
SoDisp_run(SoDisp* o, S32 timeout)
{

   struct timeval tv;
   struct timeval* tvp;
   int descriptors=0;
#if BA_SODISP_WAKE_FD
   SoDispWakeup wake;
   SoDispWakeup_open(&wake, timeout);
#endif

   SoDisp_mutexSet(o);
   o->doExit = FALSE;
   SoDisp_moveFromPending2ConList(o);
   do
   {
      baFdSet recSet;
      baFdSet sendSet;
#ifdef NON_BLOCK_CON_EX
      baFdSet exceptSet;
#endif
      DoubleLink* curL;
      int highSockDesc=0;
      SoDisp_moveFromPending2ConList(o);
      /* Add to socket set i.e. prepare for select.*/
      BA_FD_ZERO(&recSet);
      BA_FD_ZERO(&sendSet);
#ifdef NON_BLOCK_CON_EX
      BA_FD_ZERO(&exceptSet);
#endif
      DoubleListEnumerator_constructor(&o->iter, &o->conList);
      curL = DoubleListEnumerator_getElement(&o->iter);
      while(curL)
      {
         SoDispCon* con = link2Con(curL);
         if(SoDispCon_isValid(con))
         {
            if(SoDispCon_recEvActive(con))
               SoDispCon_add2SockSet(con, recSet, highSockDesc);
            if(SoDispCon_sendEvActive(con))
            {
               SoDispCon_add2SockSet(con, sendSet, highSockDesc);
#ifdef NON_BLOCK_CON_EX
               SoDispCon_add2SockSet(con, exceptSet, highSockDesc);
#endif
            }
            curL = DoubleListEnumerator_nextElement(&o->iter);
         }
         else
         {
            o->curL = curL;
            SoDispCon_setDispHasRecData(con);
            SoDispCon_dispRecEvent(con);
            if(o->curL == curL)
               curL = DoubleListEnumerator_nextElement(&o->iter);
            else
               curL = o->curL;
         }
      }

#if BA_SODISP_WAKE_FD
      if(timeout >= 0 && highSockDesc)
#else
      if(timeout >= 0)
#endif
      {
         tv.tv_sec = timeout / 1000;
         tv.tv_usec = (timeout % 1000) * 1000;
         tvp=&tv;
      }
      else
      {
         tv.tv_sec = o->pollDelay / 1000;
         tv.tv_usec = (o->pollDelay % 1000) * 1000;
         tvp=&tv;
      }

#if BA_SODISP_WAKE_FD
      /* Arm before unlocking. Always give application sockets priority. */
      if(wake.rd != BA_SODISP_INVALID)
      {
         if(BA_SODISP_ADD_FD(wake.rd, &recSet, highSockDesc))
            o->timeoutO = &wake;
#ifndef BA_SODISP_KEEP_FULL
         else
            SoDispWakeup_close(&wake);
#endif
      }
#endif
      SoDisp_mutexRelease(o);
      if(highSockDesc)
      {
         descriptors = socketSelect(highSockDesc+1, &recSet, &sendSet, 
#ifdef NON_BLOCK_CON_EX
                                    &exceptSet,
#else
                                    0,
#endif
                                    tvp);
      }
      else
      {
         descriptors=0;
         Thread_sleep(o->pollDelay);
      }
      SoDisp_mutexSet(o);

#if BA_SODISP_WAKE_FD
      o->timeoutO = 0;
      if(descriptors > 0 && wake.rd != BA_SODISP_INVALID &&
         BA_FD_ISSET(wake.rd, &recSet))
      {
         SoDispWakeup_drain(&wake);
         /* Rebuild immediately for a wake alone, but keep simultaneous I/O. */
         if(descriptors == 1)
            continue;
      }
#endif
      /*Check socket descriptors and execute if data.*/
      if(descriptors > 0)
      {
         DoubleListEnumerator_constructor(&o->iter, &o->conList);
         o->curL = curL = DoubleListEnumerator_getElement(&o->iter);
         while(curL)
         {
            SoDispCon* con = link2Con(curL);
            if(SoDispCon_isValid(con))
            {
               /* Interests can change while select or a callback releases
                  the mutex. Never dispatch a now-disabled event. */
               if(SoDispCon_sendEvActive(con) &&
                  (BA_FD_ISSET(con->httpSocket.hndl, &sendSet)
#ifdef NON_BLOCK_CON_EX
                  || BA_FD_ISSET(con->httpSocket.hndl, &exceptSet)
#endif
                  ))
               {
                  SoDispCon_dispSendEvent(con);
               }
               if(o->curL == curL && SoDispCon_recEvActive(con) &&
                  BA_FD_ISSET(con->httpSocket.hndl, &recSet))
               {
                  SoDispCon_setDispHasRecData(con);
                  SoDispCon_dispRecEvent(con);
               }
            }
            else /* Socket failure. Can only occur in multithread mode */
            {
               if(SoDispCon_sendEvActive(con))
               {
                  SoDispCon_dispSendEvent(con);
               }
               else
               {
                  SoDispCon_setDispHasRecData(con);
                  SoDispCon_dispRecEvent(con);
               }
            }
            if(o->curL == curL)
               o->curL = DoubleListEnumerator_nextElement(&o->iter);
            curL = o->curL;
         }
      }
      else if(descriptors == 0)
      {
         baAssert(tvp != 0);
         if(o->pollDelay != o->defaultPollDelay)
         {
            if(o->pollDelay == 0)
               o->pollDelay=o->defaultPollDelay;
            else
            {
               o->pollDelay = o->pollDelay + o->pollDelay/15;
               if(o->pollDelay > o->defaultPollDelay)
                  o->pollDelay = o->defaultPollDelay;
            }
         }
      }
      else
      {
#if 0
         TRPR(("Select failed\n"));
#endif
         SoDisp_mutexRelease(o);
         Thread_sleep(10); /*Give other thread time to cleanup (remove) socket*/
         SoDisp_mutexSet(o);
      }
   } while( (timeout < 0 || descriptors > 0) && ! o->doExit );
   SoDisp_mutexRelease(o);
#if BA_SODISP_WAKE_FD
   SoDispWakeup_close(&wake);
#endif
}
