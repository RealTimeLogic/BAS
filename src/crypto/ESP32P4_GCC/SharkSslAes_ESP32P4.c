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
 *   $Id: SharkSslAes_ESP32P4.c 7164 2026-12-12 22:14:05Z gianluca $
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
#include "SharkSslAes_ESP32P4.h"
#include "aes/esp_aes.h"
#include <stdint.h>
#include <string.h>

#if (!CONFIG_IDF_TARGET_ESP32P4) || (!CONFIG_MBEDTLS_HARDWARE_AES) || (!SHARKSSL_ESP32P4_HW_AES)
#error The ESP32-P4 AES adapter requires native AES and ESP-IDF hardware AES
#endif
#if CONFIG_APP_BUILD_TYPE_PURE_RAM_APP
#error Pure RAM apps cannot allocate AES DMA descriptors on ESP32-P4
#endif

/**
 * Use aligned temporary blocks so a failed driver call leaves the caller's
 * input and output untouched. The caller retains its software fallback.
 */
int sharkssl_esp32p4_aes_block(const SharkSslAesCtx *ctx, const U8 input[16], U8 output[16], int decrypt)
{
   esp_aes_context aes;
   U32 inBlock[4], outBlock[4];
   int rc;

   if ((ctx->p4KeyLen != 16) && (ctx->p4KeyLen != 32))
   {
      return 1;
   }
   memcpy(inBlock, input, sizeof(inBlock));
   esp_aes_init(&aes);
   rc = esp_aes_setkey(&aes, ctx->p4Key, (unsigned)ctx->p4KeyLen * 8);
   if (rc == 0)
   {
      rc = esp_aes_crypt_ecb(&aes, decrypt ? ESP_AES_DECRYPT : ESP_AES_ENCRYPT,
                            (const U8*)inBlock, (U8*)outBlock);
   }
   esp_aes_free(&aes);
   if (rc == 0)
   {
      memcpy(output, outBlock, sizeof(outBlock));
   }
   sharkssl_clear(inBlock, (U32)sizeof(inBlock));
   sharkssl_clear(outBlock, (U32)sizeof(outBlock));
   return (rc == 0) ? 0 : 1;
}


/**
 * Use the hardware CBC buffer path only when the unchanged input permits
 * software recomputation after a driver error. Preserve the IV until success.
 */
int sharkssl_esp32p4_aes_cbc(const SharkSslAesCtx *ctx, U8 iv[16], const U8 *input, U8 *output, U32 len, int decrypt)
{
   esp_aes_context aes;
   U32 ivWords[4];
   int rc;

   if ((len < 256) || (!iv) ||
       ((ctx->p4KeyLen != 16) && (ctx->p4KeyLen != 32)) ||
       (((uintptr_t)input | (uintptr_t)output) & 3) ||
       (((uintptr_t)input < ((uintptr_t)output + len)) &&
        ((uintptr_t)output < ((uintptr_t)input + len))))
   {
      return 1;
   }
   memcpy(ivWords, iv, sizeof(ivWords));
   esp_aes_init(&aes);
   rc = esp_aes_setkey(&aes, ctx->p4Key, (unsigned)ctx->p4KeyLen * 8);
   if (rc == 0)
   {
      rc = esp_aes_crypt_cbc(&aes, decrypt ? ESP_AES_DECRYPT : ESP_AES_ENCRYPT,
                            len, (U8*)ivWords, input, output);
   }
   esp_aes_free(&aes);
   if (rc == 0)
   {
      memcpy(iv, ivWords, sizeof(ivWords));
   }
   sharkssl_clear(ivWords, (U32)sizeof(ivWords));
   return (rc == 0) ? 0 : 1;
}
