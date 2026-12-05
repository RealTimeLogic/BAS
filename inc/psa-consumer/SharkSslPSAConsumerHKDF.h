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
 *   $Id: SharkSslPSAConsumerHKDF.h 7039 2026-11-30 20:47:43Z wini $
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

#ifndef SHARKSSL_PSA_CONSUMER_HKDF_H
#define SHARKSSL_PSA_CONSUMER_HKDF_H

#include "SharkSSL.h"

#if (!SHARKSSL_PSA_CONSUMER)
#error SharkSslPSAConsumerHKDF.h requires SHARKSSL_PSA_CONSUMER
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** Derive a PSA key using full HKDF, HKDF-Extract or HKDF-Expand.
 * Use a PSA derivation key for secret and a provider-supported salt key, or
 * pass PSA_KEY_ID_NULL for an empty salt. Expand requires a null salt handle.
 * Extract requires empty info and output attributes sized to the hash result.
 * The caller owns both inputs and the resulting key. The provider determines
 * whether that key is exportable from the supplied output attributes.
 * On error, outputKey is null unless destruction of a partially created key
 * also fails. In that case the caller receives the handle for cleanup.
 */
SHARKSSL_API psa_status_t SharkSslPSAHKDF_deriveKey(psa_key_id_t *outputKey, const psa_key_attributes_t *attributes,
                                                    psa_key_id_t secret, psa_algorithm_t algorithm, psa_key_id_t salt,
                                                    const U8 *info, size_t infoLen);

#ifdef __cplusplus
}
#endif

#endif
