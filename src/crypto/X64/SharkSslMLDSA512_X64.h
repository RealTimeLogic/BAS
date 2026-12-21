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
 *   $Id: SharkSslMLDSA512_X64.h 7252 2026-12-21 22:32:21Z gianluca $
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

#ifndef SHARKSSL_MLDSA512_X64_H
#define SHARKSSL_MLDSA512_X64_H

#include <immintrin.h>

#if defined(_MSC_VER) && (!defined(__clang__))
#define MLD_512_INLINE static __forceinline
#define MLD_512_ENTRY  static __declspec(noinline)
#else
#define MLD_512_INLINE static inline __attribute__((target("avx512f,avx512vl"), always_inline))
#define MLD_512_ENTRY  static __attribute__((target("avx512f,avx512vl"), noinline))
#endif

/* Called only after AVX2, OSXSAVE and the XMM/YMM state checks. */
static int mldsaHasAvx512(void)
{
   #if defined(_MSC_VER)
   static volatile long available;
   long cached = _InterlockedCompareExchange(&available, 0, 0);
   if (!cached)
   {
      int info[4];
      __cpuidex(info, 7, 0);
      cached = (((U32)info[1] & 0x80010000) == 0x80010000) &&
               ((_xgetbv(0) & 0xe6) == 0xe6) ? 1 : -1;
      _InterlockedExchange(&available, cached);
   }
   return cached > 0;
   #else
   /* The compiler's CPU probe checks the XCR0 mask for opmask and ZMM. */
   return __builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vl");
   #endif
}


/* Move odd coefficients to the low word of each doubleword pair. */
MLD_512_INLINE __m512i mldsaOdd512(__m512i a)
{
   return _mm512_srli_epi64(a, 32);
}


/* The low words of even and odd hold consecutive coefficients. */
MLD_512_INLINE __m512i mldsaJoin512(__m512i even, __m512i odd)
{
   return _mm512_mask_blend_epi32(0xaaaa, even, _mm512_slli_epi64(odd, 32));
}


/**
 * Multiply by a fixed root using the same quotients as the AVX2 NTT.
 * The high word underestimates the quotient by at most one. The result
 * is in [0,2q) for every 32-bit input, including a lazy inverse sum.
 */
MLD_512_INLINE __m512i mldsaFixed512(__m512i x, __m512i root, __m512i quotient)
{
   __m512i a = _mm512_mul_epu32(x, quotient);
   __m512i b = _mm512_mul_epu32(mldsaOdd512(x), mldsaOdd512(quotient));
   __m512i e = _mm512_mask_blend_epi32(0xaaaa, mldsaOdd512(a), b);
   return _mm512_sub_epi32(_mm512_mullo_epi32(x, root), _mm512_mullo_epi32(e, _mm512_set1_epi32(MLD_Q)));
}


MLD_512_INLINE void mldsaButterfly512(__m512i *x, __m512i *y, __m512i root, __m512i quotient, int inverse)
{
   __m512i a = *x, b = *y;
   if (inverse)
   {
      /* Before the last stage a,b < 128q. Reverse the difference to negate the root. */
      *x = _mm512_add_epi32(a, b);
      b = _mm512_sub_epi32(_mm512_add_epi32(b, _mm512_set1_epi32(128 * MLD_Q)), a);
      *y = mldsaFixed512(b, root, quotient);
   }
   else
   {
      b = mldsaFixed512(b, root, quotient);
      *x = _mm512_add_epi32(a, b);
      *y = _mm512_sub_epi32(_mm512_add_epi32(a, _mm512_set1_epi32(2 * MLD_Q)), b);
   }
}


/* Each vector spans sixteen butterflies with the same root. */
MLD_512_INLINE void mldsaWide512(MldsaPoly a, int inverse)
{
   U32 length, start, i, k = inverse ? 16 : 0;
   for (length = inverse ? 16 : 128; length >= 16 && length <= 128;
        length = inverse ? length * 2 : length / 2)
   {
      for (start = 0; start < MLD_N; start += 2 * length)
      {
         U32 index = inverse ? --k : ++k;
         __m512i r = _mm512_set1_epi32((S32)mldsaRoots[index]);
         __m512i q = _mm512_set1_epi32((S32)mldsaRootQuotients[index]);
         for (i = start; i < start + length; i += 16)
         {
            __m512i x = _mm512_loadu_si512(a + i);
            __m512i y = _mm512_loadu_si512(a + i + length);
            mldsaButterfly512(&x, &y, r, q, inverse);
            _mm512_storeu_si512(a + i, x);
            _mm512_storeu_si512(a + i + length, y);
         }
      }
   }
}


/**
 * For distances 8, 4, 2 and 1, split a pair of vectors into the lower
 * and upper halves of each group. At most sixteen roots suffice
 * for a pair. The last load starts at entry 240 of the 256-entry tables.
 */
MLD_512_INLINE void mldsaNarrow512(MldsaPoly a, int inverse)
{
   const __m512i lane = _mm512_setr_epi32(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15);
   U32 step, i;
   for (step = 0; step < 4; ++step)
   {
      U32 shift = inverse ? step : 3 - step;
      U32 length = 1 << shift, count = 16 >> shift, base = 8 * count;
      /* Swap the distance bit with bit 4. The permutation is its own inverse. */
      __m512i bit = _mm512_set1_epi32((S32)length);
      __m512i upper = _mm512_sllv_epi32(_mm512_and_si512(lane, bit),
                                        _mm512_set1_epi32(4 - (S32)shift));
      __m512i lo = _mm512_or_si512(upper, _mm512_andnot_si512(bit, lane));
      __m512i hi = _mm512_add_epi32(lo, bit);
      __m512i index = _mm512_srlv_epi32(lo, _mm512_set1_epi32((S32)shift + 1));
      if (inverse)
      {
         index = _mm512_sub_epi32(_mm512_set1_epi32((S32)count - 1), index);
      }
      for (i = 0; i < MLD_N; i += 32)
      {
         U32 k = base + (inverse ? 7 - i / 32 : i / 32) * count;
         __m512i r = _mm512_permutexvar_epi32(index, _mm512_loadu_si512(mldsaRoots + k));
         __m512i q = _mm512_permutexvar_epi32(index, _mm512_loadu_si512(mldsaRootQuotients + k));
         __m512i u = _mm512_loadu_si512(a + i);
         __m512i v = _mm512_loadu_si512(a + i + 16);
         __m512i x = _mm512_permutex2var_epi32(u, lo, v);
         __m512i y = _mm512_permutex2var_epi32(u, hi, v);
         mldsaButterfly512(&x, &y, r, q, inverse);
         _mm512_storeu_si512(a + i, _mm512_permutex2var_epi32(x, lo, y));
         _mm512_storeu_si512(a + i + 16, _mm512_permutex2var_epi32(x, hi, y));
      }
   }
}


MLD_512_ENTRY void mldsaTransform512(MldsaPoly a, int inverse)
{
   const __m512i q = _mm512_set1_epi32(MLD_Q);
   U32 i;
   if (inverse)
   {
      mldsaNarrow512(a, 1);
      mldsaWide512(a, 1);
   }
   else
   {
      mldsaWide512(a, 0);
      mldsaNarrow512(a, 0);
   }
   for (i = 0; i < MLD_N; i += 16)
   {
      __m512i x = _mm512_loadu_si512(a + i);
      if (inverse)
      {
         x = mldsaFixed512(x, _mm512_set1_epi32(MLD_INV_N),
                           _mm512_set1_epi32((S32)(((U64)MLD_INV_N << 32) / MLD_Q)));
      }
      else
      {
         /* x < 17q. Since 2^23 = q + 8191, one fold leaves x < 2q. */
         x = _mm512_sub_epi32(x, _mm512_mullo_epi32(_mm512_srli_epi32(x, 23), q));
      }
      _mm512_storeu_si512(a + i, _mm512_min_epu32(x, _mm512_sub_epi32(x, q)));
   }
   _mm256_zeroupper();
}

#if (SHARKSSL_ENABLE_MLDSA_SIGN || SHARKSSL_PSA_ENABLE_MLDSA_SIGN)
/* The accumulated product is below 7q^2. Use the same reciprocal as mldsaReduceEight. */
MLD_512_INLINE __m512i mldsaReduce512(__m512i even, __m512i odd)
{
   const __m512i q = _mm512_set1_epi32(MLD_Q);
   const __m512i reciprocal = _mm512_set1_epi64((INT64_C(1) << 54) / MLD_Q);
   __m512i a = _mm512_mul_epu32(_mm512_srli_epi64(even, 22), reciprocal);
   __m512i b = _mm512_mul_epu32(_mm512_srli_epi64(odd, 22), reciprocal);
   __m512i e = _mm512_mask_blend_epi32(0xaaaa, mldsaOdd512(a), b);
   __m512i x = _mm512_sub_epi32(mldsaJoin512(even, odd), _mm512_mullo_epi32(e, q));
   return _mm512_min_epu32(x, _mm512_sub_epi32(x, q));
}


MLD_512_ENTRY void mldsaProduct512(MldsaPoly out, const MldsaPoly a, const MldsaPoly b, int add)
{
   const __m512i q = _mm512_set1_epi32(MLD_Q);
   U32 i;
   for (i = 0; i < MLD_N; i += 16)
   {
      __m512i x = _mm512_loadu_si512(a + i);
      __m512i y = _mm512_loadu_si512(b + i);
      __m512i v = mldsaReduce512(_mm512_mul_epu32(x, y), _mm512_mul_epu32(mldsaOdd512(x), mldsaOdd512(y)));
      if (add)
      {
         v = _mm512_add_epi32(v, _mm512_loadu_si512(out + i));
         v = _mm512_min_epu32(v, _mm512_sub_epi32(v, q));
      }
      _mm512_storeu_si512(out + i, v);
   }
   _mm256_zeroupper();
}


#if SHARKSSL_MLDSA_SIGN_CACHE_MATRIX
MLD_512_ENTRY void mldsaCachedRow512(MldsaPoly out, const MldsaPoly *z, const MldsaPoly *entries, U32 columns)
{
   U32 column, i;
   for (i = 0; i < MLD_N; i += 16)
   {
      __m512i even = _mm512_setzero_si512();
      __m512i odd = _mm512_setzero_si512();
      for (column = 0; column < columns; ++column)
      {
         __m512i x = _mm512_loadu_si512(entries[column] + i);
         __m512i y = _mm512_loadu_si512(z[column] + i);
         even = _mm512_add_epi64(even, _mm512_mul_epu32(x, y));
         odd = _mm512_add_epi64(odd, _mm512_mul_epu32(mldsaOdd512(x), mldsaOdd512(y)));
      }
      _mm512_storeu_si512(out + i, mldsaReduce512(even, odd));
   }
   _mm256_zeroupper();
}
#endif
#endif

#if MLD_FULL_ROW
/**
 * FIPS 202, sections 3.2 and 3.3. Keep four sponges in the 32 YMM
 * registers. AVX-512VL supplies the rotates and ternary logic without
 * changing the layout of the SHAKE128 and SHAKE256 buffers.
 */
#define MLD_XOR3(a,b,c) _mm256_ternarylogic_epi64(a, b, c, 0x96)
#define MLD_CHI(a,b,c)  _mm256_ternarylogic_epi64(a, b, c, 0xd2)
#define MLD_PI(a,b,d,r) (a) = _mm256_rol_epi64(_mm256_xor_si256(b, d), r)
#define MLD_ROW(a,b,c,d,e) do { \
   __m256i u = (a), v = (b); \
   (a) = MLD_CHI(u, v, c); \
   (b) = MLD_CHI(v, c, d); \
   (c) = MLD_CHI(c, d, e); \
   (d) = MLD_CHI(d, e, u); \
   (e) = MLD_CHI(e, u, v); \
} while (0)

MLD_512_ENTRY void mldsaPermute512(__m256i *state, const U64 *table)
{
   U32 round;
   __m256i a00 = state[0], a10 = state[1], a20 = state[2], a30 = state[3], a40 = state[4];
   __m256i a01 = state[5], a11 = state[6], a21 = state[7], a31 = state[8], a41 = state[9];
   __m256i a02 = state[10], a12 = state[11], a22 = state[12], a32 = state[13], a42 = state[14];
   __m256i a03 = state[15], a13 = state[16], a23 = state[17], a33 = state[18], a43 = state[19];
   __m256i a04 = state[20], a14 = state[21], a24 = state[22], a34 = state[23], a44 = state[24];

   for (round = 0; round < 24; ++round)
   {
      __m256i c0 = MLD_XOR3(MLD_XOR3(a00, a01, a02), a03, a04);
      __m256i c1 = MLD_XOR3(MLD_XOR3(a10, a11, a12), a13, a14);
      __m256i c2 = MLD_XOR3(MLD_XOR3(a20, a21, a22), a23, a24);
      __m256i c3 = MLD_XOR3(MLD_XOR3(a30, a31, a32), a33, a34);
      __m256i c4 = MLD_XOR3(MLD_XOR3(a40, a41, a42), a43, a44);
      __m256i d0 = _mm256_xor_si256(c4, _mm256_rol_epi64(c1, 1));
      __m256i d1 = _mm256_xor_si256(c0, _mm256_rol_epi64(c2, 1));
      __m256i d2 = _mm256_xor_si256(c1, _mm256_rol_epi64(c3, 1));
      __m256i d3 = _mm256_xor_si256(c2, _mm256_rol_epi64(c4, 1));
      __m256i d4 = _mm256_xor_si256(c3, _mm256_rol_epi64(c0, 1));
      __m256i t = a10;

      a00 = _mm256_xor_si256(a00, d0);
      MLD_PI(a10, a11, d1, 44);
      MLD_PI(a11, a41, d4, 20);
      MLD_PI(a41, a24, d2, 61);
      MLD_PI(a24, a42, d4, 39);
      MLD_PI(a42, a04, d0, 18);
      MLD_PI(a04, a20, d2, 62);
      MLD_PI(a20, a22, d2, 43);
      MLD_PI(a22, a32, d3, 25);
      MLD_PI(a32, a43, d4, 8);
      MLD_PI(a43, a34, d3, 56);
      MLD_PI(a34, a03, d0, 41);
      MLD_PI(a03, a40, d4, 27);
      MLD_PI(a40, a44, d4, 14);
      MLD_PI(a44, a14, d1, 2);
      MLD_PI(a14, a31, d3, 55);
      MLD_PI(a31, a13, d1, 45);
      MLD_PI(a13, a01, d0, 36);
      MLD_PI(a01, a30, d3, 28);
      MLD_PI(a30, a33, d3, 21);
      MLD_PI(a33, a23, d2, 15);
      MLD_PI(a23, a12, d1, 10);
      MLD_PI(a12, a21, d2, 6);
      MLD_PI(a21, a02, d0, 3);
      MLD_PI(a02, t, d1, 1);

      MLD_ROW(a00, a10, a20, a30, a40);
      MLD_ROW(a01, a11, a21, a31, a41);
      MLD_ROW(a02, a12, a22, a32, a42);
      MLD_ROW(a03, a13, a23, a33, a43);
      MLD_ROW(a04, a14, a24, a34, a44);
      a00 = _mm256_xor_si256(a00, _mm256_set1_epi64x((S64)table[round]));
   }
   state[0] = a00; state[1] = a10; state[2] = a20; state[3] = a30; state[4] = a40;
   state[5] = a01; state[6] = a11; state[7] = a21; state[8] = a31; state[9] = a41;
   state[10] = a02; state[11] = a12; state[12] = a22; state[13] = a32; state[14] = a42;
   state[15] = a03; state[16] = a13; state[17] = a23; state[18] = a33; state[19] = a43;
   state[20] = a04; state[21] = a14; state[22] = a24; state[23] = a34; state[24] = a44;
   _mm256_zeroupper();
}
#undef MLD_ROW
#undef MLD_PI
#undef MLD_CHI
#undef MLD_XOR3
#endif

#undef MLD_512_ENTRY
#undef MLD_512_INLINE
#endif  /* SHARKSSL_MLDSA512_X64_H */
