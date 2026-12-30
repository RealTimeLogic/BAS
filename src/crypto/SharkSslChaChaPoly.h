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
 *   $Id: SharkSslChaChaPoly.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               http://www.realtimelogic.com
 *               http://www.sharkssl.com
 ****************************************************************************
 *
 */

#ifndef SHARKSSL_CHACHA_POLY_H
#define SHARKSSL_CHACHA_POLY_H

/* Private RFC 8439 record operation for the native x64 cipher and PSA provider. */
#if (SHARKSSL_USE_CHACHA20 && SHARKSSL_USE_POLY1305 && SHARKSSL_OPTIMIZED_CHACHA_ASM && \
     SHARKSSL_OPTIMIZED_POLY1305_ASM && (!SHARKSSL_PSA_CONSUMER_STANDALONE_CHACHA20) && \
     ((defined(_MSC_VER) && defined(_M_X64) && !defined(_M_ARM64EC)) || \
      ((defined(__GNUC__) || defined(__clang__)) && (defined(__linux__) || defined(__QNXNTO__)) && \
       defined(__ELF__) && defined(__x86_64__) && defined(__LP64__) && !defined(__ILP32__))))
#define SHARKSSL_X64_CHACHA_POLY 1

/* Mode 2 requires private output disjoint from ciphertext, including the tag. */
#define SHARKSSL_CCP_DECRYPT_STAGED 2

/**
 * Use an initialized 256-bit key context. Input and output must be disjoint
 * or identical in ordinary modes (0 decrypt, 1 encrypt). On authentication
 * failure clear the output and return nonzero.
 */
int sharkssl_chacha20_poly1305(const SharkSslChaChaCtx *ctx, const U8 nonce[12], const U8 *aad, U32 aadlen,
                               const U8 *input, U8 *output, U32 len, U8 tag[16], int mode);

#else
#define SHARKSSL_X64_CHACHA_POLY 0
#endif

#endif  /* SHARKSSL_CHACHA_POLY_H */
