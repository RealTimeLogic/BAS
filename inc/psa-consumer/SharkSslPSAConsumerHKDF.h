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
 *   $Id: SharkSslPSAConsumerHKDF.h 7280 2026-12-30 21:45:56Z wini $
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

#ifndef SHARKSSL_PSA_CONSUMER_HKDF_H
#define SHARKSSL_PSA_CONSUMER_HKDF_H

#include "SharkSSL.h"

#if (!SHARKSSL_PSA_CONSUMER)
#error SharkSslPSAConsumerHKDF.h requires SHARKSSL_PSA_CONSUMER
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Derive a PSA key with full HKDF, HKDF-Extract or HKDF-Expand. Supply a
 * PSA derivation key for secret. For the salt, use a key the provider
 * supports or PSA_KEY_ID_NULL for an empty salt. Expand requires a null
 * salt handle. Extract requires empty info and output attributes that match
 * the hash length.
 * You own both input keys and the new key. The provider uses the output
 * attributes to decide whether you can export the result. On error,
 * outputKey is null unless the provider also fails to destroy a partially
 * created key. In that case, use the returned handle to clean up.
 */
SHARKSSL_API psa_status_t SharkSslPSAHKDF_deriveKey(psa_key_id_t *outputKey, const psa_key_attributes_t *attributes,
                                                    psa_key_id_t secret, psa_algorithm_t algorithm, psa_key_id_t salt,
                                                    const U8 *info, size_t infoLen);

#ifdef __cplusplus
}
#endif

#endif
