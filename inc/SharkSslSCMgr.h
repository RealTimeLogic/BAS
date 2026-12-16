/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 SharkSSL Embedded SSL/TLS Stack
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: SharkSslSCMgr.h 7195 2026-12-15 01:44:42Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2013 - 2026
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
#ifndef _SharkSslSCMgr_h
#define _SharkSslSCMgr_h

#include <SharkSslEx.h>
#include "SplayTree.h"
#include "DoubleList.h"

#ifndef SHARKSSL_API
#define SHARKSSL_API
#else  /* host integration */
#define SHARKSSL_BA 1
#endif 


/**
 * @addtogroup SharkSslSCMgr
 * @{
 */

/**
 * The handle returned by #SharkSslSCMgr_get. Pass a non-NULL handle to
 * #SharkSslSCMgr_replace when a resumed TLS 1.3 connection receives a
 * fresh session ticket. Call #SharkSslSCMgr_save when the returned
 * handle is NULL.
 */
typedef struct
{
   SplayTreeNode super;
   DoubleLink dlink;
   SharkSslSession* ss;
   const char* host;
   U16 hostLen;
   U16 port;
} SharkSslSCMgrNode;



/**
 * See #SharkSslSCMgr_constructor for details.
 */
typedef struct
{
   SharkSslIntf super;
   SplayTree stree;
   DoubleList dlist;
   SharkSsl* ssl;
   U32 maxTime;
   int noOfSessions;
} SharkSslSCMgr;


#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize the session manager for a TLS client.
 * \param o an uninitialized static object or dynamically allocated object.
 * \param ssl an initialized SharkSsl instance.
 * \param maxTime Maximum session age in seconds. A typical value is 60*60
 * (one hour).
 */
SHARKSSL_API void SharkSslSCMgr_constructor(
   SharkSslSCMgr* o, SharkSsl* ssl, U32 maxTime);

/**
 * Before the handshake, look for a session to resume. A NULL result means
 * the manager found no usable session. Leave the returned handle unchanged.
 * If you use SNI, use the same server name for host and for the new
 * ClientHello. The manager does not verify certificates. Store a session
 * only if you authenticated the original server certificate for that name.
 */
SHARKSSL_API SharkSslSCMgrNode* SharkSslSCMgr_get(
   SharkSslSCMgr* o,SharkSslCon* scon,const char* host,U16 port);

/**
 * Replace the saved session after a resumed TLS 1.3 connection receives
 * a fresh session ticket. The saved session remains unchanged if the
 * replacement cannot be acquired.
 *
 * \param o an initialized SharkSslSCMgr object.
 * \param n the non-NULL handle returned by #SharkSslSCMgr_get.
 * \param scon a valid SharkSslCon object.
 * \return 0 on replacement or -1 on failure.
 */
SHARKSSL_API int SharkSslSCMgr_replace(
   SharkSslSCMgr* o, SharkSslSCMgrNode* n, SharkSslCon* scon);

/**
 * Save the session only if #SharkSslSCMgr_get returned NULL. If it
 * returned a handle, a call to this function is an error. Save the
 * session just before you terminate the SharkSslCon object at close.
 * For TLS 1.3, first authenticate the server certificate for host.
 *
 * \param o An initialized SharkSslSCMgr object.
 * \param scon A valid SharkSslCon object.
 * \param host The server's domain name.
 * \param port The server's port number, for example 443.
 * \return 0 on success or -1 on failure.
 */
SHARKSSL_API int SharkSslSCMgr_save(
   SharkSslSCMgr* o, SharkSslCon* scon, const char* host, U16 port);

#ifdef __cplusplus
}
#endif

/** @} */ /* end group SharkSslSCMgr */ 

#endif
