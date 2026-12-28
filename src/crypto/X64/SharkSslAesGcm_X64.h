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
 *   $Id: SharkSslAesGcm_X64.h 7259 2026-12-24 09:12:25Z gianluca $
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

#ifndef SHARKSSL_AES_GCM_X64_H
#define SHARKSSL_AES_GCM_X64_H

/**
 * One-shot x64 GCM with a single AAD block. The runtime dispatcher checks
 * AES-NI, SSSE3 and PCLMULQDQ before entering this code. The AES-NI backend
 * has already prepared byte-reversed H through H^8 in M0[0..7].
 */
#if defined(_MSC_VER)
#define SHARKSSL_GCM_TARGET
#define SHARKSSL_GCM_INLINE static __forceinline
#else
#define SHARKSSL_GCM_TARGET __attribute__((target("aes,ssse3,pclmul")))
#define SHARKSSL_GCM_INLINE static __inline__ SHARKSSL_GCM_TARGET __attribute__((always_inline))
#endif

typedef struct SharkSslGcmProduct
{
   __m128i lo, mid, hi;
} SharkSslGcmProduct;


SHARKSSL_GCM_INLINE __m128i sharkssl_gcm_reverse(__m128i x)
{
   return _mm_shuffle_epi8(x, _mm_set_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15));
}


SHARKSSL_GCM_INLINE __m128i sharkssl_gcm_roundKey(const SharkSslAesCtx *o, unsigned r)
{
   return _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)&o->key[4 * r]),
                           _mm_set_epi8(12, 13, 14, 15, 8, 9, 10, 11, 4, 5, 6, 7, 0, 1, 2, 3));
}


/* Accumulate the three parts across all blocks before merging and reducing. */
SHARKSSL_GCM_INLINE void sharkssl_gcm_accumulate(SharkSslGcmProduct *p, __m128i x, const U8 h[16])
{
   __m128i y = _mm_loadu_si128((const __m128i*)h);
   p->lo = _mm_xor_si128(p->lo, _mm_clmulepi64_si128(x, y, 0));
   p->hi = _mm_xor_si128(p->hi, _mm_clmulepi64_si128(x, y, 0x11));
   x = _mm_xor_si128(x, _mm_shuffle_epi32(x, 0x4E));
   y = _mm_xor_si128(y, _mm_shuffle_epi32(y, 0x4E));
   p->mid = _mm_xor_si128(p->mid, _mm_clmulepi64_si128(x, y, 0));
}


/* The same byte-reversed reduction as REDUCE_BSWAP_ACCUM in the x64 assembler. */
SHARKSSL_GCM_INLINE __m128i sharkssl_gcm_reduce(SharkSslGcmProduct p)
{
   __m128i m = _mm_xor_si128(p.mid, _mm_xor_si128(p.lo, p.hi));
   __m128i l = _mm_xor_si128(p.lo, _mm_slli_si128(m, 8));
   __m128i h = _mm_xor_si128(p.hi, _mm_srli_si128(m, 8));
   __m128i carry = _mm_srli_epi64(l, 63);

   h = _mm_or_si128(_mm_slli_epi64(h, 1), _mm_alignr_epi8(_mm_srli_epi64(h, 63), carry, 8));
   l = _mm_or_si128(_mm_slli_epi64(l, 1), _mm_slli_si128(carry, 8));
   m = _mm_xor_si128(_mm_slli_epi32(l, 31), _mm_xor_si128(_mm_slli_epi32(l, 30), _mm_slli_epi32(l, 25)));
   l = _mm_xor_si128(l, _mm_slli_si128(m, 12));
   h = _mm_xor_si128(h, _mm_xor_si128(l, _mm_srli_si128(m, 4)));
   h = _mm_xor_si128(h, _mm_srli_epi32(l, 1));
   return _mm_xor_si128(h, _mm_xor_si128(_mm_srli_epi32(l, 2), _mm_srli_epi32(l, 7)));
}


SHARKSSL_GCM_INLINE __m128i sharkssl_gcm_load12(const U8 *src)
{
   U32 hi;
   memcpy(&hi, src + 8, 4);
   return _mm_unpacklo_epi64(_mm_loadl_epi64((const __m128i*)src), _mm_cvtsi32_si128((int)hi));
}


/* The TLS 1.3 and 1.2 AAD lengths are five and thirteen bytes. */
SHARKSSL_GCM_INLINE __m128i sharkssl_gcm_aad(const U8 *auth, unsigned len)
{
   __m128i x;
   if (len == 13)
   {
      return _mm_or_si128(sharkssl_gcm_load12(auth), _mm_set_epi32((int)auth[12], 0, 0, 0));
   }
   if (len == 5)
   {
      U32 lo;
      memcpy(&lo, auth, 4);
      return _mm_set_epi32(0, 0, (int)auth[4], (int)lo);
   }
   x = _mm_setzero_si128();
   memcpy(&x, auth, len);
   return x;
}


SHARKSSL_GCM_INLINE __m128i sharkssl_gcm_counter(__m128i base, U32 n)
{
   #if defined(_MSC_VER)
   n = _byteswap_ulong(n);
   #else
   n = __builtin_bswap32(n);
   #endif
   return _mm_xor_si128(base, _mm_set_epi32((int)n, 0, 0, 0));
}


SHARKSSL_GCM_INLINE __m128i sharkssl_gcm_block(const U8 *input, U8 *output, __m128i pad, SharkSslAesCtx_Type type)
{
   __m128i in = _mm_loadu_si128((const __m128i*)input);
   __m128i out = _mm_xor_si128(in, pad);
   _mm_storeu_si128((__m128i*)output, out);
   return sharkssl_gcm_reverse(type == SharkSslAesCtx_Encrypt ? out : in);
}


/* Never load beyond the last byte, including when input ends at a page boundary. */
static SHARKSSL_GCM_TARGET __m128i sharkssl_gcm_tail(const U8 *input, U8 *output, unsigned len,
                                                     __m128i pad, SharkSslAesCtx_Type type)
{
   __m128i block = _mm_setzero_si128(), ciphertext;

   if (len == 1)
   {
      U8 byte = input[0];
      U8 result = (U8)(byte ^ _mm_cvtsi128_si32(pad));
      output[0] = result;
      if (type == SharkSslAesCtx_Encrypt)
      {
         byte = result;
      }
      return _mm_slli_si128(_mm_cvtsi32_si128(byte), 15);
   }
   memcpy(&block, input, len);
   ciphertext = block;
   block = _mm_xor_si128(block, pad);
   memcpy(output, &block, len);
   if (type == SharkSslAesCtx_Encrypt)
   {
      const __m128i index = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
      ciphertext = _mm_and_si128(block, _mm_cmpgt_epi8(_mm_set1_epi8((char)len), index));
   }
   sharkssl_clear(&block, (U32)sizeof(block));
   return sharkssl_gcm_reverse(ciphertext);
}


#define SHARKSSL_GCM_ROUND5(op) \
   t = op(t, rk); \
   b0 = op(b0, rk); \
   b1 = op(b1, rk); \
   b2 = op(b2, rk); \
   b3 = op(b3, rk)

#define SHARKSSL_GCM_ROUND8(op) \
   SHARKSSL_GCM_ROUND5(op); \
   b4 = op(b4, rk); \
   b5 = op(b5, rk); \
   b6 = op(b6, rk)

#define SHARKSSL_GCM_ROUNDS(rounds) \
   for (r = 1; r < nr; ++r) \
   { \
      rk = sharkssl_gcm_roundKey(&ctx->super, r); \
      rounds(_mm_aesenc_si128); \
   } \
   rk = sharkssl_gcm_roundKey(&ctx->super, nr); \
   rounds(_mm_aesenclast_si128)


/**
 * The AVX2 kernel handles full 128-byte groups starting at counter two.
 * The incoming hash and return value are in byte-reversed GHASH order.
 */
__m128i sharkssl_x86_64_gcm_bulk(const SharkSslAesGcmCtx *ctx, __m128i base, __m128i hash,
                                 const U8 *input, U8 *output, U32 len, int encrypt, unsigned nr);


/**
 * Pipeline each batch of eight counters with GHASH of the preceding batch.
 * The last batch may end with a partial eighth block (113 to 127 bytes).
 */
static SHARKSSL_GCM_TARGET __m128i sharkssl_gcm_bulk(const SharkSslAesGcmCtx *ctx, __m128i base, __m128i hash,
                                                     const U8 *input, U8 *output, U32 len, SharkSslAesCtx_Type type,
                                                     U32 ctr)
{
   const unsigned nr = SHARKSSL_AES_NR_DECODE(ctx->super.nr);
   const __m128i zero = _mm_setzero_si128();
   __m128i pending[8];
   const __m128i rev = sharkssl_gcm_reverse(base);
   __m128i c = _mm_cvtsi32_si128((int)ctr);
   int first = 1;

   for (;;)
   {
      SharkSslGcmProduct p;
      __m128i b0, b1, b2, b3, b4, b5, b6, t, rk;
      unsigned r;

      #define SHARKSSL_GCM_LANE(i) \
         sharkssl_gcm_reverse(_mm_xor_si128(rev, _mm_add_epi32(c, _mm_cvtsi32_si128(i))))
      b0 = SHARKSSL_GCM_LANE(0);
      b1 = SHARKSSL_GCM_LANE(1);
      b2 = SHARKSSL_GCM_LANE(2);
      b3 = SHARKSSL_GCM_LANE(3);
      b4 = SHARKSSL_GCM_LANE(4);
      b5 = SHARKSSL_GCM_LANE(5);
      b6 = SHARKSSL_GCM_LANE(6);
      t = SHARKSSL_GCM_LANE(7);
      #undef SHARKSSL_GCM_LANE
      c = _mm_add_epi32(c, _mm_cvtsi32_si128(8));
      r = 1;
      if (!first)
      {
         pending[0] = _mm_xor_si128(hash, pending[0]);
         p.lo = p.mid = p.hi = zero;
         /* Keep the partial products in registers across the interleaved AES rounds. */
         #if defined(__GNUC__) && !defined(_MSC_VER)
         #define SHARKSSL_GCM_KEEP() \
            __asm__ ("" : "+x"(p.lo), "+x"(p.mid), "+x"(p.hi))
         #else
         #define SHARKSSL_GCM_KEEP() ((void)0)
         #endif
         #define SHARKSSL_GCM_PIPE(i) \
            sharkssl_gcm_accumulate(&p, pending[i], ctx->M0[7 - (i)]); \
            rk = sharkssl_gcm_roundKey(&ctx->super, (i) + 1); \
            SHARKSSL_GCM_ROUND8(_mm_aesenc_si128); \
            SHARKSSL_GCM_KEEP()

         SHARKSSL_GCM_PIPE(0);
         SHARKSSL_GCM_PIPE(1);
         SHARKSSL_GCM_PIPE(2);
         SHARKSSL_GCM_PIPE(3);
         SHARKSSL_GCM_PIPE(4);
         SHARKSSL_GCM_PIPE(5);
         SHARKSSL_GCM_PIPE(6);
         SHARKSSL_GCM_PIPE(7);
         #undef SHARKSSL_GCM_KEEP
         #undef SHARKSSL_GCM_PIPE
         hash = sharkssl_gcm_reduce(p);
         r = 9;
      }
      for (; r < nr; r++)
      {
         rk = sharkssl_gcm_roundKey(&ctx->super, r);
         SHARKSSL_GCM_ROUND8(_mm_aesenc_si128);
      }
      rk = sharkssl_gcm_roundKey(&ctx->super, nr);
      SHARKSSL_GCM_ROUND8(_mm_aesenclast_si128);

      #define SHARKSSL_GCM_PEND(i,b) \
         pending[i] = sharkssl_gcm_block(input + 16 * (i), output + 16 * (i), b, type)
      SHARKSSL_GCM_PEND(0, b0);
      SHARKSSL_GCM_PEND(1, b1);
      SHARKSSL_GCM_PEND(2, b2);
      SHARKSSL_GCM_PEND(3, b3);
      SHARKSSL_GCM_PEND(4, b4);
      SHARKSSL_GCM_PEND(5, b5);
      SHARKSSL_GCM_PEND(6, b6);
      if (len <= 128)
      {
         if (len == 128)
         {
            SHARKSSL_GCM_PEND(7, t);
         }
         else
         {
            pending[7] = sharkssl_gcm_tail(input + 112, output + 112, len - 112, t, type);
         }
         pending[0] = _mm_xor_si128(hash, pending[0]);
         p.lo = p.mid = p.hi = zero;
         for (r = 0; r < 8; r++)
         {
            sharkssl_gcm_accumulate(&p, pending[r], ctx->M0[7 - r]);
         }
         sharkssl_clear(pending, (U32)sizeof(pending));
         return sharkssl_gcm_reduce(p);
      }
      SHARKSSL_GCM_PEND(7, t);
      #undef SHARKSSL_GCM_PEND
      len -= 128;
      input += 128;
      output += 128;
      first = 0;
   }
}


/**
 * All branches and power indices depend on public parameters. For up to
 * six ciphertext blocks, combine AAD, ciphertext and lengths into one
 * reduction. Otherwise process eight blocks per group, carrying the hash
 * in byte-reversed form. In the last group, encrypt J0 alongside the data.
 */
static SHARKSSL_GCM_TARGET int sharkssl_gcm_x64(const SharkSslAesGcmCtx *ctx, const U8 iv[12], U8 tag[16],
                                                const U8 *auth, U16 authlen, const U8 *input, U8 *output,
                                                U32 len, SharkSslAesCtx_Type type)
{
   const unsigned nr = SHARKSSL_AES_NR_DECODE(ctx->super.nr);
   const __m128i lengths = _mm_set_epi64x((U64)authlen << 3, (U64)len << 3);
   const __m128i zero = _mm_setzero_si128();
   __m128i base, hash = zero, t, b0, b1, b2, b3, b4, b5, b6, rk;
   SharkSslGcmProduct p;
   U32 ctr = 2;
   unsigned r, n;

   base = sharkssl_gcm_load12(iv);
   base = _mm_xor_si128(base, sharkssl_gcm_roundKey(&ctx->super, 0));
   p.lo = p.mid = p.hi = zero;
   if (authlen)
   {
      hash = sharkssl_gcm_reverse(sharkssl_gcm_aad(auth, authlen));
      if (len <= 96)
      {
         sharkssl_gcm_accumulate(&p, hash, ctx->M0[((len + 15) >> 4) + 1]);
         hash = zero;
      }
      else
      {
         sharkssl_gcm_accumulate(&p, hash, ctx->M0[0]);
         hash = sharkssl_gcm_reduce(p);
         p.lo = p.mid = p.hi = zero;
      }
   }

   if ((len >= 128) && sharkssl_x86_avx2Available())
   {
      U32 full = len & ~127U;
      hash = sharkssl_x86_64_gcm_bulk(ctx, base, hash, input, output, full, type == SharkSslAesCtx_Encrypt, nr);
      input += full;
      output += full;
      ctr += full >> 4;
      len -= full;
   }
   if (len > 112)
   {
      U32 full = len & ~127U;
      if (len - full > 112)
      {
         full = len;
      }
      hash = sharkssl_gcm_bulk(ctx, base, hash, input, output, full, type, ctr);
      input += full;
      output += full;
      ctr += full >> 4;
      len -= full;
   }
   t = sharkssl_gcm_counter(base, 1);
   b0 = sharkssl_gcm_counter(base, ctr);
   b1 = sharkssl_gcm_counter(base, ctr + 1);
   b2 = sharkssl_gcm_counter(base, ctr + 2);
   b3 = sharkssl_gcm_counter(base, ctr + 3);
   if (len <= 64)
   {
      b4 = b5 = b6 = zero;
      SHARKSSL_GCM_ROUNDS(SHARKSSL_GCM_ROUND5);
   }
   else
   {
      b4 = sharkssl_gcm_counter(base, ctr + 4);
      b5 = sharkssl_gcm_counter(base, ctr + 5);
      b6 = sharkssl_gcm_counter(base, ctr + 6);
      SHARKSSL_GCM_ROUNDS(SHARKSSL_GCM_ROUND8);
   }

   n = (len + 15) >> 4;
   if ((ctr != 2) || (len > 96))
   {
      sharkssl_gcm_accumulate(&p, hash, ctx->M0[n]);
   }
   sharkssl_gcm_accumulate(&p, lengths, ctx->M0[0]);
   if (len)
   {
      __m128i last = b0;
      #define SHARKSSL_GCM_NEXT(i, b) \
         if (n > (i)) \
         { \
            hash = sharkssl_gcm_block(input, output, last, type); \
            sharkssl_gcm_accumulate(&p, hash, ctx->M0[n - (i) + 1]); \
            input += 16; \
            output += 16; \
            last = b; \
         }
      SHARKSSL_GCM_NEXT(1, b1)
      SHARKSSL_GCM_NEXT(2, b2)
      SHARKSSL_GCM_NEXT(3, b3)
      SHARKSSL_GCM_NEXT(4, b4)
      SHARKSSL_GCM_NEXT(5, b5)
      SHARKSSL_GCM_NEXT(6, b6)
      #undef SHARKSSL_GCM_NEXT
      if (len & 15)
      {
         hash = sharkssl_gcm_tail(input, output, len & 15, last, type);
      }
      else
      {
         hash = sharkssl_gcm_block(input, output, last, type);
      }
      sharkssl_gcm_accumulate(&p, hash, ctx->M0[1]);
   }
   t = _mm_xor_si128(t, sharkssl_gcm_reverse(sharkssl_gcm_reduce(p)));
   if (type == SharkSslAesCtx_Encrypt)
   {
      _mm_storeu_si128((__m128i*)tag, t);
      return 0;
   }
   t = _mm_cmpeq_epi8(t, _mm_loadu_si128((const __m128i*)tag));
   return _mm_movemask_epi8(t) != 0xFFFF;
}

#undef SHARKSSL_GCM_ROUNDS
#undef SHARKSSL_GCM_ROUND8
#undef SHARKSSL_GCM_ROUND5
#undef SHARKSSL_GCM_INLINE
#undef SHARKSSL_GCM_TARGET

#endif  /* SHARKSSL_AES_GCM_X64_H */
