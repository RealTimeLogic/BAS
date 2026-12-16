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
 *   $Id: SharkSslPSAConsumerKeyWrap.h 7195 2026-12-15 01:44:42Z wini $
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

#ifndef SHARKSSL_PSA_CONSUMER_KEY_WRAP_H
#define SHARKSSL_PSA_CONSUMER_KEY_WRAP_H

#include "SharkSSL.h"

#if (!SHARKSSL_PSA_CONSUMER)
#error SharkSslPSAConsumerKeyWrap.h requires SHARKSSL_PSA_CONSUMER
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Wrap an exportable PSA key with your AES key-encryption key (KEK). The
 * KEK must permit WRAP for PSA_ALG_KW or PSA_ALG_KWP. The input key must
 * permit EXPORT. On error, the function clears wrapped and sets wrappedLen
 * to zero.
 */
SHARKSSL_API int SharkSslPSAKeyWrap_wrap(psa_key_id_t kek, psa_algorithm_t algorithm, psa_key_id_t key,
                                         U8 *wrapped, U16 wrappedSize, U16 *wrappedLen);

/**
 * Unwrap a new PSA key with the attributes you supply. The KEK must permit
 * UNWRAP. You own the new key and must destroy it after use.
 * On error, *key is PSA_KEY_ID_NULL unless destruction of a partially
 * created key also failed. In that case, *key is returned for cleanup.
 */
SHARKSSL_API int SharkSslPSAKeyWrap_unwrap(psa_key_id_t kek, psa_algorithm_t algorithm,
                                           const U8 *wrapped, U16 wrappedLen,
                                           const psa_key_attributes_t *attributes, psa_key_id_t *key);

#ifdef __cplusplus
}
#endif

#endif
