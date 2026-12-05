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
 *   $Id: SharkSslMLDSAMatrix_X64.h 7039 2026-11-30 20:47:43Z wini $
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

#include <immintrin.h>

/**
 * RTL implementation from FIPS 204 ExpandA/RejNTTPoly and FIPS 202
 * Keccak-f[1600]. Each YMM register holds the same lane of four independent
 * sponges. The caller checks OS and CPU AVX2 support before entry.
 */
#if defined(_MSC_VER) && !defined(__clang__)
#define MLD_AVX2
#define MLD_AVX2_ENTRY __declspec(noinline)
#else
#define MLD_AVX2 __attribute__((target("avx2")))
#define MLD_AVX2_ENTRY __attribute__((target("avx2"), noinline))
#endif

#define KECCAK_RC(v) UINT64_C(v)
static const uint64_t mldsaIota[24] =
{
#include "SharkSslKeccakIota.inc"
};
#undef KECCAK_RC

#define MLD_X4_ROT(v,n) _mm256_or_si256(_mm256_slli_epi64((v),(n)), _mm256_srli_epi64((v),64-(n)))
#define MLD_X4_LANE(r,c,n) MLD_X4_ROT(_mm256_xor_si256(input[5*(c)+(((c)+3*(r))%5)], delta[((c)+3*(r))%5]),n)
#define MLD_X4_CHI(a,b,c) _mm256_xor_si256((a), _mm256_andnot_si256((b),(c)))
#define MLD_X4_ROW(r,n0,n1,n2,n3,n4) do { \
   __m256i b0 = MLD_X4_LANE(r,0,n0), b1 = MLD_X4_LANE(r,1,n1); \
   __m256i b2 = MLD_X4_LANE(r,2,n2), b3 = MLD_X4_LANE(r,3,n3), b4 = MLD_X4_LANE(r,4,n4); \
   output[5*(r)]   = MLD_X4_CHI(b0,b1,b2); \
   output[5*(r)+1] = MLD_X4_CHI(b1,b2,b3); \
   output[5*(r)+2] = MLD_X4_CHI(b2,b3,b4); \
   output[5*(r)+3] = MLD_X4_CHI(b3,b4,b0); \
   output[5*(r)+4] = MLD_X4_CHI(b4,b0,b1); \
} while (0)


static MLD_AVX2 void mldsaPermute4(__m256i state[25])
{
   __m256i bank[25], parity[5], delta[5];
   __m256i *input = state, *output = bank, *swap;
   unsigned round, x;

   for (round = 0; round < 24; ++round)
   {
      for (x = 0; x < 5; ++x)
      {
         parity[x] = _mm256_xor_si256(input[x], _mm256_xor_si256(
                     _mm256_xor_si256(input[x+5], input[x+10]),
                     _mm256_xor_si256(input[x+15], input[x+20])));
      }
      for (x = 0; x < 5; ++x)
      {
         delta[x] = _mm256_xor_si256(parity[(x+4)%5], MLD_X4_ROT(parity[(x+1)%5],1));
      }
      /* Rho offsets in output-row order after pi, as in the scalar permutation. */
      MLD_X4_ROW(0,  0, 44, 43, 21, 14);
      MLD_X4_ROW(1, 28, 20,  3, 45, 61);
      MLD_X4_ROW(2,  1,  6, 25,  8, 18);
      MLD_X4_ROW(3, 27, 36, 10, 15, 56);
      MLD_X4_ROW(4, 62, 55, 39, 41,  2);
      output[0] = _mm256_xor_si256(output[0], _mm256_set1_epi64x((int64_t)mldsaIota[round]));
      swap = input;
      input = output;
      output = swap;
   }
   /**
    * 24 swaps leave all four results in state. Only the public matrix seed
    * and indices enter these sponges.
    */
}
#undef MLD_X4_ROW
#undef MLD_X4_CHI
#undef MLD_X4_LANE
#undef MLD_X4_ROT


static MLD_AVX2 void mldsaAccumulateFour(uint64_t *sum, const uint32_t *z, __m128i values)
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
static MLD_AVX2 unsigned mldsaAccumulateBlock(uint64_t sum[MLD_N], const MldsaPoly z,
                                               unsigned count, const uint8_t *block, unsigned stride)
{
   const __m128i first = _mm_setr_epi8(0,1,2,-1, 3,4,5,-1, 6,7,8,-1, 9,10,11,-1);
   const __m128i last = _mm_setr_epi8(4,5,6,-1, 7,8,9,-1, 10,11,12,-1, 13,14,15,-1);
   const __m256i mask = _mm256_set1_epi32(0x7fffff);
   unsigned group;

   for (group = 0; (group < SHARKSSL_KECCAK_RATE_SHAKE128 / 24) && (count < MLD_N); ++group)
   {
      uint64_t a, b, c;
      __m128i low, high;
      __m256i values, rejected;
      const uint8_t *words = block + 3 * group * stride;
      memcpy(&a, words, sizeof(a));
      memcpy(&b, words + stride, sizeof(b));
      memcpy(&c, words + 2 * stride, sizeof(c));
      low = _mm_shuffle_epi8(_mm_set_epi64x((int64_t)b, (int64_t)a), first);
      high = _mm_shuffle_epi8(_mm_set_epi64x((int64_t)c, (int64_t)b), last);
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
         uint32_t candidates[8];
         unsigned i;
         _mm256_storeu_si256((__m256i *)candidates, values);
         for (i = 0; (i < 8) && (count < MLD_N); ++i)
         {
            if (candidates[i] < MLD_Q)
            {
               sum[count] += (uint64_t)candidates[i] * z[count];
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
static MLD_AVX2_ENTRY void mldsaMatrixRowAvx2(MldsaPoly product, const MldsaPoly *z,
                                               uint64_t sum[MLD_N], uint8_t *block,
                                               const uint8_t *rho, unsigned row, unsigned columns)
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
         uint8_t suffix[2] = {(uint8_t)column, (uint8_t)row};
         SharkSslKeccak_init(&state.single, SHARKSSL_KECCAK_RATE_SHAKE128);
         SharkSslKeccak_absorb(&state.single, rho, MLD_RHO_LEN);
         SharkSslKeccak_absorb(&state.single, suffix, sizeof(suffix));
         SharkSslKeccak_finalize(&state.single, SHARKSSL_KECCAK_SUFFIX_SHAKE);
         do
         {
            SharkSslKeccak_squeeze(&state.single, block, SHARKSSL_KECCAK_RATE_SHAKE128);
            count[0] = mldsaAccumulateBlock(sum, z[column], count[0], block, sizeof(uint64_t));
         } while (count[0] < MLD_N);
      }
      else
      {
         /* rho || column || row fits in a single SHAKE128 absorb block. */
         unsigned tail = (SHARKSSL_KECCAK_SUFFIX_SHAKE << 16) | (row << 8) | column;
         memset(state.lanes, 0, sizeof(state.lanes));
         for (i = 0; i < MLD_RHO_LEN / sizeof(uint64_t); ++i)
         {
            uint64_t word;
            memcpy(&word, rho + i * sizeof(word), sizeof(word));
            state.lanes[i] = _mm256_set1_epi64x((int64_t)word);
         }
         state.lanes[4] = _mm256_setr_epi64x(tail, tail+1, tail+2, tail+3);
         state.lanes[SHARKSSL_KECCAK_RATE_SHAKE128 / 8 - 1] = _mm256_set1_epi64x(INT64_MIN);
         if (streams > 4)
         {
            streams = 4;
         }
         do
         {
            pending = 0;
            mldsaPermute4(state.lanes);
            for (stream = 0; stream < streams; ++stream)
            {
               const uint8_t *bytes = (const uint8_t *)&state.lanes + stream * sizeof(uint64_t);
               count[stream] = mldsaAccumulateBlock(sum, z[column+stream], count[stream], bytes, sizeof(__m256i));
               pending |= (count[stream] < MLD_N);
            }
         } while (pending);
      }
   }
   for (i = 0; i < MLD_N; ++i)
   {
      product[i] = (uint32_t)(sum[i] % MLD_Q);
   }
}

#undef MLD_AVX2_ENTRY
#undef MLD_AVX2
#endif  /* SHARKSSL_MLDSA_MATRIX_X64_H */
