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
 *   $Id: SharkSslMulCT.h 7039 2026-11-30 20:47:43Z wini $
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

#ifndef _SharkSslMulCT_h
#define _SharkSslMulCT_h

/**
 * Internal compiler-derived selector. ARMv6-M and ARMv8-M Baseline long
 * products can call a variable-time runtime helper; ARMv7-M instructions can
 * terminate early. Other architectures retain their original expressions.
 * IAR defines architecture constants for several cores: compare __CORE__.
 */
#if (defined(__ARM_ARCH_6M__) || defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_8M_BASE__) || \
     (defined(__ICCARM__) && \
      ((defined(__ARM6M__) && (__CORE__ == __ARM6M__)) || \
       (defined(__ARM7M__) && (__CORE__ == __ARM7M__)) || \
       (defined(__ARM8M_BASELINE__) && (__CORE__ == __ARM8M_BASELINE__)))))
#define SHARKSSL_CT_MUL32_SPLIT16  1
#else
#define SHARKSSL_CT_MUL32_SPLIT16  0
#endif

#if SHARKSSL_CT_MUL32_SPLIT16
#define SHARKSSL_CT_MUL_WORD_BITS  32
#define SHARKSSL_CT_MUL_HALF_BITS  (SHARKSSL_CT_MUL_WORD_BITS / 2)
#define SHARKSSL_CT_MUL_HALF_MASK  (((U32)1 << SHARKSSL_CT_MUL_HALF_BITS) - 1)

#if defined(__GNUC__)
#define SHARKSSL_CT_MUL_INLINE __inline__ __attribute__((always_inline))
#else
#define SHARKSSL_CT_MUL_INLINE
#endif


/**
 * Full unsigned 32x32 product from four 16x16 products. Both intermediate
 * cross-term sums fit U32: the first is at most 0xFFFEFFFF, the second at
 * most 0xFFFF0000. U64 is used only to pack the two result words.
 */
#if defined(__ICCARM__)
#pragma inline=forced
#endif
static SHARKSSL_CT_MUL_INLINE U64 sharkssl_mul32x32CT(U32 a, U32 b)
{
   U32 a0 = a & SHARKSSL_CT_MUL_HALF_MASK, a1 = a >> SHARKSSL_CT_MUL_HALF_BITS;
   U32 b0 = b & SHARKSSL_CT_MUL_HALF_MASK, b1 = b >> SHARKSSL_CT_MUL_HALF_BITS;
   U32 lo = a0 * b0;
   U32 mid = a1 * b0 + (lo >> SHARKSSL_CT_MUL_HALF_BITS);
   U32 hi = mid >> SHARKSSL_CT_MUL_HALF_BITS;

   mid = (mid & SHARKSSL_CT_MUL_HALF_MASK) + a0 * b1;
   hi += a1 * b1 + (mid >> SHARKSSL_CT_MUL_HALF_BITS);
   return (((U64)hi << SHARKSSL_CT_MUL_WORD_BITS) | (mid << SHARKSSL_CT_MUL_HALF_BITS) | (lo & SHARKSSL_CT_MUL_HALF_MASK));
}


/**
 * Unsigned magnitudes also handle INT32_MIN. Their product is at most 2^62,
 * so conversion to S64 and the masked sign correction cannot overflow.
 * No signed right shift or negation of a signed 32-bit operand is needed.
 */
#if defined(__ICCARM__)
#pragma inline=forced
#endif
static SHARKSSL_CT_MUL_INLINE S64 sharkssl_mulS32x32CT(S32 a, S32 b)
{
   U32 sa = (U32)a >> (SHARKSSL_CT_MUL_WORD_BITS - 1);
   U32 sb = (U32)b >> (SHARKSSL_CT_MUL_WORD_BITS - 1);
   S64 r = (S64)sharkssl_mul32x32CT(((U32)a ^ (0 - sa)) + sa, ((U32)b ^ (0 - sb)) + sb);

   sa ^= sb;
   return ((r ^ -(S64)sa) + sa);
}

#else
#define sharkssl_mul32x32CT(a, b)  ((U64)(a) * (b))
#define sharkssl_mulS32x32CT(a, b) ((S64)(a) * (b))
#endif

#endif
