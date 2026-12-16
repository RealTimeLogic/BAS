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
 *   $Id: SharkSslPSAConsumerECDH.h 7195 2026-12-15 01:44:42Z wini $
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

#ifndef SHARKSSL_PSA_CONSUMER_ECDH_H
#define SHARKSSL_PSA_CONSUMER_ECDH_H

#include "SharkSSL.h"
#include "SharkSslPSAConsumerCurves.h"

#if (!SHARKSSL_PSA_CONSUMER)
#error SharkSslPSAConsumerECDH.h requires SHARKSSL_PSA_CONSUMER
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * The external PSA provider stores the private key for standalone ECDH.
 * Initialize this context once. Call the destructor before you reuse it.
 */
typedef struct SharkSslPSAEcdhKey
{
   psa_key_id_t handle;
   U16 curveID;
   U8 ownsHandle;
} SharkSslPSAEcdhKey;

/** Generate a volatile ECDH private key for a supported standalone curve. */
SHARKSSL_API int SharkSslPSAEcdhKey_generate(SharkSslPSAEcdhKey *o, U16 curveID);

/** Import a private scalar: big-endian for Weierstrass, little-endian for X25519/X448. */
SHARKSSL_API int SharkSslPSAEcdhKey_import(SharkSslPSAEcdhKey *o, U16 curveID,
                                           const U8 *privateKey, U16 privateKeyLen);

/**
 * Bind a caller-owned PSA key pair on curveID with PSA_KEY_USAGE_DERIVE.
 * The provider enforces the algorithm policy during key agreement.
 * You own the key. Keep the handle valid until you destroy the context,
 * then destroy the key.
 */
SHARKSSL_API int SharkSslPSAEcdhKey_bind(SharkSslPSAEcdhKey *o, U16 curveID, psa_key_id_t handle);

/** Export the public key as SEC1 uncompressed or RFC 7748. */
SHARKSSL_API int SharkSslPSAEcdhKey_exportPublic(const SharkSslPSAEcdhKey *o,
                                                 U8 *publicKey, U16 publicKeySize, U16 *publicKeyLen);

/** Derive a raw shared secret; clear it on any failure, including all-zero Montgomery output. */
SHARKSSL_API int SharkSslPSAEcdhKey_agree(const SharkSslPSAEcdhKey *o,
                                          const U8 *peerPublicKey, U16 peerPublicKeyLen,
                                          U8 *sharedSecret, U16 sharedSecretSize, U16 *sharedSecretLen);

/**
 * Feed the ECDH shared secret into a PSA derivation without returning its bytes.
 * Set up operation with PSA_ALG_KEY_AGREEMENT(PSA_ALG_ECDH, kdf) and supply
 * any inputs the KDF requires before the secret.
 * \param o Caller-owned ECDH context containing the local private key handle.
 * \param[in,out] operation Active PSA derivation that will receive the secret.
 * \param peerPublicKey Peer key on the same curve, in SEC1 uncompressed form
 *        for Weierstrass curves or RFC 7748 form for X25519 and X448.
 * \param peerPublicKeyLen Exact encoded peer key length in bytes.
 * \return 0 when the secret has been supplied. Continue the derivation and
 *         obtain the result with psa_key_derivation_output_key(). On -1, abort
 *         the derivation with psa_key_derivation_abort().
 */
SHARKSSL_API int SharkSslPSAEcdhKey_agreeToDerivation(const SharkSslPSAEcdhKey *o, psa_key_derivation_operation_t *operation,
                                                      const U8 *peerPublicKey, U16 peerPublicKeyLen);

/** Clear this context and destroy its PSA key if it was imported or generated here. */
SHARKSSL_API int SharkSslPSAEcdhKey_destructor(SharkSslPSAEcdhKey *o);

#ifdef __cplusplus
}
#endif

#endif
