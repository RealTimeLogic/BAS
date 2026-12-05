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
 *   $Id: LeakDetect.h 7038 2026-11-30 20:47:21Z wini $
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

/* See examples/misc/LeakDetector.cpp */
#ifdef __cplusplus
extern "C" {
#endif
#include <stddef.h>
void* baLeakDetectMalloc(size_t n, const char* file, int line);
void* baLeakDetectRealloc(void* p, size_t n, const char* file, int line);
void baLeakDetectFree(void* p, const char* file, int line);
#ifdef __cplusplus
}
#endif
#define baMalloc(n) baLeakDetectMalloc(n, __FILE__, __LINE__)
#define baRealloc(p,n) baLeakDetectRealloc(p, n, __FILE__, __LINE__)
#define baFree(p) baLeakDetectFree(p, __FILE__, __LINE__)
