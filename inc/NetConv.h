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
 *   $Id: NetConv.h 7280 2026-12-30 21:45:56Z wini $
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
#ifndef _NetConv_h
#define _NetConv_h


#if BA_BYTE_ORDER == BA_BYTE_ORDER_LITTLE_ENDIAN
#define baHtonl(x) ((U32)((((U32)(x) & 0x000000ffU) << 24) | \
                         (((U32)(x) & 0x0000ff00U) <<  8) | \
                         (((U32)(x) & 0x00ff0000U) >>  8) | \
                         (((U32)(x) & 0xff000000U) >> 24)))
#define baHtons(x) ((U16)((((U16)(x) & 0x00ff) << 8) | \
                         (((U16)(x) & 0xff00) >> 8)))
#elif (BA_BYTE_ORDER == BA_BYTE_ORDER_BIG_ENDIAN)
#define baHtonl(x) x
#define baHtons(x) x
#else
#error endian needed
#endif
#define baNtohl(x) baHtonl(x)
#define baNtohs(x) baHtons(x)

/***********************************************************************
 *  Network conversion routines
 ***********************************************************************/

#endif

