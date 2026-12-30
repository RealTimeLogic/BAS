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
 *   $Id: SharkSslAes_ESP32S3.h 7280 2026-12-30 21:45:56Z wini $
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

#ifndef SHARKSSL_AES_ESP32S3_H
#define SHARKSSL_AES_ESP32S3_H

#include "SharkSslCrypto.h"

#if SHARKSSL_ESP32S3_HW_AES_ECB
int sharkssl_esp32s3_aes_block(const SharkSslAesCtx *ctx,
                              const U8 input[16], U8 output[16], int decrypt);
#endif

#if SHARKSSL_ESP32S3_HW_AES_CBC
int sharkssl_esp32s3_aes_cbc(const SharkSslAesCtx *ctx, U8 iv[16],
                            const U8 *input, U8 *output, U32 len, int decrypt);
#endif

#if SHARKSSL_ESP32S3_HW_GCM
int sharkssl_esp32s3_aes_gcm_ctr(const SharkSslAesCtx *ctx,
                                const U8 nonce[12], const U8 *input,
                                U8 *output, U32 len);
#endif

#endif
