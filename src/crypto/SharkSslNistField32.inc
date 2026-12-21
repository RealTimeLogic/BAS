/**
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / /  __/ /___/ /_/ / /_/ / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/\___/_____/\_____/\__, /_/\___/
 *                                                       /____/
 *
 *                 SharkSSL Embedded SSL/TLS Stack
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: SharkSslNistField32.inc 7218 2026-12-18 09:01:21Z gianluca $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2014 - 2026
 *
 *   This software is copyrighted by and is the sole property of Real
 *   Time Logic LLC. All rights, title, ownership, or other interests in
 *   the software remain the property of Real Time Logic LLC. This
 *   software may only be used in accordance with the terms and conditions
 *   stipulated in the corresponding license agreement under which the
 *   software has been supplied. Any unauthorized use, duplication,
 *   transmission, distribution, or disclosure is expressly forbidden.
 *
 *   This Copyright notice may not be removed or modified without prior
 *   written consent of Real Time Logic LLC.
 *
 *   Real Time Logic LLC reserves the right to modify this software
 *   without notice.
 *
 *               http://www.realtimelogic.com
 *               http://www.sharkssl.com
 ****************************************************************************
 */

#if defined(ESP_PLATFORM)
#include "sdkconfig.h"
#endif

#define NIST32_CORTEX_C (SHARKSSL_ECC_P256_CORTEX_C || SHARKSSL_ECC_P384_CORTEX_C)

/* All field arrays contain native words, most significant first. */
#if !defined(__MIPSEB__)
#if NIST32_CORTEX_C && defined(__clang__)
#define NIST32_UNROLL _Pragma("clang loop unroll(full)")
#elif NIST32_CORTEX_C && defined(__GNUC__) && (__GNUC__ >= 8)
#define NIST32_UNROLL _Pragma("GCC unroll 8")
#else
#define NIST32_UNROLL
#endif

#if NIST32_CORTEX_C
#include "../SharkSslMulCT.h"
/**
 * Keep the carry chains straight-line even when optimizing for size.
 * The width and the row indices depend only on the operation.
 */
#define NIST32_AT(i, k, body) { const unsigned i = (k); body }
#define NIST32_DESCEND(n, i, body) do { \
   if ((n) == 12) { \
      NIST32_AT(i, 12, body) NIST32_AT(i, 11, body) \
      NIST32_AT(i, 10, body) NIST32_AT(i, 9, body) \
   } \
   NIST32_AT(i, 8, body) NIST32_AT(i, 7, body) \
   NIST32_AT(i, 6, body) NIST32_AT(i, 5, body) \
   NIST32_AT(i, 4, body) NIST32_AT(i, 3, body) \
   NIST32_AT(i, 2, body) NIST32_AT(i, 1, body) \
} while (0)

#if SHARKSSL_CT_MUL32_SPLIT16
/**
 * Multiply two adjacent radix 2^16 rows. The low row's current
 * output is consumed by the high row before storing it in t.
 * Both accumulators fit in a word: (2^16-1)^2 + 2*(2^16-1).
 * Only the public row and operand alias determine first. For a
 * square, u*v is the last cross term inside the current word.
 */
#if defined(__ICCARM__)
#pragma inline=never
#endif
static void nist16_pair(U16 *t, const U16 *b, U32 x, unsigned first, unsigned n)
{
   U32 u = (U16)x;
   U32 v = x >> 16;
   U32 c = 0, d = 0;
   if (first)
   {
      c = u * v + t[first - 1];
      t[first - 1] = (U16)c;
      c >>= 16;
   }
   #define NIST16_STEP(k) do { \
      U32 z = b[k]; \
      c += u * z + t[k]; \
      d += (U16)c; \
      t[k] = (U16)d; \
      c >>= 16; \
      d = (d >> 16) + v * z; \
   } while (0)
   switch (first >> 1)
   {
      case 0: NIST16_STEP(0); NIST16_STEP(1); /* fall through */
      case 1: NIST16_STEP(2); NIST16_STEP(3); /* fall through */
      case 2: NIST16_STEP(4); NIST16_STEP(5); /* fall through */
      case 3: NIST16_STEP(6); NIST16_STEP(7); /* fall through */
      case 4: NIST16_STEP(8); NIST16_STEP(9); /* fall through */
      case 5: NIST16_STEP(10); NIST16_STEP(11); /* fall through */
      case 6: NIST16_STEP(12); NIST16_STEP(13); /* fall through */
      case 7: NIST16_STEP(14); NIST16_STEP(15);
      #if SHARKSSL_ECC_P384_CORTEX_C
         /* fall through */
      case 8:
         if (n == 8)
         {
            break;
         }
         NIST16_STEP(16); NIST16_STEP(17); /* fall through */
      case 9: NIST16_STEP(18); NIST16_STEP(19); /* fall through */
      case 10: NIST16_STEP(20); NIST16_STEP(21); /* fall through */
      case 11: NIST16_STEP(22); NIST16_STEP(23);
      #endif
   }
   #undef NIST16_STEP
   d += c;
   t[2 * n] = (U16)d;
   t[2 * n + 1] = (U16)(d >> 16);
}


/* Convert between the word value and two increasing radix-2^16 limbs. */
static inline U32 nist16_word(U32 x)
{
   #if defined(BA_BYTE_ORDER) && (BA_BYTE_ORDER == BA_BYTE_ORDER_BIG_ENDIAN)
   return (x << 16) | (x >> 16);
   #else
   return x;
   #endif
}


#if defined(__ICCARM__)
#pragma optimize=high speed
#endif
static void nist16_product(U32 *t, const U32 *a, const U32 *b, unsigned n)
{
   enum { words = SHARKSSL_ECC_P384_CORTEX_C ? 12 : 8 };
   union
   {
      U16 limb[4 * words];
      U32 word[2 * words];
   } partial;
   union
   {
      U16 limb[2 * words];
      U32 word[words];
   } factor;
   unsigned i;

   NIST32_DESCEND(n, k,
   {
      factor.word[k - 1] = nist16_word(b[n - k]);
      partial.word[k - 1] = 0;
   });
   for (i = 0; i < n; ++i)
   {
      nist16_pair(partial.limb + 2 * i, factor.limb, a[n - 1 - i], (a == b) ? 2 * i + 2 : 0, n);
   }
   if (a == b)
   {
      U32 c = 0;
      for (i = 0; i < 2 * n; ++i)
      {
         U32 d = (U32)factor.limb[i] * factor.limb[i];
         U64 v = 2 * (U64)nist16_word(partial.word[i]) + d + c;
         t[2 * n - 1 - i] = (U32)v;
         c = (U32)(v >> 32);
      }
   }
   else
   {
      NIST32_DESCEND(n, k,
      {
         t[2 * n - k] = nist16_word(partial.word[k - 1]);
         t[n - k] = nist16_word(partial.word[n + k - 1]);
      });
   }
   NIST32_DESCEND(n, k,
   {
      ((volatile U32*)partial.word)[k - 1] = 0;
      ((volatile U32*)partial.word)[n + k - 1] = 0;
      ((volatile U32*)factor.word)[k - 1] = 0;
   });
}
#else
#if defined(__ICCARM__)
#pragma inline=forced
#endif
static inline U32 nist32_row(U32 *t, const U32 *b, U32 x, unsigned first, unsigned n)
{
   U32 carry = 0;
   t += first;
   b += first;
   #define NIST32_STEP(j) do { \
      U64 v = (U64)t[j] + carry + (U64)x * b[j]; \
      t[j] = (U32)v; \
      carry = (U32)(v >> 32); \
   } while (0)
   switch (n - first)
   {
      #if SHARKSSL_ECC_P384_CORTEX_C
      case 12: NIST32_STEP(11); /* fall through */
      case 11: NIST32_STEP(10); /* fall through */
      case 10: NIST32_STEP(9); /* fall through */
      case 9: NIST32_STEP(8);
      #endif
      /* fall through */
      case 8: NIST32_STEP(7); /* fall through */
      case 7: NIST32_STEP(6); /* fall through */
      case 6: NIST32_STEP(5); /* fall through */
      case 5: NIST32_STEP(4); /* fall through */
      case 4: NIST32_STEP(3); /* fall through */
      case 3: NIST32_STEP(2); /* fall through */
      case 2: NIST32_STEP(1); /* fall through */
      case 1: NIST32_STEP(0);
   }
   #undef NIST32_STEP
   return carry;
}
#endif
#endif
#ifndef NIST32_DESCEND
#define NIST32_DESCEND(n, i, body) do { \
   unsigned i; \
   NIST32_UNROLL \
   for (i = (n); i > 0; --i) body \
} while (0)
#endif
#if (NIST32_CORTEX_C && (!SHARKSSL_CT_MUL32_SPLIT16)) || \
    ((!NIST32_CORTEX_C) && (!defined(ESP_PLATFORM) || !defined(CONFIG_IDF_TARGET_ESP32S3) || (!CONFIG_IDF_TARGET_ESP32S3)))
/**
 * For a square, form each off-diagonal product once. Row i consumes
 * the previous row's carry and introduces one initially zero column.
 * Double the triangle and add the diagonal squares in a single pass.
 */
static void nist32_square(U32 *t, const U32 *a, unsigned n)
{
   U64 carry = 0;
   unsigned i;
   t[0] = t[2 * n - 1] = 0;
   for (i = n - 1; i > 0; --i)
   {
      t[2 * i] = 0;
      #if NIST32_CORTEX_C
      t[2 * i - 1] = nist32_row(t + i, a, a[i - 1], i, n);
      #else
      t[2 * i - 1] = sharkssl_muladd_words(t + n + i, a + n, n - i, a[i - 1]);
      #endif
   }
   NIST32_DESCEND(n, k,
   {
      U64 diagonal = (U64)a[k - 1] * a[k - 1];
      carry += 2 * (U64)t[2 * k - 1] + (U32)diagonal;
      t[2 * k - 1] = (U32)carry;
      carry = (carry >> 32) + 2 * (U64)t[2 * k - 2] + (U32)(diagonal >> 32);
      t[2 * k - 2] = (U32)carry;
      carry >>= 32;
   });
}
#endif

#if NIST32_CORTEX_C
/**
 * Base 2^32 schoolbook product, most significant word first. The sum
 * of a product, a previous word and a carry fits exactly in U64.
 * Baseline and Cortex-M3 use radix 2^16 so each chain fits in a U32.
 */
#if defined(__ICCARM__)
#pragma inline=forced
#endif
static inline void nist32_product(U32 *t, const U32 *a, const U32 *b, unsigned n)
{
   #if SHARKSSL_CT_MUL32_SPLIT16
   nist16_product(t, a, b, n);
   #else
   unsigned i, j;
   if (a == b)
   {
      nist32_square(t, a, n);
      return;
   }
   /* Only the first row needs zeroing. Each row emits one new carry. */
   for (j = n; j < 2 * n; ++j)
   {
      t[j] = 0;
   }
   for (i = n; i > 0; --i)
   {
      t[i - 1] = nist32_row(t + i, b, a[i - 1], 0, n);
   }
   #endif
}
#else
#if !defined(ESP_PLATFORM) || !defined(CONFIG_IDF_TARGET_ESP32S3) || (!CONFIG_IDF_TARGET_ESP32S3)
static void nist32_product(U32 *t, const U32 *a, const U32 *b, unsigned n)
{
   if (a == b)
   {
      nist32_square(t, a, n);
   }
   else
   {
      sharkssl_field_product32(t, a, b, n);
   }
}
#endif
#endif


#if (!NIST32_CORTEX_C)
static void nist32_canonical(U32 *r, const U32 *p, unsigned n, U32 high)
{
   U32 difference[12], mask;
   U64 borrow = 0;
   NIST32_DESCEND(n, i,
   {
      U64 v = (U64)r[i - 1] - p[i - 1] - borrow;
      difference[i - 1] = (U32)v;
      borrow = v >> 63;
   });
   mask = (U32)borrow - 1 - high;
   /* With an extra word the low part is below p, so borrow is one. */
   NIST32_DESCEND(n, i,
   {
      r[i - 1] ^= (r[i - 1] ^ difference[i - 1]) & mask;
   });
}
#endif


/* Add the modulus under an all-ones mask and return the carry for halving. */
#if defined(__ICCARM__) && NIST32_CORTEX_C
#pragma inline=forced
#endif
static inline U32 nist32_addMasked(U32 *r, const U32 *p, unsigned n, U32 mask)
{
   U64 carry = 0;
   NIST32_DESCEND(n, i,
   {
      carry += (U64)r[i - 1] + (p[i - 1] & mask);
      r[i - 1] = (U32)carry;
      carry >>= 32;
   });
   return (U32)carry;
}


#if NIST32_CORTEX_C
#if defined(__ICCARM__)
#pragma inline=forced
#endif
static inline void nist32_clearProduct(U32 *t, unsigned n)
{
   NIST32_DESCEND(n, i,
   {
      ((volatile U32*)t)[i - 1] = 0;
      ((volatile U32*)t)[n + i - 1] = 0;
   });
}
#endif


#if defined(__ICCARM__) && NIST32_CORTEX_C
#pragma inline=forced
#endif
static inline void nist32_add(U32 *r, const U32 *a, const U32 *b, const U32 *p, unsigned n)
{
   /* On Cortex-M include ~p + 1 in the sum, as in the final fold. */
   U64 carry = NIST32_CORTEX_C;
   NIST32_DESCEND(n, i,
   {
      carry += (U64)a[i - 1] + b[i - 1] + (NIST32_CORTEX_C ? ~p[i - 1] : 0);
      r[i - 1] = (U32)carry;
      carry >>= 32;
   });
   #if NIST32_CORTEX_C
   (void)nist32_addMasked(r, p, n, (U32)carry - 1);
   #else
   nist32_canonical(r, p, n, (U32)carry);
   #endif
}


#if defined(__ICCARM__) && NIST32_CORTEX_C
#pragma inline=forced
#endif
static inline void nist32_sub(U32 *r, const U32 *a, const U32 *b, const U32 *p, unsigned n)
{
   /* a + ~b + 1 carries exactly when a >= b. */
   U64 carry = 1;
   NIST32_DESCEND(n, i,
   {
      carry += (U64)a[i - 1] + (~b[i - 1]);
      r[i - 1] = (U32)carry;
      carry >>= 32;
   });
   (void)nist32_addMasked(r, p, n, (U32)carry - 1);
}


#if defined(__ICCARM__) && NIST32_CORTEX_C
#pragma inline=forced
#endif
static inline void nist32_half(U32 *a, const U32 *p, unsigned n)
{
   U32 carry = nist32_addMasked(a, p, n, 0 - (a[n - 1] & 1)), next;
   NIST32_DESCEND(n, i,
   {
      next = a[n - i] & 1;
      a[n - i] = (a[n - i] >> 1) | (carry << 31);
      carry = next;
   });
}
#endif


#if SHARKSSL_ECC_P256_FIELD && ((!NIST32_CORTEX_C) || SHARKSSL_ECC_P256_CORTEX_C)
#if defined(__MIPSEB__)
void sharkssl_p256_square_mips(U32 *product, const U32 *a);
void sharkssl_p256_product_mips(U32 *product, const U32 *a, const U32 *b);
void sharkssl_p256_reduce_mips(U32 *r, const U32 *product);
#else
#if !SHARKSSL_ECC_P256_CORTEX_C
#if defined(ESP_PLATFORM) && defined(CONFIG_IDF_TARGET_ESP32S3) && CONFIG_IDF_TARGET_ESP32S3
void sharkssl_p256_product_xtensa(U32 *t, const U32 *a, const U32 *b);
#else
#define sharkssl_p256_product_xtensa(t, a, b) nist32_product(t, a, b, 8)
#endif
void sharkssl_p256_reduce_xtensa(U32 *r, U32 *product);
#endif
static const U32 p256[8] =
{
   0xffffffff, 0x00000001, 0x00000000, 0x00000000,
   0x00000000, 0xffffffff, 0xffffffff, 0xffffffff
};
#endif


#if SHARKSSL_ECC_P256_CORTEX_C
/**
 * Collect the columns of the P-256 reduction in SP 800-186, G.1.2.
 * For B = 2^32, B^8 = B^7 - B^6 - B^3 + 1 modulo p. Adding 5p
 * keeps the final carry nonnegative. All signed columns fit in 36 bits.
 * The ordinary fold x is below 2p. Fold one extra R = 2^256 - p
 * so x + R carries exactly when x >= p. In the absence of a carry,
 * adding p modulo 2^256 removes R and restores x.
 */
static void nist32_reduceP256(U32 *r, const U32 *t)
{
   U32 a = t[7], b = t[6], c = t[5], d = t[4];
   U32 e = t[3], f = t[2], g = t[1], h = t[0];
   S64 ab = (S64)a + b, fg = (S64)f + g, de = (S64)d + e;
   S64 v = t[15] + ab - de - fg - 5;
   S64 k;
   r[7] = (U32)v;
   v = (v >> 32) + t[14] + b + c - e - fg - h;
   r[6] = (U32)v;
   v = (v >> 32) + t[13] + c + d - fg - h;
   r[5] = (U32)v;
   v = (v >> 32) + t[12] + 2 * de + f - ab - h + 5;
   r[4] = (U32)v;
   v = (v >> 32) + t[11] + 2 * ((S64)e + f) + g - b - c;
   r[3] = (U32)v;
   v = (v >> 32) + t[10] + 2 * fg + h - c - d;
   r[2] = (U32)v;
   v = (v >> 32) + t[9] + 2 * ((S64)g + h) + fg - ab + 5;
   r[1] = (U32)v;
   v = (v >> 32) + t[8] + 3 * (S64)h + a - c - de - f - 5;
   r[0] = (U32)v;
   k = (v >> 32) + 5 + 1;
   v = r[7] + k;
   r[7] = (U32)v;
   v = (v >> 32) + r[6];
   r[6] = (U32)v;
   v = (v >> 32) + r[5];
   r[5] = (U32)v;
   v = (v >> 32) + r[4] - k;
   r[4] = (U32)v;
   v = (v >> 32) + r[3];
   r[3] = (U32)v;
   v = (v >> 32) + r[2];
   r[2] = (U32)v;
   v = (v >> 32) + r[1] - k;
   r[1] = (U32)v;
   v = (v >> 32) + r[0] + k;
   r[0] = (U32)v;
   (void)nist32_addMasked(r, p256, 8, (U32)(v >> 32) - 1);
}
#endif


#if defined(__ICCARM__) && SHARKSSL_ECC_P256_CORTEX_C
#pragma optimize=high speed
#endif
void SharkSslP256_mulRaw(U32 *r, const U32 *a, const U32 *b)
{
   U32 t[16];
   #if defined(__MIPSEB__)
   if (a == b)
   {
      sharkssl_p256_square_mips(t, a);
   }
   else
   {
      sharkssl_p256_product_mips(t, a, b);
   }
   sharkssl_p256_reduce_mips(r, t);
   #elif SHARKSSL_ECC_P256_CORTEX_C
   nist32_product(t, a, b, 8);
   nist32_reduceP256(r, t);
   #else
   sharkssl_p256_product_xtensa(t, a, b);
   sharkssl_p256_reduce_xtensa(r, t);
   #endif
   #if SHARKSSL_ECC_P256_CORTEX_C
   nist32_clearProduct(t, 8);
   #else
   sharkssl_clear(t, sizeof(t));
   #endif
}


#if defined(__MIPSEB__)
void SharkSslP256_addRaw(U32 *r, const U32 *a, const U32 *b);
void SharkSslP256_subRaw(U32 *r, const U32 *a, const U32 *b);
void SharkSslP256_halfRaw(U32 *a);
#else
#if defined(__ICCARM__) && SHARKSSL_ECC_P256_CORTEX_C
#pragma optimize=high speed
#endif
void SharkSslP256_addRaw(U32 *r, const U32 *a, const U32 *b)
{
   nist32_add(r, a, b, p256, 8);
}


#if defined(__ICCARM__) && SHARKSSL_ECC_P256_CORTEX_C
#pragma optimize=high speed
#endif
void SharkSslP256_subRaw(U32 *r, const U32 *a, const U32 *b)
{
   nist32_sub(r, a, b, p256, 8);
}


void SharkSslP256_halfRaw(U32 *a)
{
   nist32_half(a, p256, 8);
}
#endif


void SharkSslP256_mulmod(const SharkSslBigInt *a, const SharkSslBigInt *b, SharkSslBigInt *r)
{
   SharkSslP256_mulRaw(r->mem + 8, a->beg, b->beg);
   r->beg = r->mem + 8;
   r->len = 8;
}


void SharkSslP256_addmod(SharkSslBigInt *a, const SharkSslBigInt *b)
{
   SharkSslP256_addRaw(a->beg, a->beg, b->beg);
}


void SharkSslP256_submod(SharkSslBigInt *a, const SharkSslBigInt *b)
{
   SharkSslP256_subRaw(a->beg, a->beg, b->beg);
}
#endif


#if SHARKSSL_ECC_P384_FIELD && ((!NIST32_CORTEX_C) || SHARKSSL_ECC_P384_CORTEX_C)
#if defined(__MIPSEB__)
void sharkssl_p384_square_mips(U32 *product, const U32 *a);
void sharkssl_p384_product_mips(U32 *product, const U32 *a, const U32 *b);
void sharkssl_p384_reduce_mips(U32 *r, const U32 *product);
#else
#if (!SHARKSSL_ECC_P384_CORTEX_C)
#if defined(ESP_PLATFORM) && defined(CONFIG_IDF_TARGET_ESP32S3) && CONFIG_IDF_TARGET_ESP32S3
void sharkssl_p384_product_xtensa(U32 *t, const U32 *a, const U32 *b);
#else
#define sharkssl_p384_product_xtensa(t, a, b) nist32_product(t, a, b, 12)
#endif
void sharkssl_p384_reduce_xtensa(U32 *r, U32 *product);
#endif
static const U32 p384[12] =
{
   0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff,
   0xffffffff, 0xffffffff, 0xffffffff, 0xfffffffe,
   0xffffffff, 0x00000000, 0x00000000, 0xffffffff
};
#endif


#if SHARKSSL_ECC_P384_CORTEX_C
/**
 * With B = 2^32, B^12 = R = B^4 + B^3 - B + 1 modulo p.
 * For high words h[i] = t[11-i], multiplying the high half by R
 * spills h[8]+h[9]-h[11], h[9]+h[10], h[10]+h[11], h[11] above B^12.
 * Add this spill to h[0..3] before collecting the columns of R.
 * The negative terms together are bounded in magnitude by
 * (B-1)*(B^11+2*B^4) < p. The signed carry q is at least -1.
 * Folding (q+1)*R tests the final subtraction as for P-256.
 * If q = -1 the low part is at least R, so the same correction works.
 */
static void nist32_reduceP384(U32 *r, const U32 *t)
{
   S64 a = (S64)t[11] + t[3] + t[2] - t[0];
   S64 b = (S64)t[10] + t[2] + t[1];
   S64 c = (S64)t[9] + t[1] + t[0];
   S64 d = (S64)t[8] + t[0];
   S64 v = t[23] + a;
   S64 k;
   r[11] = (U32)v;
   v = (v >> 32) + t[22] + b - a;
   r[10] = (U32)v;
   v = (v >> 32) + t[21] + c - b;
   r[9] = (U32)v;
   v = (v >> 32) + t[20] + d - c + a;
   r[8] = (U32)v;
   v = (v >> 32) + t[19] + t[7] - d + a + b;
   r[7] = (U32)v;
   v = (v >> 32) + t[18] + t[6] - t[7] + b + c;
   r[6] = (U32)v;
   v = (v >> 32) + t[17] + t[5] - t[6] + c + d;
   r[5] = (U32)v;
   v = (v >> 32) + t[16] + t[4] - t[5] + d + t[7];
   r[4] = (U32)v;
   v = (v >> 32) + t[15] + t[3] - t[4] + t[7] + t[6];
   r[3] = (U32)v;
   v = (v >> 32) + t[14] + t[2] - t[3] + t[6] + t[5];
   r[2] = (U32)v;
   v = (v >> 32) + t[13] + t[1] - t[2] + t[5] + t[4];
   r[1] = (U32)v;
   v = (v >> 32) + t[12] + t[0] - t[1] + t[4] + t[3];
   r[0] = (U32)v;

   k = (v >> 32) + 1;
   v = r[11] + k;
   r[11] = (U32)v;
   v = (v >> 32) + r[10] - k;
   r[10] = (U32)v;
   v = (v >> 32) + r[9];
   r[9] = (U32)v;
   v = (v >> 32) + r[8] + k;
   r[8] = (U32)v;
   NIST32_DESCEND(8, i,
   {
      v = (v >> 32) + r[i - 1] + ((i == 8) ? k : 0);
      r[i - 1] = (U32)v;
   });
   (void)nist32_addMasked(r, p384, 12, (U32)(v >> 32) - 1);
}
#endif


#if defined(__ICCARM__) && SHARKSSL_ECC_P384_CORTEX_C
#pragma optimize=high speed
#endif
void SharkSslP384_mulRaw(U32 *r, const U32 *a, const U32 *b)
{
   U32 t[24];
   #if defined(__MIPSEB__)
   if (a == b)
   {
      sharkssl_p384_square_mips(t, a);
   }
   else
   {
      sharkssl_p384_product_mips(t, a, b);
   }
   sharkssl_p384_reduce_mips(r, t);
   #elif SHARKSSL_ECC_P384_CORTEX_C
   nist32_product(t, a, b, 12);
   nist32_reduceP384(r, t);
   #else
   sharkssl_p384_product_xtensa(t, a, b);
   sharkssl_p384_reduce_xtensa(r, t);
   #endif
   #if SHARKSSL_ECC_P384_CORTEX_C
   nist32_clearProduct(t, 12);
   #else
   sharkssl_clear(t, sizeof(t));
   #endif
}


#if defined(__MIPSEB__)
void SharkSslP384_addRaw(U32 *r, const U32 *a, const U32 *b);
void SharkSslP384_subRaw(U32 *r, const U32 *a, const U32 *b);
void SharkSslP384_halfRaw(U32 *a);
#else
#if defined(__ICCARM__) && SHARKSSL_ECC_P384_CORTEX_C
#pragma optimize=high speed
#endif
void SharkSslP384_addRaw(U32 *r, const U32 *a, const U32 *b)
{
   nist32_add(r, a, b, p384, 12);
}


#if defined(__ICCARM__) && SHARKSSL_ECC_P384_CORTEX_C
#pragma optimize=high speed
#endif
void SharkSslP384_subRaw(U32 *r, const U32 *a, const U32 *b)
{
   nist32_sub(r, a, b, p384, 12);
}


void SharkSslP384_halfRaw(U32 *a)
{
   nist32_half(a, p384, 12);
}
#endif


void SharkSslP384_mulmod(const SharkSslBigInt *a, const SharkSslBigInt *b, SharkSslBigInt *r)
{
   SharkSslP384_mulRaw(r->mem + 12, a->beg, b->beg);
   r->beg = r->mem + 12;
   r->len = 12;
}


void SharkSslP384_addmod(SharkSslBigInt *a, const SharkSslBigInt *b)
{
   SharkSslP384_addRaw(a->beg, a->beg, b->beg);
}


void SharkSslP384_submod(SharkSslBigInt *a, const SharkSslBigInt *b)
{
   SharkSslP384_subRaw(a->beg, a->beg, b->beg);
}
#endif

#undef NIST32_UNROLL
#undef NIST32_DESCEND
#undef NIST32_AT
#undef NIST32_CORTEX_C
