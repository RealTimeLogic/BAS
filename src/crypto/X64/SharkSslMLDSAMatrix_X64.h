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
 *   $Id: SharkSslMLDSAMatrix_X64.h 7266 2026-12-28 09:56:55Z gianluca $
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

#ifndef SHARKSSL_MLDSA_MATRIX_X64_H
#define SHARKSSL_MLDSA_MATRIX_X64_H

/* Use the ML-DSA permutation for both matrix expansion and signing. */
#define SHARKSSL_KECCAK4_SEED_ONLY
#include "SharkSslKeccak4_X64.h"

static SHARKSSL_X64_AVX2 void mldsaPermuteFour(__m256i *state)
{
   #if SHARKSSL_MLDSA_AVX512
   if (mldsaHasAvx512())
   {
      mldsaPermute512(state, mldsaPermuteTable);
      return;
   }
   #endif
   sharkssl_mldsa_permute4_avx2(state, state + 25, mldsaPermuteTable);
}


static SHARKSSL_X64_AVX2 void mldsaAccumulateFour(U64 *sum, const U32 *z, __m128i values)
{
   __m256i a = _mm256_cvtepu32_epi64(values);
   __m256i b = _mm256_cvtepu32_epi64(_mm_loadu_si128((const __m128i *)z));
   __m256i previous = _mm256_loadu_si256((const __m256i *)sum);
   _mm256_storeu_si256((__m256i *)sum, _mm256_add_epi64(previous, _mm256_mul_epu32(a,b)));
}


/**
 * Three little-endian words encode eight 23-bit candidates. Consecutive
 * words of one stream are 8, 32 or 64 bytes apart for one, four or
 * eight streams. Read exactly the 21 words in each rate block.
 */
static SHARKSSL_X64_AVX2 U32 mldsaMatrixBlock(U64 *sum, const U32 *z, U32 *entry,
                                              U32 count, const U8 *block, U32 stride)
{
   const __m128i first = _mm_setr_epi8(0,1,2,-1, 3,4,5,-1, 6,7,8,-1, 9,10,11,-1);
   const __m128i last = _mm_setr_epi8(4,5,6,-1, 7,8,9,-1, 10,11,12,-1, 13,14,15,-1);
   const __m256i mask = _mm256_set1_epi32(0x7fffff);
   U32 group;

   for (group = 0; (group < SHARKSSL_KECCAK_RATE_SHAKE128 / 24) && (count < MLD_N); ++group)
   {
      U64 a, b, c;
      __m128i low, high;
      __m256i values, rejected;
      const U8 *words = block + 3 * group * stride;
      memcpy(&a, words, sizeof(a));
      memcpy(&b, words + stride, sizeof(b));
      memcpy(&c, words + 2 * stride, sizeof(c));
      low = _mm_shuffle_epi8(_mm_set_epi64x((S64)b, (S64)a), first);
      high = _mm_shuffle_epi8(_mm_set_epi64x((S64)c, (S64)b), last);
      values = _mm256_and_si256(_mm256_set_m128i(high, low), mask);
      rejected = _mm256_cmpgt_epi32(values, _mm256_set1_epi32(MLD_Q - 1));
      if ((count <= MLD_N - 8) && _mm256_testz_si256(rejected, rejected))
      {
         if (entry)
         {
            _mm256_storeu_si256((__m256i*)(entry + count), values);
         }
         else
         {
            mldsaAccumulateFour(sum + count, z + count, _mm256_castsi256_si128(values));
            mldsaAccumulateFour(sum + count + 4, z + count + 4, _mm256_extracti128_si256(values, 1));
         }
         count += 8;
      }
      else
      {
         U32 candidates[8];
         U32 i;
         _mm256_storeu_si256((__m256i *)candidates, values);
         for (i = 0; (i < 8) && (count < MLD_N); ++i)
         {
            if (candidates[i] < MLD_Q)
            {
               if (entry)
               {
                  entry[count] = candidates[i];
               }
               else
               {
                  sum[count] += (U64)candidates[i] * z[count];
               }
               ++count;
            }
         }
      }
   }
   return count;
}


/**
 * For sum < 7*q^2 < 2^49 the two truncations underestimate sum/q
 * by less than 2^22/q + 2^49/2^54 < 1. Subtract q at most once.
 * The quotient is the high word of the result.
 * Only the low word of the remainder is needed.
 */
static SHARKSSL_X64_AVX2 __m256i mldsaQuotientFour(__m256i sum)
{
   const __m256i reciprocal = _mm256_set1_epi64x((INT64_C(1) << 54) / MLD_Q);
   return _mm256_mul_epu32(_mm256_srli_epi64(sum, 22), reciprocal);
}


/* Copy the high word of each 64-bit lane to the low word. */
static SHARKSSL_X64_AVX2 __m256i mldsaHighWords(__m256i v)
{
   return _mm256_castps_si256(_mm256_movehdup_ps(_mm256_castsi256_ps(v)));
}


static SHARKSSL_X64_AVX2 __m256i mldsaReduceEight(__m256i even, __m256i odd)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   __m256i a = mldsaQuotientFour(even);
   __m256i b = mldsaQuotientFour(odd);
   __m256i quotient = _mm256_blend_epi32(mldsaHighWords(a), b, 0xaa);
   __m256i low = _mm256_blend_epi32(even, _mm256_castps_si256(_mm256_moveldup_ps(_mm256_castsi256_ps(odd))), 0xaa);
   __m256i value = _mm256_sub_epi32(low, _mm256_mullo_epi32(quotient, q));
   return _mm256_min_epu32(value, _mm256_sub_epi32(value, q));
}


/**
 * Expand only the current matrix row. The accumulator is bounded by
 * 7*(q-1)^2 < 2^49, so each dot product needs just one final reduction.
 * Rejections depend exclusively on rho, row and column, all public.
 */
static SHARKSSL_X64_AVX2_ENTRY void mldsaMatrixRowAvx2(MldsaPoly product, const MldsaPoly *z,
                                                       U64 sum[MLD_N], U8 *block,
                                                       const U8 *rho, U32 row, U32 columns)
{
   union
   {
      __m256i lanes[50];
      SharkSslKeccak single;
   } state;
   U32 column, i;
   memset(sum, 0, MLD_N * sizeof(*sum));
   for (column = 0; column < columns; column += 4)
   {
      U32 streams = columns - column;
      U32 count[4] = {0}, stream, pending;
      if (streams == 1)
      {
         U8 suffix[2] = {(U8)column, (U8)row};
         SharkSslKeccak_init(&state.single, SHARKSSL_KECCAK_RATE_SHAKE128);
         SharkSslKeccak_absorb(&state.single, rho, MLD_RHO_LEN);
         SharkSslKeccak_absorb(&state.single, suffix, sizeof(suffix));
         SharkSslKeccak_finalize(&state.single, SHARKSSL_KECCAK_SUFFIX_SHAKE);
         do
         {
            SharkSslKeccak_squeeze(&state.single, block, SHARKSSL_KECCAK_RATE_SHAKE128);
            count[0] = mldsaMatrixBlock(sum, z[column], NULL, count[0], block, sizeof(U64));
         } while (count[0] < MLD_N);
      }
      else
      {
         /* rho || column || row fits in a single SHAKE128 absorb block. */
         U32 tail = (SHARKSSL_KECCAK_SUFFIX_SHAKE << 16) | (row << 8) | column;
         sharkssl_keccak_seed4(state.lanes, rho, _mm256_setr_epi64x(tail, tail+1, tail+2, tail+3));
         if (streams > 4)
         {
            streams = 4;
         }
         do
         {
            pending = 0;
            mldsaPermuteFour(state.lanes);
            for (stream = 0; stream < streams; ++stream)
            {
               const U8 *bytes = (const U8 *)&state.lanes + stream * sizeof(U64);
               count[stream] = mldsaMatrixBlock(sum, z[column+stream], NULL, count[stream], bytes, sizeof(__m256i));
               pending |= (count[stream] < MLD_N);
            }
         } while (pending);
      }
   }
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i a = _mm256_loadu_si256((const __m256i*)(sum + i));
      __m256i b = _mm256_loadu_si256((const __m256i*)(sum + i + 4));
      __m256i v = mldsaReduceEight(_mm256_unpacklo_epi64(a, b), _mm256_unpackhi_epi64(a, b));
      /* Unpacking within 128-bit lanes puts pairs 1 and 2 in reverse order. */
      _mm256_storeu_si256((__m256i*)(product + i), _mm256_permute4x64_epi64(v, 0xd8));
   }
   _mm256_zeroupper();
}


#if (SHARKSSL_ENABLE_MLDSA_SIGN || SHARKSSL_PSA_ENABLE_MLDSA_SIGN)
#if SHARKSSL_ENABLE_MLDSA_SIGN
/**
 * Decode eight short coefficients at a time. Check the packed values
 * before mapping eta - value into the canonical interval.
 */
static SHARKSSL_X64_AVX2_ENTRY U32 mldsaUnpackEtaAvx2(MldsaPoly poly, const U8 *encoded, U32 eta)
{
   const __m256i shifts = eta == 2 ? _mm256_setr_epi32(0,3,6,9,12,15,18,21) :
                                    _mm256_setr_epi32(0,4,8,12,16,20,24,28);
   const __m256i mask = _mm256_set1_epi32(eta == 2 ? 7 : 15);
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   __m256i maximum = _mm256_setzero_si256();
   U32 i, invalid;
   for (i = 0; i < MLD_N; i += 8)
   {
      U32 word = 0;
      __m256i v;
      if (eta == 2)
      {
         word = encoded[0] | ((U32)encoded[1] << 8) | ((U32)encoded[2] << 16);
         encoded += 3;
      }
      else
      {
         memcpy(&word, encoded, 4);
         encoded += 4;
      }
      v = _mm256_and_si256(_mm256_srlv_epi32(_mm256_set1_epi32(word), shifts), mask);
      maximum = _mm256_max_epi32(maximum, v);
      v = _mm256_sub_epi32(_mm256_set1_epi32(eta), v);
      v = _mm256_add_epi32(v, _mm256_and_si256(_mm256_srai_epi32(v, 31), q));
      _mm256_storeu_si256((__m256i*)(poly + i), v);
   }
   maximum = _mm256_cmpgt_epi32(maximum, _mm256_set1_epi32(2 * eta));
   invalid = !_mm256_testz_si256(maximum, maximum);
   _mm256_zeroupper();
   return invalid;
}
#endif


/**
 * Compute Power2Round(A*s1 + s2), pack the ten-bit public coefficients
 * and keep the low parts for signing. Compare t0 in the same pass when
 * importing an expanded key. Each group consumes exactly thirteen bytes.
 * s2 has canonical words or, for signing, signed 16-bit coefficients.
 */
static SHARKSSL_X64_AVX2_ENTRY int mldsaRoundKeyAvx2(U8 *publicKey, MldsaPoly low, const MldsaPoly product,
                                                     const MldsaPoly s2, int small, const U8 *t0)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   const __m256i half = _mm256_set1_epi32(1 << (MLD_D - 1));
   const __m256i bytes = _mm256_setr_epi8(0,1,2,-1, 1,2,3,-1, 3,4,5,-1, 4,5,6,-1,
                                          1,2,3,-1, 3,4,5,-1, 4,5,6,-1, 6,7,-1,-1);
   const __m256i shifts = _mm256_setr_epi32(0,5,2,7,4,1,6,3);
   const __m128i even = _mm_setr_epi8(0,1,2,-1,-1,8,9,10,-1,-1,-1,-1,-1,-1,-1,-1);
   const __m128i odd = _mm_setr_epi8(-1,-1,4,5,6,-1,-1,12,13,14,-1,-1,-1,-1,-1,-1);
   __m256i diff = _mm256_setzero_si256();
   U32 i;
   int different;
   for (i = 0; i < MLD_N; i += 8, publicKey += 10)
   {
      __m256i a = _mm256_loadu_si256((const __m256i*)(product + i));
      __m256i b = small ? _mm256_cvtepi16_epi32(_mm_loadu_si128((const __m128i*)((const S16*)s2 + i))) :
                          _mm256_loadu_si256((const __m256i*)(s2 + i));
      __m256i v = _mm256_add_epi32(a, b);
      __m256i high;
      __m128i packed;
      v = _mm256_min_epu32(v, _mm256_add_epi32(v, q));
      v = _mm256_min_epu32(v, _mm256_sub_epi32(v, q));
      high = _mm256_srli_epi32(_mm256_add_epi32(v, _mm256_set1_epi32((1 << (MLD_D - 1)) - 1)), MLD_D);
      v = _mm256_sub_epi32(v, _mm256_slli_epi32(high, MLD_D));
      if (t0)
      {
         /* Two overlapping loads stay within the 13-byte group. */
         __m128i a0 = _mm_loadl_epi64((const __m128i*)t0);
         __m128i a1 = _mm_loadl_epi64((const __m128i*)(t0 + 5));
         __m256i encoded;
         t0 += 13;
         encoded = _mm256_shuffle_epi8(_mm256_set_m128i(a1, a0), bytes);
         encoded = _mm256_and_si256(_mm256_srlv_epi32(encoded, shifts), _mm256_set1_epi32((1 << MLD_D) - 1));
         diff = _mm256_or_si256(diff, _mm256_xor_si256(_mm256_sub_epi32(half, v), encoded));
      }
      v = _mm256_add_epi32(v, _mm256_and_si256(_mm256_srai_epi32(v, 31), q));
      _mm256_storeu_si256((__m256i*)(low + i), v);
      /* Form two 40-bit words from four pairs of ten-bit coefficients. */
      packed = _mm_packus_epi32(_mm256_castsi256_si128(high), _mm256_extracti128_si256(high, 1));
      packed = _mm_madd_epi16(packed, _mm_set1_epi32(0x04000001));
      packed = _mm_sllv_epi32(packed, _mm_setr_epi32(0,4,0,4));
      packed = _mm_or_si128(_mm_shuffle_epi8(packed, even), _mm_shuffle_epi8(packed, odd));
      memcpy(publicKey, &packed, 10);
   }
   different = !_mm256_testz_si256(diff, diff);
   _mm256_zeroupper();
   return different;
}


/* HighBits for the two values of (q-1)/(2*gamma2). */
static SHARKSSL_X64_AVX2 __m256i mldsaHighBitsAvx2(__m256i value, U32 levels)
{
   __m256i high = _mm256_srli_epi32(_mm256_add_epi32(value, _mm256_set1_epi32(127)), 7);
   if (levels == 16)
   {
      high = _mm256_add_epi32(high, _mm256_slli_epi32(high, 10));
      high = _mm256_srli_epi32(_mm256_add_epi32(high, _mm256_set1_epi32(1 << 21)), 22);
      return _mm256_and_si256(high, _mm256_set1_epi32(15));
   }
   high = _mm256_mullo_epi32(high, _mm256_set1_epi32(11275));
   high = _mm256_srli_epi32(_mm256_add_epi32(high, _mm256_set1_epi32(1 << 23)), 24);
   return _mm256_and_si256(high, _mm256_cmpgt_epi32(_mm256_set1_epi32(44), high));
}


/**
 * Return high*2^20 + low for Decompose (FIPS 204, Algorithm 36). The high
 * part is zero above q - 1 - gamma2, where low is value - q.
 */
static SHARKSSL_X64_AVX2 __m256i mldsaSplitAvx2(__m256i value, __m256i high, U32 levels)
{
   const U32 alpha = (MLD_Q - 1) / levels;
   __m256i wrap = _mm256_cmpgt_epi32(value, _mm256_set1_epi32(MLD_Q - 1 - alpha / 2));
   high = _mm256_mullo_epi32(high, _mm256_set1_epi32((1 << 20) - alpha));
   value = _mm256_sub_epi32(value, _mm256_and_si256(wrap, _mm256_set1_epi32(MLD_Q)));
   return _mm256_add_epi32(value, high);
}


/**
 * Encode sixteen high parts. Combine adjacent digits in pairs and
 * then pairs of pairs. For ML-DSA-44 each group occupies three bytes.
 * If requested, replace the polynomial by its split words.
 */
static SHARKSSL_X64_AVX2_ENTRY void mldsaEncodeW1Avx2(U8 *out, MldsaPoly poly, U32 levels, int split)
{
   const __m256i scale = _mm256_set1_epi32(levels == 16 ? 0x00100001 : 0x00400001);
   const __m128i pack = _mm_setr_epi8(0,1,2, 8,9,10, 4,5,6, 12,13,14, -1,-1,-1,-1);
   U32 i;
   for (i = 0; i < MLD_N; i += 16)
   {
      __m256i x = _mm256_loadu_si256((const __m256i*)(poly + i));
      __m256i y = _mm256_loadu_si256((const __m256i*)(poly + i + 8));
      __m256i a = mldsaHighBitsAvx2(x, levels);
      __m256i b = mldsaHighBitsAvx2(y, levels);
      __m256i pairs = _mm256_madd_epi16(_mm256_packs_epi32(a, b), scale);
      __m128i digits = _mm_packus_epi32(_mm256_castsi256_si128(pairs), _mm256_extracti128_si256(pairs, 1));
      if (split)
      {
         _mm256_storeu_si256((__m256i*)(poly + i), mldsaSplitAvx2(x, a, levels));
         _mm256_storeu_si256((__m256i*)(poly + i + 8), mldsaSplitAvx2(y, b, levels));
      }
      if (levels == 16)
      {
         digits = _mm_shuffle_epi32(digits, 0xd8);
         _mm_storel_epi64((__m128i*)out, _mm_packus_epi16(digits, digits));
         out += 8;
      }
      else
      {
         __m128i v = _mm_madd_epi16(digits, _mm_set1_epi32(0x10000001));
         v = _mm_shuffle_epi8(v, pack);
         memcpy(out, &v, 12);
         out += 12;
      }
   }
   _mm256_zeroupper();
}


/* Four response coefficients occupy nine or ten bytes in each lane. */
static SHARKSSL_X64_AVX2_ENTRY void mldsaEncodeZAvx2(U8 *out, const MldsaPoly z, U32 width)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   const __m256i offset = _mm256_set1_epi32(1 << (width - 1));
   const __m256i shifts = width == 18 ? _mm256_setr_epi32(0,2,4,6,0,2,4,6) :
                                        _mm256_setr_epi32(0,4,0,4,0,4,0,4);
   const __m128i even = width == 18 ?
      _mm_setr_epi8(0,1,2,-1,8,9,10,-1,-1,-1,-1,-1,-1,-1,-1,-1) :
      _mm_setr_epi8(0,1,2,-1,-1,8,9,10,-1,-1,-1,-1,-1,-1,-1,-1);
   const __m128i odd = width == 18 ?
      _mm_setr_epi8(-1,-1,4,5,6,-1,12,13,14,-1,-1,-1,-1,-1,-1,-1) :
      _mm_setr_epi8(-1,-1,4,5,6,-1,-1,12,13,14,-1,-1,-1,-1,-1,-1);
   U32 i;
   for (i = 0; i < MLD_N; i += 8, out += width)
   {
      __m128i lo, hi;
      __m256i v = _mm256_loadu_si256((const __m256i*)(z + i));
      __m256i sign = _mm256_cmpgt_epi32(v, _mm256_set1_epi32(MLD_Q / 2));
      v = _mm256_add_epi32(_mm256_sub_epi32(offset, v), _mm256_and_si256(sign, q));
      v = _mm256_sllv_epi32(v, shifts);
      v = _mm256_or_si256(_mm256_shuffle_epi8(v, _mm256_broadcastsi128_si256(even)),
                          _mm256_shuffle_epi8(v, _mm256_broadcastsi128_si256(odd)));
      lo = _mm256_castsi256_si128(v);
      hi = _mm256_extracti128_si256(v, 1);
      if (width == 18)
      {
         memcpy(out, &lo, 9);
         memcpy(out + 9, &hi, 9);
      }
      else
      {
         memcpy(out, &lo, 10);
         memcpy(out + 10, &hi, 10);
      }
   }
   _mm256_zeroupper();
}


/**
 * Expand eight mask coefficients from 18 or 20 bytes. Two 16-byte loads
 * stay within each group. Without a product, store the canonical mask
 * for the NTT. Otherwise store z = y + c*s1 in centered form and check its
 * norm over the whole polynomial before returning the result.
 */
static SHARKSSL_X64_AVX2_ENTRY int mldsaUnpackMaskAvx2(MldsaPoly poly, const U8 *encoded, const S16 *product,
                                                       U32 width, U32 bound)
{
   const __m256i mask = _mm256_set1_epi32((1 << width) - 1);
   const __m256i offset = _mm256_set1_epi32(1 << (width - 1));
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   const __m256i bytes = width == 18 ?
      _mm256_setr_epi8(0,1,2,-1, 2,3,4,-1, 4,5,6,-1, 6,7,8,-1,
                       7,8,9,-1, 9,10,11,-1, 11,12,13,-1, 13,14,15,-1) :
      _mm256_setr_epi8(0,1,2,-1, 2,3,4,-1, 5,6,7,-1, 7,8,9,-1,
                       6,7,8,-1, 8,9,10,-1, 11,12,13,-1, 13,14,15,-1);
   const __m256i shifts = width == 18 ? _mm256_setr_epi32(0,2,4,6,0,2,4,6) :
                                        _mm256_setr_epi32(0,4,0,4,0,4,0,4);
   __m256i maximum = _mm256_setzero_si256();
   U32 i;
   int invalid;
   for (i = 0; i < MLD_N; i += 8, encoded += width)
   {
      __m128i lo = _mm_loadu_si128((const __m128i*)encoded);
      __m128i hi = _mm_loadu_si128((const __m128i*)(encoded + width - 16));
      __m256i v = _mm256_shuffle_epi8(_mm256_set_m128i(hi, lo), bytes);
      v = _mm256_sub_epi32(offset, _mm256_and_si256(_mm256_srlv_epi32(v, shifts), mask));
      if (product)
      {
         v = _mm256_add_epi32(v, _mm256_cvtepi16_epi32(_mm_loadu_si128((const __m128i*)(product + i))));
         maximum = _mm256_max_epi32(maximum, _mm256_abs_epi32(v));
      }
      else
      {
         v = _mm256_min_epu32(v, _mm256_add_epi32(v, q));
      }
      _mm256_storeu_si256((__m256i*)(poly + i), v);
   }
   maximum = _mm256_cmpgt_epi32(maximum, _mm256_set1_epi32(bound - 1));
   invalid = !_mm256_testz_si256(maximum, maximum);
   _mm256_zeroupper();
   return invalid;
}


/**
 * The products c*s1 and c*s2 have coefficients of at most tau*eta = 196,
 * so their residues modulo the prime 769 determine them. Compute them in
 * 16-bit lanes: X^256 + 1 splits into 128 quadratic factors modulo 769.
 * The idea of a small auxiliary modulus is public, see
 * https://eprint.iacr.org/2022/112.
 *
 * The tables hold 7^BitRev7(i) mod 769 in centered form and the same
 * values times 2^15/769, rounded to the nearest integer.
 */
#define MLD_P              769
#define MLD_P_INVERSE      (-767)   /* 769^-1 mod 2^16 */

static const S16 mldsaSmallRoots[128] =
{
   1, 62, 40, 173, -136, 27, -57, 311, 377, 304, -300, -144,
   251, 182, 43, 359, 94, -324, -85, 113, 289, 231, 25, 12,
   64, 123, 253, 306, -245, 190, 197, -90, 49, -38, -347, 18,
   257, -215, 283, -141, 17, 285, -89, -135, -5, -310, -200, -96,
   -8, 273, -320, 154, 319, -216, -313, -181, 60, -125, 93, 383,
   299, 82, -344, 204, 7, -335, 280, -327, -183, 189, 370, -130,
   332, -179, 207, -239, 219, -264, 301, 206, -111, 39, 174, 22,
   -284, 79, 175, 84, -321, 92, 233, -165, -177, -208, -159, 139,
   343, -266, -122, 126, 261, 33, -326, -218, 119, -312, 146, -176,
   -35, 137, 138, 97, -56, 373, 67, 309, -74, 26, 116, 271,
   -349, -106, -118, 374, -214, -195, -101, -110
};

static const S16 mldsaSmallQuotients[128] =
{
   43, 2642, 1704, 7372, -5795, 1151, -2429, 13252, 16064, 12954, -12783, -6136,
   10695, 7755, 1832, 15297, 4005, -13806, -3622, 4815, 12315, 9843, 1065, 511,
   2727, 5241, 10781, 13039, -10440, 8096, 8394, -3835, 2088, -1619, -14786, 767,
   10951, -9161, 12059, -6008, 724, 12144, -3792, -5753, -213, -13209, -8522, -4091,
   -341, 11633, -13636, 6562, 13593, -9204, -13337, -7713, 2557, -5326, 3963, 16320,
   12741, 3494, -14658, 8693, 298, -14275, 11931, -13934, -7798, 8054, 15766, -5539,
   14147, -7627, 8821, -10184, 9332, -11249, 12826, 8778, -4730, 1662, 7414, 937,
   -12102, 3366, 7457, 3579, -13678, 3920, 9928, -7031, -7542, -8863, -6775, 5923,
   14616, -11335, -5199, 5369, 11122, 1406, -13891, -9289, 5071, -13295, 6221, -7500,
   -1491, 5838, 5880, 4133, -2386, 15894, 2855, 13167, -3153, 1108, 4943, 11548,
   -14871, -4517, -5028, 15937, -9119, -8309, -4304, -4687
};

/* Byte shuffles that spread eight 16-bit roots over the groups of a stage. */
static const U8 mldsaSmallSpread[5][32] =
{
   {0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1, 2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3},
   {0,1,0,1,0,1,0,1,2,3,2,3,2,3,2,3, 4,5,4,5,4,5,4,5,6,7,6,7,6,7,6,7},
   {0,1,0,1,2,3,2,3,4,5,4,5,6,7,6,7, 8,9,8,9,10,11,10,11,12,13,12,13,14,15,14,15},
   {14,15,14,15,12,13,12,13,10,11,10,11,8,9,8,9, 6,7,6,7,4,5,4,5,2,3,2,3,0,1,0,1},
   {14,15,14,15,14,15,14,15,12,13,12,13,12,13,12,13, 10,11,10,11,10,11,10,11,8,9,8,9,8,9,8,9}
};


static SHARKSSL_X64_AVX2 __m256i mldsaSpreadSmall(const S16 *table, U32 shape)
{
   return _mm256_shuffle_epi8(_mm256_broadcastsi128_si256(_mm_loadu_si128((const __m128i*)table)),
                              _mm256_loadu_si256((const __m256i*)mldsaSmallSpread[shape]));
}


/* GCC would replace the products with constants by slower shifts. */
static SHARKSSL_X64_AVX2 __m256i mldsaSmallFactor(S16 factor)
{
   __m256i v = _mm256_set1_epi16(factor);
   #if (defined(__GNUC__) && !defined(__clang__))
   __asm__("" : "+x" (v));
   #endif
   return v;
}


/**
 * a*b mod 769 for a root b and its quotient. The rounded product with
 * the quotient is within 1/2 + |a|/2^16 of a*b/769, hence the result is
 * below (1/2 + |a|/2^16)*769 in absolute value.
 */
static SHARKSSL_X64_AVX2 __m256i mldsaMulSmall(__m256i a, __m256i b, __m256i quotient)
{
   quotient = _mm256_mullo_epi16(_mm256_mulhrs_epi16(a, quotient), mldsaSmallFactor(MLD_P));
   return _mm256_sub_epi16(_mm256_mullo_epi16(a, b), quotient);
}


static SHARKSSL_X64_AVX2 void mldsaForwardSmall(__m256i *x, __m256i *y, __m256i root, __m256i quotient)
{
   __m256i t = mldsaMulSmall(*y, root, quotient);
   *y = _mm256_sub_epi16(*x, t);
   *x = _mm256_add_epi16(*x, t);
}


static SHARKSSL_X64_AVX2 void mldsaInverseSmall(__m256i *x, __m256i *y, __m256i root, __m256i quotient)
{
   __m256i t = _mm256_sub_epi16(*y, *x);
   *x = _mm256_add_epi16(*x, *y);
   *y = mldsaMulSmall(t, root, quotient);
}


/**
 * Seven forward stages. The input is at most eta or one in absolute
 * value and each stage adds less than 460, so no sum reaches 3300.
 */
static SHARKSSL_X64_AVX2_ENTRY void mldsaTransformSmallAvx2(S16 a[MLD_N])
{
   __m256i *v = (__m256i*)a;
   U32 length, start, i, k = 1;
   for (length = 8; length; length /= 2)
   {
      for (start = 0; start < MLD_N / 16; start += 2 * length, ++k)
      {
         __m256i root = _mm256_set1_epi16(mldsaSmallRoots[k]);
         __m256i quotient = _mm256_set1_epi16(mldsaSmallQuotients[k]);
         for (i = start; i < start + length; ++i)
         {
            __m256i x = _mm256_loadu_si256(v + i), y = _mm256_loadu_si256(v + i + length);
            mldsaForwardSmall(&x, &y, root, quotient);
            _mm256_storeu_si256(v + i, x);
            _mm256_storeu_si256(v + i + length, y);
         }
      }
   }
   for (i = 0; i < 8; ++i, v += 2)
   {
      __m256i a0 = _mm256_loadu_si256(v), a1 = _mm256_loadu_si256(v + 1);
      __m256i x = _mm256_permute2x128_si256(a0, a1, 0x20), y = _mm256_permute2x128_si256(a0, a1, 0x31);
      mldsaForwardSmall(&x, &y, mldsaSpreadSmall(mldsaSmallRoots + 16 + 2 * i, 0),
                        mldsaSpreadSmall(mldsaSmallQuotients + 16 + 2 * i, 0));
      a0 = _mm256_unpacklo_epi64(x, y);
      a1 = _mm256_unpackhi_epi64(x, y);
      mldsaForwardSmall(&a0, &a1, mldsaSpreadSmall(mldsaSmallRoots + 32 + 4 * i, 1),
                        mldsaSpreadSmall(mldsaSmallQuotients + 32 + 4 * i, 1));
      x = _mm256_blend_epi32(a0, _mm256_shuffle_epi32(a1, 0xa0), 0xaa);
      y = _mm256_blend_epi32(_mm256_shuffle_epi32(a0, 0xf5), a1, 0xaa);
      mldsaForwardSmall(&x, &y, mldsaSpreadSmall(mldsaSmallRoots + 64 + 8 * i, 2),
                        mldsaSpreadSmall(mldsaSmallQuotients + 64 + 8 * i, 2));
      _mm256_storeu_si256(v, x);
      _mm256_storeu_si256(v + 1, y);
   }
}


/**
 * Transform the challenge and arrange each factor b0 + b1*X for the
 * products modulo X^2 - r as the pairs (b0, b1*r) and (b1, b0).
 */
static SHARKSSL_X64_AVX2_ENTRY void mldsaPrepareSmallAvx2(S16 out[2 * MLD_N], S16 challenge[MLD_N])
{
   __m256i *v = (__m256i*)challenge, *w = (__m256i*)out;
   U32 i, j;
   mldsaTransformSmallAvx2(challenge);
   for (i = 0; i < 8; ++i)
   {
      __m256i root = mldsaSpreadSmall(mldsaSmallRoots + 64 + 8 * i, 2);
      __m256i quotient = mldsaSpreadSmall(mldsaSmallQuotients + 64 + 8 * i, 2);
      for (j = 0; j < 2; ++j, ++v, w += 2)
      {
         /* The two halves of a block have opposite roots. */
         __m256i b = _mm256_loadu_si256(v);
         __m256i t = mldsaMulSmall(b, root, quotient);
         t = j ? _mm256_sub_epi16(_mm256_setzero_si256(), t) : t;
         _mm256_storeu_si256(w, _mm256_blend_epi16(b, t, 0xaa));
         _mm256_storeu_si256(w + 1, _mm256_or_si256(_mm256_slli_epi32(b, 16), _mm256_srli_epi32(b, 16)));
      }
   }
   _mm256_zeroupper();
}


/**
 * Multiply by the prepared challenge and transform back. The inputs stay
 * below 3300 and 460, so a pair sum is below 2^24 and its Montgomery
 * reduction below 570. The sums double in each inverse stage. Reduce
 * them once, after distance 8. Before the last stage they are below
 * 4000. The final factors include 2^16/128, and the result has absolute
 * value below 480. Only one representative of a true value in
 * [-196,196] is that small.
 */
static SHARKSSL_X64_AVX2_ENTRY void mldsaProductSmallAvx2(S16 out[MLD_N], const S16 challenge[2 * MLD_N],
                                                          const S16 secret[MLD_N])
{
   const __m256i p = mldsaSmallFactor(MLD_P);
   const __m256i inverse = mldsaSmallFactor(MLD_P_INVERSE);
   const __m256i *w = (const __m256i*)challenge, *s = (const __m256i*)secret;
   __m256i *v = (__m256i*)out;
   U32 length, start, i, j, k;
   for (i = 0; i < 8; ++i, v += 2, s += 2)
   {
      __m256i a[2], x, y;
      for (j = 0; j < 2; ++j, w += 2)
      {
         __m256i t = _mm256_loadu_si256(s + j);
         x = _mm256_madd_epi16(t, _mm256_loadu_si256(w));
         y = _mm256_madd_epi16(t, _mm256_loadu_si256(w + 1));
         t = _mm256_blend_epi16(x, _mm256_slli_epi32(y, 16), 0xaa);
         x = _mm256_blend_epi16(_mm256_srli_epi32(x, 16), y, 0xaa);
         t = _mm256_mulhi_epi16(_mm256_mullo_epi16(t, inverse), p);
         a[j] = _mm256_sub_epi16(x, t);
      }
      mldsaInverseSmall(&a[0], &a[1], mldsaSpreadSmall(mldsaSmallRoots + 120 - 8 * i, 3),
                        mldsaSpreadSmall(mldsaSmallQuotients + 120 - 8 * i, 3));
      x = _mm256_blend_epi32(a[0], _mm256_shuffle_epi32(a[1], 0xa0), 0xaa);
      y = _mm256_blend_epi32(_mm256_shuffle_epi32(a[0], 0xf5), a[1], 0xaa);
      mldsaInverseSmall(&x, &y, mldsaSpreadSmall(mldsaSmallRoots + 56 - 4 * i, 4),
                        mldsaSpreadSmall(mldsaSmallQuotients + 56 - 4 * i, 4));
      a[0] = _mm256_unpacklo_epi64(x, y);
      a[1] = _mm256_unpackhi_epi64(x, y);
      k = 31 - 2 * i;
      x = _mm256_set_m128i(_mm_set1_epi16(mldsaSmallRoots[k - 1]), _mm_set1_epi16(mldsaSmallRoots[k]));
      y = _mm256_set_m128i(_mm_set1_epi16(mldsaSmallQuotients[k - 1]), _mm_set1_epi16(mldsaSmallQuotients[k]));
      mldsaInverseSmall(&a[0], &a[1], x, y);
      /* 43 is 2^15/769, rounded. The sum is below 4600. */
      x = _mm256_mulhrs_epi16(a[0], _mm256_set1_epi16(43));
      a[0] = _mm256_sub_epi16(a[0], _mm256_mullo_epi16(x, p));
      _mm256_storeu_si256(v, _mm256_permute2x128_si256(a[0], a[1], 0x20));
      _mm256_storeu_si256(v + 1, _mm256_permute2x128_si256(a[0], a[1], 0x31));
   }
   v = (__m256i*)out;
   for (length = 1, k = 15; length < 8; length *= 2)
   {
      for (start = 0; start < MLD_N / 16; start += 2 * length, --k)
      {
         __m256i root = _mm256_set1_epi16(mldsaSmallRoots[k]);
         __m256i quotient = _mm256_set1_epi16(mldsaSmallQuotients[k]);
         for (i = start; i < start + length; ++i)
         {
            __m256i x = _mm256_loadu_si256(v + i), y = _mm256_loadu_si256(v + i + length);
            mldsaInverseSmall(&x, &y, root, quotient);
            _mm256_storeu_si256(v + i, x);
            _mm256_storeu_si256(v + i + length, y);
         }
      }
   }
   for (i = 0; i < 8; ++i)
   {
      /* 2^16/128 = -257 and its product with the last root is 215. */
      __m256i x = _mm256_loadu_si256(v + i), y = _mm256_loadu_si256(v + i + 8);
      __m256i t = _mm256_sub_epi16(y, x);
      x = mldsaMulSmall(_mm256_add_epi16(x, y), mldsaSmallFactor(-257), _mm256_set1_epi16(-10951));
      y = mldsaMulSmall(t, mldsaSmallFactor(215), _mm256_set1_epi16(9161));
      _mm256_storeu_si256(v + i, x);
      _mm256_storeu_si256(v + i + 8, y);
   }
   _mm256_zeroupper();
}


/* Centered 16-bit copy of a canonical polynomial with short coefficients. */
static SHARKSSL_X64_AVX2_ENTRY void mldsaNarrowAvx2(S16 out[MLD_N], const MldsaPoly poly)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q), half = _mm256_set1_epi32(MLD_Q / 2);
   U32 i;
   for (i = 0; i < MLD_N; i += 16)
   {
      /* out may be the lower half of poly, so load both vectors first. */
      __m256i a = _mm256_loadu_si256((const __m256i*)(poly + i));
      __m256i b = _mm256_loadu_si256((const __m256i*)(poly + i + 8));
      a = _mm256_sub_epi32(a, _mm256_and_si256(_mm256_cmpgt_epi32(a, half), q));
      b = _mm256_sub_epi32(b, _mm256_and_si256(_mm256_cmpgt_epi32(b, half), q));
      a = _mm256_permute4x64_epi64(_mm256_packs_epi32(a, b), 0xd8);
      _mm256_storeu_si256((__m256i*)(out + i), a);
   }
   _mm256_zeroupper();
}


/* Canonical words from signed 16-bit coefficients. */
static SHARKSSL_X64_AVX2_ENTRY void mldsaWidenAvx2(MldsaPoly out, const S16 poly[MLD_N])
{
   U32 i;
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i v = _mm256_cvtepi16_epi32(_mm_loadu_si128((const __m128i*)(poly + i)));
      v = _mm256_min_epu32(v, _mm256_add_epi32(v, _mm256_set1_epi32(MLD_Q)));
      _mm256_storeu_si256((__m256i*)(out + i), v);
   }
   _mm256_zeroupper();
}


/**
 * Each split word holds high*2^20 + low, where low is the signed remainder
 * of Decompose. Subtract c*s2 and check the new low part. If it stays
 * below the bound, the high part of w - c*s2 is that of w. If it leaves
 * the interval of Decompose, LowBits(w - c*s2) also exceeds the bound.
 */
static SHARKSSL_X64_AVX2 __m256i mldsaSplitLow(__m256i v)
{
   return _mm256_srai_epi32(_mm256_slli_epi32(v, 12), 12);
}


static SHARKSSL_X64_AVX2_ENTRY int mldsaLowNormAvx2(MldsaPoly split, const S16 product[MLD_N], U32 bound)
{
   __m256i maximum = _mm256_setzero_si256();
   U32 i;
   int invalid;
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i v = _mm256_loadu_si256((const __m256i*)(split + i));
      v = _mm256_sub_epi32(v, _mm256_cvtepi16_epi32(_mm_loadu_si128((const __m128i*)(product + i))));
      _mm256_storeu_si256((__m256i*)(split + i), v);
      maximum = _mm256_max_epi32(maximum, _mm256_abs_epi32(mldsaSplitLow(v)));
   }
   maximum = _mm256_cmpgt_epi32(maximum, _mm256_set1_epi32(bound - 1));
   invalid = !_mm256_testz_si256(maximum, maximum);
   _mm256_zeroupper();
   return invalid;
}


/**
 * A hint is set if low + c*t0 leaves the interval of Decompose, which is
 * open at -gamma2 except for a zero high part. Return one bit for each
 * coefficient and add the number of hints.
 */
static SHARKSSL_X64_AVX2_ENTRY int mldsaHintsAvx2(U8 hints[MLD_N / 8], const MldsaPoly split, const MldsaPoly product,
                                                  U32 gamma2, U32 *count)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   const __m256i top = _mm256_set1_epi32(gamma2), bottom = _mm256_set1_epi32(1 - (S32)gamma2);
   __m256i total = _mm256_setzero_si256(), maximum = total;
   __m128i sum;
   U32 i;
   int invalid;
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i v = _mm256_loadu_si256((const __m256i*)(split + i));
      __m256i b = _mm256_loadu_si256((const __m256i*)(product + i));
      __m256i low = mldsaSplitLow(v), limit;
      b = _mm256_sub_epi32(b, _mm256_and_si256(_mm256_cmpgt_epi32(b, _mm256_set1_epi32(MLD_Q / 2)), q));
      maximum = _mm256_max_epi32(maximum, _mm256_abs_epi32(b));
      limit = _mm256_add_epi32(bottom, _mm256_cmpeq_epi32(v, low));
      b = _mm256_add_epi32(b, low);
      b = _mm256_or_si256(_mm256_cmpgt_epi32(b, top), _mm256_cmpgt_epi32(limit, b));
      total = _mm256_sub_epi32(total, b);
      hints[i / 8] = (U8)_mm256_movemask_ps(_mm256_castsi256_ps(b));
   }
   sum = _mm_add_epi32(_mm256_castsi256_si128(total), _mm256_extracti128_si256(total, 1));
   sum = _mm_add_epi32(sum, _mm_srli_si128(sum, 8));
   sum = _mm_add_epi32(sum, _mm_srli_si128(sum, 4));
   *count += _mm_cvtsi128_si32(sum);
   maximum = _mm256_cmpgt_epi32(maximum, _mm256_set1_epi32(gamma2 - 1));
   invalid = !_mm256_testz_si256(maximum, maximum);
   _mm256_zeroupper();
   return invalid;
}


/* out = a*b, or out += a*b for the response vector. */
static SHARKSSL_X64_AVX2_ENTRY void mldsaProductAvx2(MldsaPoly out, const MldsaPoly a,
                                                     const MldsaPoly b, int add)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   U32 i;
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i x = _mm256_loadu_si256((const __m256i*)(a + i));
      __m256i y = _mm256_loadu_si256((const __m256i*)(b + i));
      __m256i even = _mm256_mul_epu32(x, y);
      __m256i odd = _mm256_mul_epu32(mldsaHighWords(x), mldsaHighWords(y));
      __m256i value = mldsaReduceEight(even, odd);
      if (add)
      {
         value = _mm256_add_epi32(value, _mm256_loadu_si256((const __m256i*)(out + i)));
         value = _mm256_min_epu32(value, _mm256_sub_epi32(value, q));
      }
      _mm256_storeu_si256((__m256i*)(out + i), value);
   }
   _mm256_zeroupper();
}


#if SHARKSSL_MLDSA_SIGN_CACHE_MATRIX
/* Accumulate the entire row before reducing the eight dot products. */
static SHARKSSL_X64_AVX2_ENTRY void mldsaCachedRowAvx2(MldsaPoly product, const MldsaPoly *z,
                                                       const MldsaPoly *entries, U32 columns)
{
   U32 column, i;
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i even = _mm256_setzero_si256();
      __m256i odd = _mm256_setzero_si256();
      for (column = 0; column < columns; column++)
      {
         __m256i a = _mm256_loadu_si256((const __m256i*)(entries[column] + i));
         __m256i b = _mm256_loadu_si256((const __m256i*)(z[column] + i));
         even = _mm256_add_epi64(even, _mm256_mul_epu32(a, b));
         odd = _mm256_add_epi64(odd, _mm256_mul_epu32(mldsaHighWords(a), mldsaHighWords(b)));
      }
      _mm256_storeu_si256((__m256i*)(product + i), mldsaReduceEight(even, odd));
   }
   _mm256_zeroupper();
}


#if defined(_MSC_VER) && !defined(__clang__)
#define MLD_EXPAND_INLINE static __forceinline
#else
#define MLD_EXPAND_INLINE static SHARKSSL_X64_AVX2 inline __attribute__((always_inline))
#endif

/**
 * Inline both calls so the lane count and the SHAKE stride are constant.
 * ExpandA in row order. Each lane takes the next entry as soon as it
 * finishes one. Rejection depends only on the public matrix.
 * If a public key is given, the first lane starts with tr = H(pk), which
 * is also public. Eight 25-word states and alignment fit in work[256].
 */
MLD_EXPAND_INLINE void mldsaExpandStreams(MldsaPoly *entries, U64 *work, const U8 *rho,
                                          U32 rows, U32 columns,
                                          const U8 *publicKey, U32 publicKeyLen, U8 *tr, U32 streams)
{
   U64 *state = (U64*)(((size_t)work + 63) & ~(size_t)63);
   U32 entry[8], count[8], i, stream, next = 0, total = rows * columns;
   U32 pending = (publicKey != NULL);
   for (stream = 0; stream < streams; stream++)
   {
      entry[stream] = total;
      count[stream] = MLD_N;
   }
   if (publicKey)
   {
      memset(state, 0, 25 * streams * sizeof(*state));
   }
   do
   {
      stream = 0;
      /* Seed four idle lanes together. The public key hash also occupies a lane. */
      if ((streams == 4) && (!pending) && (next + 4 <= total))
      {
         U32 row = next / columns, column = next % columns;
         U32 tail = (SHARKSSL_KECCAK_SUFFIX_SHAKE << 16) | (row << 8) | column;
         __m256i offsets = _mm256_setr_epi64x(0, 1, 2, 3);
         __m256i wrap = _mm256_cmpgt_epi64(offsets, _mm256_set1_epi64x(columns - column - 1));
         __m256i tails = _mm256_add_epi64(_mm256_set1_epi64x(tail), offsets);
         /* A group crosses at most one row. The row index is in the next byte. */
         tails = _mm256_add_epi64(tails, _mm256_and_si256(wrap, _mm256_set1_epi64x(256 - columns)));
         sharkssl_keccak_seed4((__m256i*)state, rho, tails);
         for (; stream < 4; stream++)
         {
            entry[stream] = next++;
            count[stream] = 0;
         }
      }
      pending = 0;
      for (; stream < streams; stream++)
      {
         U64 *lane = state + stream, word;
         if ((!stream) && publicKey)
         {
            U8 last[SHARKSSL_KECCAK_RATE_SHAKE256];
            const U8 *block = publicKey;
            if (publicKeyLen < sizeof(last))
            {
               memset(last, 0, sizeof(last));
               memcpy(last, publicKey, publicKeyLen);
               last[publicKeyLen] = SHARKSSL_KECCAK_SUFFIX_SHAKE;
               last[sizeof(last) - 1] |= 0x80;
               block = last;
            }
            for (i = 0; i < sizeof(last) / 8; i++)
            {
               memcpy(&word, block + 8 * i, sizeof(word));
               lane[streams * i] ^= word;
            }
         }
         else if ((count[stream] == MLD_N) && (next < total))
         {
            for (i = 0; i < 25; i++)
            {
               lane[streams * i] = 0;
            }
            for (i = 0; i < MLD_RHO_LEN / 8; i++)
            {
               memcpy(&word, rho + 8 * i, sizeof(word));
               lane[streams * i] = word;
            }
            lane[streams * 4] = (SHARKSSL_KECCAK_SUFFIX_SHAKE << 16) | ((next / columns) << 8) | (next % columns);
            lane[streams * (SHARKSSL_KECCAK_RATE_SHAKE128 / 8 - 1)] = UINT64_C(1) << 63;
            entry[stream] = next++;
            count[stream] = 0;
         }
      }
      #if SHARKSSL_MLDSA_AVX512
      if (streams == 8)
      {
         mldsaPermuteEight512((__m512i*)state, mldsaPermuteTable);
      }
      else
      #endif
      {
         sharkssl_mldsa_permute4_avx2((__m256i*)state, (__m256i*)state + 25, mldsaPermuteTable);
      }
      for (stream = 0; stream < streams; stream++)
      {
         const U64 *lane = state + stream;
         if ((!stream) && publicKey)
         {
            pending = 1;
            if (publicKeyLen >= SHARKSSL_KECCAK_RATE_SHAKE256)
            {
               publicKey += SHARKSSL_KECCAK_RATE_SHAKE256;
               publicKeyLen -= SHARKSSL_KECCAK_RATE_SHAKE256;
               continue;
            }
            for (i = 0; i < MLD_DIGEST_LEN / 8; i++)
            {
               memcpy(tr + 8 * i, lane + streams * i, 8);
            }
            publicKey = NULL;
         }
         else if (count[stream] < MLD_N)
         {
            count[stream] = mldsaMatrixBlock(NULL, NULL, entries[entry[stream]], count[stream],
                                             (const U8*)lane, streams * sizeof(*state));
            pending |= count[stream] < MLD_N;
         }
      }
   } while (pending || (next < total));
   _mm256_zeroupper();
}
#undef MLD_EXPAND_INLINE


static SHARKSSL_X64_AVX2_ENTRY void mldsaExpandMatrixAvx2(MldsaPoly *entries, U64 *work, const U8 *rho,
                                                          U32 rows, U32 columns,
                                                          const U8 *publicKey, U32 publicKeyLen, U8 *tr)
{
   #if SHARKSSL_MLDSA_AVX512
   if (mldsaHasAvx512())
   {
      mldsaExpandStreams(entries, work, rho, rows, columns, publicKey, publicKeyLen, tr, 8);
      return;
   }
   #endif
   mldsaExpandStreams(entries, work, rho, rows, columns, publicKey, publicKeyLen, tr, 4);
}
#endif
#endif

#endif  /* SHARKSSL_MLDSA_MATRIX_X64_H */
