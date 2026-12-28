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
 *   $Id: SharkSslMLKEMMatrix_X64.h 7266 2026-12-28 09:56:55Z gianluca $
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

#ifndef SHARKSSL_MLKEM_MATRIX_X64_H
#define SHARKSSL_MLKEM_MATRIX_X64_H

/* Share the four-way permutation when the ML-DSA assembly is linked. */
#if SHARKSSL_USE_MLDSA && SHARKSSL_OPTIMIZED_MLDSA_ASM
#define SHARKSSL_KECCAK4_SEED_ONLY
#endif
#include "SharkSslKeccak4_X64.h"


/**
 * A mask bit selects one of four 16-bit candidates. The low bytes
 * give the offsets of the selected words, in input order.
 */
static const struct
{
   U32 offsets;
   U8 count;
} sharkssl_mlkem_select[16] =
{
   {0, 0}, {0, 1}, {2, 1}, {0x0200, 2},
   {4, 1}, {0x0400, 2}, {0x0402, 2}, {0x040200, 3},
   {6, 1}, {0x0600, 2}, {0x0602, 2}, {0x060200, 3},
   {0x0604, 2}, {0x060400, 3}, {0x060402, 3}, {0x06040200, 4}
};


static SHARKSSL_X64_AVX2 U32 sharkssl_mlkem_pack8(U16 *poly, __m128i values, U32 mask)
{
   U32 first = mask & 15, last = mask >> 4;
   U32 n = sharkssl_mlkem_select[first].count;
   U64 offsets = sharkssl_mlkem_select[first].offsets;
   __m128i even;

   offsets |= (U64)(sharkssl_mlkem_select[last].offsets + 0x08080808) << (8*n);
   even = _mm_cvtsi64_si128((S64)offsets);
   even = _mm_unpacklo_epi8(even, _mm_add_epi8(even, _mm_set1_epi8(1)));
   _mm_storeu_si128((__m128i *)poly, _mm_shuffle_epi8(values, even));
   return n + sharkssl_mlkem_select[last].count;
}


/**
 * SampleNTT consumes 24 bytes at a time. Three successive words of
 * one stream are 32 bytes apart. Only public matrix data determines
 * the rejection masks, table indices and number of SHAKE blocks.
 */
static SHARKSSL_X64_AVX2 U32 sharkssl_mlkem_sampleBlock(U16 *poly, U32 count, const U8 *bytes)
{
   const __m256i shuffle = _mm256_setr_epi8(
      0,1,1,2, 3,4,4,5, 6,7,7,8, 9,10,10,11,
      4,5,5,6, 7,8,8,9, 10,11,11,12, 13,14,14,15);
   U32 i;
   for (i = 0; i < MLK_SHAKE128_RATE/24 && count < MLK_N; ++i)
   {
      U64 a, b, c;
      U16 tail[16];
      U16 *out = count <= MLK_N-16 ? poly+count : tail;
      __m128i low, high;
      __m256i words, values, keep;
      U32 mask, n;

      memcpy(&a, bytes, sizeof(a));
      memcpy(&b, bytes+sizeof(__m256i), sizeof(b));
      memcpy(&c, bytes+2*sizeof(__m256i), sizeof(c));
      bytes += 3*sizeof(__m256i);
      low = _mm_set_epi64x((S64)b, (S64)a);
      high = _mm_set_epi64x((S64)c, (S64)b);
      words = _mm256_shuffle_epi8(_mm256_set_m128i(high, low), shuffle);
      values = _mm256_blend_epi16(words, _mm256_srli_epi16(words, 4), 0xaa);
      values = _mm256_and_si256(values, _mm256_set1_epi16(4095));
      keep = _mm256_cmpgt_epi16(_mm256_set1_epi16(MLK_Q), values);
      mask = _mm_movemask_epi8(_mm_packs_epi16(_mm256_castsi256_si128(keep),
                                               _mm256_extracti128_si256(keep, 1)));
      n = sharkssl_mlkem_pack8(out, _mm256_castsi256_si128(values), mask & 255);
      n += sharkssl_mlkem_pack8(out+n, _mm256_extracti128_si256(values, 1), mask >> 8);
      if (out == tail)
      {
         if (n > MLK_N-count)
         {
            n = MLK_N-count;
         }
         memcpy(poly+count, tail, n*sizeof(U16));
      }
      count += n;
   }
   return count;
}


/**
 * Expand one row of A or its transpose. The first product replaces
 * its left operand in the accumulator. For ML-KEM-512 the complete
 * matrix fits in four streams. Keep the second row in extra[].
 */
static SHARKSSL_X64_AVX2_ENTRY void sharkssl_mlkem_matrixRowAvx2(SharkSslMLKEMWorkspace *o,
                                                                 SharkSslMLKEMPoly *extra, const SharkSslMLKEMPoly *vector,
                                                                 const U8 *rho, U32 row, U32 k, int transpose)
{
   #ifdef SHARKSSL_KECCAK4_SEED_ONLY
   __m256i state[50];
   #else
   __m256i state[25];
   #endif
   U16 *poly[4] = { o->accumulator, o->temporary, extra[0], extra[1] };
   U32 count[4] = {0};
   U32 first = (MLK_SHAKE_SUFFIX << 16) | (transpose ? row : row << 8);
   U32 step = transpose ? 256 : 1;
   U32 third = first + 2*step, streams = k;
   U32 i, pending;

   if (k == SHARKSSL_MLKEM512_K)
   {
      if (row)
      {
         sharkssl_mlkem_mul_avx2(o->accumulator, sharkssl_mlkem_roots, extra[0], vector[0]);
         sharkssl_mlkem_mac_avx2(o->accumulator, sharkssl_mlkem_roots, extra[1], vector[1]);
         return;
      }
      third = first + (transpose ? 1 : 256);
      streams = 4;
   }
   sharkssl_keccak_seed4(state, rho, _mm256_setr_epi64x(first, first+step, third, third+step));
   do
   {
      pending = 0;
      #ifdef SHARKSSL_KECCAK4_SEED_ONLY
      sharkssl_mldsa_permute4_avx2(state, state+25, mldsaPermuteTable);
      #else
      sharkssl_keccak_permute4(state);
      #endif
      for (i = 0; i < streams; ++i)
      {
         count[i] = sharkssl_mlkem_sampleBlock(poly[i], count[i], (const U8 *)state+i*sizeof(U64));
         pending |= count[i] < MLK_N;
      }
   } while (pending);

   sharkssl_mlkem_mul_avx2(o->accumulator, sharkssl_mlkem_roots, poly[0], vector[0]);
   for (i = 1; i < k; ++i)
   {
      sharkssl_mlkem_mac_avx2(o->accumulator, sharkssl_mlkem_roots, poly[i], vector[i]);
   }
}
#endif  /* SHARKSSL_MLKEM_MATRIX_X64_H */
