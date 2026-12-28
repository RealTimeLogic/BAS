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
 *   $Id: xedge.h 7271 2026-12-28 16:57:15Z wini $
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
  Declarations for the entropy, PSA, disk and auxiliary startup hooks.
  See details below.
  In addition:
  API designed to simplify the two following options as detailed in
  the example file led.c:
    2. Utilize the custom Xedge configuration file API for
       reading/writing the Xedge configuration file
    3. Add additional secrets for TPM key generation
  These optional configuration options must be set in the xedgeOpenAUX function.
*/
#include "XedgeConfig.h"
#include <barracuda.h>


struct XedgeOpenAUX;

/* Function pointer to addSecret() in xedge.c */
typedef void (*AddSecret)(
   struct XedgeOpenAUX* aux, BaBool unique, const U8* secret, size_t slen);

/* Set this in xedgeOpenAUX() to enable (2)
 */
typedef int (*XedgeCfgFile)(lua_State* L);

typedef struct XedgeOpenAUX {
   lua_State* L; /* The main Lua state */
   IoIntfPtr dio; /* The DiskIo instance unless compiled with XEDGE_ENABLE_DISK_IO=0 */
   AddSecret addSecret; /* Callback to addSecret() in xedge.c */
   int initXedgeFuncRef; /* Reference to the init function in Xedge's .config */
   XedgeCfgFile xedgeCfgFile; /* Set this in xedgeOpenAUX() to enable (2) */
} XedgeOpenAUX;


#ifdef xedgeWait4Network
/* Optional function you may enable if the system needs to wait for
 * the network to be up before starting the socket dispatcher
 * SoDisp
*/
void xedgeWait4Network(void);
#endif


/* External code can call this function for graceful shutdown
 */
void setDispExit(void);

#if SHARKSSL_PSA_CONSUMER
/* Required platform hook in PSA builds. No arguments; return int 0 on success
 * or a nonzero error code to stop startup. Initialize entropy, hardware, and
 * persistent storage in the provider's required order, including a successful
 * psa_crypto_init(). Platform prerequisites must be ready here.
 *
 * Called once per barracuda() invocation, before cryptography, resource
 * verification, Lua, or the dispatcher mutex. Not called on a Lua debugger
 * restart. Keep provider state alive through shutdown and safely reuse it
 * if barracuda() is invoked again sequentially, never concurrently.
 * xedgeInitDiskIo() and xedgeOpenAUX() run too late for provider setup.
 * Do not use Lua/server objects or reset persistent keys here.
 * See PsaSimInit.c for the Windows simulator implementation.
 */
int xedgeInitPsa(void);
#else
/* Called once per barracuda() invocation before the dispatcher, ZIP or Lua.
 * On an RTOS, fill all len bytes (currently 48) from a secure random source.
 * Limit the wait for the source. If you cannot fill buf, clear it and
 * handle the failure here without returning. Do not retain buf or call Lua.
 * When you return, Xedge seeds the generator and clears buf.
 * Desktop hosts supply the hook unless XEDGE_USE_DEFAULT_ENTROPY=0.
 */
#ifdef __cplusplus
extern "C"
#endif
void xedgeGetEntropy(U8* buf, U16 len);
#endif

#if XEDGE_ENABLE_DISK_IO
/* You must create this function unless compiled with XEDGE_ENABLE_DISK_IO=0.
   Some embedded operating systems require the IO to be configured,
   such as setting the root directory (base path).
*/
int xedgeInitDiskIo(DiskIo* dio);
#endif

/* You must create this function and add your custom Lua bindings in
 * this function.
 */
int xedgeOpenAUX(XedgeOpenAUX* aux);
