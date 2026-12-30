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
 *   $Id: LeakDetect.h 7280 2026-12-30 21:45:56Z wini $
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
