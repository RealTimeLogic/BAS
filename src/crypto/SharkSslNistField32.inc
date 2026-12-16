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
 *   $Id: SharkSslNistField32.inc 7200 2026-12-16 17:55:12Z gianluca $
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

/* All field arrays contain native words, most significant first. */
#if !defined(__MIPSEB__)
#if SHARKSSL_ECC_P256_CORTEX_C
#include "../SharkSslMulCT.h"
#if defined(__clang__)
#define NIST32_UNROLL _Pragma("clang loop unroll(full)")
#elif defined(__GNUC__) && (__GNUC__ >= 8)
#define NIST32_UNROLL _Pragma("GCC unroll 8")
#else
#define NIST32_UNROLL
#endif

/**
 * Base 2^32 schoolbook product, most significant word first. The sum
 * of a product, a previous word and a carry fits exactly in U64.
 * Baseline and Cortex-M3 use radix 2^16 so each chain fits in a U32.
 */
static void nist32_product(U32 *t, const U32 *a, const U32 *b, unsigned n)
{
   unsigned i, j;
   (void)n;
   #if SHARKSSL_CT_MUL32_SPLIT16
   U16 partial[32], factor[16];

   NIST32_UNROLL
   for (j = 0; j < 8; j++)
   {
      factor[2 * j] = (U16)b[7 - j];
      factor[2 * j + 1] = (U16)(b[7 - j] >> 16);
      partial[2 * j] = partial[2 * j + 1] = 0;
   }
   for (i = 0; i < 16; i++)
   {
      U32 x = (U16)(a[7 - (i >> 1)] >> (16 * (i & 1)));
      U32 c = 0;
      NIST32_UNROLL
      for (j = 0; j < 16; j++)
      {
         c += x * factor[j] + partial[i + j];
         partial[i + j] = (U16)c;
         c >>= 16;
      }
      partial[i + 16] = (U16)c;
   }
   for (i = 0; i < 16; i++)
   {
      t[15 - i] = (U32)partial[2 * i] | ((U32)partial[2 * i + 1] << 16);
   }
   sharkssl_clear(partial, sizeof(partial));
   sharkssl_clear(factor, sizeof(factor));
   #else
   NIST32_UNROLL
   for (j = 0; j < 8; j++)
   {
      t[j] = 0;
   }
   for (i = 8; i > 0; --i)
   {
      U32 x = a[i - 1];
      U64 c = 0;
      NIST32_UNROLL
      for (j = 8; j > 0; --j)
      {
         U32 y = b[j - 1];
         c += (U64)x * y;
         c += t[j - 1];
         if (j == 8)
         {
            t[i + 7] = (U32)c;
         }
         else
         {
            t[j] = (U32)c;
         }
         c >>= 32;
      }
      t[0] = (U32)c;
   }
   #endif
}
#else
#define NIST32_UNROLL
#if !defined(ESP_PLATFORM) || !defined(CONFIG_IDF_TARGET_ESP32S3) || (!CONFIG_IDF_TARGET_ESP32S3)
/**
 * For a square, form each off-diagonal product once. Row i consumes
 * the previous row's carry and introduces one initially zero column.
 * Double the triangle and add the diagonal squares in a single pass.
 */
static void nist32_product(U32 *t, const U32 *a, const U32 *b, unsigned n)
{
   U64 carry = 0;
   unsigned i;
   if (a != b)
   {
      sharkssl_field_product32(t, a, b, n);
      return;
   }
   t[0] = t[2 * n - 1] = 0;
   for (i = n - 1; i > 0; --i)
   {
      t[2 * i] = 0;
      t[2 * i - 1] = sharkssl_muladd_words(t + n + i, a + n, n - i, a[i - 1]);
   }
   for (i = n; i > 0; --i)
   {
      U64 diagonal = (U64)a[i - 1] * a[i - 1];
      carry += 2 * (U64)t[2 * i - 1] + (U32)diagonal;
      t[2 * i - 1] = (U32)carry;
      carry = (carry >> 32) + 2 * (U64)t[2 * i - 2] + (U32)(diagonal >> 32);
      t[2 * i - 2] = (U32)carry;
      carry >>= 32;
   }
}
#endif
#endif


static void nist32_canonical(U32 *r, const U32 *p, unsigned n, U32 high)
{
   U32 difference[12], mask;
   U64 borrow = 0;
   unsigned i;
   NIST32_UNROLL
   for (i = n; i > 0; --i)
   {
      U64 v = (U64)r[i - 1] - p[i - 1] - borrow;
      difference[i - 1] = (U32)v;
      borrow = v >> 63;
   }
   mask = (U32)borrow - 1 - high;
   /* With an extra word the low part is below p, so borrow is one. */
   NIST32_UNROLL
   for (i = 0; i < n; ++i)
   {
      r[i] ^= (r[i] ^ difference[i]) & mask;
   }
}


static void nist32_sub(U32 *r, const U32 *a, const U32 *b, const U32 *p, unsigned n)
{
   U64 carry = 0;
   U32 mask;
   unsigned i;
   NIST32_UNROLL
   for (i = n; i > 0; --i)
   {
      U64 v = (U64)a[i - 1] - b[i - 1] - carry;
      r[i - 1] = (U32)v;
      carry = v >> 63;
   }
   mask = 0 - (U32)carry;
   carry = 0;
   NIST32_UNROLL
   for (i = n; i > 0; --i)
   {
      carry += (U64)r[i - 1] + (p[i - 1] & mask);
      r[i - 1] = (U32)carry;
      carry >>= 32;
   }
}


static void nist32_half(U32 *a, const U32 *p, unsigned n)
{
   U64 carry = 0;
   U32 mask = 0 - (a[n - 1] & 1), next;
   unsigned i;
   NIST32_UNROLL
   for (i = n; i > 0; --i)
   {
      carry += (U64)a[i - 1] + (p[i - 1] & mask);
      a[i - 1] = (U32)carry;
      carry >>= 32;
   }
   NIST32_UNROLL
   for (i = 0; i < n; ++i)
   {
      next = a[i] & 1;
      a[i] = (a[i] >> 1) | ((U32)carry << 31);
      carry = next;
   }
}
#endif


#if SHARKSSL_ECC_P256_FIELD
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
 * The last fold is less than 2p, including the carry above bit 255.
 */
static void nist32_reduceP256(U32 *r, const U32 *t)
{
   S64 a = t[7], b = t[6], c = t[5], d = t[4];
   S64 e = t[3], f = t[2], g = t[1], h = t[0];
   S64 ab = a + b, fg = f + g, de = d + e;
   S64 v = t[15] + ab - de - fg - 5;
   S64 k;
   r[7] = (U32)v;
   v = (v >> 32) + t[14] + b + c - e - fg - h;
   r[6] = (U32)v;
   v = (v >> 32) + t[13] + c + d - fg - h;
   r[5] = (U32)v;
   v = (v >> 32) + t[12] + 2 * de + f - ab - h + 5;
   r[4] = (U32)v;
   v = (v >> 32) + t[11] + 2 * (e + f) + g - b - c;
   r[3] = (U32)v;
   v = (v >> 32) + t[10] + 2 * fg + h - c - d;
   r[2] = (U32)v;
   v = (v >> 32) + t[9] + 2 * (g + h) + fg - ab + 5;
   r[1] = (U32)v;
   v = (v >> 32) + t[8] + 3 * h + a - c - de - f - 5;
   r[0] = (U32)v;
   k = (v >> 32) + 5;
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
   nist32_canonical(r, p256, 8, (U32)(v >> 32));
}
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
   {
      unsigned i;
      NIST32_UNROLL
      for (i = 0; i < 8; i++)
      {
         ((volatile U32*)t)[i] = 0;
         ((volatile U32*)t)[i + 8] = 0;
      }
   }
   #else
   sharkssl_clear(t, sizeof(t));
   #endif
}


#if defined(__MIPSEB__)
void SharkSslP256_addRaw(U32 *r, const U32 *a, const U32 *b);
void SharkSslP256_subRaw(U32 *r, const U32 *a, const U32 *b);
void SharkSslP256_halfRaw(U32 *a);
#else
void SharkSslP256_addRaw(U32 *r, const U32 *a, const U32 *b)
{
   U64 carry = 0;
   unsigned i;
   NIST32_UNROLL
   for (i = 8; i > 0; --i)
   {
      carry += (U64)a[i - 1] + b[i - 1];
      r[i - 1] = (U32)carry;
      carry >>= 32;
   }
   nist32_canonical(r, p256, 8, (U32)carry);
}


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


#undef NIST32_UNROLL
#if SHARKSSL_ECC_P384_ASM && (!SHARKSSL_ECC_P256_CORTEX_C)
#if defined(__MIPSEB__)
void sharkssl_p384_square_mips(U32 *product, const U32 *a);
void sharkssl_p384_product_mips(U32 *product, const U32 *a, const U32 *b);
void sharkssl_p384_reduce_mips(U32 *r, const U32 *product);
#else
#if defined(ESP_PLATFORM) && defined(CONFIG_IDF_TARGET_ESP32S3) && CONFIG_IDF_TARGET_ESP32S3
void sharkssl_p384_product_xtensa(U32 *t, const U32 *a, const U32 *b);
#else
#define sharkssl_p384_product_xtensa(t, a, b) nist32_product(t, a, b, 12)
#endif
void sharkssl_p384_reduce_xtensa(U32 *r, U32 *product);
static const U32 p384[12] = 
{
   0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff,
   0xffffffff, 0xffffffff, 0xffffffff, 0xfffffffe,
   0xffffffff, 0x00000000, 0x00000000, 0xffffffff
};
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
   #else
   sharkssl_p384_product_xtensa(t, a, b);
   sharkssl_p384_reduce_xtensa(r, t);
   #endif
   sharkssl_clear(t, sizeof(t));
}


#if defined(__MIPSEB__)
void SharkSslP384_addRaw(U32 *r, const U32 *a, const U32 *b);
void SharkSslP384_subRaw(U32 *r, const U32 *a, const U32 *b);
void SharkSslP384_halfRaw(U32 *a);
#else
void SharkSslP384_addRaw(U32 *r, const U32 *a, const U32 *b)
{
   U64 carry = 0;
   unsigned i;
   for (i = 12; i > 0; --i)
   {
      carry += (U64)a[i - 1] + b[i - 1];
      r[i - 1] = (U32)carry;
      carry >>= 32;
   }
   nist32_canonical(r, p384, 12, (U32)carry);
}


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
