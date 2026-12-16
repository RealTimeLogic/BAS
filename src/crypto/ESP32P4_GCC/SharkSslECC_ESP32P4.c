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
 *   $Id: SharkSslECC_ESP32P4.c 7183 2026-12-14 06:55:27Z gianluca $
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

#include "sdkconfig.h"
#include "SharkSslECC_ESP32P4.h"
#include "soc/soc_caps.h"
#include "ecc_impl.h"
#include <string.h>

#if (!CONFIG_IDF_TARGET_ESP32P4) || (!CONFIG_MBEDTLS_HARDWARE_ECC)
#error The ESP32-P4 P-256 adapter requires ESP-IDF hardware ECC
#endif
#if (SHARKSSL_BIGINT_WORDSIZE != 32) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN)
#error The ESP32-P4 P-256 adapter requires little-endian 32-bit BigInt words
#endif

int SharkSslECCurve_isP256_ESP32P4(const SharkSslECCurve *o)
{
   static const SharkSslBigIntWord prime[] = {0xFFFFFFFF, 0x00000001, 0x00000000, 0x00000000,
                                              0x00000000, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF};
   static const SharkSslBigIntWord order[] = {0xFFFFFFFF, 0x00000000, 0xFFFFFFFF, 0xFFFFFFFF,
                                              0xBCE6FAAD, 0xA7179E84, 0xF3B9CAC2, 0xFC632551};

   return (o->bits == 256) && (o->prime.len == sizeof(prime) / sizeof(prime[0])) &&
          (o->order.len == sizeof(order) / sizeof(order[0])) &&
          (memcmp(o->prime.beg, prime, sizeof(prime)) == 0) &&
          (memcmp(o->order.beg, order, sizeof(order)) == 0);
}

/**
 * Convert SharkSSL's most-significant-word-first number to the peripheral's
 * fixed 32-byte little-endian representation. Word bytes are little endian
 * on this target; the unused high words are zero-padded.
 */
static void SharkSslBigInt_toP256LittleEndian(const SharkSslBigInt *o, U8 out[P256_LEN])
{
   U16 i;

   for (i = 0; i < P256_LEN / SHARKSSL__M; i++)
   {
      if (i < o->len)
      {
         memcpy(out + (i * SHARKSSL__M), o->beg + (o->len - 1 - i), SHARKSSL__M);
      }
      else
      {
         memset(out + (i * SHARKSSL__M), 0, SHARKSSL__M);
      }
   }
}


int SharkSslECCurve_multiplyP256_ESP32P4(SharkSslECCurve *o, const SharkSslBigInt *k, SharkSslECPoint *result)
{
   ecc_point_t input, output;
   U8 scalar[P256_LEN];
   int rc;
   U16 i;

   baAssert((o->bits == 256) && (o->prime.len == P256_LEN / SHARKSSL__M));
   baAssert((k->len <= P256_LEN / SHARKSSL__M) && (result->x.len == P256_LEN / SHARKSSL__M) && (result->y.len == P256_LEN / SHARKSSL__M));
   memset(&input, 0, sizeof(input));
   memset(&output, 0, sizeof(output));
   SharkSslBigInt_toP256LittleEndian(&o->G.x, input.x);
   SharkSslBigInt_toP256LittleEndian(&o->G.y, input.y);
   SharkSslBigInt_toP256LittleEndian(k, scalar);
   input.len = P256_LEN;

   /**
    * The SDK selects its constant-time scalar multiplication mode. Verify
    * the point in hardware before multiplication as an extra guard.
    */
   rc = esp_ecc_point_multiply(&input, scalar, &output, true);
   if (rc == 0)
   {
      for (i = 0; i < P256_LEN / SHARKSSL__M; i++)
      {
         memcpy(result->x.beg + i, output.x + P256_LEN - ((i + 1) * SHARKSSL__M), SHARKSSL__M);
         memcpy(result->y.beg + i, output.y + P256_LEN - ((i + 1) * SHARKSSL__M), SHARKSSL__M);
      }
   }
   sharkssl_clear(scalar, (U32)sizeof(scalar));
   sharkssl_clear(&output, (U32)sizeof(output));
   sharkssl_clear(&input, (U32)sizeof(input));
   return (rc == 0) ? 0 : 1;
}
