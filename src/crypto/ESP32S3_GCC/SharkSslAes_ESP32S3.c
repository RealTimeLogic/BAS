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
 *   $Id: SharkSslAes_ESP32S3.c 7183 2026-12-14 06:55:27Z gianluca $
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
#include "SharkSslAes_ESP32S3.h"
#include "aes/esp_aes.h"
#include "esp_memory_utils.h"
#include "esp_heap_caps.h"
#include <stdint.h>
#include <string.h>

#if (!CONFIG_IDF_TARGET_ESP32S3) || (!CONFIG_MBEDTLS_HARDWARE_AES) || !(SHARKSSL_ESP32S3_HW_AES_CBC || SHARKSSL_ESP32S3_HW_AES_ECB || SHARKSSL_ESP32S3_HW_GCM)
#error The ESP32-S3 AES adapter requires ESP-IDF hardware AES
#endif
#if CONFIG_APP_BUILD_TYPE_PURE_RAM_APP
#error Pure RAM apps cannot allocate AES DMA descriptors on ESP32-S3
#endif

#if SHARKSSL_ESP32S3_HW_GCM
/**
 * GCM's inc32 counter starts at nonce || 2. Stage buffers that are not
 * suitable for DMA so the original input survives a driver failure.
 * Authentication remains with SharkSSL's fixed-access GHASH.
 */
int sharkssl_esp32s3_aes_gcm_ctr(const SharkSslAesCtx *ctx,
                                const U8 nonce[12], const U8 *input,
                                U8 *output, U32 len)
{
   esp_aes_context aes;
   U32 counter[4], stream[4] = { 0, 0, 0, 0 };
   U8 *stagedInput = 0, *stagedOutput = 0;
   const U8 *dmaInput = input;
   U8 *dmaOutput = output;
   size_t offset = 0;
   int rc;

   if ((len < 256) || (!nonce) || (!input) || (!output) ||
       ((ctx->s3KeyLen != 16) && (ctx->s3KeyLen != 32)))
   {
      return 1;
   }
   if ((((uintptr_t)input | (uintptr_t)output) & 3) ||
       (!esp_ptr_dma_capable(input)) || (!esp_ptr_dma_capable(output)) ||
       (((uintptr_t)input < ((uintptr_t)output + len)) &&
        ((uintptr_t)output < ((uintptr_t)input + len))))
   {
      stagedInput = (U8*)heap_caps_malloc(len, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
      stagedOutput = (U8*)heap_caps_malloc(len, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
      if ((!stagedInput) || (!stagedOutput))
      {
         if (stagedInput)
         {
            heap_caps_free(stagedInput);
         }
         if (stagedOutput)
         {
            heap_caps_free(stagedOutput);
         }
         return 1;
      }
      memcpy(stagedInput, input, len);
      dmaInput = stagedInput;
      dmaOutput = stagedOutput;
   }
   memcpy(counter, nonce, 12);
   ((U8*)counter)[12] = 0;
   ((U8*)counter)[13] = 0;
   ((U8*)counter)[14] = 0;
   ((U8*)counter)[15] = 2;
   esp_aes_init(&aes);
   rc = esp_aes_setkey(&aes, ctx->s3Key, (unsigned)ctx->s3KeyLen * 8);
   if (rc == 0)
   {
      rc = esp_aes_crypt_ctr(&aes, len, &offset, (U8*)counter,
                             (U8*)stream, dmaInput, dmaOutput);
   }
   esp_aes_free(&aes);
   if ((rc == 0) && stagedOutput)
   {
      memcpy(output, stagedOutput, len);
   }
   if (stagedInput)
   {
      sharkssl_clear(stagedInput, len);
      heap_caps_free(stagedInput);
   }
   if (stagedOutput)
   {
      sharkssl_clear(stagedOutput, len);
      heap_caps_free(stagedOutput);
   }
   sharkssl_clear(counter, (U32)sizeof(counter));
   sharkssl_clear(stream, (U32)sizeof(stream));
   return (rc == 0) ? 0 : 1;
}
#endif

#if SHARKSSL_ESP32S3_HW_AES_ECB
/** Keep the caller's input and output untouched if the driver fails. */
int sharkssl_esp32s3_aes_block(const SharkSslAesCtx *ctx,
                              const U8 input[16], U8 output[16], int decrypt)
{
   esp_aes_context aes;
   U32 inBlock[4], outBlock[4];
   int rc;

   if ((ctx->s3KeyLen != 16) && (ctx->s3KeyLen != 32))
   {
      return 1;
   }
   memcpy(inBlock, input, sizeof(inBlock));
   esp_aes_init(&aes);
   rc = esp_aes_setkey(&aes, ctx->s3Key, (unsigned)ctx->s3KeyLen * 8);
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
#endif

#if SHARKSSL_ESP32S3_HW_AES_CBC
/**
 * Use separate DMA-capable buffers so a failed driver call can be
 * recomputed from the unchanged input and IV by the native software path.
 */
int sharkssl_esp32s3_aes_cbc(const SharkSslAesCtx *ctx, U8 iv[16],
                            const U8 *input, U8 *output, U32 len, int decrypt)
{
   esp_aes_context aes;
   U32 ivWords[4];
   int rc;

   if ((len < 256) || (!iv) ||
       ((ctx->s3KeyLen != 16) && (ctx->s3KeyLen != 32)) ||
       (((uintptr_t)input | (uintptr_t)output) & 3) ||
       !esp_ptr_dma_capable(input) || !esp_ptr_dma_capable(output) ||
       (((uintptr_t)input < ((uintptr_t)output + len)) &&
        ((uintptr_t)output < ((uintptr_t)input + len))))
   {
      return 1;
   }
   memcpy(ivWords, iv, sizeof(ivWords));
   esp_aes_init(&aes);
   rc = esp_aes_setkey(&aes, ctx->s3Key, (unsigned)ctx->s3KeyLen * 8);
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
#endif
