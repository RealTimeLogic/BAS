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
 *   $Id: gBsdDspO.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2004
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

/*
 *              Do not directly include this file!!!
 */

#ifndef _gBsdDspO_h
#define _gBsdDspO_h

/* gBsdDspO -> generic BSD SoDisp object declarations. */

/***********************************************************************
 *  SoDisp object in HttpConnection
 ***********************************************************************/

#define CONNECTION_DISPATCHER_OBJ DoubleLink dispatcherLink;



/***********************************************************************
 *  SoDisp object
 ***********************************************************************/
#include <DoubleList.h>
#define DISPATCHER_DATA \
  DoubleList conList; \
  DoubleList pendingList; \
  DoubleLink* curL; \
  DoubleListEnumerator iter; \
  int defaultPollDelay; \
  int pollDelay
#endif
