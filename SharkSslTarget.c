/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 Mako Server
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: SharkSslTarget.c 7038 2026-11-30 20:47:21Z wini $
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

/*
 *   Preprocess only, with the selected compiler and target flags. Never execute.
 */

/* Respect explicit command-line and SharkSSL_opts.h optimization settings. */
#include <TargConfig.h>
#include "SharkSSL_opts.h"
/* Distinguish application choices from the defaults in SharkSSL_cfg.h. */
#ifdef SHARKSSL_OPTIMIZED_AES_ASM
SHARKSSL_MAKE_AES_DEFINED
#if SHARKSSL_OPTIMIZED_AES_ASM
SHARKSSL_MAKE_AES_REQUIRED
#endif
#endif
#ifdef SHARKSSL_OPTIMIZED_GCM_ASM
SHARKSSL_MAKE_GCM_DEFINED
#if SHARKSSL_OPTIMIZED_GCM_ASM
SHARKSSL_MAKE_GCM_REQUIRED
#endif
#endif
#ifdef SHARKSSL_OPTIMIZED_GHASH_ASM
SHARKSSL_MAKE_GHASH_DEFINED
#if SHARKSSL_OPTIMIZED_GHASH_ASM
SHARKSSL_MAKE_GHASH_REQUIRED
#endif
#endif
#ifdef SHARKSSL_OPTIMIZED_GCM_VAES_ASM
SHARKSSL_MAKE_GCM_VAES_DEFINED
#if SHARKSSL_OPTIMIZED_GCM_VAES_ASM
SHARKSSL_MAKE_GCM_VAES_REQUIRED
#endif
#endif
#ifdef SHARKSSL_OPTIMIZED_CHACHA_ASM
SHARKSSL_MAKE_CHACHA_DEFINED
#if SHARKSSL_OPTIMIZED_CHACHA_ASM
SHARKSSL_MAKE_CHACHA_REQUIRED
#endif
#endif
#ifdef SHARKSSL_OPTIMIZED_POLY1305_ASM
SHARKSSL_MAKE_POLY1305_DEFINED
#if SHARKSSL_OPTIMIZED_POLY1305_ASM
SHARKSSL_MAKE_POLY1305_REQUIRED
#endif
#endif
#ifdef SHARKSSL_X25519_ASM_HOOK
SHARKSSL_MAKE_X25519_DEFINED
#if SHARKSSL_X25519_ASM_HOOK
SHARKSSL_MAKE_X25519_REQUIRED
#endif
#endif
#if defined(__aarch64__)
#ifdef SHARKSSL_ARM64_SHA256_INTRINSICS
SHARKSSL_MAKE_SHA256_DEFINED
#if SHARKSSL_ARM64_SHA256_INTRINSICS
SHARKSSL_MAKE_SHA256_REQUIRED
#endif
#endif
#else
#ifdef SHARKSSL_OPTIMIZED_SHA256_ASM
SHARKSSL_MAKE_SHA256_DEFINED
#if SHARKSSL_OPTIMIZED_SHA256_ASM
SHARKSSL_MAKE_SHA256_REQUIRED
#endif
#endif
#endif
#ifdef SHARKSSL_OPTIMIZED_SHA384_ASM
SHARKSSL_MAKE_SHA384_DEFINED
#if SHARKSSL_OPTIMIZED_SHA384_ASM
SHARKSSL_MAKE_SHA384_REQUIRED
#endif
#endif
#ifdef SHARKSSL_OPTIMIZED_BIGINT_ASM
SHARKSSL_MAKE_BIGINT_DEFINED
#if SHARKSSL_OPTIMIZED_BIGINT_ASM
SHARKSSL_MAKE_BIGINT_REQUIRED
#else
SHARKSSL_MAKE_BIGINT_DISABLED
#endif
#endif
#ifdef SHARKSSL_ECC_P256_ASM
SHARKSSL_MAKE_P256_DEFINED
#if SHARKSSL_ECC_P256_ASM
SHARKSSL_MAKE_P256_REQUIRED
#endif
#endif
#ifdef SHARKSSL_ECC_P384_ASM
SHARKSSL_MAKE_P384_DEFINED
#if SHARKSSL_ECC_P384_ASM
SHARKSSL_MAKE_P384_REQUIRED
#endif
#endif
#ifdef SHARKSSL_OPTIMIZED_KECCAK_ASM
SHARKSSL_MAKE_KECCAK_DEFINED
#if SHARKSSL_OPTIMIZED_KECCAK_ASM
SHARKSSL_MAKE_KECCAK_REQUIRED
#else
SHARKSSL_MAKE_KECCAK_DISABLED
#endif
#endif
#ifdef SHARKSSL_USE_MLDSA
SHARKSSL_MAKE_USE_MLDSA_DEFINED
#if !SHARKSSL_USE_MLDSA
SHARKSSL_MAKE_MLDSA_UNAVAILABLE
#endif
#endif
#ifdef SHARKSSL_OPTIMIZED_MLDSA_ASM
SHARKSSL_MAKE_MLDSA_DEFINED
#if SHARKSSL_OPTIMIZED_MLDSA_ASM
SHARKSSL_MAKE_MLDSA_REQUIRED
#else
SHARKSSL_MAKE_MLDSA_DISABLED
#endif
#endif
#include "SharkSSL_cfg.h"

#if !(SHARKSSL_USE_SHAKE || SHARKSSL_USE_MLKEM || SHARKSSL_USE_MLDSA) || SHARKSSL_KECCAK_FAST_C
SHARKSSL_MAKE_KECCAK_UNAVAILABLE
#endif

#if !SHARKSSL_USE_SHA_256
SHARKSSL_MAKE_SHA256_UNAVAILABLE
#endif
#if !SHARKSSL_USE_SHA_384 && !SHARKSSL_USE_SHA_512
SHARKSSL_MAKE_SHA384_UNAVAILABLE
#endif
#if !SHARKSSL_USE_ECC || !SHARKSSL_ECC_USE_SECP256R1
SHARKSSL_MAKE_P256_UNAVAILABLE
#endif
#if !SHARKSSL_USE_ECC || !SHARKSSL_ECC_USE_SECP384R1
SHARKSSL_MAKE_P384_UNAVAILABLE
#endif


/* The private BigInt header defaults to 32-bit words. */
#if !SHARKSSL_USE_ECC || !SHARKSSL_ECC_USE_CURVE25519 || !SHARKSSL_X25519_DEDICATED || (defined(SHARKSSL_BIGINT_WORDSIZE) && SHARKSSL_BIGINT_WORDSIZE != 32) || SHARKSSL_X25519_ASM
SHARKSSL_MAKE_X25519_UNAVAILABLE
#endif

#if SHARKSSL_PSA_CONSUMER
/* The separate PSA provider owns acceleration in consumer builds. */
#elif defined(_MSC_VER) && !defined(_M_ARM64EC) && defined(_M_X64)
SHARKSSL_MAKE_TARGET_X64_MSVC
#elif defined(_MSC_VER) && !defined(_M_ARM64EC) && defined(_M_IX86)
SHARKSSL_MAKE_TARGET_X86_MSVC
#elif (defined(__GNUC__) || defined(__clang__)) && (defined(__linux__) || defined(__QNXNTO__)) && defined(__ELF__) && defined(__x86_64__) && defined(__LP64__) && !defined(__ILP32__)
SHARKSSL_MAKE_TARGET_X64_GCC
#elif (defined(__GNUC__) || defined(__clang__)) && (defined(__linux__) || defined(__QNXNTO__)) && !defined(__ANDROID__) && defined(__ELF__) && defined(__aarch64__) && defined(__LP64__) && !defined(__ILP32__) && defined(__AARCH64EL__) && (BA_BYTE_ORDER == BA_BYTE_ORDER_LITTLE_ENDIAN)
SHARKSSL_MAKE_TARGET_ARM64_GCC
#endif

#if SHARKSSL_USE_AES_256 || SHARKSSL_NOPACK
SHARKSSL_MAKE_M0_244
#elif SHARKSSL_USE_AES_192
SHARKSSL_MAKE_M0_212
#else
SHARKSSL_MAKE_M0_180
#endif
