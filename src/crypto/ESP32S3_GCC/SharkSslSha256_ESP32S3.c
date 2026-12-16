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
 *   $Id: SharkSslSha256_ESP32S3.c 7183 2026-12-14 06:55:27Z gianluca $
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
#include "SharkSslSha256_ESP32S3.h"
#include "soc/soc_caps.h"
#include "sha/sha_core.h"
#include <stdint.h>
#include <string.h>

#if (!CONFIG_IDF_TARGET_ESP32S3) || (!CONFIG_MBEDTLS_HARDWARE_SHA) || (!SOC_SHA_SUPPORT_SHA256) || (!SOC_SHA_SUPPORT_RESUME) || (!SHARKSSL_ESP32S3_HW_SHA256)
#error The ESP32-S3 SHA-256 adapter requires ESP-IDF hardware SHA with resumable state
#endif
#if (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN)
#error The ESP32-S3 SHA-256 adapter requires little-endian SharkSSL state
#endif

void SharkSslSha256Ctx_process_ESP32S3(SharkSslSha256Ctx *o, const U8 data[SHARKSSL_SHA256_BLOCK_LEN])
{
   SharkSslSha256Ctx_processBlocks_ESP32S3(o, data, 1);
}

/**
 * Restore the numeric SHA state, process complete blocks under one lock,
 * then save it so native context cloning and HMAC remain valid.
 */
void SharkSslSha256Ctx_processBlocks_ESP32S3(SharkSslSha256Ctx *o, const U8 *data, U32 blocks)
{
   U32 state[SHARKSSL_SHA256_HASH_LEN / sizeof(U32)];
   U32 alignedBlock[SHARKSSL_SHA256_BLOCK_LEN / sizeof(U32)];
   U32 block;
   U16 i;

   baAssert(blocks);
   for (i = 0; i < SHARKSSL_SHA256_HASH_LEN / sizeof(U32); i++)
   {
      state[i] = __builtin_bswap32(o->state[i]);
   }
   esp_sha_acquire_hardware();
   esp_sha_set_mode(SHA2_256);
   esp_sha_write_digest_state(SHA2_256, state);
   for (block = 0; block < blocks; block++)
   {
      const U8 *blockData = data + (block * SHARKSSL_SHA256_BLOCK_LEN);
      if ((uintptr_t)blockData & (sizeof(U32) - 1))
      {
         memcpy(alignedBlock, blockData, sizeof(alignedBlock));
         blockData = (const U8*)alignedBlock;
      }
      esp_sha_block(SHA2_256, blockData, false);
   }
   esp_sha_read_digest_state(SHA2_256, state);
   esp_sha_release_hardware();
   for (i = 0; i < SHARKSSL_SHA256_HASH_LEN / sizeof(U32); i++)
   {
      o->state[i] = __builtin_bswap32(state[i]);
   }
   sharkssl_clear(state, (U32)sizeof(state));
   sharkssl_clear(alignedBlock, (U32)sizeof(alignedBlock));
}
