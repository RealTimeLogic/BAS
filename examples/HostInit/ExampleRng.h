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
 *   $Id: ExampleRng.h 7050 2026-12-01 19:13:16Z wini $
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
 *   Distributed under the same license as the SharkSSL examples.
 *
 *   DEMONSTRATION ONLY: this helper supplies predictable seed bytes so the
 *   examples can run without a platform-specific entropy source. Hashing a
 *   function address adds no entropy. Never use this seed in a product.
 *   Replace the native branch with your platform's cryptographic random source.
 */

#ifndef SHARKSSL_EXAMPLE_RNG_H
#define SHARKSSL_EXAMPLE_RNG_H

/* BAS examples include their configuration before this shared header. */
#if defined(BA_ENABLE_SHARKSSL) && !BA_ENABLE_SHARKSSL
/*
 * Return success without RNG initialization when the host build disables
 * SharkSSL. This keeps the common example startup hook usable in that
 * configuration.
 */
static int sharkssl_exampleSeed(void)
{
   return 0;
}
#else

#include "SharkSslCrypto.h"
#include <string.h>

/*
 * Initialize the PSA provider or supply the native demonstration seed before
 * any RNG use or worker threads. Return zero on success, nonzero on failure.
 * The native seed is predictable; replace it with platform entropy (at least
 * 48 bytes initially and 32 fresh bytes for reseeding).
 */
static int sharkssl_exampleSeed(void)
{
#if SHARKSSL_PSA_CONSUMER
   /**
    * Initialize the PSA provider. Configure real entropy in the provider;
    * no demonstration seed is used.
    */
   return sharkssl_entropy();
#else
   int (*address)(void) = sharkssl_exampleSeed;
   U8 input[sizeof(address) + 1];
   U8 seed[2 * SHARKSSL_SHA256_HASH_LEN];
   int status;

   /* Copy the pointer value, not function code, without narrowing to U32. */
   memcpy(input, &address, sizeof(address));
   input[sizeof(address)] = 0;
   status = sharkssl_sha256(input, sizeof(input), seed);
   if (!status)
   {
      /* Two hashes provide enough bytes for the native seed API. Changing
       * this counter changes the bytes but does not add unpredictability.
       */
      input[sizeof(address)] = 1;
      status = sharkssl_sha256(input, sizeof(input),
                              seed + SHARKSSL_SHA256_HASH_LEN);
      if (!status)
         status = sharkssl_entropyEx(seed, 48);
   }
   sharkssl_clear(input, sizeof(input));
   sharkssl_clear(seed, sizeof(seed));
   return status;
#endif
}

#endif /* standalone SharkSSL or BAS with SharkSSL enabled */
#endif /* SHARKSSL_EXAMPLE_RNG_H */
