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
 *   $Id: SharkSslKeccak4_X64.h 7266 2026-12-28 09:56:55Z gianluca $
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

#ifndef SHARKSSL_KECCAK4_X64_H
#define SHARKSSL_KECCAK4_X64_H

#include <immintrin.h>
#include <string.h>

/**
 * FIPS 202 Keccak-f[1600] for ML-KEM and ML-DSA.
 * Each YMM register holds one lane of four sponges.
 * The caller checks CPU and OS support before entering AVX2 code.
 */
#if defined(_MSC_VER) && !defined(__clang__)
#define SHARKSSL_X64_AVX2
#define SHARKSSL_X64_AVX2_ENTRY __declspec(noinline)
#else
#define SHARKSSL_X64_AVX2 __attribute__((target("avx2")))
#define SHARKSSL_X64_AVX2_ENTRY __attribute__((target("avx2"), noinline))
#endif


/**
 * rho || first index || second index fits in the first SHAKE128 block.
 * Each 64-bit tail includes the two indices and the SHAKE suffix.
 */
static SHARKSSL_X64_AVX2 void sharkssl_keccak_seed4(__m256i state[25], const U8 *rho, __m256i tails)
{
   U32 i;
   for (i = 0; i < 4; ++i)
   {
      U64 word;
      memcpy(&word, rho+i*sizeof(word), sizeof(word));
      state[i] = _mm256_set1_epi64x((S64)word);
   }
   state[4] = tails;
   memset(state+5, 0, 20*sizeof(*state));
   state[SHARKSSL_KECCAK_RATE_SHAKE128/8-1] = _mm256_set1_epi64x(INT64_MIN);
}


#ifdef SHARKSSL_KECCAK4_SEED_ONLY
/**
 * Round constants, then 32-byte operands for the rotations: four byte
 * rotations, the 16-bit one, and powers of two for the word products.
 */
#define MLD_X4_LANES(v)  UINT64_C(v), UINT64_C(v), UINT64_C(v), UINT64_C(v)
#define MLD_X4_BYTES(v)  UINT64_C(v), UINT64_C(v) + UINT64_C(0x0808080808080808), \
                         UINT64_C(v), UINT64_C(v) + UINT64_C(0x0808080808080808)
#define KECCAK_RC(v) UINT64_C(v)
static const U64 mldsaPermuteTable[] =
{
   #include "../SharkSslKeccakIota.inc"
   ,
   MLD_X4_BYTES(0x0605040302010007), /* rotate left by 8 */
   MLD_X4_BYTES(0x0007060504030201), /* 56 */
   MLD_X4_BYTES(0x0403020100070605), /* 24 */
   MLD_X4_BYTES(0x0201000706050403), /* 40 */
   MLD_X4_BYTES(0x0504030201000706), /* 16 */
   MLD_X4_LANES(0x0008000800080008), /* 2^3 */
   MLD_X4_LANES(0x0040004000400040), /* 2^6 */
   MLD_X4_LANES(0x0400040004000400), /* 2^10 */
   MLD_X4_LANES(0x4000400040004000)  /* 2^14 */
};
#undef KECCAK_RC
#undef MLD_X4_BYTES
#undef MLD_X4_LANES

/* Permute four states. The first bank holds the input and the result. */
extern void sharkssl_mldsa_permute4_avx2(__m256i *state, __m256i *bank, const U64 *table);
#else
#define KECCAK_RC(v) UINT64_C(v)
static const U64 sharkssl_keccak_iota4[24] =
{
   #include "../SharkSslKeccakIota.inc"
};
#undef KECCAK_RC

#define KECCAK_X4_ROT(v,n) _mm256_or_si256(_mm256_slli_epi64((v),(n)), _mm256_srli_epi64((v),64-(n)))
#define KECCAK_X4_LANE(r,c,n) KECCAK_X4_ROT(_mm256_xor_si256(input[5*(c)+(((c)+3*(r))%5)], delta[((c)+3*(r))%5]),n)
#define KECCAK_X4_CHI(a,b,c) _mm256_xor_si256((a), _mm256_andnot_si256((b),(c)))
#define KECCAK_X4_ROW(r,n0,n1,n2,n3,n4) do { \
   __m256i b0 = KECCAK_X4_LANE(r,0,n0), b1 = KECCAK_X4_LANE(r,1,n1); \
   __m256i b2 = KECCAK_X4_LANE(r,2,n2), b3 = KECCAK_X4_LANE(r,3,n3), b4 = KECCAK_X4_LANE(r,4,n4); \
   output[5*(r)]   = KECCAK_X4_CHI(b0,b1,b2); \
   output[5*(r)+1] = KECCAK_X4_CHI(b1,b2,b3); \
   output[5*(r)+2] = KECCAK_X4_CHI(b2,b3,b4); \
   output[5*(r)+3] = KECCAK_X4_CHI(b3,b4,b0); \
   output[5*(r)+4] = KECCAK_X4_CHI(b4,b0,b1); \
} while (0)


static SHARKSSL_X64_AVX2 void sharkssl_keccak_permute4_work(__m256i state[25], __m256i bank[35])
{
   __m256i *parity = bank + 25, *delta = bank + 30;
   __m256i *input = state, *output = bank, *swap;
   U32 round, x;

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
         delta[x] = _mm256_xor_si256(parity[(x+4)%5], KECCAK_X4_ROT(parity[(x+1)%5],1));
      }
      /* Rho offsets in output-row order after pi, as in the scalar permutation. */
      KECCAK_X4_ROW(0,  0, 44, 43, 21, 14);
      KECCAK_X4_ROW(1, 28, 20,  3, 45, 61);
      KECCAK_X4_ROW(2,  1,  6, 25,  8, 18);
      KECCAK_X4_ROW(3, 27, 36, 10, 15, 56);
      KECCAK_X4_ROW(4, 62, 55, 39, 41,  2);
      output[0] = _mm256_xor_si256(output[0], _mm256_set1_epi64x((S64)sharkssl_keccak_iota4[round]));
      swap = input;
      input = output;
      output = swap;
   }
   /* The 24 swaps leave all four results in state. */
}
#undef KECCAK_X4_ROW
#undef KECCAK_X4_CHI
#undef KECCAK_X4_LANE
#undef KECCAK_X4_ROT


/* The public matrix needs no persistent workspace between calls. */
static SHARKSSL_X64_AVX2 void sharkssl_keccak_permute4(__m256i state[25])
{
   __m256i bank[35];
   sharkssl_keccak_permute4_work(state, bank);
}

#endif  /* SHARKSSL_KECCAK4_SEED_ONLY */


#endif  /* SHARKSSL_KECCAK4_X64_H */
