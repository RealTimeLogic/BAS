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
 *   $Id: SharkSslBigInt_P4.c 7183 2026-12-14 06:55:27Z gianluca $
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
 * ESP32-P4 BigInt multiplication and Montgomery product with the PIE vector
 * unit. The numbers are split into 16-bit limbs and each column of the product
 * is a dot product: esp.vmulas.u16.xacc adds eight 16 x 16 products to the
 * 40-bit XACC accumulator, which saturates and does not wrap.
 * A column of 256 products plus the carry of the previous column stays below
 * 2^40, so 64 words is the limit here; longer numbers use the RV32IM code.
 * Branches and addresses depend only on the operand lengths.
 */
#ifndef BA_LIB
#define BA_LIB
#endif

#include "SharkSslBigInt.h"

#if SHARKSSL_OPTIMIZED_BIGINT_ASM && SHARKSSL_BIGINT_P4_PIE

#if !defined(__riscv_xespv)
#error SharkSslBigInt_P4.c requires the ESP32-P4 PIE extension
#endif

#define P4_MAX_WORDS 64
/* measured crossovers with the RV32IM code, which also has a dedicated square */
#define P4_MIN_WORDS 16
#define P4_MIN_SQUARE 32
/* zero limbs around the arrays; a vector access can pass either end by this many bytes */
#define P4_PAD_FRONT 16
#define P4_PAD_BACK  48
#define P4_LIMB_BYTES(words) ((U32)(words) * 4)
#define P4_INLINE static inline __attribute__((always_inline))

extern void sharkssl_rv32_mult(const SharkSslBigInt *o1, const SharkSslBigInt *o2, SharkSslBigInt *result);
extern void sharkssl_rv32_monpro(const SharkSslBigInt *o1, const SharkSslBigInt *o2, SharkSslBigInt *result,
                                 const SharkSslBigInt *mod, SharkSslBigIntWord mu);

#define P4_BLOCK "esp.vld.128.ip q1, %[r], 16\n"   \
                 "esp.src.q.qup q2, q0, q1\n"      \
                 "esp.vmulas.u16.xacc.ld.ip q3, %[a], 16, q2, q3\n"

/**
 * XACC += the sum of a[i] * r[i], over blocks of eight limbs; a is 16-byte aligned.
 * It reads one aligned block of a past the last one used.
 * No esp.lp.setup here: with that hardware loop, a Montgomery product on revision
 * v1.3 lost a block of products with no error. The cause was not isolated.
 */
P4_INLINE void p4_dot(const U16 *a, const U16 *r, U32 blocks)
{
   U32 rest;
   __asm__ volatile("esp.ld.128.usar.ip q0, %[r], 16\n"
                    "esp.vld.128.ip q3, %[a], 16\n"
                    "andi %[t], %[n], 3\n"
                    "beqz %[t], 2f\n"
                    "1:\n" P4_BLOCK
                    "addi %[t], %[t], -1\n"
                    "bnez %[t], 1b\n"
                    "2: srli %[n], %[n], 2\n"
                    "beqz %[n], 4f\n"
                    "3:\n" P4_BLOCK P4_BLOCK P4_BLOCK P4_BLOCK
                    "addi %[n], %[n], -1\n"
                    "bnez %[n], 3b\n"
                    "4:\n"
                    : [a] "+cr"(a), [r] "+cr"(r), [n] "+r"(blocks), [t] "=&r"(rest) :: "memory");
}

P4_INLINE void p4_zero(void *p, U32 bytes)
{
   U32 blocks = (bytes + 15) >> 4;
   __asm__ volatile("esp.zero.q q0\n"
                    "1: esp.vst.128.ip q0, %[p], 16\n"
                    "addi %[n], %[n], -1\n"
                    "bnez %[n], 1b\n"
                    : [p] "+cr"(p), [n] "+r"(blocks) :: "memory");
}

/* the limb below the point is returned and removed */
P4_INLINE U32 p4_column_out(void)
{
   U32 lo, shift = 16, rest;
   __asm__ volatile("esp.movx.r.xacc.l %[lo]\n"
                    "esp.srs.u.xacc %[rest], %[shift]\n"
                    : [lo] "=&cr"(lo), [rest] "=&cr"(rest) : [shift] "cr"(shift));
   return lo & 0xFFFF;
}

P4_INLINE void p4_wipe_registers(void)
{
   __asm__ volatile("esp.zero.q q0\n esp.zero.q q1\n esp.zero.q q2\n esp.zero.q q3\n esp.zero.xacc\n");
}

/* least significant limb first */
P4_INLINE void p4_load_ls(U16 *dst, const SharkSslBigIntWord *beg, U32 words)
{
   U32 *d = (U32*)dst;
   const SharkSslBigIntWord *s = beg + words;
   while (words--)
   {
      *d++ = *--s;
   }
}

/* most significant limb first, the other side of the dot product */
P4_INLINE void p4_load_ms(U16 *dst, const SharkSslBigIntWord *beg, U32 words)
{
   U32 *d = (U32*)dst;
   while (words--)
   {
      const U32 w = *beg++;
      *d++ = (w >> 16) | (w << 16);
   }
}

/* column k of a * b; r is b, most significant limb first */
P4_INLINE void p4_column(const U16 *a, U32 na, const U16 *r, U32 nb, U32 k)
{
   const U32 lo = (k >= nb) ? (k - nb + 1) : 0;
   const U32 hi = (k < na) ? k : (na - 1);
   if (lo <= hi)
   {
      const U32 i0 = lo & ~7u;
      p4_dot(&a[i0], &r[(S32)(nb - 1 - k + i0)], ((hi - i0) >> 3) + 1);
   }
}

void SharkSslBigInt_mult_(const SharkSslBigInt *o1, const SharkSslBigInt *o2, SharkSslBigInt *result)
{
   const U32 w1 = o1->len, w2 = o2->len;
   const U32 lowest = (o1 == o2) ? P4_MIN_SQUARE : P4_MIN_WORDS;
   if ((w1 > P4_MAX_WORDS) || (w2 > P4_MAX_WORDS) || (w1 < lowest) || (w2 < lowest))
   {
      sharkssl_rv32_mult(o1, o2, result);
   }
   else
   {
      const U32 ls = (P4_LIMB_BYTES(w1) + P4_PAD_BACK + 15) & ~15u;
      const U32 size = ls + ((P4_PAD_FRONT + P4_LIMB_BYTES(w2) + P4_PAD_BACK + 15) & ~15u);
      U8 buf[size] __attribute__((aligned(16)));
      U16 *a = (U16*)buf;
      U16 *r = (U16*)(buf + ls + P4_PAD_FRONT);
      const U32 na = w1 * 2, nb = w2 * 2;
      SharkSslBigIntWord *out;
      U32 k;

      result->beg = result->mem;
      SharkSslBigInt_zero(result);
      out = &result->beg[result->len];
      p4_zero(buf, size);
      p4_load_ls(a, o1->beg, w1);
      p4_load_ms(r, o2->beg, w2);
      __asm__ volatile("esp.zero.xacc\n");
      for (k = 0; k < (na + nb); k += 2)
      {
         U32 word;
         p4_column(a, na, r, nb, k);
         word = p4_column_out();
         p4_column(a, na, r, nb, k + 1);
         word |= p4_column_out() << 16;
         *--out = word;
      }
      p4_zero(buf, size);
      p4_wipe_registers();
   }
}

void SharkSslBigInt_monpro(const SharkSslBigInt *o1, const SharkSslBigInt *o2, SharkSslBigInt *result,
                           const SharkSslBigInt *mod, SharkSslBigIntWord mu)
{
   const U32 n = mod->len, w1 = o1->len, w2 = o2->len;
   if ((n > P4_MAX_WORDS) || (n < P4_MIN_WORDS) || (w1 > n) || (w2 > n) || (0 == w1) || (0 == w2))
   {
      sharkssl_rv32_monpro(o1, o2, result, mod, mu);
   }
   else
   {
      const U32 ls = (P4_LIMB_BYTES(n) + P4_PAD_BACK + 15) & ~15u;
      const U32 ms = (P4_PAD_FRONT + P4_LIMB_BYTES(n) + P4_PAD_BACK + 15) & ~15u;
      const U32 size = 2 * (ls + ms);
      U8 buf[size] __attribute__((aligned(16)));
      U16 *a = (U16*)buf;
      U16 *q = (U16*)(buf + ls);
      U16 *rb = (U16*)(buf + (2 * ls) + P4_PAD_FRONT);
      U16 *rm = (U16*)(buf + (2 * ls) + ms + P4_PAD_FRONT);
      const U32 na = w1 * 2, nb = w2 * 2, nm = n * 2;
      const U32 mu16 = mu & 0xFFFF;
      const U32 m0 = mod->beg[n - 1] & 0xFFFF;
      SharkSslBigIntWord *out, *pr;
      const SharkSslBigIntWord *pm;
      SharkSslBigIntWord mask;
      U64 s;
      U32 k, x;

      result->beg = result->mem;
      result->len = (U16)(n + 1);
      p4_zero(buf, size);
      p4_load_ls(a, o1->beg, w1);
      p4_load_ms(rb, o2->beg, w2);
      p4_load_ms(rm, mod->beg, n);
      __asm__ volatile("esp.zero.xacc\n");

      /* the low half gives the quotient limbs, q[k] makes column k divisible by 2^16 */
      for (k = 0; k < nm; ++k)
      {
         U32 lo, hi, sum, limb;
         p4_column(a, na, rb, nb, k);
         if (k)
         {
            p4_dot(q, &rm[nm - 1 - k], ((k - 1) >> 3) + 1);
         }
         __asm__ volatile("esp.movx.r.xacc.l %[lo]\n esp.movx.r.xacc.h %[hi]\n"
                          : [lo] "=&cr"(lo), [hi] "=&cr"(hi));
         limb = ((lo & 0xFFFF) * mu16) & 0xFFFF;
         q[k] = (U16)limb;
         sum = lo + (limb * m0);
         hi += (sum < lo);
         lo = (sum >> 16) | (hi << 16);
         hi >>= 16;
         __asm__ volatile("esp.movx.w.xacc.l %[lo]\n esp.movx.w.xacc.h %[hi]\n"
                          :: [lo] "cr"(lo), [hi] "cr"(hi));
      }

      /* the high half is the result */
      out = &result->beg[n + 1];
      for (k = nm; k < (2 * nm); k += 2)
      {
         U32 word, i0;
         p4_column(a, na, rb, nb, k);
         i0 = (k - nm + 1) & ~7u;
         p4_dot(&q[i0], &rm[(S32)(nm - 1 - k + i0)], ((nm - 1 - i0) >> 3) + 1);
         word = p4_column_out();
         if ((k + 1) < ((2 * nm) - 1))
         {
            p4_column(a, na, rb, nb, k + 1);
            i0 = (k + 2 - nm) & ~7u;
            p4_dot(&q[i0], &rm[(S32)(nm - 2 - k + i0)], ((nm - 1 - i0) >> 3) + 1);
         }
         word |= p4_column_out() << 16;
         *--out = word;
      }
      result->mem[0] = p4_column_out();

      /* subtract mod when result >= mod, with no branch on data */
      mask = SharkSslBigInt_sub(result, mod);
      pr = &result->beg[n];
      pm = &mod->beg[n - 1];
      s = 0;
      for (x = n; x > 0; x--)
      {
         s = (U64)*pr + (*pm-- & mask) + (s >> 32);
         *pr-- = (SharkSslBigIntWord)s;
      }
      result->beg++;
      result->len--;

      p4_zero(buf, size);
      p4_wipe_registers();
   }
}

#endif
