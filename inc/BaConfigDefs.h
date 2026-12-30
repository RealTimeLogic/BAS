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
 *   $Id: BaConfigDefs.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

/*
 *   Named values shared by application overrides and BAS port defaults.
 */

#ifndef _BaConfigDefs_h
#define _BaConfigDefs_h

#define BA_LUA_OS_LIBRARY_FULL 0
#define BA_LUA_OS_LIBRARY_MINIMAL 1

#define BA_ALLOCATOR_DEFAULT 0
#define BA_ALLOCATOR_DLMALLOC 1
#define BA_ALLOCATOR_MQX 2

#ifndef BA_BYTE_ORDER_LITTLE_ENDIAN
#define BA_BYTE_ORDER_LITTLE_ENDIAN 1234
#elif BA_BYTE_ORDER_LITTLE_ENDIAN != 1234
#error BA_BYTE_ORDER_LITTLE_ENDIAN must be 1234
#endif
#ifndef BA_BYTE_ORDER_BIG_ENDIAN
#define BA_BYTE_ORDER_BIG_ENDIAN 4321
#elif BA_BYTE_ORDER_BIG_ENDIAN != 4321
#error BA_BYTE_ORDER_BIG_ENDIAN must be 4321
#endif

#define BA_TIMER_SOURCE_INTERNAL 0
#define BA_TIMER_SOURCE_EXTERNAL 1

#endif
