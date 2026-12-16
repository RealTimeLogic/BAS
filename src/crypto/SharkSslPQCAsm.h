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
 *   $Id: SharkSslPQCAsm.h 7183 2026-12-14 06:55:27Z gianluca $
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
