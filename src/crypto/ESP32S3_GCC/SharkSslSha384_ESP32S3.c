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
 *   $Id: SharkSslSha384_ESP32S3.c 7280 2026-12-30 21:45:56Z wini $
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

#include "sdkconfig.h"
#include "SharkSslSha384_ESP32S3.h"
#include "soc/soc_caps.h"
#include "sha/sha_core.h"
#include <stdint.h>
#include <string.h>

#if (!CONFIG_IDF_TARGET_ESP32S3) || (!CONFIG_MBEDTLS_HARDWARE_SHA) || (!SOC_SHA_SUPPORT_SHA384) || (!SOC_SHA_SUPPORT_RESUME) || (!SHARKSSL_ESP32S3_HW_SHA384)
#error The ESP32-S3 SHA-384 adapter requires ESP-IDF hardware SHA with resumable state
#endif
#if (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN)
#error The ESP32-S3 SHA-384 adapter requires little-endian SharkSSL state
#endif

void SharkSslSha384Ctx_process_ESP32S3(SharkSslSha384Ctx *o, const U8 data[SHARKSSL_SHA384_BLOCK_LEN])
{
   SharkSslSha384Ctx_processBlocks_ESP32S3(o, data, 1);
}

/**
 * Restore the SHA-384 state, process complete blocks under one lock,
 * then save it for partial updates, copied contexts and HMAC.
 */
void SharkSslSha384Ctx_processBlocks_ESP32S3(SharkSslSha384Ctx *o, const U8 *data, U32 blocks)
{
   U64 state[8];
   U32 alignedBlock[SHARKSSL_SHA384_BLOCK_LEN / sizeof(U32)];
   U32 block;
   U16 i;

   baAssert(blocks);
   for (i = 0; i < 8; i++)
   {
      state[i] = __builtin_bswap64(o->state[i]);
   }
   esp_sha_acquire_hardware();
   esp_sha_set_mode(SHA2_384);
   esp_sha_write_digest_state(SHA2_384, state);
   for (block = 0; block < blocks; block++)
   {
      const U8 *blockData = data + (block * SHARKSSL_SHA384_BLOCK_LEN);
      if ((uintptr_t)blockData & (sizeof(U32) - 1))
      {
         memcpy(alignedBlock, blockData, sizeof(alignedBlock));
         blockData = (const U8*)alignedBlock;
      }
      esp_sha_block(SHA2_384, blockData, false);
   }
   esp_sha_read_digest_state(SHA2_384, state);
   esp_sha_release_hardware();
   for (i = 0; i < 8; i++)
   {
      o->state[i] = __builtin_bswap64(state[i]);
   }
   sharkssl_clear(state, (U32)sizeof(state));
   sharkssl_clear(alignedBlock, (U32)sizeof(alignedBlock));
}
