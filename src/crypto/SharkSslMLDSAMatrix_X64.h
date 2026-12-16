/*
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
 *   $Id: SharkSslMLDSAMatrix_X64.h 7174 2026-12-13 07:44:17Z gianluca $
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
static SHARKSSL_X64_AVX2 unsigned mldsaAccumulateBlock(U64 sum[MLD_N], const MldsaPoly z,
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
         mldsaAccumulateFour(sum + count, z + count, _mm256_castsi256_si128(values));
         mldsaAccumulateFour(sum + count + 4, z + count + 4, _mm256_extracti128_si256(values, 1));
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
               sum[count] += (U64)candidates[i] * z[count];
               ++count;
            }
         }
      }
   }
   return count;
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
            count[0] = mldsaAccumulateBlock(sum, z[column], count[0], block, sizeof(U64));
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
               count[stream] = mldsaAccumulateBlock(sum, z[column+stream], count[stream], bytes, sizeof(__m256i));
               pending |= (count[stream] < MLD_N);
            }
         } while (pending);
      }
   }
   for (i = 0; i < MLD_N; ++i)
   {
      product[i] = (U32)(sum[i] % MLD_Q);
   }
}

#endif  /* SHARKSSL_MLDSA_MATRIX_X64_H */
