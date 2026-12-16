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
 *   $Id: SharkSslX25519_RISCV.c 7164 2026-12-12 22:14:05Z gianluca $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2014 - 2026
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
 * X25519 ladder and inversion over the field routines of SharkSslX25519_RISCV.S. The ladder
 * is the loop of SharkSslBigInt_X25519_mult for the C field code: all 256 bits of the
 * scalar, swaps by mask, and a loop count that does not depend on the scalar.
 */
#ifndef BA_LIB
#define BA_LIB
#endif
#include "../../SharkSslBigInt.h"

#if (SHARKSSL_ECC_USE_CURVE25519 && SHARKSSL_X25519_DEDICATED && SHARKSSL_X25519_ASM)
#if (!defined(__riscv)) || (__riscv_xlen != 32)
#error SharkSslX25519_RISCV.c requires RV32
#endif

typedef struct { U32 w[8]; } fe25519;

extern void SharkSslX25519_feAdd8x32Asm(fe25519 *o, const fe25519 *a, const fe25519 *b);
extern void SharkSslX25519_feSub8x32Asm(fe25519 *o, const fe25519 *a, const fe25519 *b);
extern void SharkSslX25519_feCswap8x32Asm(fe25519 *a, fe25519 *b, U32 swap);
extern void SharkSslX25519_feMul8x32Asm(fe25519 *o, const fe25519 *a, const fe25519 *b);
extern void SharkSslX25519_feSq8x32Asm(fe25519 *o, const fe25519 *a);
extern void SharkSslX25519_feMul121666_8x32Asm(fe25519 *o, const fe25519 *a);

#define fe_add        SharkSslX25519_feAdd8x32Asm
#define fe_sub        SharkSslX25519_feSub8x32Asm
#define fe_cswap      SharkSslX25519_feCswap8x32Asm
#define fe_mul        SharkSslX25519_feMul8x32Asm
#define fe_sq         SharkSslX25519_feSq8x32Asm
#define fe_mul121666  SharkSslX25519_feMul121666_8x32Asm

static void fe_sqn(fe25519 *o, const fe25519 *a, int n)
{
   fe_sq(o, a);
   while (--n > 0)
   {
      fe_sq(o, o);
   }
}

/* o = z^(2^255 - 21) = 1 / z */
void SharkSslX25519_feInvert8x32Asm(fe25519 *o, const fe25519 *z)
{
   fe25519 t0, t1, t2, t3;

   fe_sq(&t0, z);               /* 2 */
   fe_sqn(&t1, &t0, 2);         /* 8 */
   fe_mul(&t1, z, &t1);         /* 9 */
   fe_mul(&t0, &t0, &t1);       /* 11 */
   fe_sq(&t2, &t0);             /* 22 */
   fe_mul(&t1, &t1, &t2);       /* 2^5 - 1 */
   fe_sqn(&t2, &t1, 5);
   fe_mul(&t1, &t2, &t1);       /* 2^10 - 1 */
   fe_sqn(&t2, &t1, 10);
   fe_mul(&t2, &t2, &t1);       /* 2^20 - 1 */
   fe_sqn(&t3, &t2, 20);
   fe_mul(&t2, &t3, &t2);       /* 2^40 - 1 */
   fe_sqn(&t2, &t2, 10);
   fe_mul(&t1, &t2, &t1);       /* 2^50 - 1 */
   fe_sqn(&t2, &t1, 50);
   fe_mul(&t2, &t2, &t1);       /* 2^100 - 1 */
   fe_sqn(&t3, &t2, 100);
   fe_mul(&t2, &t3, &t2);       /* 2^200 - 1 */
   fe_sqn(&t2, &t2, 50);
   fe_mul(&t1, &t2, &t1);       /* 2^250 - 1 */
   fe_sqn(&t1, &t1, 5);
   fe_mul(o, &t1, &t0);         /* 2^255 - 21 */
   sharkssl_clear(&t0, (U32)sizeof(t0));
   sharkssl_clear(&t1, (U32)sizeof(t1));
   sharkssl_clear(&t2, (U32)sizeof(t2));
   sharkssl_clear(&t3, (U32)sizeof(t3));
}

/* The caller sets x2 = 1, z2 = 0, x3 = x1 = u and z3 = 1. The scalar words are most significant first. */
void SharkSslX25519_ladder8x32Asm(fe25519 *x1, fe25519 *x2, fe25519 *z2, fe25519 *x3,
                                  fe25519 *z3, fe25519 *t0, fe25519 *t1, const U32 *scalarWords)
{
   U32 swap = 0;
   int i;

   for (i = 255; i >= 0; --i)
   {
      U32 kt = (scalarWords[(unsigned)(255 - i) >> 5] >> (31 - ((unsigned)(255 - i) & 31))) & 1;
      swap ^= kt;
      fe_cswap(x2, x3, (U32)0 - swap);
      fe_cswap(z2, z3, (U32)0 - swap);
      swap = kt;

      fe_sub(t0, x3, z3);
      fe_sub(t1, x2, z2);
      fe_add(x2, x2, z2);
      fe_add(z2, x3, z3);
      fe_mul(z3, t0, x2);
      fe_mul(z2, z2, t1);
      fe_sq(t0, t1);
      fe_sq(t1, x2);
      fe_add(x3, z3, z2);
      fe_sub(z2, z3, z2);
      fe_mul(x2, t1, t0);
      fe_sub(t1, t1, t0);
      fe_sq(z2, z2);
      fe_mul121666(z3, t1);
      fe_sq(x3, x3);
      fe_add(t0, t0, z3);
      fe_mul(z3, x1, z2);
      fe_mul(z2, t1, t0);
   }
   fe_cswap(x2, x3, (U32)0 - swap);
   fe_cswap(z2, z3, (U32)0 - swap);
   sharkssl_clear(&swap, (U32)sizeof(swap));
}

#endif
