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
 *   $Id: SharkSslMLDSA512_X64.h 7256 2026-12-22 23:07:12Z gianluca $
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


/* GCC would replace the products with q by more shifts and additions. */
MLD_512_INLINE __m512i mldsaModulus512(void)
{
   __m512i q = _mm512_set1_epi32(MLD_Q);
   #if (defined(__GNUC__) && !defined(__clang__))
   __asm__("" : "+v" (q));
   #endif
   return q;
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
   __m512i e = _mm512_mask_shuffle_epi32(b, 0x5555, a, _MM_PERM_DDBB);
   return _mm512_sub_epi32(_mm512_mullo_epi32(x, root), _mm512_mullo_epi32(e, mldsaModulus512()));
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


/**
 * Combine the two longest stages in each pass. For the last inverse
 * stage, fold the scale into the root and scale the sums separately.
 * If m = -sum mod 256, (sum + m*q) / 256 is an integer below 2q.
 */
MLD_512_INLINE void mldsaWide512(MldsaPoly a, int inverse, U32 stride)
{
   const __m512i q = mldsaModulus512();
   U32 i;
   for (i = 0; i < MLD_N / 4; i += 16)
   {
      U32 p = i % stride + 4 * (i / stride) * stride;
      U32 k = inverse ? (127 - i) / stride : (64 + i) / stride;
      __m512i x = _mm512_loadu_si512(a + p);
      __m512i y = _mm512_loadu_si512(a + p + stride);
      __m512i z = _mm512_loadu_si512(a + p + 2 * stride);
      __m512i w = _mm512_loadu_si512(a + p + 3 * stride);
      #define MLD_PAIR(a,b,n,inv) mldsaButterfly512(&(a), &(b), _mm512_set1_epi32((S32)mldsaRoots[n]), _mm512_set1_epi32((S32)mldsaRootQuotients[n]), inv)
      if (inverse)
      {
         MLD_PAIR(x, y, 2 * k + 1, 1);
         MLD_PAIR(z, w, 2 * k, 1);
         if (stride == 64)
         {
            /* root[1] / 256 mod q and its scaled quotient. */
            __m512i scale = _mm512_set1_epi32(8333727);
            __m512i factor = _mm512_set1_epi32((S32)4271038651);
            __m512i low = _mm512_set1_epi32(255);
            __m512i u, v;
            mldsaButterfly512(&x, &z, scale, factor, 1);
            mldsaButterfly512(&y, &w, scale, factor, 1);
            u = _mm512_and_si512(low, _mm512_sub_epi32(_mm512_setzero_si512(), x));
            v = _mm512_and_si512(low, _mm512_sub_epi32(_mm512_setzero_si512(), y));
            x = _mm512_srli_epi32(_mm512_add_epi32(x, _mm512_mullo_epi32(u, q)), 8);
            y = _mm512_srli_epi32(_mm512_add_epi32(y, _mm512_mullo_epi32(v, q)), 8);
            x = _mm512_min_epu32(x, _mm512_sub_epi32(x, q));
            y = _mm512_min_epu32(y, _mm512_sub_epi32(y, q));
            z = _mm512_min_epu32(z, _mm512_sub_epi32(z, q));
            w = _mm512_min_epu32(w, _mm512_sub_epi32(w, q));
         }
         else
         {
            MLD_PAIR(x, z, k, 1);
            MLD_PAIR(y, w, k, 1);
         }
      }
      else
      {
         MLD_PAIR(x, z, k, 0);
         MLD_PAIR(y, w, k, 0);
         MLD_PAIR(x, y, 2 * k, 0);
         MLD_PAIR(z, w, 2 * k + 1, 0);
      }
      #undef MLD_PAIR
      _mm512_storeu_si512(a + p, x);
      _mm512_storeu_si512(a + p + stride, y);
      _mm512_storeu_si512(a + p + 2 * stride, z);
      _mm512_storeu_si512(a + p + 3 * stride, w);
   }
}


/* x < 17q. Since 2^23 = q + 8191, one fold leaves x < 2q. */
MLD_512_INLINE __m512i mldsaNormalize512(__m512i x)
{
   const __m512i q = mldsaModulus512();
   x = _mm512_sub_epi32(x, _mm512_mullo_epi32(_mm512_srli_epi32(x, 23), q));
   return _mm512_min_epu32(x, _mm512_sub_epi32(x, q));
}


/**
 * Distances 8, 4, 2 and 1. Keep the two halves in registers between
 * stages and distribute the roots in the same order as the lanes.
 */
MLD_512_INLINE void mldsaNarrow512(MldsaPoly a, int inverse, int lastPair)
{
   const __m512i s8 = _mm512_setr_epi32(0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1);
   const __m512i s4 = _mm512_setr_epi32(0,0,0,0,2,2,2,2,1,1,1,1,3,3,3,3);
   const __m512i s2 = _mm512_setr_epi32(0,0,1,1,4,4,5,5,2,2,3,3,6,6,7,7);
   const __m512i s1 = _mm512_setr_epi32(0,2,1,3,8,10,9,11,4,6,5,7,12,14,13,15);
   U32 i;
   for (i = 0; i < 8; ++i)
   {
      U32 k = inverse ? 15 - i : 8 + i;
      __m512i u = _mm512_loadu_si512(a + 32 * i);
      __m512i v = _mm512_loadu_si512(a + 32 * i + 16);
      __m512i x, y;
      #define MLD_STEP(a,b,idx,n) mldsaButterfly512(&(a), &(b), \
         _mm512_permutexvar_epi32(idx, _mm512_loadu_si512(mldsaRoots + n)), \
         _mm512_permutexvar_epi32(idx, _mm512_loadu_si512(mldsaRootQuotients + n)), inverse)
      if (inverse && !lastPair)
      {
         const __m512i evens = _mm512_setr_epi32(0,4,2,6,16,20,18,22,8,12,10,14,24,28,26,30);
         const __m512i odds = _mm512_add_epi32(evens, _mm512_set1_epi32(1));
         x = _mm512_permutex2var_epi32(u, evens, v);
         y = _mm512_permutex2var_epi32(u, odds, v);
         MLD_STEP(x, y, _mm512_sub_epi32(_mm512_set1_epi32(15), s1), k * 16);
         u = _mm512_unpacklo_epi32(x, y);
         v = _mm512_unpackhi_epi32(x, y);
         MLD_STEP(u, v, _mm512_sub_epi32(_mm512_set1_epi32(7), s2), k * 8);
         x = u;
         y = v;
      }
      else if (inverse)
      {
         x = _mm512_unpacklo_epi64(u, v);
         y = _mm512_unpackhi_epi64(u, v);
         MLD_STEP(x, y, _mm512_sub_epi32(_mm512_set1_epi32(3), s4), k * 4);
         u = _mm512_shuffle_i32x4(x, y, 0x44);
         v = _mm512_shuffle_i32x4(x, y, 0xee);
         MLD_STEP(u, v, _mm512_setr_epi32(1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0), k * 2);
         x = _mm512_shuffle_i32x4(u, v, 0x88);
         y = _mm512_shuffle_i32x4(u, v, 0xdd);
      }
      else if (!lastPair)
      {
         x = _mm512_shuffle_i32x4(u, v, 0x44);
         y = _mm512_shuffle_i32x4(u, v, 0xee);
         MLD_STEP(x, y, s8, k * 2);
         u = _mm512_shuffle_i32x4(x, y, 0x88);
         v = _mm512_shuffle_i32x4(x, y, 0xdd);
         MLD_STEP(u, v, s4, k * 4);
         x = u;
         y = v;
      }
      else
      {
         const __m512i first = _mm512_setr_epi32(0,16,2,18,1,17,3,19,8,24,10,26,9,25,11,27);
         const __m512i last = _mm512_add_epi32(first, _mm512_set1_epi32(4));
         x = _mm512_unpacklo_epi64(u, v);
         y = _mm512_unpackhi_epi64(u, v);
         MLD_STEP(x, y, s2, k * 8);
         u = _mm512_castps_si512(_mm512_shuffle_ps(_mm512_castsi512_ps(x), _mm512_castsi512_ps(y), 0x88));
         v = _mm512_castps_si512(_mm512_shuffle_ps(_mm512_castsi512_ps(x), _mm512_castsi512_ps(y), 0xdd));
         MLD_STEP(u, v, s1, k * 16);
         u = mldsaNormalize512(u);
         v = mldsaNormalize512(v);
         x = _mm512_permutex2var_epi32(u, first, v);
         y = _mm512_permutex2var_epi32(u, last, v);
      }
      #undef MLD_STEP
      _mm512_storeu_si512(a + 32 * i, x);
      _mm512_storeu_si512(a + 32 * i + 16, y);
   }
}


MLD_512_ENTRY void mldsaTransform512(MldsaPoly a, int inverse)
{
   if (inverse)
   {
      mldsaNarrow512(a, 1, 0);
      mldsaNarrow512(a, 1, 1);
      mldsaWide512(a, 1, 16);
      mldsaWide512(a, 1, 64);
   }
   else
   {
      mldsaWide512(a, 0, 64);
      mldsaWide512(a, 0, 16);
      mldsaNarrow512(a, 0, 0);
      mldsaNarrow512(a, 0, 1);
   }
   _mm256_zeroupper();
}

#if (SHARKSSL_ENABLE_MLDSA_SIGN || SHARKSSL_PSA_ENABLE_MLDSA_SIGN)
/* The accumulated product is below 7q^2. Use the same reciprocal as mldsaReduceEight. */
MLD_512_INLINE __m512i mldsaReduce512(__m512i even, __m512i odd)
{
   const __m512i q = mldsaModulus512();
   const __m512i reciprocal = _mm512_set1_epi64((INT64_C(1) << 54) / MLD_Q);
   __m512i a = _mm512_mul_epu32(_mm512_srli_epi64(even, 22), reciprocal);
   __m512i b = _mm512_mul_epu32(_mm512_srli_epi64(odd, 22), reciprocal);
   __m512i e = _mm512_mask_blend_epi32(0xaaaa, mldsaOdd512(a), b);
   __m512i x = _mm512_sub_epi32(mldsaJoin512(even, odd), _mm512_mullo_epi32(e, q));
   return _mm512_min_epu32(x, _mm512_sub_epi32(x, q));
}


MLD_512_ENTRY void mldsaProduct512(MldsaPoly out, const MldsaPoly a, const MldsaPoly b, int add)
{
   const __m512i q = mldsaModulus512();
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
MLD_512_INLINE void mldsaRowProduct512(MldsaPoly out, const MldsaPoly *z, const MldsaPoly *entries, U32 columns)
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
         x = _mm512_shuffle_epi32(x, _MM_PERM_DDBB);
         y = _mm512_shuffle_epi32(y, _MM_PERM_DDBB);
         odd = _mm512_add_epi64(odd, _mm512_mul_epu32(x, y));
      }
      _mm512_storeu_si512(out + i, mldsaReduce512(even, odd));
   }
}


MLD_512_ENTRY void mldsaCachedRow512(MldsaPoly out, const MldsaPoly *z, const MldsaPoly *entries, U32 columns)
{
   /* Expose the fixed inner loop bound for ML-DSA-87. */
   if (columns == 7)
   {
      mldsaRowProduct512(out, z, entries, 7);
   }
   else
   {
      mldsaRowProduct512(out, z, entries, columns);
   }
   _mm256_zeroupper();
}
#endif
#endif

#if MLD_FULL_ROW
/* Four lanes for the signer and the uncached matrix row. */
#define MLD_PERMUTE      mldsaPermute512
#define MLD_VECTOR       __m256i
#define MLD_TERNARY      _mm256_ternarylogic_epi64
#define MLD_XOR          _mm256_xor_si256
#define MLD_ROL          _mm256_rol_epi64
#define MLD_BROADCAST    _mm256_set1_epi64x
#include "SharkSslMLDSAKeccak_X64.inc"

#if ((SHARKSSL_ENABLE_MLDSA_SIGN || SHARKSSL_PSA_ENABLE_MLDSA_SIGN) && SHARKSSL_MLDSA_SIGN_CACHE_MATRIX)
/* Eight lanes when the complete matrix is available. */
#define MLD_PERMUTE      mldsaPermuteEight512
#define MLD_VECTOR       __m512i
#define MLD_TERNARY      _mm512_ternarylogic_epi64
#define MLD_XOR          _mm512_xor_si512
#define MLD_ROL          _mm512_rol_epi64
#define MLD_BROADCAST    _mm512_set1_epi64
#include "SharkSslMLDSAKeccak_X64.inc"
#endif
#endif

#undef MLD_512_ENTRY
#undef MLD_512_INLINE
#endif  /* SHARKSSL_MLDSA512_X64_H */
