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
 *   $Id: SharkSslGcm_ESP32P4.c 7183 2026-12-14 06:55:27Z gianluca $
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

/* Optional ESP32-P4 AES-GCM peripheral adapter for native SharkSSL GCM. */
#include "sdkconfig.h"
#include "SharkSslGcm_ESP32P4.h"
#include "aes/esp_aes_gcm.h"
#include "esp_memory_utils.h"
#include "esp_heap_caps.h"
#include <string.h>

#if (!CONFIG_IDF_TARGET_ESP32P4) || (!CONFIG_MBEDTLS_HARDWARE_AES) || (!CONFIG_MBEDTLS_HARDWARE_GCM)
#error The ESP32-P4 GCM adapter requires ESP-IDF hardware AES and GCM
#endif
#if CONFIG_APP_BUILD_TYPE_PURE_RAM_APP
#error Pure RAM apps cannot allocate AES-GCM DMA descriptors on ESP32-P4
#endif

/**
 * Process one complete GCM message with a 12-byte IV and 16-byte tag.
 * PSRAM/non-DMA buffers use one bounded internal buffer, including AAD,
 * because IDF otherwise selects its table-based software GHASH path.
 * Return 1 only before changing output/tag, allowing constant-time software
 * fallback. Return 0 on success or -1 on error (decryption output cleared).
 * Decrypted staged data is copied back only after authentication succeeds.
 */
int sharkssl_esp32p4_gcm_process(const U8 *key, U8 keyLen,
                                 const U8 vect[12], U8 tag[16],
                                 const U8 *auth, U16 authlen,
                                 const U8 *input, U8 *output,
                                 U32 len, int encrypt)
{
   esp_gcm_context ctx;
   U8 *stage = NULL;
   U8 *result = output;
   size_t stageLen = 0;
   int rc;

   if (len < 256 || len >= (1 << 29) || authlen > 4080 ||
       (authlen && !auth) || !input || !output)
   {
      return 1;
   }
   if ((authlen && !esp_ptr_dma_capable(auth)) ||
       !esp_ptr_dma_capable(input) || !esp_ptr_dma_capable(output))
   {
      /**
       * Cover TLS records including overhead; bound internal heap use for
       * larger generic crypto calls. Padding keeps AAD on a block boundary.
       */
      if (len > 18 * 1024)
      {
         return 1;
      }
      stageLen = ((len + 15) & ~15u) + authlen;
      stage = heap_caps_malloc(stageLen, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
      if (!stage)
      {
         return 1;
      }
      memcpy(stage, input, len);
      if (authlen)
      {
         U8 *aad = stage + ((len + 15) & ~15u);
         memcpy(aad, auth, authlen);
         auth = aad;
      }
      input = result = stage;
   }

   esp_aes_gcm_init(&ctx);
   rc = esp_aes_gcm_setkey(&ctx, 0, key, (unsigned)keyLen * 8);
   if (rc == 0)
   {
      if (encrypt)
      {
         rc = esp_aes_gcm_crypt_and_tag(&ctx, ESP_AES_ENCRYPT, len,
                                        vect, 12, auth, authlen,
                                        input, result, 16, tag);
      }
      else
      {
         rc = esp_aes_gcm_auth_decrypt(&ctx, len, vect, 12,
                                        auth, authlen, tag, 16,
                                        input, result);
      }
   }
   esp_aes_gcm_free(&ctx);
   if (stage)
   {
      if (rc == 0)
      {
         memcpy(output, stage, len);
      }
      sharkssl_clear(stage, stageLen);
      heap_caps_free(stage);
   }
   if (rc != 0)
   {
      if (!encrypt)
      {
         memset(output, 0, len);
      }
      return -1;
   }
   return 0;
}
