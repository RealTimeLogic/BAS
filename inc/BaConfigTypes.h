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
 *   $Id: BaConfigTypes.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2023 - 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

/*
 * ABI settings shared by the port configuration and primitive types.
 */

#ifndef _BaConfigTypes_h
#define _BaConfigTypes_h
#include <BaConfigDefs.h>
#include <stdint.h>

#if UINTPTR_MAX == UINT64_MAX
#ifndef BA_ARCH_64BIT
#define BA_ARCH_64BIT 1
#endif
#if BA_ARCH_64BIT != 1
#error BA_ARCH_64BIT disagrees with the compiler pointer size
#endif
#elif UINTPTR_MAX == UINT32_MAX
#ifndef BA_ARCH_64BIT
#define BA_ARCH_64BIT 0
#endif
#if BA_ARCH_64BIT != 0
#error BA_ARCH_64BIT disagrees with the compiler pointer size
#endif
#else
#error BAS requires 32-bit or 64-bit pointers
#endif

/* A port may choose its file ABI before including this header. */
#ifndef BA_FILE_OFFSET_BITS
#define BA_FILE_OFFSET_BITS 32
#endif
#if BA_FILE_OFFSET_BITS != 32 && BA_FILE_OFFSET_BITS != 64
#error BA_FILE_OFFSET_BITS must be 32 or 64
#endif
#endif
