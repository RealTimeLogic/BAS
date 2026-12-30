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
 *   $Id: SharkSslPSAConsumerSP800108.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2010 - 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

#ifndef SHARKSSL_PSA_CONSUMER_SP800108_H
#define SHARKSSL_PSA_CONSUMER_SP800108_H

#include "SharkSSL.h"

#if (!SHARKSSL_PSA_CONSUMER)
#error SharkSslPSAConsumerSP800108.h requires SHARKSSL_PSA_CONSUMER
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Derive exactly outputLen bytes with SP 800-108 in counter mode with HMAC
 * or CMAC. Your PSA key must permit DERIVE and the selected algorithm. The
 * label cannot contain NUL. The requested length determines the KDF's L
 * value. On success, the function returns zero. On failure, it clears
 * output and returns -1.
 */
SHARKSSL_API int SharkSslPSASP800108_derive(U8 *output, U16 outputLen, psa_key_id_t key,
                                            psa_algorithm_t algorithm, const U8 *label, U16 labelLen,
                                            const U8 *context, U16 contextLen);

/**
 * Derive a key directly in PSA from a caller-owned input handle.
 * Set the output attributes for an unstructured, byte-aligned key. The output
 * size in bits fixes the KDF's L value. The caller owns the returned handle.
 * On failure the output handle is null, except when destroying a partially
 * created key also fails. In that case the caller can destroy that handle.
 */
SHARKSSL_API psa_status_t SharkSslPSASP800108_deriveKey(psa_key_id_t *outputKey, const psa_key_attributes_t *attributes,
                                                        psa_key_id_t key, psa_algorithm_t algorithm, const U8 *label,
                                                        U16 labelLen, const U8 *context, U16 contextLen);

#ifdef __cplusplus
}
#endif

#endif
