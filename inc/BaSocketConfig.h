/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 Barracuda Application Server
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: BaSocketConfig.h 7202 2026-12-16 19:37:27Z wini $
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

/*
 *   Network defaults and validation after the selected HttpCfg.h.
 *   Port capability definitions take precedence; applications use BaConfigOpts.h.
 */

#ifndef BA_SOCKET_CONFIG_H
#define BA_SOCKET_CONFIG_H

#ifndef BA_USE_GETADDRINFO
#define BA_USE_GETADDRINFO 0
#endif
#if (BA_USE_GETADDRINFO != 0) && (BA_USE_GETADDRINFO != 1)
#error BA_USE_GETADDRINFO must be 0 or 1
#endif

#ifndef BA_LWIP_USE_NETCONN_CALLBACK_DATA
#define BA_LWIP_USE_NETCONN_CALLBACK_DATA 0
#endif
#if (BA_LWIP_USE_NETCONN_CALLBACK_DATA != 0) && (BA_LWIP_USE_NETCONN_CALLBACK_DATA != 1)
#error BA_LWIP_USE_NETCONN_CALLBACK_DATA must be 0 or 1
#endif

#ifndef BA_HAVE_SODISPCON_RECVFROM
#define BA_HAVE_SODISPCON_RECVFROM 0
#endif
#if (BA_HAVE_SODISPCON_RECVFROM != 0) && (BA_HAVE_SODISPCON_RECVFROM != 1)
#error BA_HAVE_SODISPCON_RECVFROM must be 0 or 1
#endif

#ifndef BA_ENABLE_UDP
#define BA_ENABLE_UDP 0
#endif
#if (BA_ENABLE_UDP != 0) && (BA_ENABLE_UDP != 1)
#error BA_ENABLE_UDP must be 0 or 1
#endif

/* Interrupt a blocked dispatcher when a worker enables a socket event.
   HttpCfg.h selects the notification mechanism. Native queue ports keep
   their own signaling. Ports without a notifier use a bounded idle wait. */
#ifndef BA_ENABLE_SODISP_WAKEUP
#define BA_ENABLE_SODISP_WAKEUP 1
#endif
#if BA_ENABLE_SODISP_WAKEUP != 0 && BA_ENABLE_SODISP_WAKEUP != 1
#error BA_ENABLE_SODISP_WAKEUP must be 0 or 1
#endif

#if BA_ENABLE_SODISP_WAKEUP && (defined(BA_SODISP_USE_PIPE) + \
    defined(BA_SODISP_USE_EVENTFD) + defined(BA_SODISP_USE_UDP) + \
    defined(BA_SODISP_USE_SIGNAL) > 1)
#error Select only one SoDisp wakeup mechanism
#endif

#if BA_ENABLE_SODISP_WAKEUP && (defined(BA_SODISP_USE_PIPE) || \
    defined(BA_SODISP_USE_EVENTFD) || defined(BA_SODISP_USE_UDP))
#define BA_SODISP_WAKE_FD 1
#else
#define BA_SODISP_WAKE_FD 0
#endif

/* Milliseconds for ports that poll in run(-1). An explicit nonnegative
   timeout is still controlled by the caller. */
#ifndef BA_SODISP_POLL_DELAY
#if BA_ENABLE_SODISP_WAKEUP && !BA_SODISP_WAKE_FD && !defined(BA_SODISP_USE_SIGNAL)
#define BA_SODISP_POLL_DELAY 50
#else
#define BA_SODISP_POLL_DELAY 1000
#endif
#endif
#if BA_SODISP_POLL_DELAY < 1 || BA_SODISP_POLL_DELAY > 2147483647
#error BA_SODISP_POLL_DELAY must be a positive signed millisecond count
#endif

#ifndef BA_ENABLE_IPV6
#define BA_ENABLE_IPV6 0
#endif
#if (BA_ENABLE_IPV6 != 0) && (BA_ENABLE_IPV6 != 1)
#error BA_ENABLE_IPV6 must be 0 or 1
#endif

#ifndef BA_HAVE_SOCKET_WRITE_EVENTS
#define BA_HAVE_SOCKET_WRITE_EVENTS 1
#endif
#if (BA_HAVE_SOCKET_WRITE_EVENTS != 0) && (BA_HAVE_SOCKET_WRITE_EVENTS != 1)
#error BA_HAVE_SOCKET_WRITE_EVENTS must be 0 or 1
#endif

#ifndef BA_HAVE_IPV6_MULTICAST_MEMBERSHIP
#define BA_HAVE_IPV6_MULTICAST_MEMBERSHIP 1
#endif
#if (BA_HAVE_IPV6_MULTICAST_MEMBERSHIP != 0) && (BA_HAVE_IPV6_MULTICAST_MEMBERSHIP != 1)
#error BA_HAVE_IPV6_MULTICAST_MEMBERSHIP must be 0 or 1
#endif

#ifndef BA_HAVE_TCP_KEEPALIVE_TUNING
#define BA_HAVE_TCP_KEEPALIVE_TUNING 1
#endif
#if (BA_HAVE_TCP_KEEPALIVE_TUNING != 0) && (BA_HAVE_TCP_KEEPALIVE_TUNING != 1)
#error BA_HAVE_TCP_KEEPALIVE_TUNING must be 0 or 1
#endif

#endif
