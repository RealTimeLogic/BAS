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
 *   $Id: SharkSslPSAConsumerPBKDF2.h 7195 2026-12-15 01:44:42Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2010 - 2026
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

#ifndef SHARKSSL_PSA_CONSUMER_PBKDF2_H
#define SHARKSSL_PSA_CONSUMER_PBKDF2_H

#include "SharkSSL.h"

#if (!SHARKSSL_PSA_CONSUMER)
#error SharkSslPSAConsumerPBKDF2.h requires SHARKSSL_PSA_CONSUMER
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Derive bytes with PSA PBKDF2-HMAC or PBKDF2-AES-CMAC-PRF-128.
 * Supply your own output buffer and its exact size in outputLen. On
 * success, the function returns zero. On failure, it clears output and
 * returns -1.
 */
SHARKSSL_API int SharkSslPSAPBKDF2_derive(U8 *output, const U8 *password, const U8 *salt,
                                          psa_algorithm_t alg, U32 passwordLen,
                                          U32 saltLen, U32 iterations, U16 outputLen);

/**
 * Derive a PSA key from a caller-owned password key.
 * \param[out] key Receives the derived key handle. The caller must destroy
 *        any non-null handle, including one left after a cleanup failure.
 * \param attributes Output key type, size in bits, lifetime and usage policy.
 *        Omit PSA_KEY_USAGE_EXPORT to keep the derived material in the provider.
 * \param salt Salt bytes. May be NULL when saltLen is zero.
 * \param password Caller-owned PSA password key authorized for derivation with alg.
 * \param alg PBKDF2-HMAC algorithm, or PBKDF2-AES-CMAC-PRF-128 when supported.
 * \param saltLen Salt length in bytes.
 * \param iterations Positive PBKDF2 iteration count.
 * \return PSA_SUCCESS on success, otherwise a PSA error from validation,
 *         derivation or cleanup.
 */
SHARKSSL_API psa_status_t SharkSslPSAPBKDF2_deriveKey(psa_key_id_t *key, const psa_key_attributes_t *attributes, const U8 *salt,
                                                      psa_key_id_t password, psa_algorithm_t alg, U32 saltLen, U32 iterations);

#ifdef __cplusplus
}
#endif

#endif
