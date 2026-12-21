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
 *   $Id: SharkSslMLDSAMatrix_X64.h 7237 2026-12-20 18:36:03Z gianluca $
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

#include "SharkSslKeccak4_X64.h"

#if (SHARKSSL_ENABLE_MLDSA_SIGN || SHARKSSL_PSA_ENABLE_MLDSA_SIGN)
extern void sharkssl_mldsa_permute4_avx2(__m256i *state, __m256i *bank, const U64 *iota);
#endif


static SHARKSSL_X64_AVX2 void mldsaAccumulateFour(U64 *sum, const U32 *z, __m128i values)
{
   __m256i a = _mm256_cvtepu32_epi64(values);
   __m256i b = _mm256_cvtepu32_epi64(_mm_loadu_si128((const __m128i *)z));
   __m256i previous = _mm256_loadu_si256((const __m256i *)sum);
   _mm256_storeu_si256((__m256i *)sum, _mm256_add_epi64(previous, _mm256_mul_epu32(a,b)));
}


/**
 * Three little-endian words encode eight 23-bit candidates. The four-stream
 * layout has 32 bytes between consecutive words of a stream, the scalar
 * SHAKE block has eight. Read exactly the 21 words in each rate block.
 */
static SHARKSSL_X64_AVX2 unsigned mldsaMatrixBlock(U64 *sum, const U32 *z, U32 *entry,
                                                   unsigned count, const U8 *block, unsigned stride)
{
   const __m128i first = _mm_setr_epi8(0,1,2,-1, 3,4,5,-1, 6,7,8,-1, 9,10,11,-1);
   const __m128i last = _mm_setr_epi8(4,5,6,-1, 7,8,9,-1, 10,11,12,-1, 13,14,15,-1);
   const __m256i mask = _mm256_set1_epi32(0x7fffff);
   unsigned group;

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
         unsigned i;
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
 * Only the low word of the remainder is needed.
 */
static SHARKSSL_X64_AVX2 __m256i mldsaQuotientFour(__m256i sum)
{
   const __m256i reciprocal = _mm256_set1_epi64x((INT64_C(1) << 54) / MLD_Q);
   __m256i estimate = _mm256_mul_epu32(_mm256_srli_epi64(sum, 22), reciprocal);
   return _mm256_srli_epi64(estimate, 32);
}


static SHARKSSL_X64_AVX2 __m256i mldsaReduceEight(__m256i even, __m256i odd)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   __m256i a = mldsaQuotientFour(even);
   __m256i b = mldsaQuotientFour(odd);
   __m256i quotient = _mm256_blend_epi32(a, _mm256_slli_epi64(b, 32), 0xaa);
   __m256i low = _mm256_blend_epi32(even, _mm256_slli_epi64(odd, 32), 0xaa);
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
                                                       const U8 *rho, unsigned row, unsigned columns)
{
   union
   {
      __m256i lanes[25];
      SharkSslKeccak single;
   } state;
   unsigned column, i;
   memset(sum, 0, MLD_N * sizeof(*sum));
   for (column = 0; column < columns; column += 4)
   {
      unsigned streams = columns - column;
      unsigned count[4] = {0}, stream, pending;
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
         unsigned tail = (SHARKSSL_KECCAK_SUFFIX_SHAKE << 16) | (row << 8) | column;
         sharkssl_keccak_seed4(state.lanes, rho, _mm256_setr_epi64x(tail, tail+1, tail+2, tail+3));
         if (streams > 4)
         {
            streams = 4;
         }
         do
         {
            pending = 0;
            sharkssl_keccak_permute4(state.lanes);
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
static SHARKSSL_X64_AVX2_ENTRY unsigned mldsaUnpackEtaAvx2(MldsaPoly poly, const U8 *encoded, unsigned eta)
{
   const __m256i shifts = eta == 2 ? _mm256_setr_epi32(0,3,6,9,12,15,18,21) :
                                    _mm256_setr_epi32(0,4,8,12,16,20,24,28);
   const __m256i mask = _mm256_set1_epi32(eta == 2 ? 7 : 15);
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   __m256i maximum = _mm256_setzero_si256();
   unsigned i, invalid;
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
 */
static SHARKSSL_X64_AVX2_ENTRY int mldsaRoundKeyAvx2(U8 *publicKey, MldsaPoly low, const MldsaPoly product,
                                                     const MldsaPoly s2, const U8 *t0)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   const __m256i half = _mm256_set1_epi32(1 << (MLD_D - 1));
   const __m256i bytes = _mm256_setr_epi8(0,1,2,-1, 1,2,3,-1, 3,4,5,-1, 4,5,6,-1,
                                          1,2,3,-1, 3,4,5,-1, 4,5,6,-1, 6,7,-1,-1);
   const __m256i shifts = _mm256_setr_epi32(0,5,2,7,4,1,6,3);
   const __m128i even = _mm_setr_epi8(0,1,2,-1,-1,8,9,10,-1,-1,-1,-1,-1,-1,-1,-1);
   const __m128i odd = _mm_setr_epi8(-1,-1,4,5,6,-1,-1,12,13,14,-1,-1,-1,-1,-1,-1);
   __m256i diff = _mm256_setzero_si256();
   unsigned i;
   int different;
   for (i = 0; i < MLD_N; i += 8, publicKey += 10)
   {
      __m256i a = _mm256_loadu_si256((const __m256i*)(product + i));
      __m256i b = _mm256_loadu_si256((const __m256i*)(s2 + i));
      __m256i v = _mm256_add_epi32(a, b);
      __m256i high;
      __m128i packed;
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
static SHARKSSL_X64_AVX2 __m256i mldsaHighBitsAvx2(__m256i value, unsigned levels)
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
 * Encode sixteen high parts. Combine adjacent digits in pairs and
 * then pairs of pairs. For ML-DSA-44 each group occupies three bytes.
 */
static SHARKSSL_X64_AVX2_ENTRY void mldsaEncodeW1Avx2(U8 *out, const MldsaPoly poly, unsigned levels)
{
   const __m256i scale = _mm256_set1_epi32(levels == 16 ? 0x00100001 : 0x00400001);
   const __m128i pack = _mm_setr_epi8(0,1,2, 8,9,10, 4,5,6, 12,13,14, -1,-1,-1,-1);
   unsigned i;
   for (i = 0; i < MLD_N; i += 16)
   {
      __m256i a = mldsaHighBitsAvx2(_mm256_loadu_si256((const __m256i*)(poly + i)), levels);
      __m256i b = mldsaHighBitsAvx2(_mm256_loadu_si256((const __m256i*)(poly + i + 8)), levels);
      __m256i pairs = _mm256_madd_epi16(_mm256_packs_epi32(a, b), scale);
      __m128i digits = _mm_packus_epi32(_mm256_castsi256_si128(pairs), _mm256_extracti128_si256(pairs, 1));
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
static SHARKSSL_X64_AVX2_ENTRY void mldsaEncodeZAvx2(U8 *out, const MldsaPoly z, unsigned width)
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
   unsigned i;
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


static SHARKSSL_X64_AVX2_ENTRY int mldsaNormAvx2(const MldsaPoly poly, unsigned bound)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   __m256i maximum = _mm256_setzero_si256();
   unsigned i;
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i v = _mm256_loadu_si256((const __m256i*)(poly + i));
      maximum = _mm256_max_epi32(maximum, _mm256_min_epi32(v, _mm256_sub_epi32(q, v)));
   }
   maximum = _mm256_cmpgt_epi32(maximum, _mm256_set1_epi32(bound - 1));
   return !_mm256_testz_si256(maximum, maximum);
}


/* Subtract c*s2 and check all the low parts before testing the result. */
static SHARKSSL_X64_AVX2_ENTRY int mldsaLowNormAvx2(MldsaPoly w, const MldsaPoly product,
                                                    unsigned levels, unsigned alpha, unsigned bound)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   __m256i maximum = _mm256_setzero_si256();
   unsigned i;
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i a = _mm256_loadu_si256((const __m256i*)(w + i));
      __m256i b = _mm256_loadu_si256((const __m256i*)(product + i));
      __m256i high, low;
      a = _mm256_sub_epi32(a, b);
      a = _mm256_min_epu32(a, _mm256_add_epi32(a, q));
      _mm256_storeu_si256((__m256i*)(w + i), a);
      high = mldsaHighBitsAvx2(a, levels);
      low = _mm256_sub_epi32(a, _mm256_mullo_epi32(high, _mm256_set1_epi32(alpha)));
      b = _mm256_cmpgt_epi32(low, _mm256_set1_epi32(MLD_Q / 2));
      low = _mm256_sub_epi32(low, _mm256_and_si256(b, q));
      maximum = _mm256_max_epi32(maximum, _mm256_abs_epi32(low));
   }
   maximum = _mm256_cmpgt_epi32(maximum, _mm256_set1_epi32(bound - 1));
   return !_mm256_testz_si256(maximum, maximum);
}


/* Mark the hints and count them without indexing by a private coefficient. */
static SHARKSSL_X64_AVX2_ENTRY int mldsaHintsAvx2(MldsaPoly w, const MldsaPoly product, unsigned levels,
                                                  unsigned gamma2, unsigned *count)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   const __m256i one = _mm256_set1_epi32(1);
   __m256i total = _mm256_setzero_si256(), maximum = total;
   __m128i sum;
   unsigned i;
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i a = _mm256_loadu_si256((const __m256i*)(w + i));
      __m256i b = _mm256_loadu_si256((const __m256i*)(product + i));
      __m256i v = _mm256_add_epi32(a, b);
      __m256i hints;
      v = _mm256_min_epu32(v, _mm256_sub_epi32(v, q));
      maximum = _mm256_max_epi32(maximum, _mm256_min_epi32(b, _mm256_sub_epi32(q, b)));
      hints = _mm256_cmpeq_epi32(mldsaHighBitsAvx2(a, levels), mldsaHighBitsAvx2(v, levels));
      hints = _mm256_andnot_si256(hints, one);
      _mm256_storeu_si256((__m256i*)(w + i), hints);
      total = _mm256_add_epi32(total, hints);
   }
   sum = _mm_add_epi32(_mm256_castsi256_si128(total), _mm256_extracti128_si256(total, 1));
   sum = _mm_add_epi32(sum, _mm_srli_si128(sum, 8));
   sum = _mm_add_epi32(sum, _mm_srli_si128(sum, 4));
   *count += _mm_cvtsi128_si32(sum);
   maximum = _mm256_cmpgt_epi32(maximum, _mm256_set1_epi32(gamma2 - 1));
   return !_mm256_testz_si256(maximum, maximum);
}


/**
 * Expand eight coefficients from 18 or 20 bytes. The two 16-byte
 * loads stay within this group, including the last one. Both precede
 * the store since the mask and its encoding may share a buffer.
 */
static SHARKSSL_X64_AVX2_ENTRY void mldsaUnpackMaskAvx2(MldsaPoly poly, const U8 *encoded, unsigned width)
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
   unsigned i;
   for (i = 0; i < MLD_N; i += 8, encoded += width)
   {
      __m128i lo = _mm_loadu_si128((const __m128i*)encoded);
      __m128i hi = _mm_loadu_si128((const __m128i*)(encoded + width - 16));
      __m256i v = _mm256_shuffle_epi8(_mm256_set_m128i(hi, lo), bytes);
      v = _mm256_sub_epi32(offset, _mm256_and_si256(_mm256_srlv_epi32(v, shifts), mask));
      v = _mm256_add_epi32(v, _mm256_and_si256(_mm256_srai_epi32(v, 31), q));
      _mm256_storeu_si256((__m256i*)(poly + i), v);
   }
   _mm256_zeroupper();
}


/* out = a*b, or out += a*b for the response vector. */
static SHARKSSL_X64_AVX2_ENTRY void mldsaProductAvx2(MldsaPoly out, const MldsaPoly a,
                                                     const MldsaPoly b, int add)
{
   const __m256i q = _mm256_set1_epi32(MLD_Q);
   unsigned i;
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i x = _mm256_loadu_si256((const __m256i*)(a + i));
      __m256i y = _mm256_loadu_si256((const __m256i*)(b + i));
      __m256i even = _mm256_mul_epu32(x, y);
      __m256i odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32));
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
                                                       const MldsaPoly *entries, unsigned columns)
{
   unsigned column, i;
   for (i = 0; i < MLD_N; i += 8)
   {
      __m256i even = _mm256_setzero_si256();
      __m256i odd = _mm256_setzero_si256();
      for (column = 0; column < columns; column++)
      {
         __m256i a = _mm256_loadu_si256((const __m256i*)(entries[column] + i));
         __m256i b = _mm256_loadu_si256((const __m256i*)(z[column] + i));
         even = _mm256_add_epi64(even, _mm256_mul_epu32(a, b));
         odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_srli_epi64(a, 32), _mm256_srli_epi64(b, 32)));
      }
      _mm256_storeu_si256((__m256i*)(product + i), mldsaReduceEight(even, odd));
   }
   _mm256_zeroupper();
}


/**
 * Expand four consecutive entries in row order. The last group may
 * have two entries. Rejection depends only on the public matrix.
 */
static SHARKSSL_X64_AVX2_ENTRY void mldsaExpandMatrixAvx2(MldsaPoly *entries, U64 *work,
                                                          const U8 *rho, unsigned rows, unsigned columns)
{
   __m256i *state = (__m256i*)(((uintptr_t)work + 31) & ~(uintptr_t)31);
   unsigned first, stream, tail[4], total = rows * columns;
   for (first = 0; first < total; first += 4)
   {
      unsigned streams = (total - first < 4) ? total - first : 4;
      unsigned count[4] = {0}, pending;
      for (stream = 0; stream < 4; stream++)
      {
         unsigned index = first + stream;
         tail[stream] = (SHARKSSL_KECCAK_SUFFIX_SHAKE << 16) | ((index / columns) << 8) | (index % columns);
      }
      sharkssl_keccak_seed4(state, rho, _mm256_setr_epi64x(tail[0], tail[1], tail[2], tail[3]));
      do
      {
         pending = 0;
         sharkssl_mldsa_permute4_avx2(state, state + 25, sharkssl_keccak_iota4);
         for (stream = 0; stream < streams; stream++)
         {
            const U8 *bytes = (const U8*)state + stream * sizeof(U64);
            count[stream] = mldsaMatrixBlock(NULL, NULL, entries[first + stream],
                                             count[stream], bytes, sizeof(__m256i));
            pending |= count[stream] < MLD_N;
         }
      } while (pending);
   }
   _mm256_zeroupper();
}
#endif
#endif

#endif  /* SHARKSSL_MLDSA_MATRIX_X64_H */
