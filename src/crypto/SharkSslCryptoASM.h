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
 *   $Id: SharkSslCryptoASM.h 7266 2026-12-28 09:56:55Z gianluca $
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

/**
 *   Private interface for runtime-dispatched x86 cipher backends.
 *   Uses the same license as SharkSslCrypto.c. Not an application API.
 */

#ifndef SHARKSSL_CRYPTO_ASM_H
#define SHARKSSL_CRYPTO_ASM_H

#if (defined(_MSC_VER) && !defined(_M_ARM64EC) && (defined(_M_X64) || defined(_M_IX86))) || \
    ((defined(__GNUC__) || defined(__clang__)) && (defined(__linux__) || defined(__QNXNTO__)) && defined(__ELF__) && (defined(__i386__) || (defined(__x86_64__) && defined(__LP64__) && !defined(__ILP32__))))
#define SHARKSSL_X86_ASM_PLATFORM 1
#else
#define SHARKSSL_X86_ASM_PLATFORM 0
#endif
#if SHARKSSL_X86_ASM_PLATFORM && !defined(_M_IX86) && !defined(__i386__)
#define SHARKSSL_X64_ASM_PLATFORM 1
#else
#define SHARKSSL_X64_ASM_PLATFORM 0
#endif

#if SHARKSSL_X86_ASM_PLATFORM && (SHARKSSL_OPTIMIZED_CHACHA_ASM || SHARKSSL_OPTIMIZED_POLY1305_ASM || SHARKSSL_OPTIMIZED_AES_ASM || (SHARKSSL_OPTIMIZED_SHA256_ASM && SHARKSSL_USE_SHA_256 && (!SHARKSSL_PSA_CONSUMER)) || (SHARKSSL_OPTIMIZED_GCM_ASM && SHARKSSL_OPTIMIZED_GHASH_ASM) || (SHARKSSL_OPTIMIZED_SHA384_ASM && SHARKSSL_X64_ASM_PLATFORM && (SHARKSSL_USE_SHA_384 || SHARKSSL_USE_SHA_512) && (!SHARKSSL_PSA_CONSUMER)))
#if defined(_MSC_VER)
#include <intrin.h>
#define SHARKSSL_ASM_LOAD(p) ((U8)_InterlockedCompareExchange8((volatile char*)(p), (char)-1, (char)-1))
#define SHARKSSL_ASM_INIT(p,v) ((void)_InterlockedCompareExchange8((volatile char*)(p), (char)(v), (char)-1))
#else
#define SHARKSSL_ASM_LOAD(p) __atomic_load_n((p), __ATOMIC_RELAXED)
/* All initializers compute the same CPU/OS result; publication carries no data. */
#define SHARKSSL_ASM_INIT(p,v) __atomic_store_n((p), (v), __ATOMIC_RELAXED)
#endif

/* Keep these tiny helpers inline in the caller, without an indirect hot call. */
#define SHARKSSL_ASM_AVAILABILITY(name,probe) \
static U8 name(void) \
{ \
   static volatile U8 cached = 0xFF; \
   if (0xFF == SHARKSSL_ASM_LOAD(&cached)) \
   { \
      U8 available = (probe) ? 1 : 0; \
      SHARKSSL_ASM_INIT(&cached, available); \
   } \
   return SHARKSSL_ASM_LOAD(&cached); \
}

#if (SHARKSSL_OPTIMIZED_CHACHA_ASM || SHARKSSL_OPTIMIZED_POLY1305_ASM || \
     (SHARKSSL_X64_ASM_PLATFORM && SHARKSSL_OPTIMIZED_GCM_ASM && SHARKSSL_OPTIMIZED_GHASH_ASM))
#if (!SHARKSSL_X64_ASM_PLATFORM)
int sharkssl_x86_avx2_available(void);
SHARKSSL_ASM_AVAILABILITY(sharkssl_x86_avx2Available, sharkssl_x86_avx2_available())
#else
int sharkssl_x86_64_avx2_available(void);
SHARKSSL_ASM_AVAILABILITY(sharkssl_x86_avx2Available, sharkssl_x86_64_avx2_available())
#endif
#endif

#if SHARKSSL_OPTIMIZED_GCM_ASM && SHARKSSL_OPTIMIZED_GHASH_ASM
#if (!SHARKSSL_X64_ASM_PLATFORM)
int sharkssl_x86_gcm_available(void);
SHARKSSL_ASM_AVAILABILITY(sharkssl_gcm_asmAvailable, sharkssl_x86_gcm_available())
#else
int sharkssl_x86_64_gcm_available(void);
SHARKSSL_ASM_AVAILABILITY(sharkssl_gcm_asmAvailable, sharkssl_x86_64_gcm_available())
#endif
#if SHARKSSL_X64_ASM_PLATFORM && SHARKSSL_OPTIMIZED_GCM_VAES_ASM
int sharkssl_x86_64_vaes_available(void);
SHARKSSL_ASM_AVAILABILITY(sharkssl_gcm_vaesAvailable, sharkssl_x86_64_vaes_available())
#endif
#endif
#if SHARKSSL_OPTIMIZED_AES_ASM && (!SHARKSSL_PSA_CONSUMER_STANDALONE_AES)
/* AES-NI, from SharkSslAes_X86 or SharkSslAes_X64 */
int sharkssl_aes_hw_probe(void);
#if defined(_MSC_VER) && (_MSC_VER >= 1920) && SHARKSSL_X64_ASM_PLATFORM
/**
 * An aligned byte load is atomic on x64. Keep the interlocked operation
 * on the cold path only. All initializers discover the same capabilities.
 */
static U8 sharkssl_aes_hwAvailable(void)
{
   static volatile U8 cached = 0xFF;
   U8 available = (U8)__iso_volatile_load8((const volatile __int8*)&cached);

   if (0xFF == available)
   {
      available = sharkssl_aes_hw_probe() ? 1 : 0;
      SHARKSSL_ASM_INIT(&cached, available);
   }
   return available;
}
#else
SHARKSSL_ASM_AVAILABILITY(sharkssl_aes_hwAvailable, sharkssl_aes_hw_probe())
#endif
#endif
#if (SHARKSSL_OPTIMIZED_SHA256_ASM && SHARKSSL_USE_SHA_256 && (!SHARKSSL_PSA_CONSUMER))
/**
 * SHA, SSSE3 and SSE2 only; no AVX or OS extended-state requirement.
 * The cached feature result is public and does not depend on hash input.
 */
int sharkssl_sha256_hw_probe(void);
SHARKSSL_ASM_AVAILABILITY(sharkssl_sha256_hwAvailable, sharkssl_sha256_hw_probe())
#endif
#if (SHARKSSL_OPTIMIZED_SHA384_ASM && SHARKSSL_X64_ASM_PLATFORM && (SHARKSSL_USE_SHA_384 || SHARKSSL_USE_SHA_512) && (!SHARKSSL_PSA_CONSUMER))
/**
 * The SHA-384 and SHA-512 kernels require BMI2, SSSE3 and AVX.
 * Check OSXSAVE and the XMM and YMM state before using them.
 */
int sharkssl_sha512_bmi2_probe(void);
SHARKSSL_ASM_AVAILABILITY(sharkssl_sha512_bmi2Available, sharkssl_sha512_bmi2_probe())
#endif
#undef SHARKSSL_ASM_AVAILABILITY
#undef SHARKSSL_ASM_LOAD
#undef SHARKSSL_ASM_INIT
#endif
#endif
