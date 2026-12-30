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
 *   $Id: SharkSslPQCAsm.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

#ifndef SHARKSSL_PQC_ASM_H
#define SHARKSSL_PQC_ASM_H

/**
 * Native kernels available for this target. The public options enable
 * Keccak and polynomial arithmetic independently.
 */
#if defined(__i386__) || defined(__x86_64__) || defined(_M_IX86) || defined(_M_X64)
#if (defined(_MSC_VER) && defined(_M_X64) && !defined(_M_ARM64EC)) || \
    (defined(__x86_64__) && defined(__LP64__) && defined(__ELF__) && !defined(__ILP32__))
#define SHARKSSL_PQC_HAS_KECCAK 1
#define SHARKSSL_PQC_HAS_PRODUCT 1
#else
#define SHARKSSL_PQC_HAS_KECCAK 0
#define SHARKSSL_PQC_HAS_PRODUCT 0
#endif
#elif defined(__aarch64__) || defined(__ARM_ARCH_ISA_A64)
#if (defined(__ARM_NEON) || SHARKSSL_ARM64_NEON) && !defined(__AARCH64EB__) && !defined(__ARM_BIG_ENDIAN)
#define SHARKSSL_PQC_HAS_PRODUCT 1
#else
#define SHARKSSL_PQC_HAS_PRODUCT 0
#endif
#if defined(__ARM_FEATURE_SHA3) || SHARKSSL_ARM64_SHA3
#define SHARKSSL_PQC_HAS_KECCAK 1
#else
#define SHARKSSL_PQC_HAS_KECCAK SHARKSSL_PQC_HAS_PRODUCT
#endif
#elif defined(__riscv)
#if (__riscv_xlen == 32) && (__riscv_xespv >= 2001000)
#define SHARKSSL_PQC_HAS_KECCAK 1
#else
#define SHARKSSL_PQC_HAS_KECCAK 0
#endif
#if defined(__riscv_mul) || defined(__riscv_zmmul)
#define SHARKSSL_PQC_HAS_PRODUCT 1
#else
#define SHARKSSL_PQC_HAS_PRODUCT 0
#endif
#else
#define SHARKSSL_PQC_HAS_KECCAK  1
#define SHARKSSL_PQC_HAS_PRODUCT 1
#endif

#if defined(__XTENSA__) || defined(__MIPSEB__) || (defined(__ARM_ARCH_6M__) && defined(__GNUC__) && !defined(__ICCARM__))
#define SHARKSSL_PQC_HAS_NTT 0
#else
#define SHARKSSL_PQC_HAS_NTT SHARKSSL_PQC_HAS_PRODUCT
#endif

#if defined(__aarch64__) && defined(__clang__) && !defined(__ICCARM__)
#define SHARKSSL_PQC_HAS_INVNTT 0
#else
#define SHARKSSL_PQC_HAS_INVNTT SHARKSSL_PQC_HAS_NTT
#endif

#endif
