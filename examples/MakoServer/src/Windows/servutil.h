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
 *   $Id: servutil.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2012
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifndef _CRT_NONSTDC_NO_WARNING
#define _CRT_NONSTDC_NO_WARNING
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN 1
#endif
#ifndef STRICT
#define STRICT 1
#endif
#include <windows.h>
#include <stdlib.h>


void servicePrintf(const char* fmt, ...);
void serviceErrPrintf(const char* fmt, ...);
void serviceVPrintf(int isErr, const char* fmt, va_list argList);

int serviceStart(const char* servname, int argc, const char ** argv);
int serviceStop(const char* servname);
int servicePause(const char* servname);
int serviceContinue(const char* servname);
int serviceUsercode(const char* servname, int action);
int serviceState(const char* servname);
const char* serviceStateDesc(int state);
int serviceGetStartup(const char* servname);
int serviceSetStartup(const char* servname, int startType);
int serviceInstall(
   const char* servicename, int autostart, int argc, const char ** argv);
int serviceRemove(const char* servicename);

