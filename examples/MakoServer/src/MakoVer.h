/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 Mako Server
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: MakoVer.h 7280 2026-12-30 21:45:56Z wini $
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


#define MAKO_VER "4.3"

#define MA_STR_HELPER(x) #x
#define MA_STR(x) MA_STR_HELPER(x)

#ifdef BASLIB_VER_NO
#define MAKO_DATE "BAS lib " MA_STR(BASLIB_VER_NO) ". Build date: " __DATE__
#else
#define MAKO_DATE "Build date: " __DATE__
#endif
