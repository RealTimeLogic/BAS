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
 *   $Id: SharkSSL_cfg.h 7280 2026-12-30 21:45:56Z wini $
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

/**
 * Do not directly edit the options in this file. Instead, add your
 * custom options in SharkSSL_opts.h
 */

#ifndef _SharkSsl_cfg_h
#define _SharkSsl_cfg_h

/* The host integration supplies byte order through BaConfigEndian.h. */
#ifndef _BaConfigEndian_h
#include "SharkSslConfigEndian.h"
#else
#include "SharkSSL_opts.h"
#endif

/** \cond INTERNAL_CFG_INPUTS */
/**
 * Remember explicit settings from the build or SharkSSL_opts.h before
 * assigning the documented defaults. Only omitted options follow the
 * platform and profile defaults below SharkSslCfg.
 */
#ifdef SHARKSSL_ENABLE_HELLO_RETRY_REQUEST
#define SHARKSSL_CFG_SET_ENABLE_HELLO_RETRY_REQUEST      1
#endif
#ifdef SHARKSSL_ENABLE_SECURE_RENEGOTIATION
#define SHARKSSL_CFG_SET_ENABLE_SECURE_RENEGOTIATION     1
#endif
#ifdef SHARKSSL_MAX_HANDSHAKE_LENGTH
#define SHARKSSL_CFG_SET_MAX_HANDSHAKE_LENGTH            1
#endif
#ifdef SHARKSSL_ENABLE_AES_CMAC
#define SHARKSSL_CFG_SET_ENABLE_AES_CMAC                 1
#endif
#ifdef SHARKSSL_USE_MLDSA
#define SHARKSSL_CFG_SET_USE_MLDSA                       1
#endif
#ifdef SHARKSSL_OPTIMIZED_MLKEM_ASM
#define SHARKSSL_CFG_SET_OPTIMIZED_MLKEM_ASM             1
#endif
#ifdef SHARKSSL_OPTIMIZED_KECCAK_ASM
#define SHARKSSL_CFG_SET_OPTIMIZED_KECCAK_ASM            1
#endif
#ifdef SHARKSSL_ENABLE_CERT_KEYUSAGE
#define SHARKSSL_CFG_SET_ENABLE_CERT_KEYUSAGE            1
#endif
#ifdef SHARKSSL_CHECK_DATE
#define SHARKSSL_CFG_SET_CHECK_DATE                      1
#endif
#ifdef SHARKSSL_UNALIGNED_ACCESS
#define SHARKSSL_CFG_SET_UNALIGNED_ACCESS                1
#endif
#ifdef SHARKSSL_ECC_P256_COMB_SPLIT
#define SHARKSSL_CFG_SET_ECC_P256_COMB_SPLIT             1
#endif
#ifdef SHARKSSL_ECC_P256_FAST_VERIFY
#define SHARKSSL_CFG_SET_ECC_P256_FAST_VERIFY            1
#endif
#ifdef SHARKSSL_ECC_P384_FAST_VERIFY
#define SHARKSSL_CFG_SET_ECC_P384_FAST_VERIFY            1
#endif
#ifdef SHARKSSL_X25519_FIXED_BASE
#define SHARKSSL_CFG_SET_X25519_FIXED_BASE               1
#endif
#ifdef SHARKSSL_AES_CT_NEON
#define SHARKSSL_CFG_SET_AES_CT_NEON                     1
#endif
#ifdef SHARKSSL_ARM32_CHACHA_NEON
#define SHARKSSL_CFG_SET_ARM32_CHACHA_NEON               1
#endif
#ifdef SHARKSSL_ARM32_POLY1305_NEON
#define SHARKSSL_CFG_SET_ARM32_POLY1305_NEON             1
#endif
#ifdef SHARKSSL_ARM32_SHA512_NEON
#define SHARKSSL_CFG_SET_ARM32_SHA512_NEON               1
#endif
#ifdef SHARKSSL_ARM32_PQC_NEON
#define SHARKSSL_CFG_SET_ARM32_PQC_NEON                  1
#endif
#ifdef SHARKSSL_ARM32_X25519_NEON
#define SHARKSSL_CFG_SET_ARM32_X25519_NEON               1
#endif
/** \endcond */

/**
 * @addtogroup SharkSslCfg
 * @{
 */

/**
 * Select a native TLS 1.3 build with standalone ML-KEM key exchange and
 * ML-DSA certificate authentication. Each handshake uses certificate
 * authentication. The symmetric algorithms and hashes are configured
 * independently. Size the handshake buffers for the ML-DSA certificate
 * chain and signature.
 */
#ifndef SHARKSSL_PQC_ONLY
#define SHARKSSL_PQC_ONLY                                0
#endif

/**
 * TLS 1.3 stack
 * Disable by setting SHARKSSL_TLS_1_3=0
 */
#ifndef SHARKSSL_TLS_1_3
#define SHARKSSL_TLS_1_3                                 1
#endif

/**
 * TLS 1.2 stack
 * Disable by setting SHARKSSL_TLS_1_2=0
 */
#ifndef SHARKSSL_TLS_1_2
#define SHARKSSL_TLS_1_2                                 1
#endif

/**
 * Select 1 to enforce the compile-time feature set required by the general
 * RFC 9846 profile. This verifies configuration prerequisites only; it is not
 * a certification statement and does not replace protocol conformance tests.
 */
#ifndef SHARKSSL_RFC_9846_CONFORMANCE_PROFILE
#define SHARKSSL_RFC_9846_CONFORMANCE_PROFILE            0
#endif

/**
 * Select 1 to enable SERVER side TLS
 */
#ifndef SHARKSSL_SSL_SERVER_CODE
#define SHARKSSL_SSL_SERVER_CODE                         1
#endif

/**
 * Select 1 to enable CLIENT side TLS
 */
#ifndef SHARKSSL_SSL_CLIENT_CODE
#define SHARKSSL_SSL_CLIENT_CODE                         1
#endif

/**
 * Select 1 to enable client authentication from server
 */
#ifndef SHARKSSL_ENABLE_CLIENT_AUTH
#define SHARKSSL_ENABLE_CLIENT_AUTH                      1
#endif

/**
 * Set to 1 to enable experimental TLS 1.3 post-handshake authentication
 * (RFC 8446, sections 4.2.6 and 4.6.2). This requires #SHARKSSL_TLS_1_3 and
 * #SHARKSSL_ENABLE_CLIENT_AUTH. Send the encrypted application data from
 * SharkSslCon_encrypt() before you call SharkSslCon_decrypt() again.
 */
#ifndef SHARKSSL_ENABLE_POST_HANDSHAKE_AUTH
#define SHARKSSL_ENABLE_POST_HANDSHAKE_AUTH              0
#endif

/**
 * Maximum accepted body length of one incoming TLS handshake message.
 * The default is 16 KiB, or 24 KiB when ML-DSA certificate verification is
 * enabled. Override this value for a different chain size, e.g. 0x00008000UL
 * for 32 KiB. The limit applies to one complete handshake-message body, which
 * may span multiple TLS records. Values above 16 KiB widen three internal
 * buffer counters from U16 to U32 and require input-buffer expansion.
 * The maximum 0x00FFFFFFUL covers the full uint24 range in RFC 9846 section 4.
 */
#ifndef SHARKSSL_MAX_HANDSHAKE_LENGTH
#define SHARKSSL_MAX_HANDSHAKE_LENGTH                    0x00004000UL
#endif

/**
 * Number of volatile key slots in the SharkSSL PSA provider. In the default
 * static mode, all slots reserve memory even when unused; in dynamic mode,
 * this value limits the number of allocated slots. Twelve covers one TLS 1.3
 * RSA/X25519 handshake with session caching and PSA secret handles, including
 * a subsequent KeyUpdate. Increase it for concurrent handshakes or other
 * keys kept alive by the application. This does not configure an external
 * PSA provider used by SHARKSSL_PSA_CONSUMER.
 */
#ifndef SHARKSSL_PSA_KEY_SLOTS
#define SHARKSSL_PSA_KEY_SLOTS                           12
#endif

/**
 * Select 1 to allocate SharkSSL PSA provider key slots on demand. The
 * static mode remains the default for deterministic embedded memory use.
 */
#ifndef SHARKSSL_PSA_DYNAMIC_KEY_SLOTS
#define SHARKSSL_PSA_DYNAMIC_KEY_SLOTS                   0
#endif

/**
 * Provider selection is independent of native SharkSSL and the PSA consumer.
 * AEAD_ONLY keeps the key store, random generation and the selected AEADs.
 * Each enabled AEAD also requires its native implementation.
 */
#ifndef SHARKSSL_PSA_AEAD_ONLY
#define SHARKSSL_PSA_AEAD_ONLY                           0
#endif

/**
 * Share scratch space between mutually exclusive PSA derivation steps.
 * Use the same setting and SHA-384/512 selection in provider and clients.
 * The default retains the original operation layout and linkage.
 */
#ifndef SHARKSSL_PSA_COMPACT_KDF
#define SHARKSSL_PSA_COMPACT_KDF                         0
#endif

/**
 * Select ChaCha20-Poly1305 for the SharkSSL PSA provider.
 */
#ifndef SHARKSSL_PSA_ENABLE_CHACHA20_POLY1305
#define SHARKSSL_PSA_ENABLE_CHACHA20_POLY1305            1
#endif

/**
 * Select AES-GCM for the SharkSSL PSA provider.
 */
#ifndef SHARKSSL_PSA_ENABLE_AES_GCM
#define SHARKSSL_PSA_ENABLE_AES_GCM                      1
#endif

/**
 * Select AES-CCM for the SharkSSL PSA provider.
 */
#ifndef SHARKSSL_PSA_ENABLE_AES_CCM
#define SHARKSSL_PSA_ENABLE_AES_CCM                      1
#endif

/** Enable ML-DSA and HashML-DSA signing in the standalone PSA provider. */
#ifndef SHARKSSL_PSA_ENABLE_MLDSA_SIGN
#define SHARKSSL_PSA_ENABLE_MLDSA_SIGN                   0
#endif

/**
 * The optional MCXN947 provider port requires SharkSslPSANXP.c and the
 * NXP MCUXCl library. Select these switches only in the provider build.
 * The application must initialize and serialize access to ELS and PKC.
 * ELS accelerates AES blocks, one-shot GCM and SHA-2 compression.
 * Use SHARKSSL_PSA_NXP_PKC for public key operations.
 */
#ifndef SHARKSSL_PSA_NXP_ELS
#define SHARKSSL_PSA_NXP_ELS                             0
#endif

/**
 * Enable the MCXN947 PKC accelerator for X25519, P-256, P-384 and RSA.
 */
#ifndef SHARKSSL_PSA_NXP_PKC
#define SHARKSSL_PSA_NXP_PKC                             0
#endif

/**
 * \defgroup SharkSslCfgPsa PSA consumer
 * \ingroup SharkSslCfg
 * @{
 */

/**
 * Select 1 to use an external PSA Crypto provider for TLS operations.
 * X.509 parsing and optional ML-DSA certificate verification and signing
 * remain native. For ML-DSA, link SharkSslCryptoMLDSA.c and the shared
 * Keccak code in SharkSslCryptoMLKEM.c. TLS ML-KEM still requires the
 * selected provider's PSA ML-KEM interface.
 */
#ifndef SHARKSSL_PSA_CONSUMER
#define SHARKSSL_PSA_CONSUMER                            0
#endif

/**
 * Select 1 to enable standalone AES through the external PSA provider.
 * Link SharkSslPSAConsumerAES.c when enabled.
 */
#ifndef SHARKSSL_PSA_CONSUMER_STANDALONE_AES
#define SHARKSSL_PSA_CONSUMER_STANDALONE_AES             0
#endif

/** Enable standalone ChaCha20 through the external PSA provider. */
#ifndef SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20
#define SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20        0
#endif

/**
 * Select 1 to keep TLS 1.3 handshake and traffic secrets in PSA key handles.
 * Requires SHARKSSL_PSA_CONSUMER=1, TLS 1.3, and a provider supporting HKDF
 * derivation from key handles, including a key handle as the HKDF salt.
 * TLS 1.2 uses PSA master and record key handles independently of this option.
 * The default consumer path remains available for other PSA providers.
 */
#ifndef SHARKSSL_PSA_CONSUMER_SECRET_HANDLES
#define SHARKSSL_PSA_CONSUMER_SECRET_HANDLES             0
#endif

/**
 * Select 1 to keep the ECDHE and ML-KEM secrets of TLS 1.3 hybrid groups in
 * the SharkSSL PSA provider. Requires its hybrid HKDF-Extract extension and
 * a provider built with the ML-KEM parameter sets used by the TLS groups.
 */
#ifndef SHARKSSL_PSA_CONSUMER_HYBRID_HANDLES
#define SHARKSSL_PSA_CONSUMER_HYBRID_HANDLES             0
#endif

/**
 * Select 1 to require handle-based TLS 1.3 key exchange and key derivation.
 * Requires #SHARKSSL_PSA_CONSUMER_SECRET_HANDLES. Hybrid TLS groups require
 * #SHARKSSL_PSA_CONSUMER_HYBRID_HANDLES. To enable PQC with a provider
 * without that extension, enable \ref shark_config_mlkem_standalone "SHARKSSL_ENABLE_MLKEM_STANDALONE".
 */
#ifndef SHARKSSL_PSA_CONSUMER_NO_SECRET_EXPORT
#define SHARKSSL_PSA_CONSUMER_NO_SECRET_EXPORT           0
#endif

/**
 * Select 1 to require a PSA signing key for every local TLS identity.
 * Certificate blobs must contain only the public key. The provider key's
 * public half and signing policy are checked when adding the certificate.
 */
#ifndef SHARKSSL_PSA_CONSUMER_STRICT_IDENTITY
#define SHARKSSL_PSA_CONSUMER_STRICT_IDENTITY            0
#endif

/**
 * Select 1 to keep the AES decryption key for encrypted PKCS#8 in PSA.
 * Requires the PSA consumer and encrypted PKCS#8 support. The provider must
 * support password keys, PBKDF2-HMAC-SHA-256 to a key handle, and AES-CBC.
 */
#ifndef SHARKSSL_PSA_CONSUMER_PKCS8_KEY_HANDLE
#define SHARKSSL_PSA_CONSUMER_PKCS8_KEY_HANDLE           0
#endif

/** @} */ /* end group SharkSslCfgPsa */

/**
 * Enable/disable AES 256
 */
#ifndef SHARKSSL_USE_AES_256
#define SHARKSSL_USE_AES_256                             1
#endif

/**
 * Enable/disable AES 128
 */
#ifndef SHARKSSL_USE_AES_128
#define SHARKSSL_USE_AES_128                             1
#endif

/**
 * AES-192 is not used in SSL/TLS
 * enable only if needed in application using the crypto API
 */
#ifndef SHARKSSL_USE_AES_192
#define SHARKSSL_USE_AES_192                             0
#endif

/**
 * Enable native AES-CMAC for the PSA provider and the OpenSSL adapter.
 * The default follows AES-128 or AES-256 support.
 */
#ifndef SHARKSSL_ENABLE_AES_CMAC
#define SHARKSSL_ENABLE_AES_CMAC                         1
#endif

/**
 * AES-GCM requires AES:
 * the AES-GCM ciphersuites are included
 */
#ifndef SHARKSSL_ENABLE_AES_GCM
#define SHARKSSL_ENABLE_AES_GCM                          1
#endif

/**
 * Select the scalar GHASH helper for software AES-GCM on little-endian
 * Cortex-M4, M7, M85 or Cortex-M33 with DSP (GNU assembly only on M33).
 * The helper requires fixed-latency UMULL. On M33, verify that timing
 * is independent of the operands before enabling this option.
 * Compile crypto/Cortex-M_GCC/SharkSslAesGcmCT_M4.S (GCC) or
 * crypto/Cortex-M_IAR/SharkSslAesGcmCT_M4.s (IAR) with the same options.
 * Cortex-M3 is not supported. The public AES-GCM context is unchanged.
 */
#ifndef SHARKSSL_AES_GCM_CT_M4_ASM
#define SHARKSSL_AES_GCM_CT_M4_ASM                       0
#endif

/**
 * Select the Cortex-M85 Helium (MVE) GHASH for software CT AES-GCM,
 * instead of SHARKSSL_AES_GCM_CT_M4_ASM. Compile
 * crypto/Cortex-M_GCC/SharkSslAesGcmCT_MVE.S (GCC) or
 * crypto/Cortex-M_IAR/SharkSslAesGcmCT_MVE.s (IAR) with the same options.
 * The core must implement MVE and the platform must enable CP10/CP11 in
 * CPACR before AES-GCM is used. The public AES-GCM context is unchanged.
 */
#ifndef SHARKSSL_AES_GCM_CT_MVE_ASM
#define SHARKSSL_AES_GCM_CT_MVE_ASM                      0
#endif

/**
 * Use RXv3 EMULU for the software AES-GCM GHASH on little-endian Renesas RX.
 * GNU RX and IAR compile the helper from C. Verify operand-independent
 * EMULU latency on the target before enabling the helper.
 * The public AES-GCM context is unchanged.
 */
#ifndef SHARKSSL_AES_GCM_CT_RX_EMULU
#define SHARKSSL_AES_GCM_CT_RX_EMULU                     0
#endif

/**
 * Run the AES-128/192/256 key expansion of the bitsliced AES in Thumb-2 on
 * little-endian Cortex-M4/M7/M33/M85: compile crypto/Cortex-M_GCC/SharkSslAesCT_M4.S
 * (GCC) or crypto/Cortex-M_IAR/SharkSslAesCT_M4.s (IAR) with the same
 * options. The context and the API are unchanged.
 */
#ifndef SHARKSSL_AES_CT_KEY_ASM
#define SHARKSSL_AES_CT_KEY_ASM                          0
#endif

/**
 * AES-CCM requires AES:
 * only for crypto functions - CCM TLS ciphersuites removed
 */
#ifndef SHARKSSL_ENABLE_AES_CCM
#define SHARKSSL_ENABLE_AES_CCM                          0
#endif

/**
 * AES-CBC requires AES:
 * CBC TLS ciphersuites removed
 * for crypto functions and PEM certificate decryption
 */
#ifndef SHARKSSL_ENABLE_AES_CBC
#define SHARKSSL_ENABLE_AES_CBC                          0
#endif

/**
 * Select 1 to include AES CTR mode (USE_AES_xxx must be enabled)
 */
#ifndef SHARKSSL_ENABLE_AES_CTR_MODE
#define SHARKSSL_ENABLE_AES_CTR_MODE                     1
#endif

/**
 * Select 0 for smaller AES loops or 1 to unroll them. Measure code size
 * and execution time with the application's compiler and target.
 */
#ifndef SHARKSSL_AES_CIPHER_LOOP_UNROLL
#define SHARKSSL_AES_CIPHER_LOOP_UNROLL                  1
#endif

/**
 * Enable/disable CHACHA20 support. When POLY1305 is also enabled
 * (#SHARKSSL_USE_POLY1305), the CHACHA20-POLY1305 ciphersuites are
 * included: TLS_CHACHA20_POLY1305_SHA256 for TLS 1.3 and the
 * ECDHE_ECDSA, ECDHE_RSA and DHE_RSA variants for TLS 1.2
 */
#ifndef SHARKSSL_USE_CHACHA20
#define SHARKSSL_USE_CHACHA20                            1
#endif

/**
 * \defgroup SharkSslCfgHash HASH algorithms
 * \ingroup SharkSslCfg
 * @{
 */

/**
 * Enable SHA-256 for certificate signatures and cipher suites.
 * TLS 1.2 and TLS 1.3 require SHA-256, so SharkSSL always enables it.
 */
#ifndef SHARKSSL_USE_SHA_256
#define SHARKSSL_USE_SHA_256                             1
#endif

/**
 * Enable standalone SHA-224 through the PSA consumer. The native backend has
 * no SHA-224 API, so this option is disabled by default.
 */
#ifndef SHARKSSL_USE_SHA_224
#define SHARKSSL_USE_SHA_224                             0
#endif

/**
 * Enable/disable SHA384 support and also include
 * SHA384 ciphersuites
 */
#ifndef SHARKSSL_USE_SHA_384
#define SHARKSSL_USE_SHA_384                             1
#endif

/**
 * Enable SHA-512 for certificate signatures and standalone hashing.
 * Native Ed25519 forces this on outside the composite profile.
 * Composite builds can set it to 0 to omit Ed25519.
 */
#ifndef SHARKSSL_USE_SHA_512
#define SHARKSSL_USE_SHA_512                             1
#endif

/**
 * Enable SHA-1. With this option, TLS 1.2 offers and accepts legacy RSA and
 * ECDSA signature schemes that use SHA-1. SharkSSL can also verify
 * certificates signed with SHA-1. Leave this option off unless you need it
 * for legacy peers or certificates, RSA OAEP in the public RSA API, or
 * examples that use SHA-1.
 */
#ifndef SHARKSSL_USE_SHA1
#define SHARKSSL_USE_SHA1                                0
#endif

/**
 * Enable MD5 to verify certificates signed with MD5. To decrypt traditional
 * OpenSSL PKCS#1 private keys (PEM with DEK-Info) through the public PEM
 * API, enable both MD5 and AES.
 */
#ifndef SHARKSSL_USE_MD5
#define SHARKSSL_USE_MD5                                 0
#endif

/** Enable standalone SHAKE128 and SHAKE256. */
#ifndef SHARKSSL_USE_SHAKE
#define SHARKSSL_USE_SHAKE                               0
#endif

/**
 * Enable/disable POLY1305 support. When CHACHA20 is also enabled
 * (#SHARKSSL_USE_CHACHA20), the CHACHA20-POLY1305 ciphersuites are
 * included for TLS 1.3 and TLS 1.2
 */
#ifndef SHARKSSL_USE_POLY1305
#define SHARKSSL_USE_POLY1305                            1
#endif

/**
 * Select 1 for smaller, but slower MD5
 */
#ifndef SHARKSSL_MD5_SMALL_FOOTPRINT
#define SHARKSSL_MD5_SMALL_FOOTPRINT                     0
#endif

/**
 * Select 1 for smaller, but slower SHA1
 */
#ifndef SHARKSSL_SHA1_SMALL_FOOTPRINT
#define SHARKSSL_SHA1_SMALL_FOOTPRINT                    0
#endif

/**
 * Select 1 for smaller, but slower SHA256
 */
#ifndef SHARKSSL_SHA256_SMALL_FOOTPRINT
#define SHARKSSL_SHA256_SMALL_FOOTPRINT                  0
#endif

/** @} */ /* end group SharkSslCfgHash */

/**
 * Enable native ML-DSA-44, ML-DSA-65 and ML-DSA-87 verification.
 * The default follows #SHARKSSL_ENABLE_MLDSA_CERT.
 * See \ref sharkssl_mldsa65_verify and \ref SharkSslPqc.
 */
#ifndef SHARKSSL_USE_MLDSA
#define SHARKSSL_USE_MLDSA                               0
#endif

/** Verify ML-DSA-44/65/87 X.509 signatures and TLS 1.3 peer CertificateVerify messages. */
#ifndef SHARKSSL_ENABLE_MLDSA_CERT
#define SHARKSSL_ENABLE_MLDSA_CERT                       0
#endif  /* SHARKSSL_ENABLE_MLDSA_CERT */

/**
 * Verify RFC 10073 composite messages and X.509 signatures with ML-DSA and ECDSA,
 * RSA-PSS, RSA PKCS#1 v1.5, Ed25519 or Ed448. Add \ref shark_config_mldsa_sign
 * to sign application messages with a composite private key.
 * See \ref shark_config_mldsa_composite_cert for the supported combinations.
 */
#ifndef SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT
#define SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT             0
#endif

/**
 * Enable native ML-DSA-44/65/87 signing, including TLS 1.3 CertificateVerify.
 * Requires native ML-DSA certificate support. TLS builds require TLS 1.3.
 * A local native signing key is incompatible with PSA strict identity.
 * Standalone composite signing requires \ref shark_config_mldsa_composite_cert.
 */
#ifndef SHARKSSL_ENABLE_MLDSA_SIGN
#define SHARKSSL_ENABLE_MLDSA_SIGN                       0
#endif  /* SHARKSSL_ENABLE_MLDSA_SIGN */

/**
 * Enable TLS 1.3 hybrid key agreement using ML-KEM-768 with X25519
 * or secp256r1, and ML-KEM-1024 with secp384r1 when that curve is enabled.
 * By default the client sends one hybrid share,
 * preferring X25519MLKEM768 when available.
 * Without HelloRetryRequest it also sends an independent X25519 share when
 * the connection policy permits X25519.
 * See \ref SharkSslPqc for supported groups, policy selection and setup.
 */
#ifndef SHARKSSL_ENABLE_PQC
#define SHARKSSL_ENABLE_PQC                              0
#endif

/**
 * Also enable the standalone MLKEM768 and MLKEM1024 TLS 1.3 Named Groups.
 * Their shares contain only the ML-KEM public key or ciphertext. Keep these
 * groups opt-in so enabling PQC preserves the hybrid-first group list.
 */
#ifndef SHARKSSL_ENABLE_MLKEM_STANDALONE
#define SHARKSSL_ENABLE_MLKEM_STANDALONE                 0
#endif

/**
 * Select the FIPS 203 ML-KEM parameter sets independently. For a 512-only
 * build, define SHARKSSL_USE_MLKEM512=1. When all three are zero, the PQC
 * profiles and the legacy SHARKSSL_USE_MLKEM=1 enable 768 and 1024.
 */
#ifndef SHARKSSL_USE_MLKEM512
#define SHARKSSL_USE_MLKEM512                            0
#endif

/**
 * Compile ML-KEM-768. See \ref shark_config_use_mlkem for profile defaults.
 */
#ifndef SHARKSSL_USE_MLKEM768
#define SHARKSSL_USE_MLKEM768                            0
#endif

/**
 * Compile ML-KEM-1024. See \ref shark_config_use_mlkem for profile defaults.
 */
#ifndef SHARKSSL_USE_MLKEM1024
#define SHARKSSL_USE_MLKEM1024                           0
#endif

/**
 * Enable the IANA SecP256r1MLKEM512 TLS 1.3 group (4585).
 * Requires SHARKSSL_ENABLE_PQC, SHARKSSL_USE_MLKEM512 and secp256r1.
 */
#ifndef SHARKSSL_ENABLE_SECP256R1MLKEM512
#define SHARKSSL_ENABLE_SECP256R1MLKEM512                0
#endif

/**
 * With PQC and HelloRetryRequest enabled, send an empty initial key_share.
 * This saves client key generation until the server requests a group, at the
 * cost of one extra round trip. Zero sends the hybrid share in ClientHello1.
 */
#ifndef SHARKSSL_PQC_DEFER_INITIAL_SHARE
#define SHARKSSL_PQC_DEFER_INITIAL_SHARE                 0
#endif

/**
 * Select the native Thumb-2 polynomial and Keccak kernels for ML-KEM on
 * little-endian Cortex-M4/M7 or Cortex-M33 with DSP. Link the M4 sources for
 * the chosen assembler (GNU .S or IAR .s).
 */
#ifndef SHARKSSL_MLKEM_M4_ASM
#define SHARKSSL_MLKEM_M4_ASM                            0
#endif

/**
 * Select 1 to use the available polynomial assembly kernels for ML-KEM-512,
 * ML-KEM-768 and ML-KEM-1024. Link the SharkSslMLKEM
 * assembly file for the target CPU and assembler. Use MVE on Cortex-M85
 * with Helium enabled, or M4 on Cortex-M33 with DSP. The ARM64 entry
 * selects NEON from the target flags. On ESP32-P4, the RISC-V entry uses
 * PIE with xespv2p1. The runtime must enable and preserve the PIE state.
 * On x64 link SharkSslMLKEM_X64 and, for MSVC, SharkSslCrypto_X64_CPUID.c.
 * The x64 code checks for AVX2 at runtime and falls back to C.
 * The default follows #SHARKSSL_MLKEM_M4_ASM.
 */
#ifndef SHARKSSL_OPTIMIZED_MLKEM_ASM
#define SHARKSSL_OPTIMIZED_MLKEM_ASM                     0
#endif

/**
 * Link SharkSslMLDSA_X64 for AVX2 forward and inverse transforms.
 * This option also selects parallel SHAKE128 matrix expansion and
 * polynomial products. With signing enabled, it accelerates SHAKE256
 * mask generation and decoding with either matrix cache setting.
 * MSVC also needs SharkSslCrypto_X64_CPUID.c. SharkSSL uses C if the
 * CPU or operating system lacks AVX2 support.
 */
#ifndef SHARKSSL_OPTIMIZED_MLDSA_ASM
#define SHARKSSL_OPTIMIZED_MLDSA_ASM                     0
#endif

/**
 * Use NEON intrinsics for the ML-DSA forward and inverse transforms.
 * Enable on little-endian AArch64 targets with Advanced SIMD available.
 */
#ifndef SHARKSSL_MLDSA_NEON
#define SHARKSSL_MLDSA_NEON                              0
#endif

/**
 * Use MVE integer intrinsics for ML-DSA forward and inverse transforms.
 * Enable on little-endian Cortex-M targets with integer MVE enabled in
 * the compiler and platform startup.
 */
#ifndef SHARKSSL_MLDSA_MVE
#define SHARKSSL_MLDSA_MVE                               0
#endif

/**
 * Link SharkSslMLDSA_M4 for the ML-DSA transforms, SHAKE128 public
 * matrix expansion and row multiplication on little-endian Cortex-M4/M7
 * or Cortex-M33 with DSP (GNU assembly).
 * The GNU and IAR assembly uses FP registers if enabled for that object.
 */
#ifndef SHARKSSL_MLDSA_M4_ASM
#define SHARKSSL_MLDSA_M4_ASM                            0
#endif

/**
 * Use two polynomials for ML-DSA verification. Recompute the challenge and
 * the transformed response for each matrix row to reduce temporary memory.
 * Signing and key generation are unchanged.
 */
#ifndef SHARKSSL_MLDSA_SMALL_MEMORY_VERIFY
#define SHARKSSL_MLDSA_SMALL_MEMORY_VERIFY               0
#endif

/**
 * Set to 1 to expand the public matrix once per signing call and reuse
 * it across attempts. Budget 16 KiB for ML-DSA-44, 30 KiB for ML-DSA-65
 * or 56 KiB for ML-DSA-87 for the matrix in the signing workspace.
 * The default (0) expands rows on demand. For identical inputs, including
 * signing randomness, both settings produce the same signature. Key
 * generation and verification are unchanged.
 */
#ifndef SHARKSSL_MLDSA_SIGN_CACHE_MATRIX
#define SHARKSSL_MLDSA_SIGN_CACHE_MATRIX                 0
#endif

/**
 * Link SharkSslMLDSA_ESP32P4.S for ML-DSA forward and inverse transforms.
 * Compile for RV32 with xespv2p1. The runtime must enable and save PIE state.
 */
#ifndef SHARKSSL_MLDSA_P4_PIE
#define SHARKSSL_MLDSA_P4_PIE                            0
#endif

/**
 * Link SharkSslMLDSA_RX for the ML-DSA forward and inverse transforms
 * on little-endian RXv3. Select the GCC or IAR assembler wrapper.
 */
#ifndef SHARKSSL_MLDSA_RX_ASM
#define SHARKSSL_MLDSA_RX_ASM                            0
#endif

/**
 * Link SharkSslMLDSA_ESP32S3.S for ML-DSA forward and inverse transforms
 * on little-endian ESP32-S3 Xtensa with 32-bit high multiplication.
 */
#ifndef SHARKSSL_MLDSA_S3_ASM
#define SHARKSSL_MLDSA_S3_ASM                            0
#endif

/**
 * Link SharkSslMLDSA_MIPS.S for the ML-DSA transforms, SHAKE128 public
 * matrix expansion and row products on MIPS32 Release 2 through 5, o32.
 * The GCC backend supports both byte orders.
 */
#ifndef SHARKSSL_MLDSA_MIPS_ASM
#define SHARKSSL_MLDSA_MIPS_ASM                          0
#endif

/**
 * Link SharkSslMLDSA_RISCV.S for ML-DSA transforms, SHAKE128 public
 * matrix expansion and row products on RV32 with M or Zmmul.
 */
#ifndef SHARKSSL_MLDSA_RV32_ASM
#define SHARKSSL_MLDSA_RV32_ASM                          0
#endif

/**
 * Use native Keccak-f[1600] for SHA-3 and SHAKE in ML-KEM and ML-DSA.
 * Link the SharkSslKeccak assembly file for the target CPU and assembler.
 * The x64 kernel uses baseline integer instructions and SSE2. Assemble the
 * MSVC file with src/crypto on the include path. On ARM64,
 * compile for +sha3 to use the SHA3 instructions, or select NEON alone.
 * For IAR targets with SHA3, define SHARKSSL_ARM64_SHA3=1 in the assembler.
 * The default follows #SHARKSSL_MLKEM_M4_ASM.
 */
#ifndef SHARKSSL_OPTIMIZED_KECCAK_ASM
#define SHARKSSL_OPTIMIZED_KECCAK_ASM                    0
#endif

/**
 * Select the portable, two-bank C permutation for native PQC. It uses
 * 32-bit lane halves, compile-time rho/pi positions and 480 bytes of array
 * scratch. GCC, Clang, IAR and MSVC can compile it directly.
 * Leave at 0 for the smaller scalar permutation.
 * In C-only ML-KEM-1024 benchmarks (GCC -O3), setting this to 1 cost
 * about 4% more cycles on Cortex-M4 and saved 8-9% on Cortex-M7.
 * Peak decapsulation stack grew from 648 to 1092 bytes on M4 and
 * from 660 to 1092 bytes on M7. Use 0 with SHARKSSL_OPTIMIZED_KECCAK_ASM.
 */
#ifndef SHARKSSL_KECCAK_FAST_C
#define SHARKSSL_KECCAK_FAST_C                           0
#endif

/**
 * Compile TLS 1.3 HelloRetryRequest handling. It is enabled by default when
 * TLS 1.3 is enabled. Set this to 0 to omit the retry path on constrained
 * targets; an unsupported HelloRetryRequest is rejected explicitly.
 */
#ifndef SHARKSSL_ENABLE_HELLO_RETRY_REQUEST
#define SHARKSSL_ENABLE_HELLO_RETRY_REQUEST              1
#endif

/**
 * Select 1 to send only an X25519 key share in the initial TLS 1.3 ClientHello.
 * This setting is effective only when HelloRetryRequest and X25519 are enabled;
 * otherwise the client sends every available TLS 1.3 key share as before.
 * The PSA consumer sends one P-256 share when X25519 is disabled.
 */
#ifndef SHARKSSL_TLS_1_3_INITIAL_KEY_SHARE_X25519_ONLY
#define SHARKSSL_TLS_1_3_INITIAL_KEY_SHARE_X25519_ONLY   0
#endif

/**
 * Select one RFC 8734 Brainpool group as the initial TLS 1.3 key share
 * Set to TLS_NAMEDGROUP_BRAINPOOLP256R1TLS13, P384R1TLS13, or P512R1TLS13
 * Zero retains the usual initial key shares
 */
#ifndef SHARKSSL_TLS_1_3_INITIAL_BRAINPOOL_GROUP
#define SHARKSSL_TLS_1_3_INITIAL_BRAINPOOL_GROUP         0
#endif

/**
 * Set to 1 to enable TLS 1.3 KeyUpdate (RFC 9846, section 4.7.3 and RFC
 * 8446, section 4.6.3). TLS 1.3 builds enable it by default.
 * Disabling this option reduces the per-connection RAM and code footprint,
 * but receiving a TLS 1.3 peer KeyUpdate then closes the connection with a
 * fatal unexpected_message alert. The resulting constrained profile is not
 * fully TLS 1.3 conformant.
 */
#ifndef SHARKSSL_ENABLE_KEY_UPDATE
#define SHARKSSL_ENABLE_KEY_UPDATE                       1
#endif

/**
 * Number of TLS 1.3 records that may be encrypted with one AES-GCM key before
 * SharkSSL proactively sends a KeyUpdate. Every record is counted as a full-size
 * record, which is conservative for smaller records. The value may be reduced,
 * but must not exceed the default 2^23-record threshold; this leaves ample room
 * below the RFC 9846 section 5.5 usage limit for a pending split write and the
 * KeyUpdate record itself.
 * This value is effective only when SHARKSSL_ENABLE_KEY_UPDATE is 1.
 */
#ifndef SHARKSSL_TLS_1_3_AES_GCM_KEY_UPDATE_THRESHOLD
#define SHARKSSL_TLS_1_3_AES_GCM_KEY_UPDATE_THRESHOLD    0x00800000UL
#endif

/**
 * Enable per-connection diagnostic callbacks for software TLS session secrets.
 */
#ifndef SHARKSSL_ENABLE_KEYLOG
#define SHARKSSL_ENABLE_KEYLOG                           0
#endif

/**
 * Select 1 to let applications derive keying material from a completed TLS
 * connection with SharkSslCon_exportKeyingMaterial. Native TLS 1.2 negotiates
 * the extended master secret (RFC 7627) and exports only when it was negotiated.
 * TLS 1.2-capable native builds reserve 112 bytes per connection for the secret
 * and Hello randoms. TLS 1.3-only builds reserve 32 bytes, or 48 with SHA-384.
 * The default omits this storage and the exporter. The PSA consumer and
 * TSIP-protected handshakes report the exporter as unavailable.
 */
#ifndef SHARKSSL_ENABLE_EXPORTER
#define SHARKSSL_ENABLE_EXPORTER                         0
#endif

/**
 * Select 1 to randomize the order of extensions in ClientHello
 */
#ifndef SHARKSSL_RANDOMIZE_EXTENSIONS
#define SHARKSSL_RANDOMIZE_EXTENSIONS                    1
#endif

/**
 * Select 1 to enable support for Server Name Indication
 */
#ifndef SHARKSSL_ENABLE_SNI
#define SHARKSSL_ENABLE_SNI                              1
#endif

/**
 * Set to 1 to enable the Certificate Authorities extension (RFC 8446,
 * section 4.2.4). This requires #SHARKSSL_TLS_1_3 and
 * #SHARKSSL_ENABLE_CA_LIST.
 */
#ifndef SHARKSSL_ENABLE_CA_EXTENSION
#define SHARKSSL_ENABLE_CA_EXTENSION                     1
#endif

/**
 * Select 1 to enable session caching
 */
#ifndef SHARKSSL_ENABLE_SESSION_CACHE
#define SHARKSSL_ENABLE_SESSION_CACHE                    1
#endif

/**
 * Maximum TLS 1.3 session ticket size in bytes cached by the client.
 * Tickets are allocated at their received size. Lower the limit on targets
 * with tight memory budgets or fixed handshake buffers.
 */
#ifndef SHARKSSL_MAX_SESSION_TICKET_LEN
#define SHARKSSL_MAX_SESSION_TICKET_LEN                  4096
#endif

/**
 * Set to 1 to enable secure renegotiation (RFC 5746). SharkSSL supports
 * only secure renegotiation and only on the server. TLS 1.2 builds enable
 * it by default.
 */
#ifndef SHARKSSL_ENABLE_SECURE_RENEGOTIATION
#define SHARKSSL_ENABLE_SECURE_RENEGOTIATION             1
#endif

/**
 * Enable legacy TLS 1.2 DHE_RSA ciphersuites.
 * RFC 10015 requires clients not to offer and servers not to select
 * these ciphersuites. Keep disabled for RFC 10015 compliance.
 */
#ifndef SHARKSSL_ENABLE_DHE_RSA
#define SHARKSSL_ENABLE_DHE_RSA                          0
#endif

/**
 * Minimum size in bits of the DHE_RSA prime p sent by a server: the
 * client aborts the handshake with an insufficient_security alert when
 * p is shorter. 2048 follows NIST SP 800-131A; 1024 is the lowest value
 * accepted, for legacy servers only (512- and 768-bit groups are broken).
 */
#ifndef SHARKSSL_DHE_MIN_PRIME_BITS
#define SHARKSSL_DHE_MIN_PRIME_BITS                      2048
#endif

/**
 * Select 1 to enable ECDHE_RSA ciphersuites (RFC 8422)
 * Elliptic Curve Cryptography (#SHARKSSL_USE_ECC) must be enabled
 * RSA (#SHARKSSL_ENABLE_RSA) must be enabled
 */
#ifndef SHARKSSL_ENABLE_ECDHE_RSA
#define SHARKSSL_ENABLE_ECDHE_RSA                        1
#endif

/**
 * Select 1 to enable ECDHE_ECDSA ciphersuites (RFC 8422)
 * Elliptic Curve Cryptography (#SHARKSSL_USE_ECC) must be enabled
 * SHARKSSL_ENABLE_ECDSA must be set
 */
#ifndef SHARKSSL_ENABLE_ECDHE_ECDSA
#define SHARKSSL_ENABLE_ECDHE_ECDSA                      1
#endif

/**
 * Enable/disable the SharkSslCon_selectCiphersuite API
 */
#ifndef SHARKSSL_ENABLE_SELECT_CIPHERSUITE
#define SHARKSSL_ENABLE_SELECT_CIPHERSUITE               1
#endif

/**
 * With #SHARKSSL_ENABLE_SELECT_CIPHERSUITE enabled, this value limits the
 * number of cipher suites you can select. List them in order of preference,
 * most preferred first.
 */
#ifndef SHARKSSL_SELECT_CIPHERSUITE_LIST_DEPTH
#define SHARKSSL_SELECT_CIPHERSUITE_LIST_DEPTH           8
#endif

/**
 * Enable/disable ALPN API (support for ALPN extension, RFC 7301)
 */
#ifndef SHARKSSL_ENABLE_ALPN_EXTENSION
#define SHARKSSL_ENABLE_ALPN_EXTENSION                   1
#endif

/**
 * Select 0 to disable RSA: the RSA ciphersuites in TLS 1.2 and RSA
 * certificates and signatures in TLS 1.2 and TLS 1.3
 */
#ifndef SHARKSSL_ENABLE_RSA
#define SHARKSSL_ENABLE_RSA                              1
#endif

/**
 * Enable/disable RSA API (sharkssl_RSA_public_encrypt,
 * sharkssl_RSA_private_decrypt, sharkssl_RSA_private_encrypt,
 * sharkssl_RSA_public_decrypt, SharkSslRSAKey_size)
 */
#ifndef SHARKSSL_ENABLE_RSA_API
#define SHARKSSL_ENABLE_RSA_API                          1
#endif

/**
 * Enable the native RSA key generator. PSA library builds enable this option.
 */
#ifndef SHARKSSL_ENABLE_RSAKEY_CREATE
#define SHARKSSL_ENABLE_RSAKEY_CREATE                    0
#endif

/**
 * Enable/disable PKCS1 padding in RSA API
 * (#SHARKSSL_ENABLE_RSA_API must be enabled to use PKCS1 through the
 * RSA API)
 * Also used by TLS for RSA certificate signatures, TLS 1.2 RSA signatures
 * and the TLS 1.3 signature_algorithms_cert extension
 */
#ifndef SHARKSSL_ENABLE_RSA_PKCS1
#define SHARKSSL_ENABLE_RSA_PKCS1                        1
#endif

/**
 * Enable/disable RSASSA-PSS padding in RSA API (RFC 8017)
 * (#SHARKSSL_ENABLE_RSA_API must be enabled to use RSASSA-PSS
 * through the RSA API)
 *
 * RSASSA-PSS is automatically enabled for RSA CertificateVerify
 * signatures when TLS 1.3 and RSA are enabled
 */
#ifndef SHARKSSL_ENABLE_RSASSA_PSS
#define SHARKSSL_ENABLE_RSASSA_PSS                       1
#endif

/**
 * Enable/disable OAEP padding in RSA API
 * (#SHARKSSL_ENABLE_RSA_API must be enabled)
 */
#ifndef SHARKSSL_ENABLE_RSA_OAEP
#define SHARKSSL_ENABLE_RSA_OAEP                         0
#endif

/**
 * Enable/disable ECDSA API (sharkssl_ECDSA_sign,
 * sharkssl_ECDSA_verify, SharkSslECDSA_siglen)
 */
#ifndef SHARKSSL_ENABLE_ECDSA_API
#define SHARKSSL_ENABLE_ECDSA_API                        1
#endif

/**
 * Enable the native PureEdDSA key and message API.
 * PSA consumers use SharkSslPSAEdDSAKey with provider-owned keys.
 */
#ifndef SHARKSSL_ENABLE_EDDSA_API
#define SHARKSSL_ENABLE_EDDSA_API                        1
#endif

/**
 * In a crypto-only build with #SHARKSSL_ENABLE_ECDSA_API, set this option
 * to 1 to save code space by omitting sharkssl_ECDSA_sign and
 * SharkSslECDSA_siglen. If you build a TLS client or server, set it to 0.
 */
#ifndef SHARKSSL_ECDSA_ONLY_VERIFY
#define SHARKSSL_ECDSA_ONLY_VERIFY                       0
#endif

/**
 * Set to 1 to decode PEM certificates and keys. The RSA API also supplies
 * sharkssl_PEM_to_RSAKey and SharkSslRSAKey_free. The ECDSA API supplies
 * sharkssl_PEM_to_ECCKey and SharkSslECCKey_free.
 */
#ifndef SHARKSSL_ENABLE_PEM_API
#define SHARKSSL_ENABLE_PEM_API                          1
#endif

/**
 * Enable/disable support for encrypted PKCS#8 certificates
 * in sharkssl_PEM function
 * Requires SHARKSSL_USE_SHA_256. The byte-based path also requires
 * SHARKSSL_ENABLE_AES_CBC. SHARKSSL_PSA_CONSUMER_PKCS8_KEY_HANDLE uses the
 * provider's AES-CBC directly.
 */
#ifndef SHARKSSL_ENABLE_ENCRYPTED_PKCS8_SUPPORT
#define SHARKSSL_ENABLE_ENCRYPTED_PKCS8_SUPPORT          0
#endif

/**
 * Enable/disable #SharkSslCon_getCiphersuite, #SharkSslCon_getProtocol and #SharkSslCon_isResumed.
 * Also enables #SharkSslCon_getNegotiatedGroup to report the negotiated TLS 1.3 group
 * and #SharkSslCon_wasHelloRetryRequest to report whether the handshake used HelloRetryRequest.
 */
#ifndef SHARKSSL_ENABLE_INFO_API
#define SHARKSSL_ENABLE_INFO_API                         1
#endif

/**
 * Enable a per-connection policy hook for presented peer certificates.
 * The default omits the hook pointer from SharkSslCon.
 */
#ifndef SHARKSSL_ENABLE_CERT_VERIFY_HOOK
#define SHARKSSL_ENABLE_CERT_VERIFY_HOOK                 0
#endif

/**
 * Retain the complete certificate encoding for applications that fingerprint
 * peer certificates or export them as DER. This costs one copy per certificate.
 */
#ifndef SHARKSSL_ENABLE_CERT_DER
#define SHARKSSL_ENABLE_CERT_DER                         0
#endif

/**
 * Deliver protocol records to a diagnostic consumer before encryption and
 * after authentication. Application data is excluded.
 */
#ifndef SHARKSSL_ENABLE_PROTOCOL_MESSAGE_HOOK
#define SHARKSSL_ENABLE_PROTOCOL_MESSAGE_HOOK            0
#endif

/**
 * Retain the encoded subject Name in peer certificate information so
 * applications can inspect all common names and their ASN.1 string types.
 */
#ifndef SHARKSSL_ENABLE_CERT_COMMON_NAMES
#define SHARKSSL_ENABLE_CERT_COMMON_NAMES                0
#endif

/**
 * Retain the DER subject, issuer and extension list in peer certificate
 * information for X.509 inspection. Set this in the shared build
 * configuration for SharkSSL, the OpenSSL adapter and its callers.
 */
#ifndef SHARKSSL_ENABLE_CERT_X509_METADATA
#define SHARKSSL_ENABLE_CERT_X509_METADATA               0
#endif

/**
 * Retain the original DER SubjectPublicKeyInfo in cloned peer leaf
 * certificates for public-key pinning. Set consistently in all consumers.
 */
#ifndef SHARKSSL_ENABLE_CERT_SPKI
#define SHARKSSL_ENABLE_CERT_SPKI                        0
#endif

/**
 * Select 1 to enable certificate chain support
 */
#ifndef SHARKSSL_ENABLE_CERT_CHAIN
#define SHARKSSL_ENABLE_CERT_CHAIN                       1
#endif

/**
 * Select 1 to enable CA check
 * (client or server with client auth)
 */
#ifndef SHARKSSL_ENABLE_CA_LIST
#define SHARKSSL_ENABLE_CA_LIST                          1
#endif

/**
 * Select 1 to enable certificate storage
 */
#ifndef SHARKSSL_ENABLE_CERTSTORE_API
#define SHARKSSL_ENABLE_CERTSTORE_API                    1
#endif

/**
 * Select 1 to enable #SharkSslCertInfo_parseCert for local DER certificates.
 * Requires certificate parsing for TLS, CSR signing, tools, or offline signer chains.
 */
#ifndef SHARKSSL_ENABLE_CERTINFO_PARSE_API
#define SHARKSSL_ENABLE_CERTINFO_PARSE_API               0
#endif

/**
 * Select 1 to verify an offline signer's certificate path against local roots.
 * Compile src/plugins/SharkSslCSR.c with the library. CSR signing is optional.
 */
#ifndef SHARKSSL_ENABLE_SIGNER_CHAIN
#define SHARKSSL_ENABLE_SIGNER_CHAIN                     0
#endif

/**
 * Select 1 to expose parsed KeyUsage and ExtendedKeyUsage information.
 * The offline signer-chain verifier enables and requires this information.
 * TLS 1.3 always parses KeyUsage to enforce certificate signing policy.
 */
#ifndef SHARKSSL_ENABLE_CERT_KEYUSAGE
#define SHARKSSL_ENABLE_CERT_KEYUSAGE                    0
#endif

/**
 * Check certificate dates in #SharkSslCon_trusted. The default is 1 for
 * SHARKSSL_BA builds and 0 for standalone builds. Provide the peer name
 * and a reliable UTC clock through #baGetUnixTime. A NULL name skips the
 * check. Allow up to 24 hours before the start date and no grace after
 * expiry. With checks off, SharkSslConTrust_CertCnDate is an alias for
 * SharkSslConTrust_CertCn.
 */
#ifndef SHARKSSL_CHECK_DATE
#define SHARKSSL_CHECK_DATE                              0
#endif

/**
 * Select a window size between 1 (slower, less RAM) and 5
 */
#ifndef SHARKSSL_BIGINT_EXP_SLIDING_WINDOW_K
#define SHARKSSL_BIGINT_EXP_SLIDING_WINDOW_K             4
#endif

/**
 * Select 0 for smaller multiplication loops or 1 to unroll them. Measure
 * code size and execution time with the application's compiler and target.
 */
#ifndef SHARKSSL_BIGINT_MULT_LOOP_UNROLL
#define SHARKSSL_BIGINT_MULT_LOOP_UNROLL                 1
#endif

/**
 * Allow unaligned memory access on targets that support it.
 * The default is 1 when the port defines UNALIGNED_ACCESS.
 */
#ifndef SHARKSSL_UNALIGNED_ACCESS
#define SHARKSSL_UNALIGNED_ACCESS                        0
#endif

/**
 * Elliptic Curve Cryptography
 */
#ifndef SHARKSSL_USE_ECC
#define SHARKSSL_USE_ECC                                 1
#endif

/**
 * Select 1 to enable generation and verification of
 * elliptic curve digital signatures
 */
#ifndef SHARKSSL_ENABLE_ECDSA
#define SHARKSSL_ENABLE_ECDSA                            1
#endif

/**
 * Enable PureEdDSA (RFC 8032) for X.509 and TLS 1.3, including client authentication.
 * Native Ed25519 needs ECC, CURVE25519 and SHA-512. Native Ed448 needs ECC,
 * CURVE448 and the Keccak implementation in SharkSslCryptoMLKEM.c.
 * Load RFC 8410 PKCS#8 keys with sharkssl_PEM and SharkSsl_addCertificate.
 * With SHARKSSL_PSA_CONSUMER, standalone EdDSA continues to use PSA handles.
 * RFC 10073 composite signatures share the native Edwards primitives.
 */
#ifndef SHARKSSL_ENABLE_EDDSA
#define SHARKSSL_ENABLE_EDDSA                            0
#endif

/**
 * Select 1 to verify that a point lies on a curve;
 * TLS 1.3 always enables this verification for peer key shares.
 * Verification requires more ROM for curve parameters and code,
 * and slightly increases execution time.
 */
#ifndef SHARKSSL_ECC_VERIFY_POINT
#define SHARKSSL_ECC_VERIFY_POINT                        1
#endif

/**
 * Compute k*G, for G the base point of SECP256R1 and SECP384R1 (key
 * generation, ECDSA signing), with a fixed-base comb and a table of 16
 * precomputed points per curve in flash, and 16 more with their doubles
 * unless #SHARKSSL_ECC_SMALL_FOOTPRINT is set. The comb and generic
 * implementations retain the same timing resistance. Set this option to
 * 0 to omit the tables and use generic multiplication. Measure flash
 * use and execution time for the selected curves and target.
 */
#ifndef SHARKSSL_ECC_FIXED_BASE_COMB
#define SHARKSSL_ECC_FIXED_BASE_COMB                     1
#endif

/**
 * Use stack space for the fixed-base comb used by key generation and
 * ECDSA signing. Size the stack for the largest enabled comb, 768 bytes
 * for P-256 or 1152 for P-384, plus compiler frame overhead. With
 * SHARKSSL_ECC_SMALL_FOOTPRINT these sizes are 608 and 912 bytes.
 * The default uses the heap.
 */
#ifndef SHARKSSL_ECC_COMB_STACK
#define SHARKSSL_ECC_COMB_STACK                          0
#endif

/**
 * Split the full-size P-256 fixed-base comb. On x64 with
 * #SHARKSSL_ECC_P256_ASM the two tables add 12,288 bytes of read-only
 * data. BMI2 with ADX uses 11 point doublings and BMI2 alone uses 13.
 * Without BMI2 the 52-column comb is used. On other
 * targets the split adds 2048 bytes and reduces the doublings to 26.
 * Enabled by default with P-256 ASM on x64. Set to 0 to save ROM.
 */
#ifndef SHARKSSL_ECC_P256_COMB_SPLIT
#define SHARKSSL_ECC_P256_COMB_SPLIT                     0
#endif

/**
 * Compute k*Q for any other point Q of SECP256R1, SECP384R1 and
 * SECP521R1 (ECDH shared secret) with a fixed window of this many bits
 * and the same timing resistance as generic multiplication. The window
 * holds 2^(bits - 1) precomputed points in RAM during multiplication.
 * Increasing the window increases temporary RAM use. Set it to 0 to
 * use generic multiplication. Measure flash use, peak RAM and execution
 * time for the selected curves and target.
 */
#ifndef SHARKSSL_ECC_MULT_FIXED_WINDOW
#define SHARKSSL_ECC_MULT_FIXED_WINDOW                   4
#endif

/**
 * Cache doubled points in the optimized P-256/P-384 variable-base window
 * with native field ASM on Cortex-M, AArch64, RX and x64, and P-256 on
 * RV32IM. With window 4, this uses 864/1296 extra temporary heap bytes
 * respectively. The full-size validated window omits the cache for
 * P-256 and P-384 on Cortex-M (C and ASM) and x64 (ASM).
 * This requires 32-bit words, mandatory point validation and a window
 * of at least 2 bits.
 * On the other paths set to 0 to omit the doubled table
 * and selected double; complete additions then double unconditionally
 * and select with masks. Both settings retain timing resistance and the
 * same ASM field kernels. This does not change fixed-base comb tables,
 * ASM_COMPACT, or paths excluded by SMALL_FOOTPRINT. Measure execution
 * time and peak RAM for the selected target and window size.
 */
#ifndef SHARKSSL_ECC_WINDOW_CACHE_DOUBLES
#define SHARKSSL_ECC_WINDOW_CACHE_DOUBLES                1
#endif

/**
 * Set to 1 when the stack is faster than the heap and has room for
 * the P-256 variable-base window on Cortex-M or x64 (ASM). The x64
 * BMI2/ADX point engine uses its own stack buffer regardless of this
 * option. With 32-bit words,
 * full footprint, point validation and a window W in 2..6, this moves
 * 612 + 96 * 2^(W-1) bytes from heap to stack (1380 bytes for W = 4).
 * The default keeps the existing stack budget. If both P-256 and P-384
 * windows use the stack, allow for the larger P-384 frame on both curves.
 */
#ifndef SHARKSSL_ECC_P256_WINDOW_STACK
#define SHARKSSL_ECC_P256_WINDOW_STACK                   0
#endif

/**
 * Select 1 for smaller and slower ECDSA signing and fixed-base comb code
 * with the same timing resistance. The comb then keeps only the 16
 * points per curve and doubles the accumulator inside each complete
 * addition, and the inversion modulo the curve order uses the generic
 * fixed-window exponentiation. With 0 (default) the comb also stores
 * the doubled points and has its own field-call path, and the inversion
 * scans the public exponent with a sliding window. Measure flash use and
 * signing time for the selected implementation and target.
 */
#ifndef SHARKSSL_ECC_SMALL_FOOTPRINT
#define SHARKSSL_ECC_SMALL_FOOTPRINT                     0
#endif

/**
 * Select interleaved P-256 signature verification. Enabled by default on
 * Cortex-M and on x64 with #SHARKSSL_ECC_P256_ASM enabled.
 * The fast verifier requires ECDSA, P-256, 32-bit words, public point
 * validation, the fixed-base comb, a nonzero fixed window and
 * <code>SHARKSSL_ECC_SMALL_FOOTPRINT=0</code>. It uses about 2 KiB of
 * temporary storage and 4,032 bytes of additional generator data.
 * The x64 assembly build also includes a 4,096-byte generator table
 * for BMI2 with ADX. Allow about 2.6 KiB of stack on that path.
 * Set to 0 for the generic verifier. Either fast verification
 * or the Cortex-M P-256 window for validated points (2 to 6 bits, full
 * footprint, 32-bit words) enables the fixed-width C field with ASM off.
 * Signing and key agreement never use the public recoding or inversion.
 */
#ifndef SHARKSSL_ECC_P256_FAST_VERIFY
#define SHARKSSL_ECC_P256_FAST_VERIFY                    0
#endif

/**
 * Move the fast P-256 verifier's temporary table and digits to the
 * stack. Allow 1988 bytes plus compiler frame overhead. This includes
 * verification during TLS handshakes. The default uses the heap.
 * The x64 BMI2/ADX verifier uses its own stack buffer regardless of this option.
 * If both verifiers use the stack, allow 2980 bytes on either curve.
 */
#ifndef SHARKSSL_ECC_P256_VERIFY_STACK
#define SHARKSSL_ECC_P256_VERIFY_STACK                   0
#endif

/**
 * Interleave both scalar products for ECDSA P-384 verification. Enabled
 * by default on Cortex-M and on x64 with #SHARKSSL_ECC_P384_ASM enabled.
 * The prerequisites are the same as for P-256, with P-384 enabled. Allow
 * 2976 bytes for 31 affine generator points and 2980 bytes for scratch
 * space. The signed digits and variable-time inverse are public only.
 * On Cortex-M the full fixed window for validated points or fast
 * verification selects the fixed-width C field when assembly is off.
 */
#ifndef SHARKSSL_ECC_P384_FAST_VERIFY
#define SHARKSSL_ECC_P384_FAST_VERIFY                    0
#endif

/** Use the stack for the P-384 public verifier workspace, including TLS. */
#ifndef SHARKSSL_ECC_P384_VERIFY_STACK
#define SHARKSSL_ECC_P384_VERIFY_STACK                   0
#endif

/**
 * Use stack storage for the validated P-384 window on Cortex-M or x64 (ASM).
 * Allow 916 + 144 * 2^(W-1) bytes plus the compiler frame
 * (2068 bytes at width 4).
 */
#ifndef SHARKSSL_ECC_P384_WINDOW_STACK
#define SHARKSSL_ECC_P384_WINDOW_STACK                   0
#endif

/**
 * Enable/disable the SECP256R1 curve
 */
#ifndef SHARKSSL_ECC_USE_SECP256R1
#define SHARKSSL_ECC_USE_SECP256R1                       1
#endif

/**
 * Enable/disable the SECP384R1 curve
 */
#ifndef SHARKSSL_ECC_USE_SECP384R1
#define SHARKSSL_ECC_USE_SECP384R1                       1
#endif

/**
 * Enable/disable the SECP521R1 curve
 */
#ifndef SHARKSSL_ECC_USE_SECP521R1
#define SHARKSSL_ECC_USE_SECP521R1                       1
#endif

/**
 * Enable/disable the brainpoolP256r1 curve (RFC 5639)
 */
#ifndef SHARKSSL_ECC_USE_BRAINPOOLP256R1
#define SHARKSSL_ECC_USE_BRAINPOOLP256R1                 1
#endif

/**
 * Enable/disable the brainpoolP384r1 curve (RFC 5639)
 */
#ifndef SHARKSSL_ECC_USE_BRAINPOOLP384R1
#define SHARKSSL_ECC_USE_BRAINPOOLP384R1                 1
#endif

/**
 * Enable/disable the brainpoolP512r1 curve (RFC 5639)
 */
#ifndef SHARKSSL_ECC_USE_BRAINPOOLP512R1
#define SHARKSSL_ECC_USE_BRAINPOOLP512R1                 1
#endif

/**
 * Enable/disable the Curve25519 curve (RFC 7748)
 */
#ifndef SHARKSSL_ECC_USE_CURVE25519
#define SHARKSSL_ECC_USE_CURVE25519                      1
#endif

/**
 * Enable/disable the Curve448 curve (RFC 7748)
 */
#ifndef SHARKSSL_ECC_USE_CURVE448
#define SHARKSSL_ECC_USE_CURVE448                        0
#endif

/**
 * Enable/disable the X25519 public API
 * (sharkssl_X25519_createKeyPair, sharkssl_X25519_sharedSecret)
 */
#ifndef SHARKSSL_ENABLE_X25519_API
#define SHARKSSL_ENABLE_X25519_API                       1
#endif

/**
 * Select 1 to use dedicated Curve25519 field arithmetic
 * (SharkSslBigInt.c) modulo p = 2^255 - 19, with a fixed inversion
 * chain. If \ref SHARKSSL_X25519_ASM is also enabled, the dedicated
 * whole-ASM backend is used instead. Select 0 for the generic BigInt
 * ladder, which may use optional BigInt assembly kernels. This will
 * reduce code size in flash at the cost of slower X25519 operations.
 * This option has no effect unless Curve25519
 * (#SHARKSSL_ECC_USE_CURVE25519) is enabled.
 */
#ifndef SHARKSSL_X25519_DEDICATED
#define SHARKSSL_X25519_DEDICATED                        1
#endif

/**
 * Use integer Helium for the X25519 ladder selection in SharkSslX25519_M4
 * on little-endian Cortex-M52/M55/M85 with GCC, Clang or IAR. Enable vector access
 * before calling SharkSSL and preserve the vector context across tasks.
 * The default uses integer registers only.
 */
#ifndef SHARKSSL_X25519_MVE
#define SHARKSSL_X25519_MVE                              0
#endif

/**
 * With #SHARKSSL_X25519_ASM_HOOK on x64, select the table for
 * multiplication by the base point (u = 9). Use 0 for the ladder only,
 * 1 for 6 KB or 2 for 18 KB. The default is 2 on x64 and 0 elsewhere.
 * The tables require BMI2, ADX and AVX2. Other points use the ladder.
 */
#ifndef SHARKSSL_X25519_FIXED_BASE
#define SHARKSSL_X25519_FIXED_BASE                       0
#endif

/**
 * Select the full BigInt assembly backend: add, subtract, right shift,
 * multiplication and Montgomery reduction. Link the matching port file.
 * On x64 use SharkSslBigInt_X64.S (GCC ELF LP64) or
 * SharkSslBigInt_X64.asm (MSVC x64), with baseline integer instructions
 * and constant-time public-length loops. Zero retains the C backend.
 * See \ref SharkSslAcceleration for timing properties and the target map.
 */
#ifndef SHARKSSL_OPTIMIZED_BIGINT_ASM
#define SHARKSSL_OPTIMIZED_BIGINT_ASM                    0
#endif

/**
 * Select an assembly backend for BigInt add, subtract and right shift only.
 * Multiplication and Montgomery product remain in SharkSslBigInt.c. The
 * MIPS32 big-endian GCC backend uses this option; it is independent of the
 * all-BigInt assembler option above and must not be combined with it.
 */
#ifndef SHARKSSL_OPTIMIZED_BIGINT_WORD_ASM
#define SHARKSSL_OPTIMIZED_BIGINT_WORD_ASM               0
#endif

/**
 * Select 1 to use the assembly for the P-256 (secp256r1) field arithmetic:
 * on Cortex-M4/M7/M33/M35P/M52/M55/M85 with DSP use SharkSslP256_M4.S
 * for GCC or Keil, SharkSslP256_M4.s for IAR. On an M33 without DSP select
 * -mcpu=cortex-m33+nodsp for GCC or Clang, or --cpu Cortex-M33.no_dsp
 * for IAR, with the same M4 P-256 file and the M3 BigInt backend.
 * On M0/M0+/M1/M23 use SharkSslP256_M0 instead.
 * On RXv2/RXv3 use SharkSslP256_RX.S for GCC, SharkSslP256_RX.s for IAR;
 * on AArch64 SharkSslP256_ARM64.S for GCC or .s for IAR; on RV32IM
 * SharkSslP256_RISCV.S for GCC. On x64 link SharkSslP256_X64.S for
 * GCC or SharkSslP256_X64.asm for MSVC: BMI2 is selected at run time,
 * otherwise the constant-time C field arithmetic remains in use.
 * Multiplication, addition and subtraction modulo the P-256
 * prime then run in assembly and in constant time; the other curves are
 * not affected. Independent of #SHARKSSL_OPTIMIZED_BIGINT_ASM.
 */
#ifndef SHARKSSL_ECC_P256_ASM
#define SHARKSSL_ECC_P256_ASM                            0
#endif

/**
 * Thumb-2 targets using SharkSslP256_M4 with #SHARKSSL_ECC_P256_ASM:
 * select 1 for the compact
 * P-256 multiplication of SharkSslP256_M4 (on DSP cores the field functions
 * take about 0.9 KB instead of 1.9 KB), 0 for the unrolled one. The compact code
 * executes more cycles, but it stays in a small flash instruction cache
 * (about 1 KB on STM32 parts with the ART accelerator), so it is the faster
 * one where instruction fetch from flash is the limit, and the slower one
 * with zero-wait-state flash, code in RAM or a larger cache. Measured
 * with GCC, TLS 1.3 handshake with P-256: STM32L496 at 80 MHz 6% faster,
 * Kinetis K64F at 21 MHz 8% slower. Both are constant time.
 */
#ifndef SHARKSSL_ECC_P256_ASM_COMPACT
#define SHARKSSL_ECC_P256_ASM_COMPACT                    0
#endif

/**
 * Select 1 to use a native P-384 (secp384r1) field backend:
 * on Cortex-M4/M7/M33 with DSP/M85 SharkSslP384_M4.S for GCC or Keil,
 * SharkSslP384_M4.s for IAR; on M0/M0+/M23 use SharkSslP384_M0 instead.
 * On RXv2/RXv3 use SharkSslP384_RX.S for GCC, SharkSslP384_RX.s for IAR;
 * on AArch64 SharkSslP384_ARM64.S for GCC or .s for IAR. On RV32IM compile
 * SharkSslP384_RISCV.c (which uses inline M-extension multiplication).
 * On big-endian MIPS32r2 through r5 with the o32 ABI, use SharkSslField_MIPS.S.
 * On x64 link SharkSslP384_X64.S for GCC or SharkSslP384_X64.asm
 * for MSVC: BMI2 is selected at run time, otherwise the constant-time C field
 * arithmetic remains in use.
 * Multiplication, addition and subtraction modulo the P-384 prime
 * then use the native backend with fixed control and address schedules;
 * the other curves are not affected.
 * Independent of #SHARKSSL_ECC_P256_ASM and #SHARKSSL_OPTIMIZED_BIGINT_ASM.
 */
#ifndef SHARKSSL_ECC_P384_ASM
#define SHARKSSL_ECC_P384_ASM                            0
#endif

/**
 * Cortex-M4/M7/M33 with DSP/M85, GCC and IAR, with #SHARKSSL_ECC_P384_ASM:
 * select 1
 * to share one 4x4 multiply-accumulate block, 0 to inline all nine blocks.
 * Both variants are constant time. The compact variant reduces code size
 * and uses eight extra stack bytes during the private helper call, with
 * no extra heap. Flash/cache behavior determines the speed tradeoff.
 * Independent of #SHARKSSL_ECC_WINDOW_CACHE_DOUBLES.
 */
#ifndef SHARKSSL_ECC_P384_ASM_COMPACT
#define SHARKSSL_ECC_P384_ASM_COMPACT                    0
#endif

/**
 * Enabling assembler optimized CHACHA requires SharkSslCrypto_XX.s
 */
#ifndef SHARKSSL_OPTIMIZED_CHACHA_ASM
#define SHARKSSL_OPTIMIZED_CHACHA_ASM                    0
#endif

/**
 * Enabling assembler optimized POLY requires SharkSslCrypto_XX.s
 */
#ifndef SHARKSSL_OPTIMIZED_POLY1305_ASM
#define SHARKSSL_OPTIMIZED_POLY1305_ASM                  0
#endif

/**
 * Enabling assembler SHA-256 requires the target backend. On x86/x64,
 * link SharkSslSha256_X86 or SharkSslSha256_X64: SHA-NI is selected at
 * run time when SHA, SSSE3 and SSE2 are available, with the constant-time
 * C compressor retained as fallback. Cortex-M and RX use SharkSslCrypto_XX.s.
 * PSA consumers use their provider instead of these native compressors.
 */
#ifndef SHARKSSL_OPTIMIZED_SHA256_ASM
#define SHARKSSL_OPTIMIZED_SHA256_ASM                    0
#endif

/**
 * Enabling assembler SHA-384 and SHA-512 requires the target backend.
 * On x64, link SharkSslSha512_X64. Run-time selection requires BMI2,
 * SSSE3 and AVX with XMM and YMM state enabled by the OS. Otherwise
 * the constant-time C compressor is used. PSA consumers use their provider.
 */
#ifndef SHARKSSL_OPTIMIZED_SHA384_ASM
#define SHARKSSL_OPTIMIZED_SHA384_ASM                    0
#endif

/**
 * Enabling assembler optimized GHASH requires SharkSslCrypto_XX.s.
 * Constant-time x86/x64 and ARM64 assembler only, and only together with
 * SHARKSSL_OPTIMIZED_GCM_ASM.
 */
#ifndef SHARKSSL_OPTIMIZED_GHASH_ASM
#define SHARKSSL_OPTIMIZED_GHASH_ASM                     0
#endif

/**
 * Enabling the combined assembler AES-GCM block kernel requires
 * SharkSslCrypto_XX.s. Constant-time x86/x64 (AES-NI, PCLMULQDQ) and
 * ARM64 (AES-CE, PMULL, ASIMD) assembler only, together with
 * SHARKSSL_OPTIMIZED_GHASH_ASM. An x86/x64 processor without AES-NI and
 * PCLMULQDQ uses the constant-time software AES-GCM at run time.
 */
#ifndef SHARKSSL_OPTIMIZED_GCM_ASM
#define SHARKSSL_OPTIMIZED_GCM_ASM                       0
#endif

/**
 * Enabling the assembler AES block cipher requires SharkSslAes_XX.s:
 * AES-NI on x86/x64, AES-CE on ARM64 (with SharkSslCrypto_ARM64.c).
 * It serves SharkSslAesCtx: the block API, CBC, CTR and CCM. A processor
 * without the AES instructions uses the constant-time bitsliced AES at run
 * time. AES-GCM keeps its own selection, SHARKSSL_OPTIMIZED_GCM_ASM.
 */
#ifndef SHARKSSL_OPTIMIZED_AES_ASM
#define SHARKSSL_OPTIMIZED_AES_ASM                       0
#endif

/**
 * Enabling the VAES/VPCLMULQDQ AES-GCM backend requires the VAES
 * assembly file and its CPUID probe in addition to the AES-NI kernel.
 * Use SharkSslCrypto_X64_VAES.S for GCC ELF x64 or
 * SharkSslCrypto_X64_VAES.asm for Microsoft x64, together with the
 * matching port's SharkSslCrypto_X64_VAES_CPUID.c. Keep the probe on
 * the baseline ISA; CPU and OS support are checked at run time. See
 * \ref port_x64_gcc and \ref port_x64_msvc for build requirements.
 */
#ifndef SHARKSSL_OPTIMIZED_GCM_VAES_ASM
#define SHARKSSL_OPTIMIZED_GCM_VAES_ASM                  0
#endif

/**
 * The constant-time bitsliced AES on Advanced SIMD (NEON) registers,
 * AArch64 or AArch32, eight blocks per call: CTR, CBC decryption and the
 * software AES-GCM use it for three or more blocks. The software AES-GCM
 * also takes a NEON GHASH (PMULL.8B or VMULL.P8, four blocks per
 * reduction), unless SHARKSSL_AES_GCM_CT_M4_ASM selects the Cortex-M one
 * (AArch32; slower than the NEON GHASH). It is C with arm_neon.h
 * intrinsics in SharkSslCrypto.c, so no assembler file is needed, and it
 * serves the cores without the AES instructions (Cortex-A7, A9, A53, A72,
 * ...); a context that uses AES-CE through SHARKSSL_OPTIMIZED_AES_ASM or
 * SHARKSSL_OPTIMIZED_GCM_ASM does not reach it. Defaults to 1 when the
 * compiler targets little-endian AArch64 with Advanced SIMD, with IAR only
 * when SHARKSSL_ARM64_IAR_HAS_ASIMD is 1, and when GCC or Clang target
 * little-endian AArch32 with Advanced SIMD (-mfpu=neon, -march=armv7-a+simd,
 * __ARM_NEON). IAR enables NEON for every --cpu Cortex-A..., also for cores
 * built without it, so on AArch32 IAR needs SHARKSSL_AES_CT_NEON=1. Set 0
 * for the portable C.
 */
#ifndef SHARKSSL_AES_CT_NEON
#define SHARKSSL_AES_CT_NEON                             0
#endif

/**
 * ChaCha20 on Advanced SIMD (NEON), four blocks at a time, for
 * SHARKSSL_OPTIMIZED_CHACHA_ASM on Cortex-A in AArch32 state:
 * SharkSslChaCha_ARM32 of src/crypto/ARM32_GCC or ARM32_IAR runs the
 * groups of 256 bytes, the integer code of SharkSslCrypto_M3 (then named
 * sharkssl_arm32_chacha_int) the rest. GCC or Clang on Linux: on by
 * default, NEON is probed at run time, so the C needs no -mfpu=neon. IAR:
 * set 1 only if every processor that runs the image has NEON.
 */
#ifndef SHARKSSL_ARM32_CHACHA_NEON
#define SHARKSSL_ARM32_CHACHA_NEON                       0
#endif

/**
 * Poly1305 on Advanced SIMD (NEON), four blocks at a time, for
 * SHARKSSL_OPTIMIZED_POLY1305_ASM on Cortex-A in AArch32 state:
 * SharkSslPoly1305_ARM32 of src/crypto/ARM32_GCC or ARM32_IAR runs the
 * groups of 64 bytes of an input of 128 bytes or more, the integer code of
 * SharkSslCrypto_M3 (then named sharkssl_arm32_poly1305_int) the rest.
 * Defaults as for SHARKSSL_ARM32_CHACHA_NEON.
 */
#ifndef SHARKSSL_ARM32_POLY1305_NEON
#define SHARKSSL_ARM32_POLY1305_NEON                     0
#endif

/**
 * SHA-384 and SHA-512 on Advanced SIMD (NEON), for
 * SHARKSSL_OPTIMIZED_SHA384_ASM on Cortex-A in AArch32 state:
 * SharkSslSha512_ARM32 of src/crypto/ARM32_GCC or ARM32_IAR; without NEON
 * the integer code of SharkSslCrypto_M3 (then named
 * sharkssl_arm32_sha512_int) runs. Defaults as for
 * SHARKSSL_ARM32_CHACHA_NEON.
 */
#ifndef SHARKSSL_ARM32_SHA512_NEON
#define SHARKSSL_ARM32_SHA512_NEON                       0
#endif

/**
 * Post-quantum kernels on Advanced SIMD (NEON), for SHARKSSL_MLKEM_M4_ASM
 * and SHARKSSL_MLDSA_M4_ASM on Cortex-A in AArch32 state, from
 * src/crypto/ARM32_GCC or ARM32_IAR: with SHARKSSL_MLKEM_M4_ASM,
 * SharkSslKeccak_ARM32 runs SHA-3 and SHAKE for ML-KEM and ML-DSA (the
 * ML-DSA matrix sampler then keeps native lanes instead of bit planes) and
 * SharkSslMLKEM_ARM32 the ML-KEM transforms and products; with
 * SHARKSSL_MLDSA_M4_ASM, SharkSslMLDSA_ARM32 the ML-DSA transforms.
 * Without NEON the M4 code (SharkSslKeccak_M4, SharkSslMLKEM_M4,
 * SharkSslMLDSA_M4) runs. Defaults as for SHARKSSL_ARM32_CHACHA_NEON.
 */
#ifndef SHARKSSL_ARM32_PQC_NEON
#define SHARKSSL_ARM32_PQC_NEON                          0
#endif

/**
 * X25519 on Advanced SIMD (NEON), for SHARKSSL_X25519_ASM on Cortex-A in
 * AArch32 state: SharkSslX25519_ARM32 and SharkSslX25519_ARM32_Adapter of
 * src/crypto/ARM32_GCC compute the whole scalar multiplication, two field
 * elements per instruction; without NEON the Cortex-M4 code
 * (SharkSslX25519_M4) runs. Sets SHARKSSL_X25519_ASM_HOOK. The same
 * files are in src/crypto/ARM32_IAR. Defaults as for
 * SHARKSSL_ARM32_CHACHA_NEON.
 */
#ifndef SHARKSSL_ARM32_X25519_NEON
#define SHARKSSL_ARM32_X25519_NEON                       0
#endif

/**
 * Montgomery products on Advanced SIMD (NEON), for
 * SHARKSSL_OPTIMIZED_BIGINT_ASM on Cortex-A in AArch32 state: RSA, DHE and
 * the other modular exponentiations. SharkSslMonpro_ARM32 and
 * SharkSslMonpro_ARM32_Adapter of src/crypto/ARM32_GCC take
 * SharkSslBigInt_monpro for moduli of 16 to 128 words; shorter ones and
 * processors without NEON run the Cortex-M4 code (SharkSslBigInt_M4). The
 * same files are in src/crypto/ARM32_IAR. Off by default: on Cortex-A72
 * and A76 the integer code is as fast or faster for RSA-2048.
 */
#ifndef SHARKSSL_ARM32_MONPRO_NEON
#define SHARKSSL_ARM32_MONPRO_NEON                       0
#endif

/**
 * ESP32-P4 hardware acceleration.
 */

/**
 * Optional ESP32-P4 SHA-1 peripheral compression backend. Link
 * src/crypto/ESP32P4_GCC/SharkSslSha1_ESP32P4.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_SHA. Native SHA-1 must be enabled too.
 */
#ifndef SHARKSSL_ESP32P4_HW_SHA1
#define SHARKSSL_ESP32P4_HW_SHA1                         0
#endif

/**
 * Optional ESP32-P4 SHA-256 peripheral compression backend. Link
 * src/crypto/ESP32P4_GCC/SharkSslSha256_ESP32P4.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_SHA. The public SharkSSL hash context,
 * cloning, padding and HMAC behavior remain unchanged.
 */
#ifndef SHARKSSL_ESP32P4_HW_SHA256
#define SHARKSSL_ESP32P4_HW_SHA256                       0
#endif

/**
 * Optional ESP32-P4 SHA-384 peripheral compression backend. Link
 * src/crypto/ESP32P4_GCC/SharkSslSha384_ESP32P4.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_SHA. SHA-512 has a separate selector.
 */
#ifndef SHARKSSL_ESP32P4_HW_SHA384
#define SHARKSSL_ESP32P4_HW_SHA384                       0
#endif

/**
 * Optional ESP32-P4 SHA-512 peripheral compression backend. Link
 * src/crypto/ESP32P4_GCC/SharkSslSha512_ESP32P4.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_SHA. The native context stays copyable.
 */
#ifndef SHARKSSL_ESP32P4_HW_SHA512
#define SHARKSSL_ESP32P4_HW_SHA512                       0
#endif

/**
 * Optional ESP32-P4 AES-GCM peripheral backend for native SharkSSL GCM.
 * Link src/crypto/ESP32P4_GCC/SharkSslGcm_ESP32P4.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_GCM. The backend uses full hardware GCM
 * for DMA-capable messages of at least 256 bytes and keeps the native
 * constant-time software implementation for other messages. Build without
 * CONFIG_APP_BUILD_TYPE_PURE_RAM_APP, which forbids DMA allocations on P4.
 */
#ifndef SHARKSSL_ESP32P4_HW_GCM
#define SHARKSSL_ESP32P4_HW_GCM                          0
#endif

/**
 * Optional ESP32-P4 AES peripheral for native block and CBC APIs.
 * Link src/crypto/ESP32P4_GCC/SharkSslAes_ESP32P4.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_AES. AES-192 keeps the software path.
 */
#ifndef SHARKSSL_ESP32P4_HW_AES
#define SHARKSSL_ESP32P4_HW_AES                          0
#endif

/**
 * Optional ESP32-P4 constant-time ECC peripheral for P-256 point
 * multiplication. Link src/crypto/ESP32P4_GCC/SharkSslECC_ESP32P4.c
 * with ESP-IDF 6.1 and enable CONFIG_MBEDTLS_HARDWARE_ECC. Other curves
 * retain the native SharkSSL implementation.
 */
#ifndef SHARKSSL_ESP32P4_HW_P256
#define SHARKSSL_ESP32P4_HW_P256                         0
#endif

/**
 * ESP32-S3 hardware acceleration.
 */

/**
 * Optional ESP32-S3 SHA-1 peripheral compression backend. Link
 * src/crypto/ESP32S3_GCC/SharkSslSha1_ESP32S3.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_SHA. Native SHA-1 must be enabled too.
 */
#ifndef SHARKSSL_ESP32S3_HW_SHA1
#define SHARKSSL_ESP32S3_HW_SHA1                         0
#endif

/**
 * Optional ESP32-S3 SHA-256 peripheral compression backend. Link
 * src/crypto/ESP32S3_GCC/SharkSslSha256_ESP32S3.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_SHA. Native SHA-256 only.
 */
#ifndef SHARKSSL_ESP32S3_HW_SHA256
#define SHARKSSL_ESP32S3_HW_SHA256                       0
#endif

/**
 * Optional ESP32-S3 SHA-384 peripheral compression backend. Link
 * src/crypto/ESP32S3_GCC/SharkSslSha384_ESP32S3.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_SHA. Native SHA-384 only.
 */
#ifndef SHARKSSL_ESP32S3_HW_SHA384
#define SHARKSSL_ESP32S3_HW_SHA384                       0
#endif

/**
 * Optional ESP32-S3 SHA-512 peripheral compression backend. Link
 * src/crypto/ESP32S3_GCC/SharkSslSha512_ESP32S3.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_SHA. Native SHA-512 only.
 */
#ifndef SHARKSSL_ESP32S3_HW_SHA512
#define SHARKSSL_ESP32S3_HW_SHA512                       0
#endif

/**
 * Optional ESP32-S3 AES-128/256 CBC peripheral backend. Link
 * src/crypto/ESP32S3_GCC/SharkSslAes_ESP32S3.c with ESP-IDF 6.1 and
 * enable CONFIG_MBEDTLS_HARDWARE_AES. Other native AES modes retain
 * the bitsliced implementation.
 */
#ifndef SHARKSSL_ESP32S3_HW_AES_CBC
#define SHARKSSL_ESP32S3_HW_AES_CBC                      0
#endif

/**
 * Optional ESP32-S3 AES-128/256 single-block ECB peripheral backend.
 * Link src/crypto/ESP32S3_GCC/SharkSslAes_ESP32S3.c with ESP-IDF 6.1
 * and enable CONFIG_MBEDTLS_HARDWARE_AES.
 */
#ifndef SHARKSSL_ESP32S3_HW_AES_ECB
#define SHARKSSL_ESP32S3_HW_AES_ECB                      0
#endif

/**
 * Optional ESP32-S3 AES-128/256 GCM backend. AES-CTR uses the peripheral;
 * GHASH remains the fixed-access SharkSSL implementation. Link the S3 AES
 * adapter with ESP-IDF 6.1 and enable CONFIG_MBEDTLS_HARDWARE_AES.
 */
#ifndef SHARKSSL_ESP32S3_HW_GCM
#define SHARKSSL_ESP32S3_HW_GCM                          0
#endif

/**
 * Renesas RX72N TSIP TLS 1.3 server acceleration. Link SharkSslTls_TSIP.c
 * with the RX TSIP FIT driver. The application opens TSIP before use and
 * serializes all users of the peripheral over complete operations.
 * Uses protected session keys for P-256 / TLS_AES_128_GCM_SHA256 when the
 * server cache size is zero and post-handshake authentication is inactive.
 */
#ifndef SHARKSSL_RX_TSIP_TLS
#define SHARKSSL_RX_TSIP_TLS                             0
#endif

/**
 * Use TSIP AES-GCM for TLS 1.3 records after hybrid ML-KEM key exchange.
 * The software key schedule imports each traffic key through AES key wrap.
 * Enable TSIP_AES_128_KEY_WRAP and TSIP_AES_128_ECB_ENCRYPT in FIT.
 * Enable both FIT AES-256-GCM directions to also accelerate 256-bit keys.
 */
#ifndef SHARKSSL_RX_TSIP_HYBRID_GCM
#define SHARKSSL_RX_TSIP_HYBRID_GCM                      0
#endif

/** Use a TSIP-protected P-256 identity key for TLS CertificateVerify. */
#ifndef SHARKSSL_RX_TSIP_ECDSA
#define SHARKSSL_RX_TSIP_ECDSA                           0
#endif

/**
 * Setting this macro to 1 enables native sharkssl_rng use in a multithreaded
 * environment. Initialize the native RNG with at least 48 unpredictable
 * bytes through sharkssl_entropyEx before starting worker threads.
 */
#ifndef SHARKSSL_RNG_MULTITHREADED
#define SHARKSSL_RNG_MULTITHREADED                       1
#endif

/**
 * Select 1 to keep every optional field of the public structures
 * whatever the configuration, so that their layout does not depend
 * on the selected options
 */
#ifndef SHARKSSL_NOPACK
#define SHARKSSL_NOPACK                                  0
#endif

/** @} */ /* end group SharkSslCfg */

/* Resolve profiles before applying dependent defaults and checking the configuration. */
#if ((SHARKSSL_PQC_ONLY != 0) && (SHARKSSL_PQC_ONLY != 1))
#error SHARKSSL_PQC_ONLY must be 0 or 1
#endif

#if SHARKSSL_PQC_ONLY
#undef  SHARKSSL_TLS_1_2
#define SHARKSSL_TLS_1_2                                 0
#undef  SHARKSSL_TLS_1_3
#define SHARKSSL_TLS_1_3                                 1
#undef  SHARKSSL_ENABLE_PQC
#define SHARKSSL_ENABLE_PQC                              1
#undef  SHARKSSL_ENABLE_MLKEM_STANDALONE
#define SHARKSSL_ENABLE_MLKEM_STANDALONE                 1
#undef  SHARKSSL_USE_MLDSA
#define SHARKSSL_USE_MLDSA                               1
#undef  SHARKSSL_ENABLE_MLDSA_CERT
#define SHARKSSL_ENABLE_MLDSA_CERT                       1
#undef  SHARKSSL_ENABLE_MLDSA_SIGN
#define SHARKSSL_ENABLE_MLDSA_SIGN                       1
#undef  SHARKSSL_ENABLE_RSA
#define SHARKSSL_ENABLE_RSA                              0
#undef  SHARKSSL_ENABLE_RSA_API
#define SHARKSSL_ENABLE_RSA_API                          0
#undef  SHARKSSL_ENABLE_RSAKEY_CREATE
#define SHARKSSL_ENABLE_RSAKEY_CREATE                    0
#undef  SHARKSSL_ENABLE_RSA_PKCS1
#define SHARKSSL_ENABLE_RSA_PKCS1                        0
#undef  SHARKSSL_ENABLE_RSASSA_PSS
#define SHARKSSL_ENABLE_RSASSA_PSS                       0
#undef  SHARKSSL_ENABLE_RSA_OAEP
#define SHARKSSL_ENABLE_RSA_OAEP                         0
#undef  SHARKSSL_ENABLE_DHE_RSA
#define SHARKSSL_ENABLE_DHE_RSA                          0
#undef  SHARKSSL_ENABLE_ECDHE_RSA
#define SHARKSSL_ENABLE_ECDHE_RSA                        0
#undef  SHARKSSL_ENABLE_ECDHE_ECDSA
#define SHARKSSL_ENABLE_ECDHE_ECDSA                      0
#undef  SHARKSSL_ENABLE_ECDSA
#define SHARKSSL_ENABLE_ECDSA                            0
#undef  SHARKSSL_ENABLE_ECDSA_API
#define SHARKSSL_ENABLE_ECDSA_API                        0
#undef  SHARKSSL_ENABLE_EDDSA
#define SHARKSSL_ENABLE_EDDSA                            0
#undef  SHARKSSL_USE_ECC
#define SHARKSSL_USE_ECC                                 0
#undef  SHARKSSL_ENABLE_X25519_API
#define SHARKSSL_ENABLE_X25519_API                       0
#undef  SHARKSSL_ENABLE_SESSION_CACHE
#define SHARKSSL_ENABLE_SESSION_CACHE                    0
#endif  /* SHARKSSL_PQC_ONLY */

/* TLS requirements and protocol-dependent defaults. */
#if (SHARKSSL_USE_SHA_256 != 1)
#undef  SHARKSSL_USE_SHA_256
#define SHARKSSL_USE_SHA_256                             1
#endif
#if (SHARKSSL_TLS_1_3 && SHARKSSL_ENABLE_RSA)
#undef  SHARKSSL_ENABLE_RSASSA_PSS
#define SHARKSSL_ENABLE_RSASSA_PSS                       1
#endif
#if (!SHARKSSL_TLS_1_3)
#if (!defined(SHARKSSL_CFG_SET_ENABLE_HELLO_RETRY_REQUEST))
#undef  SHARKSSL_ENABLE_HELLO_RETRY_REQUEST
#define SHARKSSL_ENABLE_HELLO_RETRY_REQUEST              0
#endif
#undef  SHARKSSL_ENABLE_KEY_UPDATE
#define SHARKSSL_ENABLE_KEY_UPDATE                       0
#endif
#if (!SHARKSSL_TLS_1_2)
#if (SHARKSSL_TLS_1_3 || (!defined(SHARKSSL_CFG_SET_ENABLE_SECURE_RENEGOTIATION)))
#undef  SHARKSSL_ENABLE_SECURE_RENEGOTIATION
#define SHARKSSL_ENABLE_SECURE_RENEGOTIATION             0
#endif
#if SHARKSSL_TLS_1_3
#undef  SHARKSSL_ENABLE_DHE_RSA
#define SHARKSSL_ENABLE_DHE_RSA                          0
#endif
#endif

/* Native Ed25519 needs SHA-512. Composite profiles may omit Ed25519. */
#if (SHARKSSL_ENABLE_EDDSA && (!SHARKSSL_PSA_CONSUMER) && SHARKSSL_USE_ECC && \
     SHARKSSL_ECC_USE_CURVE25519 && (!SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT))
#undef  SHARKSSL_USE_SHA_512
#define SHARKSSL_USE_SHA_512                             1
#endif

/* Keep explicit sizes and optional features selected by the application. */
#if ((!defined(SHARKSSL_CFG_SET_MAX_HANDSHAKE_LENGTH)) && SHARKSSL_ENABLE_MLDSA_CERT)
#undef  SHARKSSL_MAX_HANDSHAKE_LENGTH
#define SHARKSSL_MAX_HANDSHAKE_LENGTH                    0x00006000UL
#endif
#if ((!defined(SHARKSSL_CFG_SET_USE_MLDSA)) && SHARKSSL_ENABLE_MLDSA_CERT && (!SHARKSSL_PQC_ONLY))
#undef  SHARKSSL_USE_MLDSA
#define SHARKSSL_USE_MLDSA                               1
#endif
#if ((!defined(SHARKSSL_CFG_SET_ENABLE_CERT_KEYUSAGE)) && SHARKSSL_ENABLE_SIGNER_CHAIN)
#undef  SHARKSSL_ENABLE_CERT_KEYUSAGE
#define SHARKSSL_ENABLE_CERT_KEYUSAGE                    1
#endif
#if ((!defined(SHARKSSL_CFG_SET_ENABLE_AES_CMAC)) && (!SHARKSSL_USE_AES_128) && (!SHARKSSL_USE_AES_256))
#undef  SHARKSSL_ENABLE_AES_CMAC
#define SHARKSSL_ENABLE_AES_CMAC                         0
#endif
#if ((!defined(SHARKSSL_CFG_SET_CHECK_DATE)) && defined(SHARKSSL_BA) && (!defined(__DOXYGEN__)))
#undef  SHARKSSL_CHECK_DATE
#define SHARKSSL_CHECK_DATE                              1
#endif
#if ((!defined(SHARKSSL_CFG_SET_UNALIGNED_ACCESS)) && defined(UNALIGNED_ACCESS))
#undef  SHARKSSL_UNALIGNED_ACCESS
#define SHARKSSL_UNALIGNED_ACCESS                        1
#endif

#if SHARKSSL_MLKEM_M4_ASM
#if (!defined(SHARKSSL_CFG_SET_OPTIMIZED_MLKEM_ASM))
#undef  SHARKSSL_OPTIMIZED_MLKEM_ASM
#define SHARKSSL_OPTIMIZED_MLKEM_ASM                     1
#endif
#if (!defined(SHARKSSL_CFG_SET_OPTIMIZED_KECCAK_ASM))
#undef  SHARKSSL_OPTIMIZED_KECCAK_ASM
#define SHARKSSL_OPTIMIZED_KECCAK_ASM                    1
#endif
#endif

/** \cond INTERNAL_MLKEM_DEFAULTS */
/* A legacy selection overrides the PQC default except in PQC-only builds. */
#if (SHARKSSL_PQC_ONLY || (defined(SHARKSSL_USE_MLKEM) && SHARKSSL_USE_MLKEM) || \
     ((!defined(SHARKSSL_USE_MLKEM)) && SHARKSSL_ENABLE_PQC))
#if (!(SHARKSSL_USE_MLKEM512 || SHARKSSL_USE_MLKEM768 || SHARKSSL_USE_MLKEM1024))
#undef  SHARKSSL_USE_MLKEM768
#define SHARKSSL_USE_MLKEM768                            1
#undef  SHARKSSL_USE_MLKEM1024
#define SHARKSSL_USE_MLKEM1024                           1
#endif
#endif

#undef  SHARKSSL_USE_MLKEM
/** \endcond */

/**
 * Indicates whether the build includes any ML-KEM parameter set.
 * See \ref shark_config_use_mlkem for the legacy build option and its defaults.
 */
#define SHARKSSL_USE_MLKEM                               (SHARKSSL_USE_MLKEM512 || SHARKSSL_USE_MLKEM768 || SHARKSSL_USE_MLKEM1024)

/**
 * The GNU and IAR Thumb-2 P-256 and X25519 files also support
 * little-endian Armv8-M Mainline without DSP. Use the same selection
 * for C and assembly. Armv7-M retains its separate backend.
 */
#if (defined(__GNUC__) && (!defined(__ICCARM__)) && defined(__ARM_ARCH_8M_MAIN__) && defined(__thumb__) && defined(__ARM_ARCH_ISA_THUMB) && (__ARM_ARCH_ISA_THUMB == 2) && defined(__ARMEL__) && (!defined(__ARM_FEATURE_DSP)))
#define SHARKSSL_ARM_M_ECC_NODSP                         1
#elif ((defined(__ICCARM__) || defined(__IAR_SYSTEMS_ASM__)) && defined(__ARM_PROFILE_M__) && defined(__ARM8M_MAINLINE__) && (__CORE__ == __ARM8M_MAINLINE__) && __LITTLE_ENDIAN__ && (!defined(__ARM_FEATURE_DSP)))
#define SHARKSSL_ARM_M_ECC_NODSP                         1
#else
#define SHARKSSL_ARM_M_ECC_NODSP                         0
#endif

/**
 * GCC or Clang for an A-profile core with Thumb-2 (ARMv7-A, or ARMv8-A in
 * AArch32 state), little-endian. These cores have the DSP instructions and
 * run the Cortex-M4 assembly unchanged; the assembly checks below accept
 * them. The C may be compiled in Thumb (-mthumb) or Arm state (-marm): the
 * assembly files select Thumb themselves, and calls between the states
 * interwork (BLX, BX). IAR: --cpu Cortex-A... in AArch32 state, the C
 * compiled with --thumb or --arm.
 */
#if (defined(__GNUC__) && (!defined(__ICCARM__)) && defined(__ARM_ARCH_ISA_THUMB) && (__ARM_ARCH_ISA_THUMB == 2) && defined(__ARM_ARCH_PROFILE) && (__ARM_ARCH_PROFILE == 'A') && defined(__ARM_FEATURE_DSP) && (!defined(__aarch64__)) && (!defined(__ARMEB__)))
#define SHARKSSL_ARM_A_THUMB2_DSP                        1
#elif ((defined(__IAR_SYSTEMS_ASM__) || defined(__ICCARM__)) && defined(__ARM_ARCH_PROFILE) && (__ARM_ARCH_PROFILE == 'A') && defined(__ARM_FEATURE_DSP) && (!defined(__aarch64__)) && defined(__LITTLE_ENDIAN__) && __LITTLE_ENDIAN__)
#define SHARKSSL_ARM_A_THUMB2_DSP                        1
#else
#define SHARKSSL_ARM_A_THUMB2_DSP                        0
#endif

#if (defined(__GNUC__) && defined(__thumb__) && defined(__ARM_ARCH_8M_MAIN__) && defined(__ARM_FEATURE_DSP) && (!defined(__ICCARM__)))
#define SHARKSSL_GNU_ARMV8M_MAIN_DSP                     1
#else
#define SHARKSSL_GNU_ARMV8M_MAIN_DSP                     0
#endif

/* Match the target defaults in both C and assembly builds. */
#if ((defined(__x86_64__) || defined(_M_X64)) && (!defined(_M_ARM64EC)))
#if (!defined(SHARKSSL_CFG_SET_X25519_FIXED_BASE))
#undef  SHARKSSL_X25519_FIXED_BASE
#define SHARKSSL_X25519_FIXED_BASE                       2
#endif
#if ((!defined(SHARKSSL_CFG_SET_ECC_P256_COMB_SPLIT)) && SHARKSSL_ECC_P256_ASM)
#undef  SHARKSSL_ECC_P256_COMB_SPLIT
#define SHARKSSL_ECC_P256_COMB_SPLIT                     1
#endif
#endif

#if (defined(__ARM_ARCH_PROFILE) && (__ARM_ARCH_PROFILE == 'M'))
#if (!defined(SHARKSSL_CFG_SET_ECC_P256_FAST_VERIFY))
#undef  SHARKSSL_ECC_P256_FAST_VERIFY
#define SHARKSSL_ECC_P256_FAST_VERIFY                    1
#endif
#if (!defined(SHARKSSL_CFG_SET_ECC_P384_FAST_VERIFY))
#undef  SHARKSSL_ECC_P384_FAST_VERIFY
#define SHARKSSL_ECC_P384_FAST_VERIFY                    1
#endif
#elif ((defined(__x86_64__) || defined(_M_X64)) && (!defined(_M_ARM64EC)))
#if ((!defined(SHARKSSL_CFG_SET_ECC_P256_FAST_VERIFY)) && SHARKSSL_ECC_P256_ASM)
#undef  SHARKSSL_ECC_P256_FAST_VERIFY
#define SHARKSSL_ECC_P256_FAST_VERIFY                    1
#endif
#if ((!defined(SHARKSSL_CFG_SET_ECC_P384_FAST_VERIFY)) && SHARKSSL_ECC_P384_ASM)
#undef  SHARKSSL_ECC_P384_FAST_VERIFY
#define SHARKSSL_ECC_P384_FAST_VERIFY                    1
#endif
#endif

/* IAR AArch64 requires an explicit ASIMD guarantee from the port. */
#if (!defined(SHARKSSL_CFG_SET_AES_CT_NEON))
#if (defined(__aarch64__) && defined(__ARM_NEON) && (!defined(__AARCH64EB__)))
#if ((!defined(__ICCARM__)) || (defined(SHARKSSL_ARM64_IAR_HAS_ASIMD) && SHARKSSL_ARM64_IAR_HAS_ASIMD))
#undef  SHARKSSL_AES_CT_NEON
#define SHARKSSL_AES_CT_NEON                             1
#endif
#elif (defined(__GNUC__) && (!defined(__ICCARM__)) && defined(__arm__) && defined(__ARM_NEON) && defined(__ARMEL__))
#undef  SHARKSSL_AES_CT_NEON
#define SHARKSSL_AES_CT_NEON                             1
#endif
#endif

#if (SHARKSSL_ARM_A_THUMB2_DSP && defined(__GNUC__) && (!defined(__ICCARM__)) && defined(__linux__))
#if (!defined(SHARKSSL_CFG_SET_ARM32_CHACHA_NEON))
#undef  SHARKSSL_ARM32_CHACHA_NEON
#define SHARKSSL_ARM32_CHACHA_NEON                       1
#endif
#if (!defined(SHARKSSL_CFG_SET_ARM32_POLY1305_NEON))
#undef  SHARKSSL_ARM32_POLY1305_NEON
#define SHARKSSL_ARM32_POLY1305_NEON                     1
#endif
#if (!defined(SHARKSSL_CFG_SET_ARM32_SHA512_NEON))
#undef  SHARKSSL_ARM32_SHA512_NEON
#define SHARKSSL_ARM32_SHA512_NEON                       1
#endif
#if (!defined(SHARKSSL_CFG_SET_ARM32_PQC_NEON))
#undef  SHARKSSL_ARM32_PQC_NEON
#define SHARKSSL_ARM32_PQC_NEON                          1
#endif
#if (!defined(SHARKSSL_CFG_SET_ARM32_X25519_NEON))
#undef  SHARKSSL_ARM32_X25519_NEON
#define SHARKSSL_ARM32_X25519_NEON                       1
#endif
#endif
#if (SHARKSSL_ARM32_X25519_NEON && SHARKSSL_X25519_ASM && (!defined(SHARKSSL_X25519_ASM_HOOK)))
#define SHARKSSL_X25519_ASM_HOOK                         1
#endif

/* Discard the temporary input flags. */
#undef  SHARKSSL_CFG_SET_ENABLE_HELLO_RETRY_REQUEST
#undef  SHARKSSL_CFG_SET_ENABLE_SECURE_RENEGOTIATION
#undef  SHARKSSL_CFG_SET_MAX_HANDSHAKE_LENGTH
#undef  SHARKSSL_CFG_SET_ENABLE_AES_CMAC
#undef  SHARKSSL_CFG_SET_USE_MLDSA
#undef  SHARKSSL_CFG_SET_OPTIMIZED_MLKEM_ASM
#undef  SHARKSSL_CFG_SET_OPTIMIZED_KECCAK_ASM
#undef  SHARKSSL_CFG_SET_ENABLE_CERT_KEYUSAGE
#undef  SHARKSSL_CFG_SET_CHECK_DATE
#undef  SHARKSSL_CFG_SET_UNALIGNED_ACCESS
#undef  SHARKSSL_CFG_SET_ECC_P256_COMB_SPLIT
#undef  SHARKSSL_CFG_SET_ECC_P256_FAST_VERIFY
#undef  SHARKSSL_CFG_SET_ECC_P384_FAST_VERIFY
#undef  SHARKSSL_CFG_SET_X25519_FIXED_BASE
#undef  SHARKSSL_CFG_SET_AES_CT_NEON
#undef  SHARKSSL_CFG_SET_ARM32_CHACHA_NEON
#undef  SHARKSSL_CFG_SET_ARM32_POLY1305_NEON
#undef  SHARKSSL_CFG_SET_ARM32_SHA512_NEON
#undef  SHARKSSL_CFG_SET_ARM32_PQC_NEON
#undef  SHARKSSL_CFG_SET_ARM32_X25519_NEON

/* Standalone identities use the selected backend. Composites always use native EdDSA. */
#define SHARKSSL_NATIVE_ED25519                          (SHARKSSL_ENABLE_EDDSA && (!SHARKSSL_PSA_CONSUMER) && SHARKSSL_USE_ECC && SHARKSSL_ECC_USE_CURVE25519 && SHARKSSL_USE_SHA_512)
#define SHARKSSL_NATIVE_ED448                            (SHARKSSL_ENABLE_EDDSA && (!SHARKSSL_PSA_CONSUMER) && SHARKSSL_USE_ECC && SHARKSSL_ECC_USE_CURVE448)
#define SHARKSSL_NATIVE_EDDSA                            (SHARKSSL_NATIVE_ED25519 || SHARKSSL_NATIVE_ED448)
#define SHARKSSL_HAS_ED25519                             (SHARKSSL_NATIVE_ED25519 || (SHARKSSL_ENABLE_EDDSA && SHARKSSL_PSA_CONSUMER))
#define SHARKSSL_HAS_ED448                               (SHARKSSL_NATIVE_ED448 || (SHARKSSL_ENABLE_EDDSA && SHARKSSL_PSA_CONSUMER))
#define SHARKSSL_HAS_EDDSA                               (SHARKSSL_HAS_ED25519 || SHARKSSL_HAS_ED448)
#define SHARKSSL_HAS_X509                                (SHARKSSL_ENABLE_RSA || SHARKSSL_ENABLE_ECDSA || SHARKSSL_HAS_EDDSA || SHARKSSL_ENABLE_MLDSA_CERT)

#if (!SHARKSSL_NATIVE_EDDSA)
#undef  SHARKSSL_ENABLE_EDDSA_API
#define SHARKSSL_ENABLE_EDDSA_API                        0
#endif

/* RFC 10073 profiles available with the selected algorithms and hashes. */
#define SHARKSSL_HAS_MLDSA_ECC_CERT                      (SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT && SHARKSSL_USE_ECC)
#define SHARKSSL_HAS_MLDSA_P256_CERT                     (SHARKSSL_HAS_MLDSA_ECC_CERT && SHARKSSL_ENABLE_ECDSA && SHARKSSL_ECC_USE_SECP256R1 && SHARKSSL_USE_SHA_256)
#define SHARKSSL_HAS_MLDSA_P384_CERT                     (SHARKSSL_HAS_MLDSA_ECC_CERT && SHARKSSL_ENABLE_ECDSA && SHARKSSL_ECC_USE_SECP384R1 && SHARKSSL_USE_SHA_384 && SHARKSSL_USE_SHA_512)
#define SHARKSSL_HAS_MLDSA_P521_CERT                     (SHARKSSL_HAS_MLDSA_ECC_CERT && SHARKSSL_ENABLE_ECDSA && SHARKSSL_ECC_USE_SECP521R1 && SHARKSSL_USE_SHA_512)
#define SHARKSSL_HAS_MLDSA_BP256_CERT                    (SHARKSSL_HAS_MLDSA_ECC_CERT && SHARKSSL_ENABLE_ECDSA && SHARKSSL_ECC_USE_BRAINPOOLP256R1 && SHARKSSL_USE_SHA_256 && SHARKSSL_USE_SHA_512)
#define SHARKSSL_HAS_MLDSA_BP384_CERT                    (SHARKSSL_HAS_MLDSA_ECC_CERT && SHARKSSL_ENABLE_ECDSA && SHARKSSL_ECC_USE_BRAINPOOLP384R1 && SHARKSSL_USE_SHA_384 && SHARKSSL_USE_SHA_512)
#define SHARKSSL_HAS_MLDSA_ECDSA_CERT                    (SHARKSSL_HAS_MLDSA_P256_CERT || SHARKSSL_HAS_MLDSA_P384_CERT || SHARKSSL_HAS_MLDSA_P521_CERT || SHARKSSL_HAS_MLDSA_BP256_CERT || SHARKSSL_HAS_MLDSA_BP384_CERT)
#define SHARKSSL_HAS_MLDSA_ED25519_CERT                  (SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT && SHARKSSL_NATIVE_ED25519)
#define SHARKSSL_HAS_MLDSA_ED448_CERT                    (SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT && SHARKSSL_NATIVE_ED448)
#define SHARKSSL_HAS_MLDSA_EDDSA_CERT                    (SHARKSSL_HAS_MLDSA_ED25519_CERT || SHARKSSL_HAS_MLDSA_ED448_CERT)
#define SHARKSSL_HAS_MLDSA_EDDSA_SIGN                    (SHARKSSL_HAS_MLDSA_EDDSA_CERT && SHARKSSL_ENABLE_MLDSA_SIGN)
#define SHARKSSL_HAS_MLDSA_ECDSA_KEYGEN                  (SHARKSSL_ENABLE_ECCKEY_CREATE && SHARKSSL_ENABLE_MLDSA_SIGN && SHARKSSL_HAS_MLDSA_ECDSA_CERT && (!SHARKSSL_ECDSA_ONLY_VERIFY))
#define SHARKSSL_HAS_MLDSA_EDDSA_KEYGEN                  (SHARKSSL_ENABLE_ECCKEY_CREATE && SHARKSSL_HAS_MLDSA_EDDSA_SIGN)
#define SHARKSSL_HAS_MLDSA_RSA_CERT                      (SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT && SHARKSSL_ENABLE_RSA && (SHARKSSL_ENABLE_RSASSA_PSS || SHARKSSL_ENABLE_RSA_PKCS1))
#define SHARKSSL_HAS_MLDSA_RSA2048_CERT                  (SHARKSSL_HAS_MLDSA_RSA_CERT && SHARKSSL_USE_SHA_256)
#define SHARKSSL_HAS_MLDSA_RSA3072_CERT                  (SHARKSSL_HAS_MLDSA_RSA2048_CERT && SHARKSSL_USE_SHA_512)
#define SHARKSSL_HAS_MLDSA_RSA4096_CERT                  (SHARKSSL_HAS_MLDSA_RSA_CERT && SHARKSSL_USE_SHA_384 && SHARKSSL_USE_SHA_512)

#define SHARKSSL_EDDSA_DERIVE                            (SHARKSSL_NATIVE_EDDSA && (SHARKSSL_ENABLE_EDDSA_API || SHARKSSL_TLS_1_3 || SHARKSSL_ENABLE_CSR_CREATION || SHARKSSL_ENABLE_CSR_SIGNING || SHARKSSL_HAS_MLDSA_EDDSA_KEYGEN))
#define SHARKSSL_EDDSA_SIGN                              (SHARKSSL_EDDSA_DERIVE || SHARKSSL_HAS_MLDSA_EDDSA_SIGN)
#define SHARKSSL_HAS_KECCAK                              (SHARKSSL_USE_SHAKE || SHARKSSL_USE_MLKEM || SHARKSSL_USE_MLDSA || SHARKSSL_NATIVE_ED448)
#define SHARKSSL_TLS_ECDH                                (SHARKSSL_ENABLE_ECDHE_RSA || SHARKSSL_ENABLE_ECDHE_ECDSA || (SHARKSSL_TLS_1_3 && SHARKSSL_USE_ECC && SHARKSSL_HAS_EDDSA))

/* Configuration checks. */
/**
 * Automatic certificate cloning - always enabled
 */
#ifdef SHARKSSL_ENABLE_CLONE_CERTINFO
#if (!SHARKSSL_ENABLE_CLONE_CERTINFO)
#error SHARKSSL_ENABLE_CLONE_CERTINFO is now enabled by default - please remove its #define
#endif
#endif

#if (SHARKSSL_ENABLE_SIGNER_CHAIN && ((!SHARKSSL_ENABLE_CERT_KEYUSAGE) || (!(SHARKSSL_ENABLE_RSA || SHARKSSL_ENABLE_ECDSA))))
#error SHARKSSL_ENABLE_SIGNER_CHAIN requires certificate KeyUsage and RSA or ECDSA
#endif
#if ((SHARKSSL_ENABLE_PQC != 0) && (SHARKSSL_ENABLE_PQC != 1))
#error SHARKSSL_ENABLE_PQC must be 0 or 1
#endif
#if ((SHARKSSL_ENABLE_MLKEM_STANDALONE != 0) && (SHARKSSL_ENABLE_MLKEM_STANDALONE != 1))
#error SHARKSSL_ENABLE_MLKEM_STANDALONE must be 0 or 1
#endif
#if (SHARKSSL_ENABLE_MLKEM_STANDALONE && (!SHARKSSL_ENABLE_PQC))
#error SHARKSSL_ENABLE_MLKEM_STANDALONE requires SHARKSSL_ENABLE_PQC
#endif
#if (SHARKSSL_ENABLE_SECP256R1MLKEM512 && (!(SHARKSSL_ENABLE_PQC && SHARKSSL_USE_MLKEM512 && SHARKSSL_ECC_USE_SECP256R1) || SHARKSSL_PQC_ONLY))
#error SecP256r1MLKEM512 requires TLS hybrid groups, secp256r1 and ML-KEM-512
#endif
#if (SHARKSSL_ENABLE_PQC && (!SHARKSSL_USE_MLKEM))
#error SHARKSSL_ENABLE_PQC requires at least one ML-KEM parameter set
#endif
#if ((SHARKSSL_USE_SHAKE != 0) && (SHARKSSL_USE_SHAKE != 1))
#error SHARKSSL_USE_SHAKE must be 0 or 1
#endif
#if ((SHARKSSL_USE_MLDSA != 0) && (SHARKSSL_USE_MLDSA != 1))
#error SHARKSSL_USE_MLDSA must be 0 or 1
#endif
#if (SHARKSSL_OPTIMIZED_MLDSA_ASM && ((!defined(__x86_64__) && !defined(_M_X64)) || (SHARKSSL_OPTIMIZED_MLDSA_ASM != 1)))
#error SHARKSSL_OPTIMIZED_MLDSA_ASM requires x64 and a value of 0 or 1
#endif
#if (SHARKSSL_MLDSA_NEON && ((!defined(__aarch64__)) || (!defined(__ARM_NEON)) || defined(__AARCH64EB__) || (SHARKSSL_MLDSA_NEON != 1)))
#error SHARKSSL_MLDSA_NEON requires little-endian AArch64 with Advanced SIMD and a value of 0 or 1
#endif
#if (SHARKSSL_MLDSA_MVE && ((!defined(__ARM_FEATURE_MVE)) || (!(__ARM_FEATURE_MVE & 1)) || defined(__ARMEB__) || (SHARKSSL_MLDSA_MVE != 1)))
#error SHARKSSL_MLDSA_MVE requires little-endian Arm with integer MVE and a value of 0 or 1
#endif
#if SHARKSSL_MLDSA_M4_ASM
#if (defined(__ICCARM__) || defined(__IAR_SYSTEMS_ASM__))
#if ((((!defined(__ARM_PROFILE_M__)) || (__CORE__ != __ARM7EM__)) && (!SHARKSSL_ARM_A_THUMB2_DSP)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN) || (SHARKSSL_MLDSA_M4_ASM != 1))
#error SHARKSSL_MLDSA_M4_ASM requires little-endian Cortex-M4/M7 or Cortex-A, and a value of 0 or 1
#endif
#elif (((!defined(__ARM_ARCH_7EM__)) && (!SHARKSSL_GNU_ARMV8M_MAIN_DSP) && (!SHARKSSL_ARM_A_THUMB2_DSP)) || ((!defined(__thumb__)) && (!SHARKSSL_ARM_A_THUMB2_DSP)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN) || (SHARKSSL_MLDSA_M4_ASM != 1))
#error SHARKSSL_MLDSA_M4_ASM requires little-endian Cortex-M4/M7, Cortex-M33 with DSP (GNU) or Thumb-2 Cortex-A, and a value of 0 or 1
#endif
#endif
#if (SHARKSSL_MLDSA_P4_PIE && ((__riscv_xlen != 32) || (__riscv_xespv < 2001000) || defined(__riscv_abi_rve) || (SHARKSSL_MLDSA_P4_PIE != 1)))
#error SHARKSSL_MLDSA_P4_PIE requires RV32 with xespv2p1, full integer registers and a value of 0 or 1
#endif
#if (SHARKSSL_MLDSA_RX_ASM && ((SHARKSSL_MLDSA_RX_ASM != 1) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN) || ((!defined(__RX__)) && (!defined(__ICCRX__))) || ((!defined(__RXv3__)) && (!defined(__RXV3)))))
#error SHARKSSL_MLDSA_RX_ASM requires little-endian RXv3 with GCC or IAR and a value of 0 or 1
#endif
#if (SHARKSSL_MLDSA_S3_ASM && ((SHARKSSL_MLDSA_S3_ASM != 1) || (!defined(__XTENSA__)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN)))
#error SHARKSSL_MLDSA_S3_ASM requires little-endian ESP32-S3 Xtensa and a value of 0 or 1
#endif
#if (SHARKSSL_MLDSA_MIPS_ASM && ((SHARKSSL_MLDSA_MIPS_ASM != 1) || (__mips != 32) || \
     (__mips_isa_rev < 2) || (__mips_isa_rev >= 6) || (!defined(_ABIO32)) || (_MIPS_SIM != _ABIO32) || \
     defined(__mips16) || defined(__mips_micromips)))
#error SHARKSSL_MLDSA_MIPS_ASM requires MIPS32 Release 2 through 5, standard o32 code and a value of 0 or 1
#endif
#if (SHARKSSL_MLDSA_RV32_ASM && ((SHARKSSL_MLDSA_RV32_ASM != 1) || (__riscv_xlen != 32) || \
     ((!defined(__riscv_mul)) && (!defined(__riscv_zmmul))) || defined(__riscv_e) || defined(__riscv_abi_rve)))
#error SHARKSSL_MLDSA_RV32_ASM requires RV32 with M or Zmmul, full integer registers and a value of 0 or 1
#endif
#if (SHARKSSL_MLDSA_RV32_ASM && SHARKSSL_MLDSA_P4_PIE)
#error Select one ML-DSA backend for RISC-V
#endif
#if ((SHARKSSL_PSA_AEAD_ONLY != 0) && (SHARKSSL_PSA_AEAD_ONLY != 1))
#error SHARKSSL_PSA_AEAD_ONLY must be 0 or 1
#endif

#if ((SHARKSSL_PSA_COMPACT_KDF != 0) && (SHARKSSL_PSA_COMPACT_KDF != 1))
#error SHARKSSL_PSA_COMPACT_KDF must be 0 or 1
#endif
#if ((SHARKSSL_PSA_ENABLE_CHACHA20_POLY1305 != 0) && (SHARKSSL_PSA_ENABLE_CHACHA20_POLY1305 != 1))
#error SHARKSSL_PSA_ENABLE_CHACHA20_POLY1305 must be 0 or 1
#endif
#if ((SHARKSSL_PSA_ENABLE_AES_GCM != 0) && (SHARKSSL_PSA_ENABLE_AES_GCM != 1))
#error SHARKSSL_PSA_ENABLE_AES_GCM must be 0 or 1
#endif
#if ((SHARKSSL_PSA_ENABLE_AES_CCM != 0) && (SHARKSSL_PSA_ENABLE_AES_CCM != 1))
#error SHARKSSL_PSA_ENABLE_AES_CCM must be 0 or 1
#endif
#if ((SHARKSSL_PSA_NXP_ELS != 0) && (SHARKSSL_PSA_NXP_ELS != 1))
#error SHARKSSL_PSA_NXP_ELS must be 0 or 1
#endif
#if ((SHARKSSL_PSA_NXP_PKC != 0) && (SHARKSSL_PSA_NXP_PKC != 1))
#error SHARKSSL_PSA_NXP_PKC must be 0 or 1
#endif
#if (SHARKSSL_PSA_NXP_ELS || SHARKSSL_PSA_NXP_PKC)
#if SHARKSSL_PSA_CONSUMER
#error Select the NXP accelerators in the PSA provider build only
#endif
#if ((!defined(SHARKSSL_PSA_SINGLE_THREAD)) || (!SHARKSSL_PSA_SINGLE_THREAD))
#error The NXP provider requires serialized access with SHARKSSL_PSA_SINGLE_THREAD
#endif
#endif
#if ((SHARKSSL_MLDSA_SMALL_MEMORY_VERIFY != 0) && (SHARKSSL_MLDSA_SMALL_MEMORY_VERIFY != 1))
#error SHARKSSL_MLDSA_SMALL_MEMORY_VERIFY must be 0 or 1
#endif
#if ((SHARKSSL_MLDSA_SIGN_CACHE_MATRIX != 0) && (SHARKSSL_MLDSA_SIGN_CACHE_MATRIX != 1))
#error SHARKSSL_MLDSA_SIGN_CACHE_MATRIX must be 0 or 1
#endif
#if ((SHARKSSL_ENABLE_MLDSA_CERT != 0) && (SHARKSSL_ENABLE_MLDSA_CERT != 1))
#error SHARKSSL_ENABLE_MLDSA_CERT must be 0 or 1
#endif
#if ((SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT != 0) && (SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT != 1))
#error SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT must be 0 or 1
#endif
#if (SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT && (!SHARKSSL_ENABLE_MLDSA_CERT))
#error SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT requires native ML-DSA certificates
#endif
#if ((SHARKSSL_ENABLE_MLDSA_SIGN != 0) && (SHARKSSL_ENABLE_MLDSA_SIGN != 1))
#error SHARKSSL_ENABLE_MLDSA_SIGN must be 0 or 1
#endif
#if ((SHARKSSL_PSA_ENABLE_MLDSA_SIGN != 0) && (SHARKSSL_PSA_ENABLE_MLDSA_SIGN != 1))
#error SHARKSSL_PSA_ENABLE_MLDSA_SIGN must be 0 or 1
#endif
#if (SHARKSSL_PSA_ENABLE_MLDSA_SIGN && ((!SHARKSSL_USE_MLDSA) || SHARKSSL_PSA_CONSUMER))
#error SHARKSSL_PSA_ENABLE_MLDSA_SIGN requires native SHARKSSL_USE_MLDSA
#endif
#if (SHARKSSL_ENABLE_MLDSA_SIGN && SHARKSSL_PSA_CONSUMER_STRICT_IDENTITY)
#error Native ML-DSA signing is incompatible with SHARKSSL_PSA_CONSUMER_STRICT_IDENTITY
#endif
#if (SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT && SHARKSSL_PSA_CONSUMER)
#error SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT requires native classical signature algorithms
#endif
#if (SHARKSSL_ENABLE_MLDSA_SIGN && ((!SHARKSSL_ENABLE_MLDSA_CERT) || (!SHARKSSL_USE_MLDSA) || \
     ((SHARKSSL_SSL_CLIENT_CODE || SHARKSSL_SSL_SERVER_CODE) && (!SHARKSSL_TLS_1_3)) || \
     ((!SHARKSSL_SSL_CLIENT_CODE) && (!SHARKSSL_SSL_SERVER_CODE) && (!SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT))))
#error SHARKSSL_ENABLE_MLDSA_SIGN requires native ML-DSA certificates and either TLS 1.3 or standalone composite signing
#endif
#if (SHARKSSL_ENABLE_MLDSA_CERT && (!SHARKSSL_USE_MLDSA))
#error SHARKSSL_ENABLE_MLDSA_CERT requires native ML-DSA and the native X.509 parser
#endif
#if (SHARKSSL_PQC_ONLY && (SHARKSSL_PSA_CONSUMER || SHARKSSL_RFC_9846_CONFORMANCE_PROFILE))
#error SHARKSSL_PQC_ONLY requires native TLS and excludes the RFC 9846 conformance profile
#endif
#if SHARKSSL_USE_MLKEM
#if ((SHARKSSL_MLKEM_M4_ASM != 0) && (SHARKSSL_MLKEM_M4_ASM != 1))
#error SHARKSSL_MLKEM_M4_ASM must be 0 or 1
#endif
#if (SHARKSSL_OPTIMIZED_MLKEM_ASM != 0) && (SHARKSSL_OPTIMIZED_MLKEM_ASM != 1)
#error SHARKSSL_OPTIMIZED_MLKEM_ASM must be 0 or 1
#endif
#if SHARKSSL_MLKEM_M4_ASM && (!SHARKSSL_OPTIMIZED_MLKEM_ASM)
#error SHARKSSL_MLKEM_M4_ASM includes the polynomial assembly kernels
#endif
#endif  /* SHARKSSL_USE_MLKEM */
#if SHARKSSL_HAS_KECCAK
#if ((SHARKSSL_KECCAK_FAST_C != 0) && (SHARKSSL_KECCAK_FAST_C != 1))
#error SHARKSSL_KECCAK_FAST_C must be 0 or 1
#endif
#if ((SHARKSSL_OPTIMIZED_KECCAK_ASM != 0) && (SHARKSSL_OPTIMIZED_KECCAK_ASM != 1))
#error SHARKSSL_OPTIMIZED_KECCAK_ASM must be 0 or 1
#endif
#if SHARKSSL_MLKEM_M4_ASM && (!SHARKSSL_OPTIMIZED_KECCAK_ASM)
#error SHARKSSL_MLKEM_M4_ASM includes the Keccak assembly kernel
#endif
#if SHARKSSL_OPTIMIZED_KECCAK_ASM && SHARKSSL_KECCAK_FAST_C
#error SHARKSSL_OPTIMIZED_KECCAK_ASM and SHARKSSL_KECCAK_FAST_C are exclusive
#endif
#endif  /* SHARKSSL_HAS_KECCAK */
#if SHARKSSL_ENABLE_PQC
#if (!SHARKSSL_TLS_1_3)
#error SHARKSSL_ENABLE_PQC requires TLS 1.3
#endif
#if ((!SHARKSSL_PQC_ONLY) && ((!SHARKSSL_USE_ECC) || (!(SHARKSSL_ECC_USE_CURVE25519 || SHARKSSL_ECC_USE_SECP256R1))))
#error SHARKSSL_ENABLE_PQC requires ECC and X25519 or secp256r1
#endif
#endif

#if ((SHARKSSL_ECC_P256_ASM != 0) && (SHARKSSL_ECC_P256_ASM != 1))
#error SHARKSSL_ECC_P256_ASM must be 0 or 1
#endif

#if ((SHARKSSL_ECC_P256_ASM_COMPACT != 0) && (SHARKSSL_ECC_P256_ASM_COMPACT != 1))
#error SHARKSSL_ECC_P256_ASM_COMPACT must be 0 or 1
#endif

#if ((SHARKSSL_ECC_P384_ASM != 0) && (SHARKSSL_ECC_P384_ASM != 1))
#error SHARKSSL_ECC_P384_ASM must be 0 or 1
#endif

#if ((SHARKSSL_ECC_P384_ASM_COMPACT != 0) && (SHARKSSL_ECC_P384_ASM_COMPACT != 1))
#error SHARKSSL_ECC_P384_ASM_COMPACT must be 0 or 1
#endif

#if ((SHARKSSL_ECC_FIXED_BASE_COMB != 0) && (SHARKSSL_ECC_FIXED_BASE_COMB != 1))
#error SHARKSSL_ECC_FIXED_BASE_COMB must be 0 or 1
#endif

#if ((SHARKSSL_ECC_SMALL_FOOTPRINT != 0) && (SHARKSSL_ECC_SMALL_FOOTPRINT != 1))
#error SHARKSSL_ECC_SMALL_FOOTPRINT must be 0 or 1
#endif

#if ((SHARKSSL_ECC_WINDOW_CACHE_DOUBLES != 0) && (SHARKSSL_ECC_WINDOW_CACHE_DOUBLES != 1))
#error SHARKSSL_ECC_WINDOW_CACHE_DOUBLES must be 0 or 1
#endif

#if ((SHARKSSL_ECC_P384_WINDOW_STACK != 0) && (SHARKSSL_ECC_P384_WINDOW_STACK != 1))
#error SHARKSSL_ECC_P384_WINDOW_STACK must be 0 or 1
#endif

#if ((SHARKSSL_ECC_P256_WINDOW_STACK != 0) && (SHARKSSL_ECC_P256_WINDOW_STACK != 1))
#error SHARKSSL_ECC_P256_WINDOW_STACK must be 0 or 1
#endif

#if ((SHARKSSL_ECC_COMB_STACK != 0) && (SHARKSSL_ECC_COMB_STACK != 1))
#error SHARKSSL_ECC_COMB_STACK must be 0 or 1
#endif

#if ((SHARKSSL_ECC_P256_COMB_SPLIT != 0) && (SHARKSSL_ECC_P256_COMB_SPLIT != 1))
#error SHARKSSL_ECC_P256_COMB_SPLIT must be 0 or 1
#endif

#if ((SHARKSSL_ECC_P384_FAST_VERIFY != 0) && (SHARKSSL_ECC_P384_FAST_VERIFY != 1))
#error SHARKSSL_ECC_P384_FAST_VERIFY must be 0 or 1
#endif

#if ((SHARKSSL_ECC_P256_FAST_VERIFY != 0) && (SHARKSSL_ECC_P256_FAST_VERIFY != 1))
#error SHARKSSL_ECC_P256_FAST_VERIFY must be 0 or 1
#endif

#if ((SHARKSSL_ECC_P384_VERIFY_STACK != 0) && (SHARKSSL_ECC_P384_VERIFY_STACK != 1))
#error SHARKSSL_ECC_P384_VERIFY_STACK must be 0 or 1
#endif

#if ((SHARKSSL_ECC_P256_VERIFY_STACK != 0) && (SHARKSSL_ECC_P256_VERIFY_STACK != 1))
#error SHARKSSL_ECC_P256_VERIFY_STACK must be 0 or 1
#endif

#if ((SHARKSSL_MAX_HANDSHAKE_LENGTH == 0) || (SHARKSSL_MAX_HANDSHAKE_LENGTH > 0x00FFFFFFUL))
#error SHARKSSL_MAX_HANDSHAKE_LENGTH must be in the range 1..0x00FFFFFF
#endif

#if (SHARKSSL_DHE_MIN_PRIME_BITS < 1024)
#error SHARKSSL_DHE_MIN_PRIME_BITS must be at least 1024
#endif

#if (SHARKSSL_OPTIMIZED_BIGINT_ASM && SHARKSSL_OPTIMIZED_BIGINT_WORD_ASM)
#error Select only one BigInt assembly backend
#endif

/**
 * Native private-key BigInt operations require timing resistance.
 * A legacy SHARKSSL_BIGINT_TIMING_RESISTANT=0 configuration is rejected.
 */
#if (defined(SHARKSSL_BIGINT_TIMING_RESISTANT) && (!SHARKSSL_BIGINT_TIMING_RESISTANT))
#error SHARKSSL_BIGINT_TIMING_RESISTANT=0 is no longer supported
#endif

/**
 * Native ECC private-key operations are always timing resistant.
 * A legacy SHARKSSL_ECC_TIMING_RESISTANT=0 configuration is rejected.
 */
#if (defined(SHARKSSL_ECC_TIMING_RESISTANT) && (!SHARKSSL_ECC_TIMING_RESISTANT))
#error SHARKSSL_ECC_TIMING_RESISTANT=0 is no longer supported
#endif

/**
 * TLS 1.3 sanity \#defines
 */
#if (SHARKSSL_ENABLE_KEY_UPDATE && SHARKSSL_ENABLE_AES_GCM)
#if ((SHARKSSL_TLS_1_3_AES_GCM_KEY_UPDATE_THRESHOLD == 0) || (SHARKSSL_TLS_1_3_AES_GCM_KEY_UPDATE_THRESHOLD > 0x00800000UL))
#error SHARKSSL_TLS_1_3_AES_GCM_KEY_UPDATE_THRESHOLD must be in the range 1..2^23
#endif
#endif

#if SHARKSSL_TLS_1_3
#if ((!SHARKSSL_PQC_ONLY) && (!SHARKSSL_ECC_USE_SECP256R1))
#error TLS 1.3 requires NIST curve secp256r1
#endif
#if (0 == SHARKSSL_USE_AES_128)
#error TLS 1.3 requires AES 128
#endif
#if (0 == SHARKSSL_USE_SHA_256)
#error TLS 1.3 requires SHA 256
#endif
#endif  /* SHARKSSL_TLS_1_3 */

#if (SHARKSSL_ENABLE_MLDSA_COMPOSITE_CERT && !(SHARKSSL_HAS_MLDSA_ECDSA_CERT || SHARKSSL_HAS_MLDSA_EDDSA_CERT || \
      SHARKSSL_HAS_MLDSA_RSA2048_CERT || SHARKSSL_HAS_MLDSA_RSA4096_CERT))
#error Composite certificates require at least one supported ECDSA, EdDSA or RSA profile and its hashes
#endif

#if SHARKSSL_RFC_9846_CONFORMANCE_PROFILE
#if (!SHARKSSL_TLS_1_3)
#error SHARKSSL_RFC_9846_CONFORMANCE_PROFILE requires SHARKSSL_TLS_1_3
#endif
#if ((!SHARKSSL_SSL_CLIENT_CODE) && (!SHARKSSL_SSL_SERVER_CODE))
#error SHARKSSL_RFC_9846_CONFORMANCE_PROFILE requires a TLS client or server role
#endif
#if ((!SHARKSSL_USE_AES_128) || (!SHARKSSL_ENABLE_AES_GCM) || (!SHARKSSL_USE_SHA_256))
#error SHARKSSL_RFC_9846_CONFORMANCE_PROFILE requires TLS_AES_128_GCM_SHA256
#endif
#if ((!SHARKSSL_ENABLE_RSA) || (!SHARKSSL_ENABLE_RSA_PKCS1) || (!SHARKSSL_ENABLE_RSASSA_PSS))
#error SHARKSSL_RFC_9846_CONFORMANCE_PROFILE requires RSA PKCS1 and RSASSA-PSS SHA-256 signatures
#endif
#if ((!SHARKSSL_USE_ECC) || (!SHARKSSL_ENABLE_ECDSA) || (!SHARKSSL_ECC_USE_SECP256R1))
#error SHARKSSL_RFC_9846_CONFORMANCE_PROFILE requires ECDSA and ECDHE with secp256r1
#endif
#if (!SHARKSSL_ENABLE_SNI)
#error SHARKSSL_RFC_9846_CONFORMANCE_PROFILE requires Server Name Indication
#endif
#if (!SHARKSSL_ENABLE_HELLO_RETRY_REQUEST)
#error SHARKSSL_RFC_9846_CONFORMANCE_PROFILE requires HelloRetryRequest
#endif
#if (!SHARKSSL_ENABLE_KEY_UPDATE)
#error SHARKSSL_RFC_9846_CONFORMANCE_PROFILE requires TLS 1.3 KeyUpdate
#endif
#endif  /* SHARKSSL_RFC_9846_CONFORMANCE_PROFILE */

/**
 * The native cryptographic RNG is SHA-256 Hash_DRBG (SP 800-90A Rev. 1).
 * PSA consumers use the selected provider's RNG instead. There is no
 * separate algorithm selector for the native generator.
 */
#if ((defined(SHARKSSL_USE_RNG_TINYMT) && SHARKSSL_USE_RNG_TINYMT) || (defined(SHARKSSL_USE_RNG_FORTUNA) && SHARKSSL_USE_RNG_FORTUNA))
#error TinyMT and Fortuna have been removed; native SharkSSL uses SHA-256 Hash_DRBG
#endif

#if ((SHARKSSL_X25519_DEDICATED != 0) && (SHARKSSL_X25519_DEDICATED != 1))
#error SHARKSSL_X25519_DEDICATED must be 0 or 1
#endif

#if SHARKSSL_X25519_MVE
#if ((SHARKSSL_X25519_MVE != 1) || (!SHARKSSL_X25519_ASM) || (!SHARKSSL_X25519_DEDICATED) || (!SHARKSSL_ECC_USE_CURVE25519))
#error SHARKSSL_X25519_MVE requires X25519 assembly and a value of 0 or 1
#endif
#if (defined(__ICCARM__) || defined(__IAR_SYSTEMS_ASM__))
#if ((!defined(__ARM_PROFILE_M__)) || (!defined(__ARM_FEATURE_MVE)) || (!(__ARM_FEATURE_MVE & 1)) || (!defined(__ARM_FEATURE_DSP)) || (!__LITTLE_ENDIAN__))
#error SHARKSSL_X25519_MVE requires little-endian Cortex-M with DSP and integer MVE enabled in IAR
#endif
#else
/* GCC 13 also identifies Cortex-M85 as Armv8-M Mainline. Check MVE in the .S file. */
#if ((!defined(__GNUC__)) || ((!defined(__ARM_ARCH_8M_MAIN__)) && (!defined(__ARM_ARCH_8_1M_MAIN__))) || (!defined(__ARM_FEATURE_DSP)) || (!defined(__ARMEL__)))
#error SHARKSSL_X25519_MVE requires little-endian Armv8-M Mainline with DSP and GNU assembly
#endif
#endif
#endif

#if ((SHARKSSL_X25519_FIXED_BASE < 0) || (SHARKSSL_X25519_FIXED_BASE > 2))
#error SHARKSSL_X25519_FIXED_BASE must be 0, 1 or 2
#endif

/**
 * The native software AES is constant time: SharkSslAesCtx (block
 * encryption and decryption, CBC, CTR, CCM, the PSA AES ciphers and key
 * wrap) and AES-GCM use a fixed-access bitsliced AES, and AES-GCM a
 * fixed-access GHASH. No key or data value selects a memory address, a
 * branch or a shift count, and no AES lookup table is linked. CTR, CBC
 * decryption, CCM and GCM process two blocks per bitsliced call.
 * SHARKSSL_AES_CIPHER_LOOP_UNROLL selects the faster (1) or the smaller (0)
 * code. The assembler helper options below accelerate this implementation;
 * the x86/x64 (AES-NI, PCLMULQDQ, VAES) and ARM64 (AES-CE, PMULL, ASIMD)
 * assembler AES-GCM is constant time too. Hardware AES backends have their
 * own security properties.
 * Table-based software AES/GHASH is not supported. Configurations selecting
 * SHARKSSL_AES_SOFTWARE_CT=0 or SHARKSSL_AES_GCM_SOFTWARE_CT=0 are rejected.
 * See \ref SharkSslAcceleration for backend selection and timing scope.
 */
#if ((defined(SHARKSSL_AES_SOFTWARE_CT) && (!SHARKSSL_AES_SOFTWARE_CT)) || \
     (defined(SHARKSSL_AES_GCM_SOFTWARE_CT) && (!SHARKSSL_AES_GCM_SOFTWARE_CT)))
#error The table AES and GHASH have been removed: remove SHARKSSL_AES_SOFTWARE_CT and SHARKSSL_AES_GCM_SOFTWARE_CT
#endif

/* Check the AES assembler and PSA consumer options after all TLS options are resolved. */
#if SHARKSSL_AES_CT_KEY_ASM
/* An instruction-set check: ARMv7E-M or ARMv8-M Mainline, with or without DSP. */
#if (defined(__ICCARM__) || defined(__IAR_SYSTEMS_ASM__))
#if ((((!defined(__ARM_PROFILE_M__)) || ((__CORE__ != __ARM7EM__) && (__CORE__ != __ARM8M_MAINLINE__) && (__CORE__ != __ARM8EM_MAINLINE__))) && (!SHARKSSL_ARM_A_THUMB2_DSP)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_AES_CT_KEY_ASM requires little-endian Cortex-M4/M7/M33/M85 or Cortex-A, and GCC or IAR (Thumb on Cortex-M)
#endif
#elif (((!defined(__ARM_ARCH_7EM__)) && (!defined(__ARM_ARCH_8M_MAIN__)) && (!defined(__ARM_ARCH_8_1M_MAIN__)) && (!SHARKSSL_ARM_A_THUMB2_DSP)) || (!defined(__GNUC__)) || ((!defined(__thumb__)) && (!SHARKSSL_ARM_A_THUMB2_DSP)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_AES_CT_KEY_ASM requires little-endian Cortex-M4/M7/M33/M85 or Cortex-A, and GCC or IAR (Thumb on Cortex-M)
#endif
#endif
#if SHARKSSL_AES_GCM_CT_M4_ASM
/**
 * GCC 13 identifies M85 as ARMv8-M Mainline (Clang 18 as ARMv8.1-M Mainline)
 * with the ARMv8.1-M BTI feature.
 * IAR identifies M4/M7 as __ARM7EM__ and M85 as __ARM8EM_MAINLINE__ with BTI.
 * This is an instruction-set check, not a requirement to enable BTI at run time.
 */
#if (defined(__ICCARM__) || defined(__IAR_SYSTEMS_ASM__))
#if ((((!defined(__ARM_PROFILE_M__)) || ((__CORE__ != __ARM7EM__) && ((__CORE__ != __ARM8EM_MAINLINE__) || (!defined(__ARM_FEATURE_BTI))))) && (!SHARKSSL_ARM_A_THUMB2_DSP)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_AES_GCM_CT_M4_ASM requires little-endian Cortex-M4/M7/M85 or Cortex-A, and GCC or IAR (Thumb on Cortex-M)
#endif
#elif (((!defined(__ARM_ARCH_7EM__)) && (!SHARKSSL_GNU_ARMV8M_MAIN_DSP) && (((!defined(__ARM_ARCH_8M_MAIN__)) && (!defined(__ARM_ARCH_8_1M_MAIN__))) || (!defined(__ARM_FEATURE_BTI))) && (!SHARKSSL_ARM_A_THUMB2_DSP)) || (!defined(__GNUC__)) || ((!defined(__thumb__)) && (!SHARKSSL_ARM_A_THUMB2_DSP)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_AES_GCM_CT_M4_ASM requires little-endian Cortex-M4/M7/M85, Cortex-M33 with DSP (GNU) or Cortex-A
#endif
#endif
#if SHARKSSL_AES_GCM_CT_MVE_ASM
#if SHARKSSL_AES_GCM_CT_M4_ASM
#error SHARKSSL_AES_GCM_CT_MVE_ASM and SHARKSSL_AES_GCM_CT_M4_ASM are exclusive
#endif
/**
 * Only Cortex-M85 is accepted (see SHARKSSL_AES_GCM_CT_M4_ASM). GCC does not
 * define __ARM_FEATURE_MVE with -mfloat-abi=soft, so the C code is not
 * required to use MVE; the GCC assembly file enables MVE itself.
 */
#if (defined(__ICCARM__) || defined(__IAR_SYSTEMS_ASM__))
#if ((!defined(__ARM_PROFILE_M__)) || (__CORE__ != __ARM8EM_MAINLINE__) || (!defined(__ARM_FEATURE_BTI)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_AES_GCM_CT_MVE_ASM requires little-endian Cortex-M85 and GCC Thumb or IAR
#endif
#elif (((!defined(__ARM_ARCH_8M_MAIN__)) && (!defined(__ARM_ARCH_8_1M_MAIN__))) || (!defined(__ARM_FEATURE_BTI)) || (!defined(__GNUC__)) || (!defined(__thumb__)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_AES_GCM_CT_MVE_ASM requires little-endian Cortex-M85 and GCC Thumb or IAR
#endif
#endif
#if SHARKSSL_AES_GCM_CT_RX_EMULU
#if ((!SHARKSSL_ENABLE_AES_GCM) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN) || ((!defined(__RX__)) && (!defined(__ICCRX__))) || ((!defined(__RXv3__)) && (!defined(__RXV3))))
#error SHARKSSL_AES_GCM_CT_RX_EMULU requires little-endian RXv3, GCC or IAR, and AES-GCM
#endif
#if (SHARKSSL_AES_GCM_CT_M4_ASM || SHARKSSL_AES_GCM_CT_MVE_ASM)
#error SHARKSSL_AES_GCM_CT_RX_EMULU is exclusive with Cortex-M GHASH helpers
#endif
#endif
#if (SHARKSSL_OPTIMIZED_GCM_ASM != SHARKSSL_OPTIMIZED_GHASH_ASM)
#error SHARKSSL_OPTIMIZED_GCM_ASM and SHARKSSL_OPTIMIZED_GHASH_ASM must be enabled together
#endif
/* ESP32-P4 backend controls. */
#if SHARKSSL_ESP32P4_HW_GCM && ((!SHARKSSL_ENABLE_AES_GCM) || (!defined(__riscv)))
#error SHARKSSL_ESP32P4_HW_GCM requires AES-GCM and the ESP32-P4 RISC-V build
#endif
#if SHARKSSL_ESP32P4_HW_AES && (((!SHARKSSL_USE_AES_128) && (!SHARKSSL_USE_AES_256)) || SHARKSSL_PSA_CONSUMER_STANDALONE_AES || (!defined(__riscv)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32P4_HW_AES requires native AES-128 or AES-256 on little-endian ESP32-P4 RISC-V
#endif
#if SHARKSSL_ESP32P4_HW_P256 && ((!SHARKSSL_USE_ECC) || (!SHARKSSL_ECC_USE_SECP256R1) || (!defined(__riscv)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32P4_HW_P256 requires P-256 ECC on little-endian ESP32-P4 RISC-V
#endif
#if SHARKSSL_ESP32P4_HW_SHA1 && ((!SHARKSSL_USE_SHA1) || SHARKSSL_PSA_CONSUMER || (!defined(__riscv)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32P4_HW_SHA1 requires native SHA-1 on little-endian ESP32-P4 RISC-V
#endif
#if SHARKSSL_ESP32P4_HW_SHA256 && ((!SHARKSSL_USE_SHA_256) || SHARKSSL_PSA_CONSUMER || SHARKSSL_OPTIMIZED_SHA256_ASM || (!defined(__riscv)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32P4_HW_SHA256 requires native SHA-256 on little-endian ESP32-P4 RISC-V
#endif
#if SHARKSSL_ESP32P4_HW_SHA384 && ((!SHARKSSL_USE_SHA_384) || SHARKSSL_PSA_CONSUMER || SHARKSSL_OPTIMIZED_SHA384_ASM || (!defined(__riscv)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32P4_HW_SHA384 requires native SHA-384 on little-endian ESP32-P4 RISC-V
#endif
#if SHARKSSL_ESP32P4_HW_SHA512 && ((!SHARKSSL_USE_SHA_512) || SHARKSSL_PSA_CONSUMER || SHARKSSL_OPTIMIZED_SHA384_ASM || (!defined(__riscv)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32P4_HW_SHA512 requires native SHA-512 on little-endian ESP32-P4 RISC-V
#endif

/* ESP32-S3 backend controls. */
#if SHARKSSL_ESP32S3_HW_SHA1 && ((!SHARKSSL_USE_SHA1) || SHARKSSL_PSA_CONSUMER || (!defined(__XTENSA__)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32S3_HW_SHA1 requires native SHA-1 on little-endian ESP32-S3 Xtensa
#endif
#if SHARKSSL_ESP32S3_HW_SHA256 && ((!SHARKSSL_USE_SHA_256) || SHARKSSL_PSA_CONSUMER || SHARKSSL_OPTIMIZED_SHA256_ASM || (!defined(__XTENSA__)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32S3_HW_SHA256 requires native SHA-256 on little-endian ESP32-S3 Xtensa
#endif
#if SHARKSSL_ESP32S3_HW_SHA384 && ((!SHARKSSL_USE_SHA_384) || SHARKSSL_PSA_CONSUMER || SHARKSSL_OPTIMIZED_SHA384_ASM || (!defined(__XTENSA__)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32S3_HW_SHA384 requires native SHA-384 on little-endian ESP32-S3 Xtensa
#endif
#if SHARKSSL_ESP32S3_HW_SHA512 && ((!SHARKSSL_USE_SHA_512) || SHARKSSL_PSA_CONSUMER || SHARKSSL_OPTIMIZED_SHA384_ASM || (!defined(__XTENSA__)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32S3_HW_SHA512 requires native SHA-512 on little-endian ESP32-S3 Xtensa
#endif
#if SHARKSSL_ESP32S3_HW_AES_CBC && ((!SHARKSSL_ENABLE_AES_CBC) || ((!SHARKSSL_USE_AES_128) && (!SHARKSSL_USE_AES_256)) || SHARKSSL_PSA_CONSUMER_STANDALONE_AES || (!defined(__XTENSA__)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32S3_HW_AES_CBC requires native AES-CBC on little-endian ESP32-S3 Xtensa
#endif
#if SHARKSSL_ESP32S3_HW_AES_ECB && (((!SHARKSSL_USE_AES_128) && (!SHARKSSL_USE_AES_256)) || SHARKSSL_PSA_CONSUMER_STANDALONE_AES || (!defined(__XTENSA__)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32S3_HW_AES_ECB requires native AES on little-endian ESP32-S3 Xtensa
#endif
#if SHARKSSL_ESP32S3_HW_GCM && ((!SHARKSSL_ENABLE_AES_GCM) || ((!SHARKSSL_USE_AES_128) && (!SHARKSSL_USE_AES_256)) || SHARKSSL_PSA_CONSUMER_STANDALONE_AES || (!defined(__XTENSA__)) || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_ESP32S3_HW_GCM requires native AES-GCM on little-endian ESP32-S3 Xtensa
#endif

/* Renesas RX TSIP backend controls. */
#if SHARKSSL_RX_TSIP_TLS && ((!SHARKSSL_SSL_SERVER_CODE) || (!SHARKSSL_TLS_1_3) || (!SHARKSSL_ENABLE_AES_GCM) || (!SHARKSSL_USE_AES_128) || (!SHARKSSL_ECC_USE_SECP256R1) || SHARKSSL_PSA_CONSUMER || (BA_BYTE_ORDER != BA_BYTE_ORDER_LITTLE_ENDIAN))
#error SHARKSSL_RX_TSIP_TLS requires a native little-endian TLS 1.3 server with P-256 and AES-128-GCM
#endif

#if (SHARKSSL_RX_TSIP_HYBRID_GCM && ((!SHARKSSL_RX_TSIP_TLS) || (!SHARKSSL_ENABLE_PQC)))
#error SHARKSSL_RX_TSIP_HYBRID_GCM requires SHARKSSL_RX_TSIP_TLS and SHARKSSL_ENABLE_PQC
#endif

#if (SHARKSSL_RX_TSIP_ECDSA && ((!SHARKSSL_RX_TSIP_TLS) || (!SHARKSSL_ENABLE_ECDSA)))
#error SHARKSSL_RX_TSIP_ECDSA requires SHARKSSL_RX_TSIP_TLS and ECDSA
#endif

/* Cross-target backend exclusions. */
#if (SHARKSSL_ESP32P4_HW_SHA1 && SHARKSSL_ESP32S3_HW_SHA1)
#error Select only one ESP32 SHA-1 peripheral backend
#endif
#if SHARKSSL_ESP32P4_HW_SHA256 && SHARKSSL_ESP32S3_HW_SHA256
#error Select only one ESP32 SHA-256 peripheral backend
#endif
#if SHARKSSL_ESP32P4_HW_SHA384 && SHARKSSL_ESP32S3_HW_SHA384
#error Select only one ESP32 SHA-384 peripheral backend
#endif
#if SHARKSSL_ESP32P4_HW_SHA512 && SHARKSSL_ESP32S3_HW_SHA512
#error Select only one ESP32 SHA-512 peripheral backend
#endif
#if SHARKSSL_ESP32P4_HW_AES && SHARKSSL_ESP32S3_HW_AES_CBC
#error Select only one ESP32 AES peripheral backend
#endif
#if SHARKSSL_ESP32P4_HW_AES && SHARKSSL_ESP32S3_HW_AES_ECB
#error Select only one ESP32 AES peripheral backend
#endif
#if SHARKSSL_ESP32P4_HW_GCM && SHARKSSL_ESP32S3_HW_GCM
#error Select only one ESP32 GCM peripheral backend
#endif
#if (SHARKSSL_OPTIMIZED_GCM_VAES_ASM && (!SHARKSSL_OPTIMIZED_GCM_ASM))
#error SHARKSSL_OPTIMIZED_GCM_VAES_ASM requires SHARKSSL_OPTIMIZED_GCM_ASM
#endif
#if ((SHARKSSL_OPTIMIZED_GCM_ASM || SHARKSSL_OPTIMIZED_GCM_VAES_ASM) &&      (SHARKSSL_AES_GCM_CT_M4_ASM || SHARKSSL_AES_GCM_CT_MVE_ASM || SHARKSSL_AES_GCM_CT_RX_EMULU))
#error The x86/x64, ARM64 and ARMv8-A AArch32 assembler AES-GCM excludes Cortex-M and RX GHASH helpers
#endif
#if (SHARKSSL_OPTIMIZED_AES_ASM && SHARKSSL_PSA_CONSUMER_STANDALONE_AES)
#error SHARKSSL_OPTIMIZED_AES_ASM does not apply to the standalone PSA AES
#endif
#if (SHARKSSL_PSA_CONSUMER_STRICT_IDENTITY && (!SHARKSSL_PSA_CONSUMER))
#error SHARKSSL_PSA_CONSUMER_STRICT_IDENTITY requires the PSA consumer
#endif
#if (SHARKSSL_PSA_CONSUMER_PKCS8_KEY_HANDLE && ((!SHARKSSL_PSA_CONSUMER) || (!SHARKSSL_ENABLE_ENCRYPTED_PKCS8_SUPPORT) || (!SHARKSSL_ENABLE_PEM_API)))
#error SHARKSSL_PSA_CONSUMER_PKCS8_KEY_HANDLE requires the PSA consumer and encrypted PKCS#8 PEM support
#endif
#if (SHARKSSL_PSA_CONSUMER_SECRET_HANDLES && ((!SHARKSSL_PSA_CONSUMER) || (!SHARKSSL_TLS_1_3)))
#error SHARKSSL_PSA_CONSUMER_SECRET_HANDLES requires the TLS 1.3 PSA consumer
#endif
#if (SHARKSSL_PSA_CONSUMER_HYBRID_HANDLES && ((!SHARKSSL_PSA_CONSUMER_SECRET_HANDLES) || (!SHARKSSL_ENABLE_PQC)))
#error SHARKSSL_PSA_CONSUMER_HYBRID_HANDLES requires PQC and SHARKSSL_PSA_CONSUMER_SECRET_HANDLES
#endif
#if (SHARKSSL_PSA_CONSUMER_NO_SECRET_EXPORT && (!SHARKSSL_PSA_CONSUMER_SECRET_HANDLES))
#error SHARKSSL_PSA_CONSUMER_NO_SECRET_EXPORT requires SHARKSSL_PSA_CONSUMER_SECRET_HANDLES
#endif
#if (SHARKSSL_PSA_CONSUMER_NO_SECRET_EXPORT && SHARKSSL_ENABLE_PQC && (!SHARKSSL_PSA_CONSUMER_HYBRID_HANDLES) && (!SHARKSSL_ENABLE_MLKEM_STANDALONE))
#error The PSA no-export profile requires standalone ML-KEM or hybrid handle support when PQC is enabled
#endif
#if (SHARKSSL_PSA_CONSUMER_STANDALONE_AES && (!SHARKSSL_PSA_CONSUMER))
#error SHARKSSL_PSA_CONSUMER_STANDALONE_AES requires the PSA consumer
#endif
#if (SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20 && ((!SHARKSSL_PSA_CONSUMER) || (!SHARKSSL_USE_CHACHA20)))
#error SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20 requires the PSA consumer and ChaCha20
#endif
#if (SHARKSSL_USE_SHA_224 && (!SHARKSSL_PSA_CONSUMER))
#error SHARKSSL_USE_SHA_224 requires the PSA consumer
#endif

#if SHARKSSL_PSA_CONSUMER
#if ((!SHARKSSL_TLS_1_2) && (!SHARKSSL_TLS_1_3))
#error SHARKSSL_PSA_CONSUMER requires TLS 1.2 or TLS 1.3
#endif
#if ((!SHARKSSL_SSL_CLIENT_CODE) && (!SHARKSSL_SSL_SERVER_CODE))
#error SHARKSSL_PSA_CONSUMER requires a TLS client or server role
#endif
#if ((!SHARKSSL_USE_AES_128) || (!SHARKSSL_ENABLE_AES_GCM) || (!SHARKSSL_USE_SHA_256))
#error SHARKSSL_PSA_CONSUMER requires AES-128-GCM and SHA-256
#endif
#if ((!SHARKSSL_PSA_CONSUMER_STANDALONE_AES) && (SHARKSSL_USE_AES_192 || SHARKSSL_ENABLE_AES_CCM || SHARKSSL_ENABLE_AES_CBC || SHARKSSL_ENABLE_AES_CTR_MODE))
#error SHARKSSL_PSA_CONSUMER standalone AES modes require SHARKSSL_PSA_CONSUMER_STANDALONE_AES
#endif
#if (SHARKSSL_USE_CHACHA20 != SHARKSSL_USE_POLY1305)
#error SHARKSSL_PSA_CONSUMER requires ChaCha20 and Poly1305 together
#endif
#if SHARKSSL_USE_MD5
#error SHARKSSL_PSA_CONSUMER does not support MD5
#endif
#if ((!SHARKSSL_USE_ECC) || (!SHARKSSL_ECC_USE_SECP256R1) || (!SHARKSSL_ENABLE_ECDSA) || (!SHARKSSL_ENABLE_ECDHE_ECDSA))
#error SHARKSSL_PSA_CONSUMER requires ECDHE-ECDSA with P-256
#endif
#if (SHARKSSL_TLS_1_3 && (!SHARKSSL_ENABLE_HELLO_RETRY_REQUEST))
#error SHARKSSL_PSA_CONSUMER requires HelloRetryRequest
#endif
#if (SHARKSSL_TLS_1_3 && SHARKSSL_ECC_USE_CURVE25519 && (!SHARKSSL_TLS_1_3_INITIAL_KEY_SHARE_X25519_ONLY))
#error SHARKSSL_PSA_CONSUMER requires a single initial X25519 key share when X25519 is enabled
#endif
#if (SHARKSSL_ENABLE_RSA_API || SHARKSSL_ENABLE_RSA_OAEP || SHARKSSL_ENABLE_DHE_RSA)
#error SHARKSSL_PSA_CONSUMER excludes RSA encryption and DHE_RSA
#endif
#if (SHARKSSL_ENABLE_RSA && ((!SHARKSSL_ENABLE_RSA_PKCS1) || (!SHARKSSL_ENABLE_RSASSA_PSS)))
#error SHARKSSL_PSA_CONSUMER RSA requires PKCS1 certificate signatures and RSA-PSS
#endif
#if SHARKSSL_ENABLE_ECDSA_API
#error SHARKSSL_PSA_CONSUMER excludes standalone ECDSA
#endif
#if (SHARKSSL_ENABLE_POST_HANDSHAKE_AUTH && ((!SHARKSSL_ENABLE_CLIENT_AUTH) || (!SHARKSSL_SSL_SERVER_CODE)))
#error SHARKSSL_PSA_CONSUMER post-handshake auth requires client auth and server code
#endif
#endif  /* SHARKSSL_PSA_CONSUMER */

#endif
