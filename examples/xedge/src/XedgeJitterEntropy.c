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
 *   $Id: XedgeJitterEntropy.c 7280 2026-12-30 21:45:56Z wini $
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

// [xedge-jitter]
/* Seed Xedge from CPU timing jitter on a board with a high-resolution
 * timer. Link this file with Jitter RNG 3.7.0 and use one startup thread.
 * Check the entropy rate on your board before relying on this source.
 *
 * Note: this code requires https://github.com/smuellerDD/jitterentropy-library
 */
#include "xedge.h"

#if !SHARKSSL_PSA_CONSUMER && !XEDGE_USE_DEFAULT_ENTROPY
#include <stdint.h>
#include <stdlib.h>
#include <jitterentropy.h>

/* Xedge uses all len bytes as soon as we return. Run the startup tests
 * once and release the collector after each request to save RAM.
 */
void
xedgeGetEntropy(U8* buf, U16 len)
{
   static int ready;
   const unsigned osr = 0; /* Use the default until you measure your board. */
   const unsigned flags = JENT_FORCE_FIPS | JENT_DISABLE_INTERNAL_TIMER;
   struct rand_data* collector;

   if(!ready)
   {
      if(jent_entropy_init_ex(osr, flags))
         goto failed;
      ready = 1;
   }

   collector = jent_entropy_collector_alloc(osr, flags);
   if(collector)
   {
      ssize_t n = jent_read_entropy(collector, (char*)buf, len);
      jent_entropy_collector_free(collector);
      if(n == len)
         return;
   }

failed:
   sharkssl_clear(buf, len);
   /* Replace abort() with your board's recovery procedure. Never return
    * to Xedge with a partial seed.
    */
   abort();
}

#ifdef XEDGE_JITTER_CYCLE_COUNT
/* Optional timer for a board with a free-running 32-bit cycle counter.
 * Use one reader and sample more often than the counter wraps.
 */
void
jent_get_nstime(uint64_t* out)
{
   static uint32_t last;
   static uint64_t ticks;
   uint32_t now = XEDGE_JITTER_CYCLE_COUNT();
   ticks += (uint32_t)(now - last);
   last = now;
   *out = ticks;
}
#endif
#endif
// [xedge-jitter]
