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
 *   $Id: SharkSslEd25519_X64.h 7247 2026-12-21 20:34:02Z gianluca $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
 *
 *   This software is copyrighted by and is the sole property of Real
 *   Time Logic LLC.  All rights, title, ownership, or other interests in
 *   the software remain the property of Real Time Logic LLC.  This
 *   software may only be used in accordance with the terms and
 *   conditions stipulated in the corresponding license agreement under
 *   which the software has been supplied.  Any unauthorized use,
 *   duplication, transmission, distribution, or disclosure of this
 *   software is expressly forbidden.
 *
 *   This Copyright notice may not be removed or modified without prior
 *   written consent of Real Time Logic LLC.
 *
 *   Real Time Logic LLC. reserves the right to modify this software
 *   without notice.
 *
 *               http://www.realtimelogic.com
 *               http://www.sharkssl.com
 ****************************************************************************
 *
 */

#ifndef SHARKSSL_ED25519_X64_H
#define SHARKSSL_ED25519_X64_H

/**
 * Ed25519 with the x64 X25519 field and base point table.
 * Four little-endian words represent a residue modulo 2p. Reduce
 * modulo p only for comparisons and encoding. The table is available
 * when the processor and the OS support BMI2, ADX and AVX2.
 */
typedef U64 SharkSslEd25519Field[4];

typedef struct SharkSslEd25519Point
{
   SharkSslEd25519Field x, y, z, t;
} SharkSslEd25519Point;

extern const U64 *sharkssl_ed25519_table(void);
extern void sharkssl_ed25519_base_adx(SharkSslEd25519Point *p, const U8 *s, const U64 *table, U32 level);
extern void sharkssl_ed25519_reduce_adx(U64 *x);
extern void sharkssl_x25519_inv4_adx(U64 *r, const U64 *a);
extern void sharkssl_x25519_mul4_adx(U64 *r, const U64 *a, const U64 *b);
extern void sharkssl_x25519_sq4_adx(U64 *r, const U64 *a);
extern void sharkssl_x25519_add4_adx(U64 *r, const U64 *a, const U64 *b);
extern void sharkssl_x25519_sub4_adx(U64 *r, const U64 *a, const U64 *b);

#define edMul sharkssl_x25519_mul4_adx
#define edSqr sharkssl_x25519_sq4_adx
#define edAdd sharkssl_x25519_add4_adx
#define edSub sharkssl_x25519_sub4_adx

static const SharkSslEd25519Field ed25519Zero = {0};
static const SharkSslEd25519Field ed25519One = {1};
static const SharkSslEd25519Field ed25519D =
{
   0x75EB4DCA135978A3ULL, 0x00700A4D4141D8ABULL, 0x8CC740797779E898ULL, 0x52036CEE2B6FFE73ULL
};


/* RFC 8032 section 5.1.2. The sign bit is the low bit of the affine x. */
static void SharkSslEd25519_encode(U8 *out, SharkSslEd25519Point *p)
{
   sharkssl_x25519_inv4_adx(p->z, p->z);
   edMul(p->x, p->x, p->z);
   edMul(p->y, p->y, p->z);
   sharkssl_ed25519_reduce_adx(p->x);
   sharkssl_ed25519_reduce_adx(p->y);
   memcpy(out, p->y, 32);
   out[31] |= (U8)((p->x[0] & 1) << 7);
}


/**
 * Reduce 512 bits modulo L. With m = floor(2^512 / L), the top nine
 * words of x*m give floor(x*m / 2^512). This is floor(x/L) or one
 * less, hence 0 <= x - q*L < 2L < 2^256. Only the low eight words
 * are needed for the subtraction. Always subtract L once more and
 * select with the borrow, also for the private nonce and product.
 */
static void SharkSslEd25519_reduceScalar(SharkSslBigInt *x, const SharkSslBigInt *order)
{
   static const U32 reciprocal[9] =
   {
      0x0000000F, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFEB,
      0x2106215D, 0x086329A7, 0xED9CE5A3, 0x0A2C131B
   };
   SharkSslBigInt m, q, t;
   U32 tmp[25 + 17], *r = x->beg + 8, mask;
   U64 borrow = 0, z;
   int i;

   baAssert((x->len == 16) && (order->len == 8));
   SharkSslBigInt_constructor_w(&m, 9, (void*)reciprocal);
   SharkSslBigInt_constructor_w(&q, 25, tmp);
   SharkSslBigInt_mult(x, &m, &q);
   q.len = 9;
   SharkSslBigInt_constructor_w(&t, 17, tmp + 25);
   SharkSslBigInt_mult(&q, order, &t);
   for (i = 7; i >= 0; i--)
   {
      z = (U64)r[i] - t.beg[i + 9] - borrow;
      r[i] = (U32)z;
      borrow = z >> 63;
   }
   borrow = 0;
   for (i = 7; i >= 0; i--)
   {
      z = (U64)r[i] - order->beg[i] - borrow;
      tmp[i] = (U32)z;
      borrow = z >> 63;
   }
   mask = 0 - (U32)borrow;
   SHARKSSL_VALUE_BARRIER(mask);
   for (i = 0; i < 8; i++)
   {
      r[i] = tmp[i] ^ ((r[i] ^ tmp[i]) & mask);
   }
   memset(x->beg, 0, 8 * sizeof(U32));
   sharkssl_clear(tmp, sizeof(tmp));
}


#if SHARKSSL_HAS_MLDSA_EDDSA_SIGN
/**
 * Both private multiplications use the same signed comb as X25519.
 * The assembly scans every entry in each column, also for a zero scalar.
 */
static void SharkSslEd25519_secretBase(U8 *out, const SharkSslEdNum *scalar, const U64 *table)
{
   SharkSslEd25519Point p;
   U8 k[32];
   int i;

   for (i = 0; i < 8; i++)
   {
      PUT_U32_LE(scalar->v[7 - i], k, 4 * i);
   }
   sharkssl_ed25519_base_adx(&p, k, table, SHARKSSL_X25519_FIXED_BASE);
   SharkSslEd25519_encode(out, &p);
   sharkssl_clear(&p, sizeof(p));
   sharkssl_clear(k, sizeof(k));
}
#endif


/* The remaining functions operate on the public key and signature. */
static int SharkSslEd25519_equal(const U64 *a, const U64 *b)
{
   SharkSslEd25519Field t;
   edSub(t, a, b);
   sharkssl_ed25519_reduce_adx(t);
   return !(t[0] | t[1] | t[2] | t[3]);
}


/* r = a^(2^n) b. The result may replace either input. */
static void SharkSslEd25519_sqrMul(U64 *r, const U64 *a, U16 n, const U64 *b)
{
   SharkSslEd25519Field t;
   edSqr(t, a);
   while (--n)
   {
      edSqr(t, t);
   }
   edMul(r, t, b);
}


static int SharkSslEd25519_decode(SharkSslEd25519Point *p, const U8 *key)
{
   static const SharkSslEd25519Field sqrtMinusOne =
   {
      0xC4EE1B274A0EA0B0ULL, 0x2F431806AD2FE478ULL, 0x2B4D00993DFBD7A7ULL, 0x2B8324804FC1DF0BULL
   };
   SharkSslEd25519Field u, v, a, b, t, factor;
   U8 sign = key[31] >> 7;

   memcpy(p->y, key, 32);
   p->y[3] &= 0x7FFFFFFFFFFFFFFFULL;
   memcpy(t, p->y, sizeof(t));
   sharkssl_ed25519_reduce_adx(t);
   if (memcmp(t, p->y, sizeof(t)))
   {
      return -1;
   }

   /* x = u v^3 (u v^7)^((p-5)/8), u = y^2 - 1, v = d y^2 + 1. */
   edSqr(u, p->y);
   edMul(v, u, ed25519D);
   edSub(u, u, ed25519One);
   edAdd(v, v, ed25519One);
   edSqr(t, v);
   edMul(factor, t, v);
   edMul(factor, factor, u);
   edSqr(t, t);
   edMul(t, t, factor);

   /* Build t^(2^m - 1) for m = 2, 4, 5, 10, 20, 40, 50, 100, 200, 250. */
   SharkSslEd25519_sqrMul(a, t, 1, t);
   SharkSslEd25519_sqrMul(a, a, 2, a);
   SharkSslEd25519_sqrMul(a, a, 1, t);
   SharkSslEd25519_sqrMul(a, a, 5, a);
   SharkSslEd25519_sqrMul(b, a, 10, a);
   SharkSslEd25519_sqrMul(b, b, 20, b);
   SharkSslEd25519_sqrMul(a, b, 10, a);
   SharkSslEd25519_sqrMul(b, a, 50, a);
   SharkSslEd25519_sqrMul(b, b, 100, b);
   SharkSslEd25519_sqrMul(a, b, 50, a);
   SharkSslEd25519_sqrMul(a, a, 2, t);
   edMul(p->x, a, factor);
   edSqr(t, p->x);
   edMul(t, t, v);
   if (!SharkSslEd25519_equal(t, u))
   {
      edMul(p->x, p->x, sqrtMinusOne);
      edSqr(t, p->x);
      edMul(t, t, v);
      if (!SharkSslEd25519_equal(t, u))
      {
         return -1;
      }
   }
   sharkssl_ed25519_reduce_adx(p->x);
   if (SharkSslEd25519_equal(p->x, ed25519Zero))
   {
      return -1;
   }
   if (sign != (p->x[0] & 1))
   {
      edSub(p->x, ed25519Zero, p->x);
   }
   memcpy(p->z, ed25519One, sizeof(p->z));
   edMul(p->t, p->x, p->y);
   return 0;
}


/* RFC 8032 section 5.1.4. Extended coordinates, x = X/Z, y = Y/Z, XY = ZT. */
static void SharkSslEd25519_extend(SharkSslEd25519Point *p, const U64 *e, const U64 *f, const U64 *g, const U64 *h)
{
   edMul(p->x, e, f);
   edMul(p->y, g, h);
   edMul(p->z, f, g);
   edMul(p->t, e, h);
}


static void SharkSslEd25519_double(SharkSslEd25519Point *p)
{
   SharkSslEd25519Field a, b, c, e, f, g, h;
   edSqr(a, p->x);
   edSqr(b, p->y);
   edSqr(c, p->z);
   edAdd(c, c, c);
   edAdd(e, p->x, p->y);
   edSqr(e, e);
   edAdd(h, a, b);
   edSub(e, h, e);
   edSub(g, a, b);
   edAdd(f, g, c);
   SharkSslEd25519_extend(p, e, f, g, h);
}


static void SharkSslEd25519_add(SharkSslEd25519Point *p, const SharkSslEd25519Point *q)
{
   SharkSslEd25519Field a, b, c, d, e, f, g, h;
   edSub(a, p->y, p->x);
   edSub(b, q->y, q->x);
   edMul(a, a, b);
   edAdd(b, p->y, p->x);
   edAdd(c, q->y, q->x);
   edMul(b, b, c);
   edMul(c, p->t, q->t);
   edMul(c, c, ed25519D);
   edAdd(c, c, c);
   edMul(d, p->z, q->z);
   edAdd(d, d, d);
   edSub(e, b, a);
   edSub(f, d, c);
   edAdd(g, d, c);
   edAdd(h, b, a);
   SharkSslEd25519_extend(p, e, f, g, h);
}


/* Only the public subgroup order and challenge enter this multiplier. */
static void SharkSslEd25519_multiply(SharkSslEd25519Point *p, const SharkSslEd25519Point *a,
                                      const SharkSslEdNum *k)
{
   int i;
   memset(p, 0, sizeof(*p));
   p->y[0] = p->z[0] = 1;
   for (i = 252; i >= 0; i--)
   {
      SharkSslEd25519_double(p);
      if ((k->v[7 - (i >> 5)] >> (i & 31)) & 1)
      {
         SharkSslEd25519_add(p, a);
      }
   }
}


static int SharkSslEd25519_verify(const U8 *key, const U8 *sig, const SharkSslEdNum *k, const U64 *table)
{
   SharkSslEd25519Point a, p, q;
   U8 encoded[32];

   if (SharkSslEd25519_decode(&a, key))
   {
      return -1;
   }
   SharkSslEd25519_multiply(&p, &a, &ed25519.order);
   if ((!SharkSslEd25519_equal(p.x, ed25519Zero)) || SharkSslEd25519_equal(p.z, ed25519Zero) ||
       (!SharkSslEd25519_equal(p.y, p.z)))
   {
      return -1;
   }
   /* Compare the canonical encoding of [S]B - [k]A. This also rejects a noncanonical R. */
   edSub(a.x, ed25519Zero, a.x);
   edSub(a.t, ed25519Zero, a.t);
   SharkSslEd25519_multiply(&p, &a, k);
   sharkssl_ed25519_base_adx(&q, sig + 32, table, SHARKSSL_X25519_FIXED_BASE);
   SharkSslEd25519_add(&p, &q);
   if (SharkSslEd25519_equal(p.z, ed25519Zero))
   {
      return -1;
   }
   SharkSslEd25519_encode(encoded, &p);
   return memcmp(encoded, sig, sizeof(encoded)) ? -1 : 0;
}

#undef edMul
#undef edSqr
#undef edAdd
#undef edSub

#endif  /* SHARKSSL_ED25519_X64_H */
