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
 *   $Id: SoDispWakeup.ch 7202 2026-12-16 19:37:27Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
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

/* Private implementation included by the select, poll and epoll ports.
   The run loop owns the descriptor(s). Only the dispatcher thread reads.
   A worker can write through timeoutO while holding the dispatcher mutex. */
#ifndef BA_SODISP_WAKEUP_CH
#define BA_SODISP_WAKEUP_CH

#if BA_SODISP_WAKE_FD

#if defined(BA_SODISP_USE_EVENTFD)
#include <sys/eventfd.h>
#elif defined(BA_SODISP_USE_UDP)
#ifndef BA_SODISP_SOCKET
#define BA_SODISP_SOCKET() socketSocket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)
#define BA_SODISP_ADDRLEN basocklen_t
#endif
#ifndef BA_SODISP_SEND
#define BA_SODISP_SEND socketSend
#endif
#endif

#ifndef BA_SODISP_HANDLE
#define BA_SODISP_HANDLE int
#define BA_SODISP_INVALID (-1)
#endif

typedef struct
{
   BA_SODISP_HANDLE rd;
#ifdef BA_SODISP_USE_PIPE
   int wr;
#endif
} SoDispWakeup;

static void
SoDispWakeup_close(SoDispWakeup* w)
{
   if(w->rd != BA_SODISP_INVALID)
   {
#ifdef BA_SODISP_USE_PIPE
      close(w->wr);
#endif
#ifdef BA_SODISP_USE_UDP
      socketClose(w->rd);
#else
      close(w->rd);
#endif
      w->rd = BA_SODISP_INVALID;
   }
}

static void
SoDispWakeup_open(SoDispWakeup* w, S32 timeout)
{
   w->rd = BA_SODISP_INVALID;
   if(timeout == 0)
      return;
#if defined(BA_SODISP_USE_EVENTFD)
#ifdef EFD_CLOEXEC
   w->rd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
#else
   w->rd = eventfd(0, EFD_NONBLOCK);
#endif
#elif defined(BA_SODISP_USE_PIPE)
   {
      int fd[2];
      if(pipe(fd) == 0)
      {
         w->rd = fd[0];
         w->wr = fd[1];
         if(fcntl(w->rd, F_SETFD, FD_CLOEXEC) < 0 ||
            fcntl(w->wr, F_SETFD, FD_CLOEXEC) < 0 ||
            fcntl(w->rd, F_SETFL, O_NONBLOCK) < 0 ||
            fcntl(w->wr, F_SETFL, O_NONBLOCK) < 0)
            SoDispWakeup_close(w);
      }
   }
#else
   w->rd = BA_SODISP_SOCKET();
   if(w->rd != BA_SODISP_INVALID)
   {
      struct sockaddr_in addr;
      BA_SODISP_ADDRLEN len = sizeof(addr);
      int ok;
#ifdef BA_SODISP_PREPARE
      BA_SODISP_PREPARE(w->rd, ok);
#else
      HttpSocket sock;
      int status;
      sock.hndl = w->rd;
      HttpSocket_setNonblocking(&sock, &status);
      ok = status == 0;
#endif
      memset(&addr, 0, sizeof(addr));
      addr.sin_family = AF_INET;
      addr.sin_addr.s_addr = baHtonl(0x7f000001UL);
      if(!ok || socketBind(w->rd, (struct sockaddr*)&addr, len) ||
         socketGetSockName(w->rd, (struct sockaddr*)&addr, &len) ||
         socketConnect(w->rd, (struct sockaddr*)&addr, len))
         SoDispWakeup_close(w);
   }
#endif
}

/* One successful notification covers all changes until the next wait.
   If signaling fails, another activation may retry before the timeout. */
static void
SoDisp_wake(SoDisp* o)
{
   SoDispWakeup* w = (SoDispWakeup*)o->timeoutO;
   if(w)
   {
#if defined(BA_SODISP_USE_EVENTFD)
      if(eventfd_write(w->rd, 1) == 0)
#elif defined(BA_SODISP_USE_PIPE)
      if(write(w->wr, "", 1) == 1)
#else
      if(BA_SODISP_SEND(w->rd, "", 1, 0) == 1)
#endif
         o->timeoutO = 0;
   }
}

/* Disable a broken notifier instead of spinning on a persistent error. */
static void
SoDispWakeup_drain(SoDispWakeup* w)
{
#if defined(BA_SODISP_USE_EVENTFD)
   eventfd_t value;
   if(eventfd_read(w->rd, &value) != 0)
#elif defined(BA_SODISP_USE_PIPE)
   char byte;
   if(read(w->rd, &byte, 1) != 1)
#else
   char byte;
   if(socketRecv(w->rd, &byte, 1, 0) != 1)
#endif
      SoDispWakeup_close(w);
}

#else
#define SoDisp_wake(o)
#endif
#endif
