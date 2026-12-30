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
 *   $Id: HttpCfg.h 7280 2026-12-30 21:45:56Z wini $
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

/*
 *  embOS/IP
 */

#ifndef _HttpConfig_h
#define _HttpConfig_h

#include <IP.h>
#include <TargConfig.h>
#include <gBsdDspO.h>
#include <NetConv.h>

/* Global embOS/IP macros that conflict with the C++ wrappers */
#ifdef __cplusplus
#undef send
#ifdef connect
/* Keep the BSD socket call available alongside SoDispCon::connect(). */
#undef connect
static inline int connect(SOCKTYPE sock, struct sockaddr* addr, int addrlen)
{
   return t_connect(sock, addr, addrlen);
}
#endif
/* HttpSocket_connect can also be used inside a class with a connect method. */
#ifndef socketConnect
#define socketConnect ::connect
#endif
#endif


/* Not implemented due to limitations in the TCP/IP stack
 */
#if defined(BA_HAVE_SOCKET_WRITE_EVENTS) && BA_HAVE_SOCKET_WRITE_EVENTS != 0
#error This network port does not implement socket write events
#endif
#ifndef BA_HAVE_SOCKET_WRITE_EVENTS
#define BA_HAVE_SOCKET_WRITE_EVENTS 0
#endif


/***********************************************************************
 *  The HttpSocket API
 ***********************************************************************/
#define SocketHandle SOCKTYPE 

/* embOS/IP takes int * for the address length in its socket API. */
#ifndef basocklen_t
#define basocklen_t int
#endif

typedef IP_fd_set fd_set;
#define FD_ZERO(set)      IP_FD_ZERO(set)
#define FD_ISSET(so,set)  IP_FD_ISSET(so,set)
#define FD_SET(so,set)    IP_FD_SET(so,set)
#define FD_CLR(so,set)    IP_FD_CLR(so,set)

#define socketSend(s,d,l,f)  send(s,(const char*)d,l,f)
#define socketErrno(s)       t_errno(s)   
#define socketClose          closesocket
#define HttpSocket_soReuseaddr(o,status)

#define HttpSocket_setBlocking(o, status) do { \
   int arg=0; \
  *(status)=setsockopt((o)->hndl, SOL_SOCKET, SO_NONBLOCK, &arg, sizeof(arg)); \
  (void)status; \
} while(0)

#define HttpSocket_setNonblocking(o, status) do { \
   int arg=1; \
  *(status)=setsockopt((o)->hndl, SOL_SOCKET, SO_NONBLOCK, &arg, sizeof(arg)); \
  (void)status; \
} while(0)

#define HttpSocket_wouldBlock(o, status) do { \
   int opt; \
   getsockopt((o)->hndl, SOL_SOCKET, SO_ERROR, &opt, sizeof(opt)); \
   *(status) = (opt == EWOULDBLOCK) ? TRUE : FALSE; \
} while(0)


#define HttpSockaddr_gethostbyname(o, host, useIp6, status) _HttpSockaddr_gethostbyname(o, host, useIp6, status)
#define HttpSockaddr_gethostbynameIp4(o, host, status) _HttpSockaddr_gethostbyname(o, host, FALSE, status)


/* Include the default HttpSocket functions */
#include <gBsdSock.h>


#ifdef __cplusplus
extern "C" {
#endif
void _HttpSockaddr_gethostbyname(HttpSockaddr *o, const char *host, BaBool useIp6, int *status);
#ifdef __cplusplus
}
#endif

#endif
