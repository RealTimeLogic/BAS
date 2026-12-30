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
 *   $Id: ExampleStartup.h 7280 2026-12-30 21:45:56Z wini $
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
 *   Shared startup contract for the standalone examples.
 */

#ifndef BAS_EXAMPLE_STARTUP_H
#define BAS_EXAMPLE_STARTUP_H

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize the allocator, networking, tracing, and error handling before
 * barracuda. The allocator must not depend on SharkSSL randomness. Native
 * applications must seed SharkSSL before their first RNG/TLS/authentication
 * consumer; the shared ExampleRng helper is demonstration-only. PSA hosts
 * must initialize their provider before entering barracuda. */
void hostInit(void);
/* Application-provided server entry point, called once by the host startup. */
void barracuda(void);

#ifdef __cplusplus
}
#endif

#endif
