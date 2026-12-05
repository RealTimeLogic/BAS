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
 *   $Id: SharkSslNistField32.inc 7052 2026-12-02 00:25:01Z gianluca $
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


static void nist32_canonical(U32 *r, const U32 *p, unsigned n, U32 high)
{
   U32 difference[12], mask;
   U64 borrow = 0;
   unsigned i;
   for (i = n; i > 0; --i)
   {
      U64 v = (U64)r[i - 1] - p[i - 1] - borrow;
      difference[i - 1] = (U32)v;
      borrow = v >> 63;
   }
   mask = (U32)borrow - 1u - high;
   /* With an extra word the low part is below p, so borrow is one. */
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
   for (i = n; i > 0; --i)
   {
      U64 v = (U64)a[i - 1] - b[i - 1] - carry;
      r[i - 1] = (U32)v;
      carry = v >> 63;
   }
   mask = 0u - (U32)carry;
   carry = 0;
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
   U32 mask = 0u - (a[n - 1] & 1u), next;
   unsigned i;
   for (i = n; i > 0; --i)
   {
      carry += (U64)a[i - 1] + (p[i - 1] & mask);
      a[i - 1] = (U32)carry;
      carry >>= 32;
   }
   for (i = 0; i < n; ++i)
   {
      next = a[i] & 1u;
      a[i] = (a[i] >> 1) | ((U32)carry << 31);
      carry = next;
   }
}
#endif


#if SHARKSSL_ECC_P256_ASM
#if defined(__MIPSEB__)
void sharkssl_p256_square_mips(U32 *product, const U32 *a);
void sharkssl_p256_product_mips(U32 *product, const U32 *a, const U32 *b);
void sharkssl_p256_reduce_mips(U32 *r, const U32 *product);
#else
#if defined(ESP_PLATFORM) && defined(CONFIG_IDF_TARGET_ESP32S3) && CONFIG_IDF_TARGET_ESP32S3
void sharkssl_p256_product_xtensa(U32 *t, const U32 *a, const U32 *b);
#else
#define sharkssl_p256_product_xtensa(t, a, b) nist32_product(t, a, b, 8)
#endif
void sharkssl_p256_reduce_xtensa(U32 *r, U32 *product);
static const U32 p256[8] = 
{
   0xffffffff, 0x00000001, 0x00000000, 0x00000000,
   0x00000000, 0xffffffff, 0xffffffff, 0xffffffff
};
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
   #else
   sharkssl_p256_product_xtensa(t, a, b);
   sharkssl_p256_reduce_xtensa(r, t);
   #endif
   sharkssl_clear(t, sizeof(t));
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


#if SHARKSSL_ECC_P384_ASM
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
