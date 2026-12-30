/**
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
 *   $Id: SharkSslCrypto.h 7280 2026-12-30 21:45:56Z wini $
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
#ifndef _SharkSslCrypto_h
#define _SharkSslCrypto_h

#define SHARKSSL_LIB 1
#include "SharkSSL.h"
#include <stddef.h>
#if SHARKSSL_USE_MLDSA
#include "SharkSslKeccak.h"
#endif


#define SHARKSSL_MD5_HASH_LEN                 16
#define SHARKSSL_SHA1_HASH_LEN                20
#define SHARKSSL_SHA224_HASH_LEN              28
#define SHARKSSL_SHA256_HASH_LEN              32
#define SHARKSSL_SHA384_HASH_LEN              48
#define SHARKSSL_SHA512_HASH_LEN              64
#define SHARKSSL_POLY1305_HASH_LEN            16

#define SHARKSSL_AES_BLOCK_LEN                16
#define SHARKSSL_MD5_BLOCK_LEN                64
#define SHARKSSL_SHA1_BLOCK_LEN               64
#define SHARKSSL_SHA256_BLOCK_LEN             64
#define SHARKSSL_SHA384_BLOCK_LEN             128
#define SHARKSSL_SHA512_BLOCK_LEN             128

/* RFC 8032 EdDSA key and signature sizes; Ed448 differs from X448 */
#define SHARKSSL_ED25519_PUBLIC_KEY_LEN       32
#define SHARKSSL_ED448_PUBLIC_KEY_LEN         57

#define SHARKSSL_ED25519_SIGNATURE_LEN        64
#define SHARKSSL_ED448_SIGNATURE_LEN          114

#define SHARKSSL_ED25519_BITS                 255
#define SHARKSSL_ED448_BITS                   448

/* RFC 8032 prehash output length */
#define SHARKSSL_EDDSA_PREHASH_LEN            64

#define SHARKSSL_HASHID_NONE                  0x00  /* PureEdDSA signs the message directly */

/**
 * to be used as 'hashID' parameter in SharkSslHMACCtx_constructor
 */
#define SHARKSSL_HASHID_MD5                   0x01
#define SHARKSSL_HASHID_SHA1                  0x02
#define SHARKSSL_HASHID_SHA224                0x03
#define SHARKSSL_HASHID_SHA256                0x04
#define SHARKSSL_HASHID_SHA384                0x05
#define SHARKSSL_HASHID_SHA512                0x06


#if SHARKSSL_USE_MD5
/**
 * MD5
 * \ingroup RayCryptoMD5
 */
typedef struct SharkSslMd5Ctx
{
   U32 total[2];
   U32 state[4];
   U8  buffer[64];
} SharkSslMd5Ctx;
#endif


#if SHARKSSL_USE_SHA1
/**
 * SHA1
 * \ingroup RayCryptoSHA1
 */
typedef struct SharkSslSha1Ctx
{
   #if SHARKSSL_PSA_CONSUMER
   psa_hash_operation_t operation;
   psa_status_t status;
   #else
   U32 total[2];
   U32 state[5];
   U8  buffer[64];
   #endif
} SharkSslSha1Ctx;
#endif


#if (SHARKSSL_USE_SHA_224 && SHARKSSL_PSA_CONSUMER)
typedef struct SharkSslSha224Ctx
{
   psa_hash_operation_t operation;
   psa_status_t status;
} SharkSslSha224Ctx;
#endif


#if SHARKSSL_USE_SHA_256
/**
 * SHA256
 * \ingroup RayCryptoSHA256
 */
typedef struct SharkSslSha256Ctx
{
   #if SHARKSSL_PSA_CONSUMER
   psa_hash_operation_t operation;
   psa_status_t status;
   #else
   U32 total[2];
   U32 state[8];
   U8  buffer[64];
   #endif
} SharkSslSha256Ctx;
#endif


/**
 * In PSA consumer builds, hash contexts own provider operations. Do not copy
 * an active context with memcpy; use the corresponding clone function with an
 * uninitialized target. Consumer methods return zero on success and -1 on
 * error. Abort an unfinished context before reuse.
 */


#if (SHARKSSL_USE_SHA_384 || SHARKSSL_USE_SHA_512)
/**
 * SHA384
 * \ingroup RayCryptoSHA384
 */
typedef struct SharkSslSha384Ctx
{
   #if SHARKSSL_PSA_CONSUMER
   psa_hash_operation_t operation;
   psa_status_t status;
   #else
   U32 total[4];
   U64 state[8];
   U8  buffer[128];
   #endif
} SharkSslSha384Ctx;
#endif


#if SHARKSSL_USE_SHA_512
/**
 * SHA512
 * \ingroup RayCryptoSHA512
 */
typedef struct SharkSslSha384Ctx SharkSslSha512Ctx;
#endif


#if (SHARKSSL_USE_SHA_512 || SHARKSSL_USE_SHA_384 || SHARKSSL_USE_SHA_256 || SHARKSSL_USE_SHA1 || SHARKSSL_USE_MD5)
/**
 * HMAC
 * \ingroup RayCryptoHMAC
 */
/**
 * In PSA consumer builds, finish and destructor close the MAC operation and
 * destroy any temporary key imported by SharkSSL. The caller owns any
 * handle supplied to SharkSslHMACCtx_constructorPSA or
 * SharkSslHMACCtx_verifySetupPSA. Do not copy the context.
 * Call destructor when abandoning a message. Consumer methods return zero
 * on success and -1 on error.
 */
typedef struct SharkSslHMACCtx
{
   #if SHARKSSL_PSA_CONSUMER
   psa_mac_operation_t operation;
   psa_key_id_t key;  /* temporary key imported by this context */
   psa_status_t status;
   U8 hashID;
   U8 verifying;
   #else
   union 
   {
      #if SHARKSSL_USE_MD5
      SharkSslMd5Ctx md5Ctx;
      #endif
      #if SHARKSSL_USE_SHA1
      SharkSslSha1Ctx sha1Ctx;
      #endif
      #if SHARKSSL_USE_SHA_256
      SharkSslSha256Ctx sha256Ctx;
      #endif
      #if SHARKSSL_USE_SHA_384
      SharkSslSha384Ctx sha384Ctx;
      #endif
      #if SHARKSSL_USE_SHA_512
      SharkSslSha512Ctx sha512Ctx;
      #endif
   } hashCtx;
   
   /* descending block length */
   #if   SHARKSSL_USE_SHA_512
   U8 key[SHARKSSL_SHA512_BLOCK_LEN];
   #elif SHARKSSL_USE_SHA_384
   U8 key[SHARKSSL_SHA384_BLOCK_LEN];
   #elif SHARKSSL_USE_SHA_256
   U8 key[SHARKSSL_SHA256_BLOCK_LEN];
   #elif SHARKSSL_USE_SHA1
   U8 key[SHARKSSL_SHA1_BLOCK_LEN];
   #elif SHARKSSL_USE_MD5
   U8 key[SHARKSSL_MD5_BLOCK_LEN];
   #endif
   
   U8 hashID;
   #endif
} SharkSslHMACCtx;
#endif


#if SHARKSSL_USE_POLY1305
/**
 * POLY1305
 * \ingroup RayCryptoPOLY1305
 */
typedef struct SharkSslPoly1305Ctx
{
   U32 r[5];
   U32 key[4];
   U32 nonce[4];
   U8  buffer[16];
   U8  flag, blen;
} SharkSslPoly1305Ctx;
#endif


#if (SHARKSSL_USE_CHACHA20 && ((!SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20) || defined(PSA_ALG_STREAM_CIPHER)))
/**
 * CHACHA20
 * \ingroup RayCryptoCHACHA20
 */
typedef struct
{
   #if SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20
   psa_cipher_operation_t operation;
   psa_key_id_t key;
   psa_status_t status;
   U8 stream[64];
   U8 used;
   U8 active;
   U8 ownsKey;
   #else
   U32 state[16];
   #endif
} SharkSslChaChaCtx;
#endif


#if (SHARKSSL_USE_AES_256 || SHARKSSL_USE_AES_192 || SHARKSSL_USE_AES_128)
/**
 * AES
 * \ingroup RayCryptoAES
 */
typedef struct SharkSslAesCtx
{
   #if SHARKSSL_PSA_CONSUMER_STANDALONE_AES
   union
   {
      U8 bytes[32];
      psa_key_id_t handle;
   } key;
   U8 keyLen;  /* Zero for a borrowed key. */
   U8 valid;
   #else
   #if (SHARKSSL_USE_AES_256 || SHARKSSL_NOPACK)
   U32 key[60];
   #elif SHARKSSL_USE_AES_192
   U32 key[52];
   #else
   U32 key[44];
   #endif
   U16 nr;
   #if SHARKSSL_ESP32P4_HW_AES
   U8 p4Key[32];
   U8 p4KeyLen;
   #endif
   #if (SHARKSSL_ESP32S3_HW_AES_CBC || SHARKSSL_ESP32S3_HW_AES_ECB || SHARKSSL_ESP32S3_HW_GCM)
   U8 s3Key[32];
   U8 s3KeyLen;
   #endif
   #endif
} SharkSslAesCtx;

#if (SHARKSSL_ENABLE_AES_CMAC && (!SHARKSSL_PSA_CONSUMER)) || defined(__DOXYGEN__)
/**
 * \ingroup RayCryptoAES
 * Caller-owned state for an incremental AES cipher-based message authentication
 * code (CMAC). Requires SHARKSSL_ENABLE_AES_CMAC=1 and SHARKSSL_PSA_CONSUMER=0.
 * Copy an initialized context by value to continue two messages from the same
 * prefix. Clear each copy with SharkSslAesCmacCtx_destructor when finished.
 */
typedef struct SharkSslAesCmacCtx
{
   SharkSslAesCtx aes;
   U8 subkey[SHARKSSL_AES_BLOCK_LEN];
   U8 chain[SHARKSSL_AES_BLOCK_LEN];
   U8 pending[SHARKSSL_AES_BLOCK_LEN];
   U8 pendingLen;
} SharkSslAesCmacCtx;
#endif

typedef enum
{
   SharkSslAesCtx_Decrypt,
   SharkSslAesCtx_Encrypt
} SharkSslAesCtx_Type;

#if SHARKSSL_ENABLE_AES_GCM
/**
 * AesGcmCtx
 * \ingroup RayCryptoAesGcm
 */
typedef struct SharkSslAesGcmCtx
{
   SharkSslAesCtx super;
   #if (!SHARKSSL_PSA_CONSUMER_STANDALONE_AES)
   U8 M0[16][16];
   #endif
   #if SHARKSSL_ESP32P4_HW_GCM
   U8 p4Key[32];
   U8 p4KeyLen;
   #endif
} SharkSslAesGcmCtx;
#endif

#if SHARKSSL_ENABLE_AES_CCM
/**
 * AesCcmCtx
 * \ingroup RayCryptoAesCcm
 */
typedef struct SharkSslAesCcmCtx
{
   SharkSslAesCtx super;
   U8 tagLen;
} SharkSslAesCcmCtx;
#endif
#endif  /* SHARKSSL_USE_AES_256 || SHARKSSL_USE_AES_192 || SHARKSSL_USE_AES_128 */


#ifdef __cplusplus
extern "C" {
#endif

#if SHARKSSL_USE_MLDSA
#define SHARKSSL_MLDSA44_PUBLIC_KEY_LEN  1312
#define SHARKSSL_MLDSA44_SIGNATURE_LEN   2420
#define SHARKSSL_MLDSA65_PUBLIC_KEY_LEN  1952
#define SHARKSSL_MLDSA65_SIGNATURE_LEN   3309
#define SHARKSSL_MLDSA87_PUBLIC_KEY_LEN  2592
#define SHARKSSL_MLDSA87_SIGNATURE_LEN   4627
#define SHARKSSL_MLDSA_CONTEXT_MAX_LEN   255
#define SHARKSSL_MLDSA_INVALID           (-1)
#define SHARKSSL_MLDSA_NO_MEMORY         (-2)
#define SHARKSSL_MLDSA_RNG_FAILURE       (-3)

#if SHARKSSL_ENABLE_MLDSA_SIGN
/**
 * Sign an original message using hedged pure ML-DSA.
 * \ingroup RayCryptoApi
 * The raw public key selects ML-DSA-44, ML-DSA-65 or ML-DSA-87 and must match
 * the private key. Initialize the native RNG before signing.
 * \param[out] signature Caller-owned buffer for the raw signature.
 * \param signatureCapacity Buffer capacity in bytes, at least the signature size for the selected set.
 * \param privateKey A 32-byte seed or the raw FIPS 204 expanded private key.
 * \param privateKeyLen Private key size in bytes. Expanded keys are 2560, 4032 or
 *        4896 bytes for ML-DSA-44, ML-DSA-65 or ML-DSA-87, respectively.
 * \param publicKey Raw public key corresponding to privateKey.
 * \param publicKeyLen Public key size in bytes (1312, 1952 or 2592).
 * \param message Original message bytes. May be NULL for an empty message.
 * \param messageLen Message length in bytes.
 * \param context Application context bytes. May be NULL when contextLen is zero.
 * \param contextLen Context length in bytes, from 0 through 255.
 * \return 0 on success, SHARKSSL_MLDSA_INVALID for an invalid input or signing
 *         failure, SHARKSSL_MLDSA_NO_MEMORY for workspace allocation failure,
 *         or SHARKSSL_MLDSA_RNG_FAILURE if the RNG fails.
 */
SHARKSSL_API int sharkssl_mldsa_sign_private(U8 *signature, size_t signatureCapacity,
                                             const U8 *privateKey, size_t privateKeyLen,
                                             const U8 *publicKey, size_t publicKeyLen,
                                             const U8 *message, size_t messageLen,
                                             const U8 *context, size_t contextLen);
#if SHARKSSL_MLDSA_SIGN_CACHE_MATRIX || defined(__DOXYGEN__)
/* Opaque ML-DSA signing key. Release with sharkssl_mldsa_free_key(). */
typedef struct SharkSslMldsaSigningKey SharkSslMldsaSigningKey;

/**
 * Prepare a private key for repeated hedged ML-DSA signatures.
 * \ingroup RayCryptoApi
 * Accepts the same key formats and performs the same checks as
 * sharkssl_mldsa_sign_private(). Requires SHARKSSL_MLDSA_SIGN_CACHE_MATRIX.
 * The key owns its storage. The input buffers are not retained.
 * \param[out] key Receives the key on success, NULL on failure.
 * \param privateKey A 32-byte seed or a raw FIPS 204 expanded private key.
 * \param privateKeyLen Private key length in bytes.
 * \param publicKey Matching raw public key.
 * \param publicKeyLen Public key length in bytes (1312, 1952 or 2592).
 * \return 0, SHARKSSL_MLDSA_INVALID or SHARKSSL_MLDSA_NO_MEMORY.
 */
SHARKSSL_API int sharkssl_mldsa_prepare_key(SharkSslMldsaSigningKey **key,
                                            const U8 *privateKey, size_t privateKeyLen,
                                            const U8 *publicKey, size_t publicKeyLen);

/**
 * Sign an original message with a prepared key. Initialize the native RNG
 * before signing. Each call uses fresh randomness and its own workspace.
 * \ingroup RayCryptoApi
 * \param[out] signature Buffer for the raw signature.
 * \param signatureCapacity Signature buffer capacity in bytes.
 * \param key Key returned by sharkssl_mldsa_prepare_key().
 * \param message Message bytes. May be NULL for an empty message.
 * \param messageLen Message length in bytes.
 * \param context Application context. May be NULL when contextLen is zero.
 * \param contextLen Context length in bytes, from 0 through 255.
 * \return Same status codes as sharkssl_mldsa_sign_private().
 */
SHARKSSL_API int sharkssl_mldsa_sign_prepared(U8 *signature, size_t signatureCapacity,
                                              const SharkSslMldsaSigningKey *key,
                                              const U8 *message, size_t messageLen,
                                              const U8 *context, size_t contextLen);

/**
 * Clear and release a prepared ML-DSA key after all signing calls have returned.
 * \ingroup RayCryptoApi
 * \param key Key returned by sharkssl_mldsa_prepare_key(), or NULL.
 */
SHARKSSL_API void sharkssl_mldsa_free_key(SharkSslMldsaSigningKey *key);
#endif
/**
 * Derive a raw ML-DSA-44 public key from a 32-byte seed.
 * \ingroup RayCryptoApi
 * \param[out] publicKey Caller-owned buffer for the raw public key.
 * \param publicKeyCapacity Buffer size in bytes, at least the public key size for this parameter set.
 * \param seed Private seed bytes.
 * \param seedLen Seed length in bytes, exactly 32.
 * \return 0 on success, SHARKSSL_MLDSA_INVALID for invalid input or
 *         SHARKSSL_MLDSA_NO_MEMORY if the workspace allocation fails.
 * \see \ref shark_pqc_mldsa
 */
SHARKSSL_API int sharkssl_mldsa44_public_from_seed(U8 *publicKey, size_t publicKeyCapacity, const U8 *seed, size_t seedLen);

/**
 * Derive a raw ML-DSA-65 public key from a 32-byte seed.
 * \ingroup RayCryptoApi
 * \copydetails sharkssl_mldsa44_public_from_seed
 */
SHARKSSL_API int sharkssl_mldsa65_public_from_seed(U8 *publicKey, size_t publicKeyCapacity, const U8 *seed, size_t seedLen);

/**
 * Derive a raw ML-DSA-87 public key from a 32-byte seed.
 * \ingroup RayCryptoApi
 * \copydetails sharkssl_mldsa44_public_from_seed
 */
SHARKSSL_API int sharkssl_mldsa87_public_from_seed(U8 *publicKey, size_t publicKeyCapacity, const U8 *seed, size_t seedLen);

/**
 * Create a hedged pure ML-DSA-44 signature from a 32-byte seed.
 * \ingroup RayCryptoApi
 * Initialize the native RNG before signing.
 * \param[out] signature Caller-owned buffer for the raw signature.
 * \param signatureCapacity Buffer size in bytes, at least the signature size for this parameter set.
 * \param seed Private seed bytes.
 * \param seedLen Seed length in bytes, exactly 32.
 * \param publicKey Raw public key. Signing checks that it matches the seed.
 * \param publicKeyLen Exact public key size in bytes for this parameter set.
 * \param message Original message bytes. May be NULL for an empty message.
 * \param messageLen Message length in bytes.
 * \param context Application context bytes. May be NULL when contextLen is zero.
 * \param contextLen Context length in bytes, from 0 through 255.
 * \return 0 on success, SHARKSSL_MLDSA_INVALID for an invalid input or signing
 *         failure, SHARKSSL_MLDSA_NO_MEMORY for workspace allocation failure,
 *         or SHARKSSL_MLDSA_RNG_FAILURE if the RNG fails.
 * \see \ref shark_pqc_mldsa
 */
SHARKSSL_API int sharkssl_mldsa44_sign_seed(U8 *signature, size_t signatureCapacity,
                                            const U8 *seed, size_t seedLen,
                                            const U8 *publicKey, size_t publicKeyLen,
                                            const U8 *message, size_t messageLen,
                                            const U8 *context, size_t contextLen);

/**
 * Create a hedged pure ML-DSA-65 signature from a 32-byte seed.
 * \ingroup RayCryptoApi
 * \copydetails sharkssl_mldsa44_sign_seed
 */
SHARKSSL_API int sharkssl_mldsa65_sign_seed(U8 *signature, size_t signatureCapacity,
                                            const U8 *seed, size_t seedLen,
                                            const U8 *publicKey, size_t publicKeyLen,
                                            const U8 *message, size_t messageLen,
                                            const U8 *context, size_t contextLen);

/**
 * Create a hedged pure ML-DSA-87 signature from a 32-byte seed.
 * \ingroup RayCryptoApi
 * \copydetails sharkssl_mldsa44_sign_seed
 */
SHARKSSL_API int sharkssl_mldsa87_sign_seed(U8 *signature, size_t signatureCapacity,
                                            const U8 *seed, size_t seedLen,
                                            const U8 *publicKey, size_t publicKeyLen,
                                            const U8 *message, size_t messageLen,
                                            const U8 *context, size_t contextLen);
#endif  /* SHARKSSL_ENABLE_MLDSA_SIGN */

/** The public key must remain available and unchanged until verification finishes. */
typedef struct SharkSslMldsa65VerifyCtx
{
   SharkSslKeccak sponge;
   const U8 *publicKey;
} SharkSslMldsa65VerifyCtx;

/**
 * Pure ML-DSA verification selects the parameter set from the raw public key length.
 * Keep the key unchanged from start through finish. Only finish allocates working memory.
 */
typedef struct SharkSslMldsaVerifyCtx
{
   SharkSslMldsa65VerifyCtx message;
   size_t publicKeyLen;
} SharkSslMldsaVerifyCtx;

/**
 * Start pure ML-DSA verification. The public key length selects the parameter set.
 * \ingroup RayCryptoApi
 * \param[out] ctx Caller-owned verification state.
 * \param publicKey Trusted raw public key. Keep these bytes valid and unchanged through finish.
 * \param publicKeyLen Exact raw public key size in bytes for the selected parameter set.
 * \param context Signer's application context. May be NULL when contextLen is zero.
 * \param contextLen Context length in bytes, from 0 through 255.
 * \return 0 when ready to accept message bytes, or SHARKSSL_MLDSA_INVALID for invalid input.
 */
SHARKSSL_API int sharkssl_mldsa_verify_start(SharkSslMldsaVerifyCtx *ctx, const U8 *publicKey, size_t publicKeyLen,
                                             const U8 *context, size_t contextLen);
/**
 * Append message bytes to an active pure ML-DSA verification.
 * \ingroup RayCryptoApi
 * \param[in,out] ctx Verification state after a successful start.
 * \param message Next consecutive chunk of the original message. May be NULL for an empty chunk.
 * \param messageLen Number of bytes in this chunk.
 * \return 0 when the chunk was absorbed, or SHARKSSL_MLDSA_INVALID for invalid input.
 */
SHARKSSL_API int sharkssl_mldsa_verify_update(SharkSslMldsaVerifyCtx *ctx, const U8 *message, size_t messageLen);
/**
 * Check a pure ML-DSA signature after the final message chunk.
 * \ingroup RayCryptoApi
 * \param[in,out] ctx Active state after the complete message has been supplied.
 * \param signature Raw signature from the signer.
 * \param signatureLen Exact signature size in bytes for the selected parameter set.
 * \return 0 for a valid signature, SHARKSSL_MLDSA_INVALID for invalid input or
 *         signature, or SHARKSSL_MLDSA_NO_MEMORY if the verification workspace
 *         cannot be allocated. Start a new verification before reusing the state.
 */
SHARKSSL_API int sharkssl_mldsa_verify_finish(SharkSslMldsaVerifyCtx *ctx, const U8 *signature, size_t signatureLen);
/**
 * Verify a pure ML-DSA-44, ML-DSA-65 or ML-DSA-87 signature in one call.
 * \ingroup RayCryptoApi
 * \param publicKey Trusted raw public key. Its length selects the parameter set.
 * \param publicKeyLen Public key length in bytes (1312, 1952 or 2592).
 * \param signature Raw signature from the signer.
 * \param signatureLen Signature length in bytes (2420, 3309 or 4627, respectively).
 * \param message Original message bytes. May be NULL for an empty message.
 * \param messageLen Message length in bytes.
 * \param context Signer's application context. May be NULL when contextLen is zero.
 * \param contextLen Context length in bytes, from 0 through 255.
 * \return 0 for a valid signature, SHARKSSL_MLDSA_INVALID for invalid input or
 *         signature, or SHARKSSL_MLDSA_NO_MEMORY on workspace allocation failure.
 */
SHARKSSL_API int sharkssl_mldsa_verify(const U8 *publicKey, size_t publicKeyLen, const U8 *signature,
                                       size_t signatureLen, const U8 *message, size_t messageLen,
                                       const U8 *context, size_t contextLen);

#if SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT
/**
 * RFC 10073 signature profiles. Each value is the final arc of the OID
 * 1.3.6.1.5.5.7.6.n. An algorithm is usable only when both of its
 * components and the required hash functions are enabled.
 * \ingroup RayCryptoApi
 */
typedef enum SharkSslMldsaCompositeAlgorithm
{
   SHARKSSL_MLDSA44_RSA2048_PSS_SHA256            = 37,
   SHARKSSL_MLDSA44_RSA2048_PKCS15_SHA256         = 38,
   SHARKSSL_MLDSA44_ED25519_SHA512                = 39,
   SHARKSSL_MLDSA44_ECDSA_P256_SHA256             = 40,
   SHARKSSL_MLDSA65_RSA3072_PSS_SHA512            = 41,
   SHARKSSL_MLDSA65_RSA3072_PKCS15_SHA512         = 42,
   SHARKSSL_MLDSA65_RSA4096_PSS_SHA512            = 43,
   SHARKSSL_MLDSA65_RSA4096_PKCS15_SHA512         = 44,
   SHARKSSL_MLDSA65_ECDSA_P256_SHA512             = 45,
   SHARKSSL_MLDSA65_ECDSA_P384_SHA512             = 46,
   SHARKSSL_MLDSA65_ECDSA_BRAINPOOLP256R1_SHA512  = 47,
   SHARKSSL_MLDSA65_ED25519_SHA512                = 48,
   SHARKSSL_MLDSA87_ECDSA_P384_SHA512             = 49,
   SHARKSSL_MLDSA87_ECDSA_BRAINPOOLP384R1_SHA512  = 50,
   SHARKSSL_MLDSA87_ED448_SHAKE256                = 51,
   SHARKSSL_MLDSA87_RSA3072_PSS_SHA512            = 52,
   SHARKSSL_MLDSA87_RSA4096_PSS_SHA512            = 53,
   SHARKSSL_MLDSA87_ECDSA_P521_SHA512             = 54
} SharkSslMldsaCompositeAlgorithm;

/**
 * Caller-owned RFC 10073 verification state. Initialize with
 * \ref sharkssl_mldsa_composite_verify_start and leave the fields untouched.
 * \ingroup RayCryptoApi
 */
typedef struct SharkSslMldsaCompositeVerifyCtx
{
   union
   {
      #if SHARKSSL_USE_SHA_256
      SharkSslSha256Ctx sha256;
      #endif
      #if SHARKSSL_USE_SHA_512
      SharkSslSha512Ctx sha512;
      #endif
      #if SHARKSSL_HAS_MLDSA_ED448_CERT
      SharkSslKeccak shake256;
      #endif
   } hash;
   const U8 *publicKey;
   size_t publicKeyLen;
   U16 headerLen;
   U8 profileId;
   /* Prefix, longest label, one context length byte, context and pre-hash. */
   U8 combined[32 + 37 + 1 + SHARKSSL_MLDSA_CONTEXT_MAX_LEN + SHARKSSL_SHA512_HASH_LEN];
} SharkSslMldsaCompositeVerifyCtx;

/**
 * Start verifying a composite signature over the original message.
 * \ingroup RayCryptoApi
 * \param[out] ctx Caller-owned state. A new start discards any previous operation.
 * \param algorithm Profile bound to the trusted public key.
 * \param publicKey Raw composite public key per RFC 10073 section 4.1.
 * Keep these bytes valid and unchanged until finish.
 * \param publicKeyLen Exact key length in bytes.
 * \param context Application context bytes, copied during start. May be NULL for an empty context.
 * \param contextLen Context length in bytes, from 0 through 255.
 * \return 0 when ready for message bytes, or a negative value on failure.
 * \see \ref shark_pqc_composite
 */
SHARKSSL_API int sharkssl_mldsa_composite_verify_start(SharkSslMldsaCompositeVerifyCtx *ctx,
   SharkSslMldsaCompositeAlgorithm algorithm, const U8 *publicKey, size_t publicKeyLen,
   const U8 *context, size_t contextLen);

/**
 * Append a chunk of the original message in order.
 * \ingroup RayCryptoApi
 * \param[in,out] ctx Active verification state.
 * \param message Chunk bytes. May be NULL for an empty chunk.
 * \param messageLen Number of bytes in this chunk.
 * \return 0 on success. A negative result invalidates the operation.
 */
SHARKSSL_API int sharkssl_mldsa_composite_verify_update(SharkSslMldsaCompositeVerifyCtx *ctx,
   const U8 *message, size_t messageLen);

/**
 * Check both signature components and consume the verification state.
 * \ingroup RayCryptoApi
 * \param[in,out] ctx Active state after the last chunk. Restart before reusing it, even on failure.
 * \param signature Raw composite signature per RFC 10073 section 4.3.
 * \param signatureLen Exact signature length in bytes.
 * \return 0 only if both components verify. All failures return a negative value.
 */
SHARKSSL_API int sharkssl_mldsa_composite_verify_finish(SharkSslMldsaCompositeVerifyCtx *ctx,
   const U8 *signature, size_t signatureLen);

/**
 * Verify an RFC 10073 composite signature in one call.
 * \ingroup RayCryptoApi
 * \param algorithm Profile bound to the trusted public key. Key length alone is ambiguous.
 * \param publicKey Raw composite public key per RFC 10073 section 4.1.
 * \param publicKeyLen Exact key length in bytes.
 * \param signature Raw composite signature per RFC 10073 section 4.3.
 * \param signatureLen Exact signature length in bytes.
 * \param message Original message bytes. May be NULL for an empty message.
 * \param messageLen Message length in bytes.
 * \param context Application context. May be NULL for an empty context.
 * \param contextLen Context length in bytes, from 0 through 255.
 * \return 0 only if both components verify. Invalid inputs, disabled profiles,
 * invalid signatures and operational errors return a negative value.
 * \see \ref shark_pqc_composite
 */
SHARKSSL_API int sharkssl_mldsa_composite_verify(SharkSslMldsaCompositeAlgorithm algorithm,
   const U8 *publicKey, size_t publicKeyLen, const U8 *signature, size_t signatureLen,
   const U8 *message, size_t messageLen, const U8 *context, size_t contextLen);

#if SHARKSSL_ENABLE_MLDSA_SIGN
/**
 * Signing and verification use the same RFC 10073 message pre-hash.
 * The state never retains a private key.
 * \ingroup RayCryptoApi
 */
typedef SharkSslMldsaCompositeVerifyCtx SharkSslMldsaCompositeSignCtx;

/**
 * Maximum output size for a composite signature.
 * \ingroup RayCryptoApi
 * \param algorithm Profile bound to the key pair.
 * \return Required buffer capacity in bytes, or zero when signing is unavailable.
 * ECDSA signatures have variable DER lengths. Use the actual length returned by the signer.
 */
SHARKSSL_API size_t sharkssl_mldsa_composite_signature_max_len(SharkSslMldsaCompositeAlgorithm algorithm);

#if (SHARKSSL_HAS_MLDSA_ECDSA_KEYGEN || SHARKSSL_HAS_MLDSA_EDDSA_KEYGEN)
/**
 * Get the exact serialized key lengths for RFC 10073 key generation.
 * \ingroup RayCryptoApi
 * \param algorithm Enabled ML-DSA profile with ECDSA, Ed25519 or Ed448.
 * \param[out] publicKeyLen Receives the public key length in bytes.
 * \param[out] privateKeyLen Receives the private key length in bytes.
 * \return Zero on success or SHARKSSL_MLDSA_INVALID for an unsupported profile
 * or missing or identical output pointers. On failure both outputs are unchanged.
 * \see sharkssl_mldsa_composite_keygen
 */
SHARKSSL_API int sharkssl_mldsa_composite_key_sizes(SharkSslMldsaCompositeAlgorithm algorithm,
                                                    size_t *publicKeyLen, size_t *privateKeyLen);

/**
 * Generate a fresh RFC 10073 composite key pair. Initialize the
 * native RNG first. Use \ref sharkssl_mldsa_composite_key_sizes for both
 * lengths. The two output regions must be disjoint. Keep the keys bound
 * to this profile and never reuse a component separately.
 * \ingroup RayCryptoApi
 * \param algorithm Enabled ML-DSA profile with ECDSA, Ed25519 or Ed448.
 * \param[out] publicKey Caller-owned buffer for the ML-DSA public key followed
 * by the uncompressed ECDSA point or the encoded EdDSA public key.
 * \param publicKeyCapacity Available public key buffer size in bytes.
 * \param[out] privateKey Caller-owned buffer for the 32-byte ML-DSA seed followed
 * by a DER ECPrivateKey or a raw EdDSA seed (32 bytes for Ed25519, 57 for Ed448).
 * Clear these bytes with sharkssl_clear when no longer needed.
 * \param privateKeyCapacity Available private key buffer size in bytes.
 * \return Zero on success, SHARKSSL_MLDSA_RNG_FAILURE on RNG failure,
 * SHARKSSL_MLDSA_NO_MEMORY on ML-DSA or EdDSA workspace allocation failure,
 * or SHARKSSL_MLDSA_INVALID for invalid inputs or other generation errors.
 * Both buffers remain unchanged on failure.
 * \see \ref shark_pqc_composite_keygen
 */
SHARKSSL_API int sharkssl_mldsa_composite_keygen(SharkSslMldsaCompositeAlgorithm algorithm,
   U8 *publicKey, size_t publicKeyCapacity, U8 *privateKey, size_t privateKeyCapacity);
#endif

/**
 * Start signing an original message. Initialize the native RNG before signing.
 * \ingroup RayCryptoApi
 * \param[out] ctx Caller-owned state. A new start discards any previous operation.
 * \param algorithm Profile bound to the key pair.
 * \param publicKey Serialized composite public key. Keep it unchanged through finish.
 * \param publicKeyLen Exact public key length in bytes.
 * \param context Application context copied during start. May be NULL for an empty context.
 * \param contextLen Context length in bytes, from 0 through 255.
 * \return Zero on success, a negative value on failure.
 * \see \ref shark_pqc_composite_sign
 */
SHARKSSL_API int sharkssl_mldsa_composite_sign_start(SharkSslMldsaCompositeSignCtx *ctx,
   SharkSslMldsaCompositeAlgorithm algorithm, const U8 *publicKey, size_t publicKeyLen,
   const U8 *context, size_t contextLen);

/**
 * Append an original message chunk for signing.
 * \ingroup RayCryptoApi
 * \param[in,out] ctx Active signing state.
 * \param message Chunk bytes in order. May be NULL for an empty chunk.
 * \param messageLen Number of bytes in the chunk.
 * \return Zero on success. A negative result invalidates the operation.
 */
SHARKSSL_API int sharkssl_mldsa_composite_sign_update(SharkSslMldsaCompositeSignCtx *ctx,
   const U8 *message, size_t messageLen);

/**
 * Sign the accumulated message and consume the signing state, including on failure.
 * \ingroup RayCryptoApi
 * \param[in,out] ctx Active signing state. Restart before reusing it.
 * \param[out] signature Separate output buffer for the serialized signature.
 * \param signatureCapacity Capacity from \ref sharkssl_mldsa_composite_signature_max_len or larger.
 * \param[out] signatureLen Actual number of bytes written, zero on failure.
 * \param privateKey Serialized private key per RFC 10073 section 4.2, matching the public key.
 * \param privateKeyLen Exact private key length in bytes.
 * \return Zero on success, a negative value on failure. No partial signature is returned.
 */
SHARKSSL_API int sharkssl_mldsa_composite_sign_finish(SharkSslMldsaCompositeSignCtx *ctx,
   U8 *signature, size_t signatureCapacity, size_t *signatureLen,
   const U8 *privateKey, size_t privateKeyLen);

/**
 * Produce a hedged ML-DSA composite signature over the original message.
 * \ingroup RayCryptoApi
 * Initialize the native RNG before signing. Use separate input and output buffers.
 * \param algorithm Profile bound to the key pair.
 * \param[out] signature Output buffer for the serialized signature per RFC 10073 section 4.3.
 * \param signatureCapacity Capacity from \ref sharkssl_mldsa_composite_signature_max_len or larger.
 * \param[out] signatureLen Actual number of bytes written, zero on failure.
 * \param privateKey A 32-byte ML-DSA seed followed by the traditional private key per RFC 10073 section 4.2.
 * \param privateKeyLen Exact private key length in bytes.
 * \param publicKey Corresponding serialized public key per RFC 10073 section 4.1.
 * \param publicKeyLen Exact public key length in bytes.
 * \param message Original message bytes. May be NULL for an empty message.
 * \param messageLen Message length in bytes.
 * \param context Application context. May be NULL for an empty context.
 * \param contextLen Context length in bytes, from 0 through 255.
 * \return Zero after both components have been signed and verified, a negative value on failure.
 * \see \ref shark_pqc_composite_sign
 */
SHARKSSL_API int sharkssl_mldsa_composite_sign(SharkSslMldsaCompositeAlgorithm algorithm,
   U8 *signature, size_t signatureCapacity, size_t *signatureLen,
   const U8 *privateKey, size_t privateKeyLen, const U8 *publicKey, size_t publicKeyLen,
   const U8 *message, size_t messageLen, const U8 *context, size_t contextLen);
#endif  /* SHARKSSL_ENABLE_MLDSA_SIGN */
#endif  /* SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT */

/**
 * Start ML-DSA-65 verification with a 1952-byte public key.
 * \ingroup RayCryptoApi
 * \copydetails sharkssl_mldsa_verify_start
 */
SHARKSSL_API int sharkssl_mldsa65_verify_start(SharkSslMldsa65VerifyCtx *ctx, const U8 *publicKey, size_t publicKeyLen,
                                               const U8 *context, size_t contextLen);
/**
 * Append message bytes to an active ML-DSA-65 verification.
 * \ingroup RayCryptoApi
 * \copydetails sharkssl_mldsa_verify_update
 */
SHARKSSL_API int sharkssl_mldsa65_verify_update(SharkSslMldsa65VerifyCtx *ctx, const U8 *message, size_t messageLen);
/**
 * Check a 3309-byte ML-DSA-65 signature after the final message chunk.
 * \ingroup RayCryptoApi
 * \copydetails sharkssl_mldsa_verify_finish
 */
SHARKSSL_API int sharkssl_mldsa65_verify_finish(SharkSslMldsa65VerifyCtx *ctx, const U8 *signature, size_t signatureLen);

/**
 * Verify a pure ML-DSA-65 signature as defined by FIPS 204.
 * \ingroup RayCryptoApi
 * Requires SHARKSSL_USE_MLDSA. Pass the original message, not a prehash.
 * The context must match the signer's context. All input buffers are borrowed
 * for this synchronous call and are not modified. The function allocates and
 * releases its workspace internally; it does not retain any input pointer.
 * See \ref SharkSslPqc for build requirements and the distinction between
 * signature verification and post-quantum TLS key agreement.
 * \param publicKey Required raw ML-DSA-65 public key, not DER.
 * \param publicKeyLen Exactly SHARKSSL_MLDSA65_PUBLIC_KEY_LEN (1952) bytes.
 * \param signature Required raw signature, not DER.
 * \param signatureLen Exactly SHARKSSL_MLDSA65_SIGNATURE_LEN (3309) bytes.
 * \param message Message bytes; NULL is allowed when messageLen is 0.
 * \param messageLen Message length in bytes. Zero is allowed.
 * \param context Context bytes; NULL is allowed when contextLen is 0.
 * \param contextLen Context length in bytes, from 0 through
 * SHARKSSL_MLDSA_CONTEXT_MAX_LEN (255).
 * \return 0 for a valid signature, SHARKSSL_MLDSA_INVALID for invalid
 * input or signature, or SHARKSSL_MLDSA_NO_MEMORY on allocation failure.
 */
SHARKSSL_API int sharkssl_mldsa65_verify(const U8 *publicKey, size_t publicKeyLen, const U8 *signature,
                                         size_t signatureLen, const U8 *message, size_t messageLen,
                                         const U8 *context, size_t contextLen);
#endif

/* SharkSslCrypto.c */
#if SHARKSSL_PSA_CONSUMER
/**
 * \ingroup SharkSslPsaConsumerApi
 * Initialize the PSA Crypto provider after you configure any hardware or
 * storage it needs. The provider manages entropy.
 * \return Zero on success or -1 if initialization fails.
 */
SHARKSSL_API int sharkssl_entropy(void);
#endif
#if (!SHARKSSL_PSA_CONSUMER) || defined(__DOXYGEN__)
/**
 * Seed or reseed the native random-number generator.
 * \ingroup RayCryptoApi
 *
 * Available when SHARKSSL_PSA_CONSUMER is 0. A PSA consumer instead uses
 * sharkssl_entropy() to initialize its provider, which manages entropy.
 *
 * Before you request random bytes or start threads that use SharkSSL,
 * supply the entire seed in one call. The native deterministic random bit
 * generator (DRBG) needs at least 48 bytes of entropy for its first seed
 * and at least 32 fresh bytes for each reseed. The function does not
 * collect entropy. Use a suitable platform entropy source because the
 * buffer length alone says nothing about entropy quality.
 *
 * With SHARKSSL_RNG_MULTITHREADED=1, the global RNG mutex serializes later
 * reseeds and requests for random bytes. Otherwise, your application must
 * serialize all access to the global RNG.
 *
 * \param entropy A readable buffer of len bytes. The function borrows the
 * buffer for this call and neither keeps nor erases it. After the call,
 * clear any temporary seed buffer with sharkssl_clear().
 * \param len Buffer length in bytes. Supply 48 through 65535 for the first
 * seed or 32 through 65535 for a reseed. There is no default.
 * \return 0 on success or -1 if the buffer is NULL or too short. Invalid
 * input leaves the DRBG state unchanged.
 */
SHARKSSL_API int sharkssl_entropyEx(const U8 *entropy, U16 len);
#endif


SHARKSSL_API int sharkssl_rng(U8*, U16);
SHARKSSL_API int sharkssl_kmemcmp(const void *a, const void *b, U32 n);


#if SHARKSSL_USE_MD5
/**
 * Initialize
 * \ingroup RayCryptoMD5
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslMd5Ctx).
 */
SHARKSSL_API void  SharkSslMd5Ctx_constructor(SharkSslMd5Ctx *ctx);

/**
 * append
 * \ingroup RayCryptoMD5
 */
SHARKSSL_API void  SharkSslMd5Ctx_append(SharkSslMd5Ctx *ctx, const U8 *data, U32 len);

/**
 * finish
 * \ingroup RayCryptoMD5
 */
SHARKSSL_API void  SharkSslMd5Ctx_finish(SharkSslMd5Ctx *ctx, U8 digest[SHARKSSL_MD5_HASH_LEN]);

/**
 * md5
 * \ingroup RayCryptoMD5
 */
SHARKSSL_API int   sharkssl_md5(const U8*, U32, U8*);
#endif

#if SHARKSSL_USE_SHA1
/**
 * Initialize
 * \ingroup RayCryptoSHA1
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslSha1Ctx).
 */
SHARKSSL_API int SharkSslSha1Ctx_constructor(SharkSslSha1Ctx *ctx);

/**
 * append
 * \ingroup RayCryptoSHA1
 */
SHARKSSL_API int SharkSslSha1Ctx_append(SharkSslSha1Ctx *ctx, const U8 *data, U32 len);

/**
 * finish
 * \ingroup RayCryptoSHA1
 */
SHARKSSL_API int SharkSslSha1Ctx_finish(SharkSslSha1Ctx *ctx, U8 digest[SHARKSSL_SHA1_HASH_LEN]);
#if SHARKSSL_PSA_CONSUMER
SHARKSSL_API int SharkSslSha1Ctx_clone(const SharkSslSha1Ctx *source, SharkSslSha1Ctx *target);
SHARKSSL_API int SharkSslSha1Ctx_abort(SharkSslSha1Ctx *ctx);
#endif

/**
 * sha1
 * \ingroup RayCryptoSHA1
 */
SHARKSSL_API int   sharkssl_sha1(const U8*, U32, U8*);
#endif

#if (SHARKSSL_USE_SHA_224 && SHARKSSL_PSA_CONSUMER)
SHARKSSL_API int SharkSslSha224Ctx_constructor(SharkSslSha224Ctx *ctx);
SHARKSSL_API int SharkSslSha224Ctx_append(SharkSslSha224Ctx *ctx, const U8 *data, U32 len);
SHARKSSL_API int SharkSslSha224Ctx_finish(SharkSslSha224Ctx *ctx, U8 digest[SHARKSSL_SHA224_HASH_LEN]);
SHARKSSL_API int SharkSslSha224Ctx_clone(const SharkSslSha224Ctx *source, SharkSslSha224Ctx *target);
SHARKSSL_API int SharkSslSha224Ctx_abort(SharkSslSha224Ctx *ctx);
SHARKSSL_API int sharkssl_sha224(const U8 *data, U32 len, U8 *digest);
#endif

#if SHARKSSL_USE_SHA_256
/**
 * Initialize
 * \ingroup RayCryptoSHA256
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslSha256Ctx).
 */
SHARKSSL_API int SharkSslSha256Ctx_constructor(SharkSslSha256Ctx *ctx);

/**
 * append
 * \ingroup RayCryptoSHA256
 */
SHARKSSL_API int SharkSslSha256Ctx_append(SharkSslSha256Ctx*, const U8 *data, U32 len);

/**
 * finish
 * \ingroup RayCryptoSHA256
 */
SHARKSSL_API int SharkSslSha256Ctx_finish(SharkSslSha256Ctx*, U8 digest[SHARKSSL_SHA256_HASH_LEN]);
#if SHARKSSL_PSA_CONSUMER
SHARKSSL_API int SharkSslSha256Ctx_clone(const SharkSslSha256Ctx *source, SharkSslSha256Ctx *target);
SHARKSSL_API int SharkSslSha256Ctx_abort(SharkSslSha256Ctx *ctx);
#endif

/**
 * sha256
 * \ingroup RayCryptoSHA256
 */
SHARKSSL_API int   sharkssl_sha256(const U8*, U32, U8*);
#endif

#if SHARKSSL_USE_SHA_384
/**
 * Initialize
 * \ingroup RayCryptoSHA384
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslSha384Ctx).
 */
SHARKSSL_API int SharkSslSha384Ctx_constructor(SharkSslSha384Ctx *ctx);
#endif

#if (SHARKSSL_USE_SHA_384 || SHARKSSL_USE_SHA_512)

/**
 * append
 * \ingroup RayCryptoSHA384
 */
SHARKSSL_API int SharkSslSha384Ctx_append(SharkSslSha384Ctx*, const U8 *data, U32 len);

/**
 * finish
 * \ingroup RayCryptoSHA384
 */
SHARKSSL_API int SharkSslSha384Ctx_finish(SharkSslSha384Ctx*, U8 digest[SHARKSSL_SHA384_HASH_LEN]);
#if SHARKSSL_PSA_CONSUMER
SHARKSSL_API int SharkSslSha384Ctx_clone(const SharkSslSha384Ctx *source, SharkSslSha384Ctx *target);
SHARKSSL_API int SharkSslSha384Ctx_abort(SharkSslSha384Ctx *ctx);
#endif
#endif

#if SHARKSSL_USE_SHA_384

/**
 * sha384
 * \ingroup RayCryptoSHA384
 */
SHARKSSL_API int   sharkssl_sha384(const U8*, U32, U8*);
#endif

#if SHARKSSL_USE_SHA_512
/**
 * Initialize
 * \ingroup RayCryptoSHA512
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslSha512Ctx).
 */
SHARKSSL_API int SharkSslSha512Ctx_constructor(SharkSslSha512Ctx *ctx);

/**
 * append
 * \ingroup RayCryptoSHA512
 */
SHARKSSL_API int SharkSslSha512Ctx_append(SharkSslSha512Ctx *ctx, const U8 *data, U32 len);

/**
 * finish
 * \ingroup RayCryptoSHA512
 */
SHARKSSL_API int SharkSslSha512Ctx_finish(SharkSslSha512Ctx *ctx, U8 digest[SHARKSSL_SHA512_HASH_LEN]);
#if SHARKSSL_PSA_CONSUMER
SHARKSSL_API int SharkSslSha512Ctx_clone(const SharkSslSha512Ctx *source, SharkSslSha512Ctx *target);
SHARKSSL_API int SharkSslSha512Ctx_abort(SharkSslSha512Ctx *ctx);
#endif

/**
 * sha512
 * \ingroup RayCryptoSHA512
 */
SHARKSSL_API int   sharkssl_sha512(const U8*, U32, U8*);
#endif

#if (SHARKSSL_USE_SHA_512 || SHARKSSL_USE_SHA_384 || SHARKSSL_USE_SHA_256 || SHARKSSL_USE_SHA1 || SHARKSSL_USE_MD5)
/**
 * Initialize
 * \ingroup RayCryptoHMAC
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslHMACCtx).
 * \param hashID the hash function to be used, can be one of:
 *  SHARKSSL_HASHID_MD5, SHARKSSL_HASHID_SHA1, SHARKSSL_HASHID_SHA256, SHARKSSL_HASHID_SHA384, SHARKSSL_HASHID_SHA512
 * \param key pointer to the cryptographic key
 * \param keyLen 'key' length
 */
SHARKSSL_API int SharkSslHMACCtx_constructor(SharkSslHMACCtx *ctx, U8 hashID, const U8 *key, U16 keyLen);

#if SHARKSSL_PSA_CONSUMER
/**
 * Initialize an HMAC context using a caller-owned PSA key.
 * The key must permit signing with the HMAC algorithm for hashID. Keep the
 * key valid until finish or destructor closes the operation.
 */
SHARKSSL_API int SharkSslHMACCtx_constructorPSA(SharkSslHMACCtx *o, psa_key_id_t key, U8 hashID);

/**
 * Begin multipart HMAC verification with a caller-owned PSA key.
 * The key must permit PSA_KEY_USAGE_VERIFY_MESSAGE for the selected HMAC.
 * Keep it valid until verifyFinish or destructor closes the operation.
 */
SHARKSSL_API int SharkSslHMACCtx_verifySetupPSA(SharkSslHMACCtx *ctx, psa_key_id_t key, U8 hashID);

/**
 * Verify a full-length HMAC in the provider and close the operation.
 * Returns 0 on a match, or -1 on verification or cleanup failure.
 */
SHARKSSL_API int SharkSslHMACCtx_verifyFinish(SharkSslHMACCtx *ctx, const U8 *mac, U16 macLen);
#endif

/**
 * append
 * \ingroup RayCryptoHMAC
 */
SHARKSSL_API int SharkSslHMACCtx_append(SharkSslHMACCtx*, const U8 *data, U32 len);

/**
 * finish
 * \ingroup RayCryptoHMAC
 */
SHARKSSL_API int SharkSslHMACCtx_finish(SharkSslHMACCtx*, U8 *HMAC);
SHARKSSL_API int SharkSslHMACCtx_destructor(SharkSslHMACCtx *ctx);

/**
 * HMAC
 * \ingroup RayCryptoHMAC
 *
 * \param hashID the hash function to be used, can be one of:
 *  SHARKSSL_HASHID_MD5, SHARKSSL_HASHID_SHA1, SHARKSSL_HASHID_SHA256, SHARKSSL_HASHID_SHA384, SHARKSSL_HASHID_SHA512
 * \param data pointer to the data to be hashed
 * \param len data length in bytes
 * \param key pointer to the cryptographic key
 * \param keyLen 'key' length
 * \param digest output HMAC
 */
SHARKSSL_API int sharkssl_HMAC(const U8 hashID, const U8 *data, U32 len, const U8 *key, U16 keyLen, U8 *digest);
#endif

void sharkssl_clear(void *data, U32 len);
U16 sharkssl_getHashLen(U8 hashID);
int sharkssl_hash(U8 *digest, U8 *data, U32 len, U8 hashID);


#if SHARKSSL_USE_POLY1305
/**
 * Initialize
 * \ingroup RayCryptoPOLY1305
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslPoly1305Ctx).
 * \param key 16-byte key + 16-byte nonce
 */
SHARKSSL_API void  SharkSslPoly1305Ctx_constructor(SharkSslPoly1305Ctx *ctx, const U8 key[32]);

#define SharkSslPoly1305Ctx_destructor(o) sharkssl_clear(o, sizeof(SharkSslPoly1305Ctx))

/**
 * append
 * \ingroup RayCryptoPOLY1305
 */
SHARKSSL_API void  SharkSslPoly1305Ctx_append(SharkSslPoly1305Ctx *ctx, const U8 *in, U32 len);

/**
 * finish
 * \ingroup RayCryptoPOLY1305
 */
SHARKSSL_API void  SharkSslPoly1305Ctx_finish(SharkSslPoly1305Ctx *ctx, U8 digest[SHARKSSL_POLY1305_HASH_LEN]);

/**
 * poly1305
 * \ingroup RayCryptoPOLY1305
 */
SHARKSSL_API int   sharkssl_poly1305(const U8 *data, U32 len, U8 *digest, const U8 key[32]);
#endif

#if SHARKSSL_USE_CHACHA20
#if ((!SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20) || defined(PSA_ALG_STREAM_CIPHER))
#if SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20
#define SHARKSSL_CHACHA_API_STATUS int
#else
#define SHARKSSL_CHACHA_API_STATUS void
#endif
/**
 * Initialize
 * \ingroup RayCryptoCHACHA20
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslChaChaCtx)
 * \param key 16- or 32-byte key; the PSA consumer profile requires 32 bytes
 * \param keyLen the key length in bytes (32 in the PSA consumer profile)
 */
SHARKSSL_API SHARKSSL_CHACHA_API_STATUS SharkSslChaChaCtx_constructor(SharkSslChaChaCtx *ctx,
                                                                      const U8 *key, U8 keyLen);

#if SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20
/**
 * Initialize with a caller-owned ChaCha20 key that permits PSA stream encryption.
 * Keep the key valid until the context is destroyed. The caller destroys it.
 */
SHARKSSL_API int SharkSslChaChaCtx_constructorPSA(SharkSslChaChaCtx *ctx, psa_key_id_t key);
SHARKSSL_API int SharkSslChaChaCtx_destructor(SharkSslChaChaCtx *ctx);
#else
#define SharkSslChaChaCtx_destructor(ctx) sharkssl_clear(ctx, sizeof(SharkSslChaChaCtx))
#endif

/**
 * Initialize
 * \ingroup RayCryptoCHACHA20
 *
 * \param ctx Initialized data of size sizeof(SharkSslChaChaCtx)
 * \param IV 12-byte initialization vector (per RFC 7905)
 */
SHARKSSL_API SHARKSSL_CHACHA_API_STATUS SharkSslChaChaCtx_setIV(SharkSslChaChaCtx *ctx, const U8 IV[12]);

/**
 * Encrypt or decrypt
 * \ingroup RayCryptoCHACHA20
 */
SHARKSSL_API SHARKSSL_CHACHA_API_STATUS SharkSslChaChaCtx_crypt(
   SharkSslChaChaCtx *ctx, const U8 *input, U8 *output, U32 len);
#undef SHARKSSL_CHACHA_API_STATUS
#endif
#if SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20
SHARKSSL_API int sharkssl_chacha20poly1305_encrypt(const U8 key[32], const U8 nonce[12],
                                                   const U8 *aad, const U8 *input, U8 *output, U8 tag[16], U32 len, U16 aadLen);
SHARKSSL_API int sharkssl_chacha20poly1305_decrypt(const U8 key[32], const U8 nonce[12],
                                                   const U8 *aad, const U8 *input, const U8 tag[16], U8 *output, U32 len, U16 aadLen);

/** Encrypt with a caller-owned PSA ChaCha20-Poly1305 key. Use a unique nonce for each message. */
SHARKSSL_API int sharkssl_chacha20poly1305_encryptPSA(psa_key_id_t key, const U8 nonce[12],
                                                      const U8 *aad, const U8 *input, U8 *output, U8 tag[16], U32 len, U16 aadLen);
/** Decrypt and authenticate with a caller-owned PSA ChaCha20-Poly1305 key. */
SHARKSSL_API int sharkssl_chacha20poly1305_decryptPSA(psa_key_id_t key, const U8 nonce[12],
                                                      const U8 *aad, const U8 *input, const U8 tag[16], U8 *output, U32 len, U16 aadLen);
#endif
#endif


#if (SHARKSSL_USE_AES_256 || SHARKSSL_USE_AES_192 || SHARKSSL_USE_AES_128)
#if SHARKSSL_PSA_CONSUMER_STANDALONE_AES
#define SHARKSSL_AES_API_STATUS int
#else
#define SHARKSSL_AES_API_STATUS void
#endif
/**
 * Initialize
 * \ingroup RayCryptoAES
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslAesCtx)
 * \param type encrypt/decrypt
 * \param key the encryption/decryption key
 * \param keyLen 'key' length
 */
SHARKSSL_API SHARKSSL_AES_API_STATUS SharkSslAesCtx_constructor(SharkSslAesCtx *ctx,
                                                                SharkSslAesCtx_Type type,
                                                                const U8 *key, U8 keyLen);
#if SHARKSSL_PSA_CONSUMER_STANDALONE_AES
/**
 * Initialize with a borrowed PSA AES key of an enabled size.
 * The caller keeps the key valid for the lifetime of the context and destroys
 * it when finished. The provider enforces the key policy on each operation.
 * SharkSslAesCtx_ctr_mode uses AES-ECB encryption for its counter blocks.
 * Returns 0 on success or -1 if the key cannot be used to initialize the context.
 */
SHARKSSL_API int SharkSslAesCtx_constructorPSA(SharkSslAesCtx *ctx, psa_key_id_t key);
#endif
#define SharkSslAesCtx_destructor(ctx) sharkssl_clear(ctx, sizeof(SharkSslAesCtx))

#if (!SHARKSSL_DISABLE_AES_ECB_DECRYPT)
/**
 * Decrypt
 * \ingroup RayCryptoAES
 */
SHARKSSL_API SHARKSSL_AES_API_STATUS SharkSslAesCtx_decrypt(SharkSslAesCtx *ctx, const U8 input[16], U8 output[16]);
#endif

/**
 * Encrypt
 * \ingroup RayCryptoAES
 */
SHARKSSL_API SHARKSSL_AES_API_STATUS SharkSslAesCtx_encrypt(SharkSslAesCtx *ctx, U8 input[16], U8 output[16]);

#if (SHARKSSL_ENABLE_AES_CMAC && (!SHARKSSL_PSA_CONSUMER)) || defined(__DOXYGEN__)
/**
 * \ingroup RayCryptoAES
 * Start a message with a native AES key. The context stores the expanded key.
 * \param[out] o Caller-owned context to initialize. A failed call clears it
 *               when the pointer is non-NULL.
 * \param[in] key Key bytes. The caller may release the key after this call.
 * \param[in] keyLen Key length in bytes. Use 16, 24 or 32 for an AES key size
 *                   enabled in this build.
 * \return 0 on success or -1 for a NULL context, NULL key or unsupported length.
 */
SHARKSSL_API int SharkSslAesCmacCtx_constructor(SharkSslAesCmacCtx *o, const U8 *key, U8 keyLen);

/**
 * \ingroup RayCryptoAES
 * Append the next part of the message. Call this function for each chunk,
 * in message order.
 * \param[in,out] o Initialized CMAC context.
 * \param[in] data Message bytes. May be NULL when len is zero.
 * \param[in] len Number of bytes to append. Zero leaves the context unchanged.
 */
SHARKSSL_API void SharkSslAesCmacCtx_append(SharkSslAesCmacCtx *o, const U8 *data, size_t len);

/**
 * \ingroup RayCryptoAES
 * Write the tag for all bytes appended so far. To authenticate an empty
 * message, call this function immediately after initialization.
 * \param[in] o Initialized CMAC context. It retains the message state.
 * \param[out] mac Caller-owned output buffer of at least 16 bytes, separate
 *                 from the context. Receives the full authentication tag.
 */
SHARKSSL_API void SharkSslAesCmacCtx_finish(SharkSslAesCmacCtx *o, U8 mac[SHARKSSL_AES_BLOCK_LEN]);

/**
 * \ingroup RayCryptoAES
 * Clear the key schedule and buffered message data.
 * \param[in,out] o Caller-owned CMAC context to clear.
 */
#define SharkSslAesCmacCtx_destructor(o) sharkssl_clear((o), sizeof(SharkSslAesCmacCtx))
#endif

#if SHARKSSL_ENABLE_AES_CBC
/**
 * Encrypt
 * \ingroup RayCryptoAES
 */
SHARKSSL_API SHARKSSL_AES_API_STATUS SharkSslAesCtx_cbc_encrypt(SharkSslAesCtx *ctx, U8 vect[16],
                                                                const U8 *input, U8 *output, U32 len);

/**
 * Decrypt
 * \ingroup RayCryptoAES
 */
SHARKSSL_API SHARKSSL_AES_API_STATUS SharkSslAesCtx_cbc_decrypt(SharkSslAesCtx *ctx, U8 vect[16],
                                                                const U8 *input, U8 *output, U32 len);
#if (SHARKSSL_PSA_CONSUMER_STANDALONE_AES && defined(PSA_ALG_CBC_PKCS7))
/**
 * CBC with PKCS#7 padding. On failure, output is cleared and outputLen is zero.
 */
SHARKSSL_API int SharkSslAesCtx_cbc_pkcs7_encrypt(SharkSslAesCtx *ctx, const U8 iv[16],
                                                  const U8 *input, U8 *output, U32 *outputLen, U32 len, U32 outputCapacity);
SHARKSSL_API int SharkSslAesCtx_cbc_pkcs7_decrypt(SharkSslAesCtx *ctx, const U8 iv[16],
                                                  const U8 *input, U8 *output, U32 *outputLen, U32 len, U32 outputCapacity);
#endif
#endif
#if SHARKSSL_ENABLE_AES_CTR_MODE

/**
    \ingroup RayCryptoAES
*/
SHARKSSL_API SHARKSSL_AES_API_STATUS SharkSslAesCtx_ctr_mode(SharkSslAesCtx *ctx, U8 ctr[16],
                                                             const U8 *input, U8 *output, U32 len);
#endif
#if SHARKSSL_ENABLE_AES_GCM
/**
 * Initialize
 * \ingroup RayCryptoAesGcm
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslAesGcmCtx).
 * \param key the encryption/decryption key
 * \param keyLen 'key' length
 */
SHARKSSL_API SHARKSSL_AES_API_STATUS SharkSslAesGcmCtx_constructor(SharkSslAesGcmCtx *ctx,
                                                                   const U8 *key, U8 keyLen);

#if SHARKSSL_PSA_CONSUMER_STANDALONE_AES
/** Initialize AES-GCM with a borrowed PSA key. See SharkSslAesCtx_constructorPSA. */
SHARKSSL_API int SharkSslAesGcmCtx_constructorPSA(SharkSslAesGcmCtx *ctx, psa_key_id_t key);
#endif
#define SharkSslAesGcmCtx_destructor(ctx) sharkssl_clear(ctx, sizeof(SharkSslAesGcmCtx))

/**
 * Encrypt and authenticate one complete message.
 * \ingroup RayCryptoAesGcm
 * \param ctx initialized context, retained for reuse with distinct nonces.
 * \param vect required 12-byte nonce. Never reuse a nonce with the same key.
 * \param tagout required 16-byte output tag; overwritten, not accumulated.
 * \param auth optional additional authenticated data (AAD). These bytes
 * are authenticated but not encrypted; NULL requires authlen=0.
 * \param authlen AAD length in bytes.
 * \param input plaintext bytes, borrowed for this call.
 * \param output writable ciphertext buffer of at least len bytes.
 * Exact in-place operation is supported.
 * \param len plaintext length in bytes. Keep it below 2^29 when using
 * the common native implementation, whose GCM bit-length field is 32 bits.
 *
 * Each call starts a separate GCM message. To store a large object in
 * chunks, assign a distinct nonce to every chunk under this key and keep
 * each chunk's nonce, AAD, and tag for decryption. A previous tag is not
 * input to the next call. Authenticate chunk order/identity in the AAD
 * when the application must detect rearrangement or substitution.
 */
SHARKSSL_API int   SharkSslAesGcmCtx_encrypt(SharkSslAesGcmCtx *ctx,
                                             const U8 vect[12], U8 tagout[16],
                                             const U8 *auth, U16 authlen,
                                             const U8 *input, U8 *output, U32 len);


/**
 * Decrypt and authenticate one complete message.
 * \ingroup RayCryptoAesGcm
 * \param ctx context initialized by SharkSslAesGcmCtx_constructor.
 * \param vect the same IV as used in SharkSslAesGcmCtx_encrypt.
 * \param tagin required 16-byte expected tag from the matching encryption
 * call. The native and PSA implementations read it without modification.
 * \param auth the same auth as used in SharkSslAesGcmCtx_encrypt or
 * NULL if not used.
 * \param authlen the length of the 'auth' parameter.
 * \param input the data to be decrypted.
 * \param output the decrypted plaintext. This buffer may be the same as input.
 * On authentication failure, its contents are invalid and may be modified.
 * Discard them; in-place decryption may also destroy the ciphertext.
 * \param len ciphertext length in bytes. Keep it below 2^29 with the
 * common native implementation, matching the encryption restriction.
 * \return 0 when the tag matches, nonzero otherwise. Do not access output
 * until this function returns.
 */
SHARKSSL_API int   SharkSslAesGcmCtx_decrypt(SharkSslAesGcmCtx *ctx,
                                             const U8 vect[12], U8 tagin[16],
                                             const U8 *auth, U16 authlen,
                                             U8 *input, U8 *output, U32 len);
#endif
#if SHARKSSL_ENABLE_AES_CCM
/**
 * Initialize
 * \ingroup RayCryptoAesCcm
 *
 * \param ctx Uninitialized data of size sizeof(SharkSslAesCcmCtx).
 * \param key the encryption/decryption key
 * \param keyLen 'key' length
 * \param tagLen length of the tag (8 or 16 bytes)
 */
SHARKSSL_API SHARKSSL_AES_API_STATUS SharkSslAesCcmCtx_constructor(SharkSslAesCcmCtx *ctx,
                                                                   const U8 *key, U8 keyLen, U8 tagLen);

#if SHARKSSL_PSA_CONSUMER_STANDALONE_AES
/**
 * Initialize AES-CCM with a borrowed PSA key and an 8- or 16-byte tag.
 * See SharkSslAesCtx_constructorPSA for key ownership and policy.
 */
SHARKSSL_API int SharkSslAesCcmCtx_constructorPSA(SharkSslAesCcmCtx *ctx, psa_key_id_t key, U8 tagLen);
#endif
#define SharkSslAesCcmCtx_destructor(ctx) sharkssl_clear(ctx, sizeof(SharkSslAesCcmCtx))

/**
 * Encrypt
 * \ingroup RayCryptoAesCcm
 */
SHARKSSL_API int   SharkSslAesCcmCtx_encrypt(SharkSslAesCcmCtx *ctx,
                                             const U8 vect[12], U8 *tagout,
                                             const U8 *auth, U16 authlen,
                                             const U8 *input, U8 *output, U32 len);


/**
 * Decrypt
 * \ingroup RayCryptoAesCcm
 */
SHARKSSL_API int   SharkSslAesCcmCtx_decrypt(SharkSslAesCcmCtx *ctx,
                                             const U8 vect[12], U8 *tagin,
                                             const U8 *auth, U16 authlen,
                                             const U8 *input, U8 *output, U32 len);
#endif
#undef SHARKSSL_AES_API_STATUS
#endif

#ifdef __cplusplus
}
#endif


#endif /* _SharkSslCrypto_h */
