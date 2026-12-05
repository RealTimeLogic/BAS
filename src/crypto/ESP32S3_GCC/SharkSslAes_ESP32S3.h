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
 *   $Id: SharkSslAes_ESP32S3.h 7039 2026-11-30 20:47:43Z wini $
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
