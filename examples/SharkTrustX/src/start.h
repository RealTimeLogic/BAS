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
 *   $Id: start.h 7245 2026-12-21 18:19:10Z wini $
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
 *   Use is subject to the Barracuda license supplied with this software.
 */

#ifndef SharkTrustXExample_h
#define SharkTrustXExample_h

#include <SharkTrustX.h>
#include <HttpTrace.h>
#include "../../HostInit/ExampleStartup.h"

/* Keep the preferred name stable to reuse the saved portal enrollment. */
#ifndef EXAMPLE_NAME
#define EXAMPLE_NAME "sharktrustx-c"
#endif
#ifndef SHARKTRUSTX_PRIVATE_CA
#ifndef EXAMPLE_EMAIL
#error Define EXAMPLE_EMAIL as a quoted ACME contact address or replace the placeholder below and remove this line.
#define EXAMPLE_EMAIL "john.doe@example.com"
#endif
#endif
#ifndef EXAMPLE_HTTP_PORT
#define EXAMPLE_HTTP_PORT 8080
#endif
#ifndef EXAMPLE_HTTPS_PORT
#define EXAMPLE_HTTPS_PORT 8443
#endif
#ifndef EXAMPLE_STATE_DIR
/* Existing writable directory for private state. On a device, select a
 * directory on persistent storage using the target DiskIo port's syntax.
 * On Windows/Linux, "." is the shared startup's working directory. */
#define EXAMPLE_STATE_DIR "."
#endif

void installVirtualDir(HttpServer* server);
void certificateEvent(void* context, int code);
void certificateName(void* context, const char* name, size_t length);

#endif
