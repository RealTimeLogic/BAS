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
 *   $Id: SharkSslEd25519_X64.h 7269 2026-12-28 15:10:51Z gianluca $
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

/**
 * The point arithmetic of the public verification comes as assembly that
 * expands the field macros in place. Set this to zero to keep the C
 * formulas, which call the field primitives one at a time: the
 * verification is then slower but the port is about ten kilobytes
 * smaller. The assembly files read the same name.
 */
#ifndef SHARKSSL_ECC_ED25519_ASM
#define SHARKSSL_ECC_ED25519_ASM 1
#endif

typedef struct SharkSslEd25519Point
{
   SharkSslEd25519Field x, y, z, t;
} SharkSslEd25519Point;

extern const U64 *sharkssl_ed25519_table(void);
/* Level bit of sharkssl_ed25519_base_adx for a public scalar. */
#define SHARKSSL_ED25519_PUBLIC 512
extern void sharkssl_ed25519_base_adx(SharkSslEd25519Point *p, const U8 *s, const U64 *table, U32 level);
extern void sharkssl_ed25519_reduce_adx(U64 *x);
#if SHARKSSL_ECC_ED25519_ASM
extern void sharkssl_ed25519_double_adx(U64 *p, U32 needT);
extern void sharkssl_ed25519_add_adx(U64 *p, const U64 *q, const U64 *d2, U32 negative);
extern void sharkssl_ed25519_sqrMul_adx(U64 *r, const U64 *a, U32 n, const U64 *b);
extern void sharkssl_ed25519_sqrMul2_adx(U64 *r, const U64 *a, U32 n, const U64 *b);
#endif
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
#if SHARKSSL_ECC_ED25519_ASM
/* 2d modulo p. The assembly addition takes it as a parameter. */
static const SharkSslEd25519Field ed25519D2 =
{
   0xEBD69B9426B2F159ULL, 0x00E0149A8283B156ULL, 0x198E80F2EEF3D130ULL, 0x2406D9DC56DFFCE7ULL
};
#endif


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


/* r = a^(2^n) b, n at least one. The result may replace either input. */
#if SHARKSSL_ECC_ED25519_ASM
#define SharkSslEd25519_sqrMul(r, a, n, b)  sharkssl_ed25519_sqrMul_adx(r, a, n, b)
#define SharkSslEd25519_sqrMul2(r, a, n, b) sharkssl_ed25519_sqrMul2_adx(r[0], a[0], n, b[0])
#else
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
#define SharkSslEd25519_sqrMul2(r, a, n, b) do { \
   SharkSslEd25519_sqrMul(r[0], a[0], n, b[0]); SharkSslEd25519_sqrMul(r[1], a[1], n, b[1]); } while (0)
#endif


/**
 * Decode two points at once, RFC 8032 section 5.1.3: the exponentiations
 * of both alternate, so each fills the latency of the other. The first
 * point is the public key and must not have x = 0; the second is R of
 * the signature, which may. Return a nonzero value if either fails.
 * Only the second point skips T and Z.
 */
static int SharkSslEd25519_decodePair(SharkSslEd25519Point *p, const U8 *key,
                                      SharkSslEd25519Point *r, const U8 *rBytes)
{
   static const SharkSslEd25519Field sqrtMinusOne =
   {
      0xC4EE1B274A0EA0B0ULL, 0x2F431806AD2FE478ULL, 0x2B4D00993DFBD7A7ULL, 0x2B8324804FC1DF0BULL
   };
   SharkSslEd25519Field u[2], v[2], a[2], b[2], t[2], factor[2];
   SharkSslEd25519Point *pt[2];
   const U8 *in[2];
   int i;

   pt[0] = p;
   pt[1] = r;
   in[0] = key;
   in[1] = rBytes;
   for (i = 0; i < 2; i++)
   {
      U64 *y = pt[i]->y;
      memcpy(y, in[i], 32);
      y[3] &= 0x7FFFFFFFFFFFFFFFULL;
      memcpy(t[i], y, sizeof(t[i]));
      sharkssl_ed25519_reduce_adx(t[i]);
      if (memcmp(t[i], y, sizeof(t[i])))
      {
         return -1;
      }
      /* x = u v^3 (u v^7)^((p-5)/8), u = y^2 - 1, v = d y^2 + 1. */
      edSqr(u[i], y);
      edMul(v[i], u[i], ed25519D);
      edSub(u[i], u[i], ed25519One);
      edAdd(v[i], v[i], ed25519One);
      edSqr(t[i], v[i]);
      edMul(factor[i], t[i], v[i]);
      edMul(factor[i], factor[i], u[i]);
      edSqr(t[i], t[i]);
      edMul(t[i], t[i], factor[i]);
   }

   /* Build t^(2^m - 1) for m = 2, 4, 5, 10, 20, 40, 50, 100, 200, 250. */
   SharkSslEd25519_sqrMul2(a, t, 1, t);
   SharkSslEd25519_sqrMul2(a, a, 2, a);
   SharkSslEd25519_sqrMul2(a, a, 1, t);
   SharkSslEd25519_sqrMul2(a, a, 5, a);
   SharkSslEd25519_sqrMul2(b, a, 10, a);
   SharkSslEd25519_sqrMul2(b, b, 20, b);
   SharkSslEd25519_sqrMul2(a, b, 10, a);
   SharkSslEd25519_sqrMul2(b, a, 50, a);
   SharkSslEd25519_sqrMul2(b, b, 100, b);
   SharkSslEd25519_sqrMul2(a, b, 50, a);
   SharkSslEd25519_sqrMul2(a, a, 2, t);

   for (i = 0; i < 2; i++)
   {
      U64 *x = pt[i]->x;
      edMul(x, a[i], factor[i]);
      edSqr(t[i], x);
      edMul(t[i], t[i], v[i]);
      if (!SharkSslEd25519_equal(t[i], u[i]))
      {
         edMul(x, x, sqrtMinusOne);
         edSqr(t[i], x);
         edMul(t[i], t[i], v[i]);
         if (!SharkSslEd25519_equal(t[i], u[i]))
         {
            return -1;
         }
      }
      sharkssl_ed25519_reduce_adx(x);
      if (SharkSslEd25519_equal(x, ed25519Zero))
      {
         /* A key of small order, or no x with the sign bit set. */
         if ((0 == i) || (in[i][31] >> 7))
         {
            return -1;
         }
      }
      else if ((in[i][31] >> 7) != (x[0] & 1))
      {
         edSub(x, ed25519Zero, x);
      }
   }
   memcpy(p->z, ed25519One, sizeof(p->z));
   edMul(p->t, p->x, p->y);
   return 0;
}


/* RFC 8032 section 5.1.4. Extended coordinates, x = X/Z, y = Y/Z, XY = ZT. */
#if SHARKSSL_ECC_ED25519_ASM
#define SharkSslEd25519_double(p, needT)    sharkssl_ed25519_double_adx((p)->x, needT)
#define SharkSslEd25519_add(p, q, negative) sharkssl_ed25519_add_adx((p)->x, (const U64*)(q)->x, ed25519D2, negative)
#else
static void SharkSslEd25519_extend(SharkSslEd25519Point *p, const U64 *e, const U64 *f, const U64 *g, const U64 *h)
{
   edMul(p->x, e, f);
   edMul(p->y, g, h);
   edMul(p->z, f, g);
   edMul(p->t, e, h);
}


static void SharkSslEd25519_double(SharkSslEd25519Point *p, U32 needT)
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
   edMul(p->x, e, f);
   edMul(p->y, g, h);
   edMul(p->z, f, g);
   if (needT)
   {
      edMul(p->t, e, h);
   }
}


static void SharkSslEd25519_add(SharkSslEd25519Point *p, const SharkSslEd25519Point *q, U32 negative)
{
   SharkSslEd25519Field a, b, c, d, e, f, g, h;
   edSub(a, p->y, p->x);
   edSub(e, q->y, q->x);
   edAdd(h, q->y, q->x);
   edMul(a, a, negative ? h : e);
   edAdd(b, p->y, p->x);
   edMul(b, b, negative ? e : h);
   edMul(c, p->t, q->t);
   edMul(c, c, ed25519D);
   edAdd(c, c, c);
   edMul(d, p->z, q->z);
   edAdd(d, d, d);
   edSub(e, b, a);
   edSub(f, d, c);
   edAdd(g, d, c);
   edAdd(h, b, a);
   if (negative)
   {
      SharkSslEd25519_extend(p, e, g, f, h);
   }
   else
   {
      SharkSslEd25519_extend(p, e, f, g, h);
   }
}
#endif


/* Signed digits of a public scalar, with the bucket count of the window. */
#define SHARKSSL_ED25519_SCAN     256
#define SHARKSSL_ED25519_DIGITS   52
#define SHARKSSL_ED25519_BUCKETS  8
#define SHARKSSL_ED25519_POWER    252


/**
 * Width-5 nonadjacent form of a public scalar below 2^253, as the position
 * and the value of each nonzero digit, in increasing position. Each digit
 * is odd, between -15 and 15, and leaves at least four zeros behind it, so
 * one digit in six is nonzero and a scalar never spends more than
 * SHARKSSL_ED25519_DIGITS of them. The scalar arrives in four words, least
 * significant first. Return how many digits were written. A negative digit
 * leaves a carry for the bits above its window: a bit equal to the pending
 * carry gives a zero digit, and the next five bits plus the carry give the
 * digit otherwise.
 */
static int SharkSslEd25519_recode(U8 *position, S8 *value, const U64 *scalar)
{
   U64 w[5];
   U32 carry = 0, window;
   int i = 0, used = 0;

   memcpy(w, scalar, 4 * sizeof(U64));
   w[4] = 0;
   while (i < SHARKSSL_ED25519_SCAN)
   {
      window = (U32)(w[i >> 6] >> (i & 63));
      if ((window & 1) == carry)
      {
         i++;
         continue;
      }
      if ((i & 63) > 59)
      {
         window |= (U32)(w[(i >> 6) + 1] << (64 - (i & 63)));
      }
      window = (window + carry) & 31;
      carry = window >> 4;
      position[used] = (U8)i;
      value[used] = (S8)((S32)window - (S32)(carry << 5));
      used++;
      i += 5;
   }
   return used;
}


/**
 * The weighted sum of the buckets, short of its last addition: with S(k)
 * the sum of the buckets from k upwards, r becomes 2 (S(1) + ... + S(7))
 * and sum becomes S(0), so that r + sum is the sum of (2j+1) bucket[j].
 * Bit j of used tells whether bucket j received a digit, and bit j of
 * sign whether the bucket holds the negation of its value: the addition
 * applies that sign while it reads the bucket, at no cost. A bucket
 * nobody wrote contributes nothing, so the empty ones cost no addition
 * at all. Return bit zero when r holds a point and bit one when sum
 * does. needT asks the last doubling for T, which only an addition to r
 * consumes.
 */
static U32 SharkSslEd25519_combine(SharkSslEd25519Point *r, SharkSslEd25519Point *sum,
                                   const SharkSslEd25519Point *bucket, U32 used, U32 sign, U32 needT)
{
   U32 haveSum = 0, haveR = 0, bit;
   int j;

   for (j = SHARKSSL_ED25519_BUCKETS - 1; j >= 0; j--)
   {
      bit = (sign >> j) & 1;
      if (used & ((U32)1 << j))
      {
         if (haveSum)
         {
            SharkSslEd25519_add(sum, &bucket[j], bit);
         }
         else if (0 == bit)
         {
            *sum = bucket[j];
            haveSum = 1;
         }
         else
         {
            /* The first bucket of the sum is the one sign that needs a negation. */
            memset(sum, 0, sizeof(*sum));
            sum->y[0] = sum->z[0] = 1;
            SharkSslEd25519_add(sum, &bucket[j], 1);
            haveSum = 1;
         }
      }
      if ((j > 0) && haveSum)
      {
         if (haveR)
         {
            SharkSslEd25519_add(r, sum, 0);
         }
         else
         {
            *r = *sum;
            haveR = 1;
         }
      }
   }
   if (haveR)
   {
      SharkSslEd25519_double(r, needT);
   }
   return haveR | (haveSum << 1);
}


/* The last addition of the weighted sum, for the product that is needed. */
static void SharkSslEd25519_total(SharkSslEd25519Point *r, const SharkSslEd25519Point *sum, U32 have)
{
   if (have & 1)
   {
      if (have & 2)
      {
         SharkSslEd25519_add(r, sum, 0);
      }
   }
   else if (have & 2)
   {
      *r = *sum;
   }
   else
   {
      /* Every bucket empty: the scalar is zero and so is its product. */
      memset(r, 0, sizeof(*r));
      r->y[0] = r->z[0] = 1;
   }
}


/**
 * Whether the weighted sum of the buckets is the neutral point, which is
 * the question the subgroup check asks and the only use its product has.
 * The sum vanishes when r is the opposite of sum, and two projective
 * points are opposite when X1 Z2 + X2 Z1 and Y1 Z2 - Y2 Z1 both vanish:
 * four multiplications in place of the nine of the addition that the
 * product itself would cost. A point of the curve never has a zero Z,
 * and rejecting one keeps the comparison from reading a coordinate that
 * carries no point.
 */
static int SharkSslEd25519_neutral(const SharkSslEd25519Point *r,
                                   const SharkSslEd25519Point *sum, U32 have)
{
   SharkSslEd25519Field t, u;

   if (3 != have)
   {
      if (0 == have)
      {
         return 0;
      }
      r = (have & 1) ? r : sum;
      return ((!SharkSslEd25519_equal(r->x, ed25519Zero)) ||
              SharkSslEd25519_equal(r->z, ed25519Zero) ||
              (!SharkSslEd25519_equal(r->y, r->z))) ? -1 : 0;
   }
   if (SharkSslEd25519_equal(r->z, ed25519Zero) || SharkSslEd25519_equal(sum->z, ed25519Zero))
   {
      return -1;
   }
   edMul(t, r->x, sum->z);
   edMul(u, sum->x, r->z);
   edAdd(t, t, u);
   if (!SharkSslEd25519_equal(t, ed25519Zero))
   {
      return -1;
   }
   edMul(t, r->y, sum->z);
   edMul(u, sum->y, r->z);
   return SharkSslEd25519_equal(t, u) ? 0 : -1;
}


/**
 * The digits of the order, which no signature changes: the position and
 * the value of each nonzero digit of the width-five form of L, whose
 * remainder below 2^125 fills the lower half and whose leading power of
 * two is the last entry. The lab test compares the table with
 * SharkSslEd25519_recode of the live order.
 */
#define SHARKSSL_ED25519_TERMS 23
static const U8 ed25519OrderPosition[SHARKSSL_ED25519_TERMS] =
{
     0,   5,  10,  17,  24,  29,  34,  40,  45,  50,  59,  65,
    70,  77,  83,  88,  93, 101, 107, 112, 117, 122, 252
};
static const S8 ed25519OrderDigit[SHARKSSL_ED25519_TERMS] =
{
    13,  -1, -11,  -5,  -3, -13,   7,   3, -13,   5,  11,  11,
   -13,  -3,  -1,   3, -11,  15,  -1,  -1,   7,   5,   1
};


/**
 * The operation a digit asks of its bucket: which of the sixteen buckets
 * in the low four bits, then whether there is an operation at all, whether
 * the bucket is still empty and takes a copy of the double, and whether
 * the addition subtracts it. The first digit of a bucket leaves its sign
 * in sign, and every later addition to that bucket applies that sign as it
 * reads the bucket, at no cost.
 */
static U32 SharkSslEd25519_operation(U32 set, S32 digit, U32 *used, U32 *sign)
{
   U32 slot = (U32)((digit < 0) ? -digit : digit) >> 1;
   U32 bit = (U32)1 << slot;
   U32 op = 16 | (slot + SHARKSSL_ED25519_BUCKETS * set);

   if (used[set] & bit)
   {
      op |= (((U32)(digit < 0)) ^ ((sign[set] >> slot) & 1)) << 6;
   }
   else
   {
      used[set] |= bit;
      if (digit < 0)
      {
         sign[set] |= bit;
      }
      op |= 32;
   }
   return op;
}


/* One planned operation, on the double the chain holds. The operation
   numbers the buckets of both scalars in one sequence, so bucket is the
   first of the sixteen. */
static void SharkSslEd25519_apply(SharkSslEd25519Point *bucket, const SharkSslEd25519Point *a, U32 op)
{
   if (op & 32)
   {
      bucket[op & 15] = *a;
   }
   else
   {
      SharkSslEd25519_add(&bucket[op & 15], a, (op >> 6) & 1);
   }
}


#if SHARKSSL_ECC_ED25519_ASM
extern void sharkssl_ed25519_chain_adx(U64 *a, const U32 *plan, U32 steps,
                                       U64 *bucket, const U64 *d2);
#endif


/**
 * Share the successive doubles of A between the subgroup check and the
 * signature check. Each nonzero digit adds the current double to the
 * bucket of its magnitude, and the buckets of a scalar are combined
 * once at the end. Only the product of the challenge is wanted: of the
 * product of the order the caller asks no more than whether it is the
 * neutral point, which is what the return value answers. The function
 * modifies A and leaves its scratch point in p.
 *
 * The two digit strings are merged into a plan, one step for each position
 * that carries a digit: how many doublings reach it, which need no T
 * because no digit follows them, and the one or two bucket operations of
 * the position itself. The chain then runs without consulting a digit
 * again, which is what lets the assembly spend a single prologue on all of
 * it. Every decision about buckets and signs stays here.
 */
static int SharkSslEd25519_products(SharkSslEd25519Point *p, SharkSslEd25519Point *q,
                                    SharkSslEd25519Point *a, const SharkSslEdNum *k)
{
   SharkSslEd25519Point bucket[2][SHARKSSL_ED25519_BUCKETS];
   SharkSslEd25519Point sum;
   U8 position[SHARKSSL_ED25519_DIGITS];
   S8 value[SHARKSSL_ED25519_DIGITS];
   U32 plan[SHARKSSL_ED25519_DIGITS + SHARKSSL_ED25519_TERMS];
   U64 scalar[4];
   U32 used[2], sign[2], have, steps = 0;
   int i, count, term = 0, next = 0, at = 0, rc;

   used[0] = used[1] = sign[0] = sign[1] = 0;
   for (i = 0; i < 4; i++)
   {
      scalar[i] = ((U64)k->v[6 - 2 * i] << 32) | k->v[7 - 2 * i];
   }
   count = SharkSslEd25519_recode(position, value, scalar);
   for (;;)
   {
      U32 op[2], low, high;
      low = (term < SHARKSSL_ED25519_TERMS) ? ed25519OrderPosition[term] : SHARKSSL_ED25519_SCAN;
      high = (next < count) ? position[next] : SHARKSSL_ED25519_SCAN;
      i = (int)((low < high) ? low : high);
      if (i >= SHARKSSL_ED25519_SCAN)
      {
         break;
      }
      op[0] = op[1] = 0;
      if ((U32)i == low)
      {
         op[0] = SharkSslEd25519_operation(0, ed25519OrderDigit[term], used, sign);
         term++;
      }
      if ((U32)i == high)
      {
         op[1] = SharkSslEd25519_operation(1, value[next], used, sign);
         next++;
      }
      if (0 == i)
      {
         /* The first position doubles nothing: its digits take A as it is. */
         if (op[0])
         {
            SharkSslEd25519_apply(bucket[0], a, op[0]);
         }
         if (op[1])
         {
            SharkSslEd25519_apply(bucket[0], a, op[1]);
         }
         continue;
      }
      plan[steps++] = (U32)(i - at - 1) | (op[0] << 16) | (op[1] << 24);
      at = i;
   }

   #if SHARKSSL_ECC_ED25519_ASM
   if (steps)
   {
      sharkssl_ed25519_chain_adx(a->x, plan, steps, bucket[0][0].x, ed25519D2);
   }
   #else
   for (next = 0; (U32)next < steps; next++)
   {
      U32 entry = plan[next];
      for (i = (int)(entry & 0xFFFF); i >= 0; i--)
      {
         /* The addend needs T, a doubling without one needs only X, Y and Z. */
         SharkSslEd25519_double(a, (U32)(0 == i));
      }
      if (entry & (16 << 16))
      {
         SharkSslEd25519_apply(bucket[0], a, (entry >> 16) & 0xFF);
      }
      if (entry & ((U32)16 << 24))
      {
         SharkSslEd25519_apply(bucket[0], a, (entry >> 24) & 0xFF);
      }
   }
   #endif
   have = SharkSslEd25519_combine(p, &sum, bucket[0], used[0], sign[0], 0);
   rc = SharkSslEd25519_neutral(p, &sum, have);
   have = SharkSslEd25519_combine(q, &sum, bucket[1], used[1], sign[1], 1);
   SharkSslEd25519_total(q, &sum, have);
   sharkssl_clear(bucket, sizeof(bucket));
   return rc;
}


/**
 * R must be the point [S]B - [k]A. Decoding R next to A and comparing
 * the projective coordinates gives the same answer as comparing the
 * encoding of [S]B - [k]A with R: the decoding rejects what no encoding
 * produces, a noncanonical y, no square root, or x = 0 with the sign bit.
 */
static int SharkSslEd25519_verify(const U8 *key, const U8 *sig, const SharkSslEdNum *k, const U64 *table)
{
   SharkSslEd25519Point a, p, q, r;
   SharkSslEd25519Field t;

   if (SharkSslEd25519_decodePair(&a, key, &r, sig))
   {
      return -1;
   }
   if (SharkSslEd25519_products(&p, &q, &a, k))
   {
      return -1;
   }
   /* S is public: the comb may read its entries directly. */
   sharkssl_ed25519_base_adx(&p, sig + 32, table, SHARKSSL_X25519_FIXED_BASE | SHARKSSL_ED25519_PUBLIC);
   SharkSslEd25519_add(&p, &q, 1);
   if (SharkSslEd25519_equal(p.z, ed25519Zero))
   {
      return -1;
   }
   edMul(t, r.x, p.z);
   if (!SharkSslEd25519_equal(t, p.x))
   {
      return -1;
   }
   edMul(t, r.y, p.z);
   return SharkSslEd25519_equal(t, p.y) ? 0 : -1;
}

#undef edMul
#undef edSqr
#undef edAdd
#undef edSub

#endif  /* SHARKSSL_ED25519_X64_H */
