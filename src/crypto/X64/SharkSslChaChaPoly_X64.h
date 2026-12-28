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
 *   $Id: SharkSslChaChaPoly_X64.h 7260 2026-12-26 11:34:48Z gianluca $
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

#ifndef SHARKSSL_CHACHA_POLY_X64_H
#define SHARKSSL_CHACHA_POLY_X64_H

#include <immintrin.h>
#if defined(_MSC_VER)
#define SHARKSSL_CCP_TARGET
#define SHARKSSL_CCP_INLINE static __forceinline
#else
#define SHARKSSL_CCP_TARGET __attribute__((target("avx2")))
#define SHARKSSL_CCP_INLINE static __inline__ SHARKSSL_CCP_TARGET __attribute__((always_inline))
#endif

/* Shared with the AVX2 assembly. Non-null jobs have at least one group of eight blocks. */
typedef struct SharkSslCcpJob
{
   SharkSslChaChaCtx cipher;
   const U8 *src;
   U8 *dst;
   U32 groups;
} SharkSslCcpJob;

#include <stddef.h>
typedef char SharkSslCcpLayoutCheck[(offsetof(SharkSslCcpJob, src) == 64 &&
                                     offsetof(SharkSslCcpJob, dst) == 72 &&
                                     offsetof(SharkSslCcpJob, groups) == 80) ? 1 : -1];

__m128i sharkssl_ccp_tag_x64(const U8 key[32], const U8 *aad, U32 aadlen,
                             const U8 *data, U32 len, SharkSslCcpJob *job);

#define SHARKSSL_CCP_QR(a,b,c,d) \
   a = _mm256_add_epi32(a, b); \
   d = _mm256_shuffle_epi8(_mm256_xor_si256(d, a), rot16); \
   c = _mm256_add_epi32(c, d); \
   b = _mm256_xor_si256(b, c); \
   b = _mm256_or_si256(_mm256_slli_epi32(b, 12), _mm256_srli_epi32(b, 20)); \
   a = _mm256_add_epi32(a, b); \
   d = _mm256_shuffle_epi8(_mm256_xor_si256(d, a), rot8); \
   c = _mm256_add_epi32(c, d); \
   b = _mm256_xor_si256(b, c); \
   b = _mm256_or_si256(_mm256_slli_epi32(b, 7), _mm256_srli_epi32(b, 25))

#define SHARKSSL_CCP_PAIR(i) \
   SHARKSSL_CCP_QR(a##i, b##i, c##i, d##i); \
   a##i = _mm256_shuffle_epi32(a##i, 0x93); \
   c##i = _mm256_shuffle_epi32(c##i, 0x39); \
   d##i = _mm256_shuffle_epi32(d##i, 0x4E); \
   SHARKSSL_CCP_QR(a##i, b##i, c##i, d##i); \
   a##i = _mm256_shuffle_epi32(a##i, 0x39); \
   c##i = _mm256_shuffle_epi32(c##i, 0x93); \
   d##i = _mm256_shuffle_epi32(d##i, 0x4E)

#define SHARKSSL_CCP_SAVE(x,y,n) \
   _mm256_storeu_si256((__m256i*)(out + (n)), _mm256_permute2x128_si256(x, y, 0x20)); \
   _mm256_storeu_si256((__m256i*)(out + (n) + 64), _mm256_permute2x128_si256(x, y, 0x31))

#define SHARKSSL_CCP_EMIT(i) \
   a##i = _mm256_add_epi32(a##i, a); \
   b##i = _mm256_add_epi32(b##i, b); \
   c##i = _mm256_add_epi32(c##i, c); \
   d##i = _mm256_add_epi32(d##i, _mm256_add_epi32(d, _mm256_set_epi32(0, 0, 0, 2*(i), 0, 0, 0, 2*(i)))); \
   SHARKSSL_CCP_SAVE(a##i, b##i, 128*(i)); \
   SHARKSSL_CCP_SAVE(c##i, d##i, 128*(i)+32)


/* Independent pairs of blocks occupy the two halves of each YMM register. */
SHARKSSL_CCP_INLINE void sharkssl_ccp_pairs(const SharkSslChaChaCtx *ctx, const U8 *nonce, U32 counter,
                                            U8 *out, unsigned pairs)
{
   const __m256i rot16 = _mm256_broadcastsi128_si256(_mm_set_epi32(0x0D0C0F0E, 0x09080B0A, 0x05040706, 0x01000302));
   const __m256i rot8 = _mm256_broadcastsi128_si256(_mm_set_epi32(0x0E0D0C0F, 0x0A09080B, 0x06050407, 0x02010003));
   const __m256i a = _mm256_broadcastsi128_si256(_mm_loadu_si128((const __m128i*)&ctx->state[0]));
   const __m256i b = _mm256_broadcastsi128_si256(_mm_loadu_si128((const __m128i*)&ctx->state[4]));
   const __m256i c = _mm256_broadcastsi128_si256(_mm_loadu_si128((const __m128i*)&ctx->state[8]));
   __m128i iv;
   U32 first;
   __m256i d, a0, b0, c0, d0, a1, b1, c1, d1, a2, b2, c2, d2;
   unsigned i;

   memcpy(&first, nonce, 4);
   iv = _mm_unpacklo_epi32(_mm_cvtsi32_si128((int)counter), _mm_cvtsi32_si128((int)first));
   iv = _mm_unpacklo_epi64(iv, _mm_loadl_epi64((const __m128i*)(nonce + 4)));
   d = _mm256_add_epi32(_mm256_broadcastsi128_si256(iv), _mm256_set_epi32(0, 0, 0, 1, 0, 0, 0, 0));
   a0 = a1 = a2 = a;
   b0 = b1 = b2 = b;
   c0 = c1 = c2 = c;
   d0 = d;
   d1 = _mm256_add_epi32(d, _mm256_set_epi32(0, 0, 0, 2, 0, 0, 0, 2));
   d2 = _mm256_add_epi32(d, _mm256_set_epi32(0, 0, 0, 4, 0, 0, 0, 4));
   for (i = 0; i < 10; i++)
   {
      SHARKSSL_CCP_PAIR(0);
      if (pairs > 1)
      {
         SHARKSSL_CCP_PAIR(1);
      }
      if (pairs > 2)
      {
         SHARKSSL_CCP_PAIR(2);
      }
   }
   SHARKSSL_CCP_EMIT(0);
   if (pairs > 1)
   {
      SHARKSSL_CCP_EMIT(1);
   }
   if (pairs > 2)
   {
      SHARKSSL_CCP_EMIT(2);
   }
}

#undef SHARKSSL_CCP_EMIT
#undef SHARKSSL_CCP_SAVE
#undef SHARKSSL_CCP_PAIR
#undef SHARKSSL_CCP_QR
#undef SHARKSSL_CCP_INLINE


static SHARKSSL_CCP_TARGET void sharkssl_ccp_stream(const SharkSslChaChaCtx *ctx, const U8 *nonce, U32 ctr,
                                                    U8 *stream, U32 len)
{
   if (len <= 128)
   {
      sharkssl_ccp_pairs(ctx, nonce, ctr, stream, 1);
   }
   else if (len <= 256)
   {
      sharkssl_ccp_pairs(ctx, nonce, ctr, stream, 2);
   }
   else
   {
      sharkssl_ccp_pairs(ctx, nonce, ctr, stream, 3);
   }
}


static void sharkssl_ccp_xor(const U8 *src, U8 *dst, const U8 *stream, U32 len)
{
   while (len >= 16)
   {
      __m128i x = _mm_loadu_si128((const __m128i*)src);
      x = _mm_xor_si128(x, _mm_loadu_si128((const __m128i*)stream));
      _mm_storeu_si128((__m128i*)dst, x);
      src += 16;
      dst += 16;
      stream += 16;
      len -= 16;
   }
   /* Read only the remaining public byte count, even for an in-place tail. */
   #define SHARKSSL_CCP_TAIL(type) \
      if (len & sizeof(type)) \
      { \
         type x, y; \
         memcpy(&x, src, sizeof(x)); \
         memcpy(&y, stream, sizeof(y)); \
         x ^= y; \
         memcpy(dst, &x, sizeof(x)); \
         src += sizeof(x); \
         dst += sizeof(x); \
         stream += sizeof(x); \
      }
   SHARKSSL_CCP_TAIL(U64)
   SHARKSSL_CCP_TAIL(U32)
   SHARKSSL_CCP_TAIL(U16)
   SHARKSSL_CCP_TAIL(U8)
   #undef SHARKSSL_CCP_TAIL
}


/* Process the last partial group without reading past the end of the record. */
static void sharkssl_ccp_tail(const SharkSslChaChaCtx *ctx, const U8 *nonce, const U8 *input,
                              U8 *output, U32 offset, U32 len, U8 *stream)
{
   while (offset < len)
   {
      U32 count = len - offset;
      if (count > 384)
      {
         count = 384;
      }
      sharkssl_ccp_stream(ctx, nonce, 1 + (offset >> 6), stream, count);
      sharkssl_ccp_xor(input + offset, output + offset, stream, count);
      offset += count;
   }
}


static int sharkssl_ccp_mismatch(__m128i mac, const U8 tag[16])
{
   int status;
   mac = _mm_cmpeq_epi8(mac, _mm_loadu_si128((const __m128i*)tag));
   status = _mm_movemask_epi8(mac) != 0xFFFF;
   return status;
}


/* The low lane supplies the authenticator key, the high lane supplies one data block. */
static SHARKSSL_CCP_TARGET int sharkssl_ccp_short(const SharkSslChaChaCtx *ctx, const U8 nonce[12],
                                                  const U8 *aad, U32 aadlen, const U8 *input,
                                                  U8 *output, U32 len, U8 tag[16], int mode)
{
   U8 stream[128];
   __m128i mac;
   int status = 0;

   sharkssl_ccp_pairs(ctx, nonce, 0, stream, 1);
   /* Only a private staging buffer may receive plaintext ahead of verification. */
   if (mode != 0)
   {
      sharkssl_ccp_xor(input, output, stream + 64, len);
   }
   mac = sharkssl_ccp_tag_x64(stream, aad, aadlen, (mode == 1) ? output : input, len, NULL);
   if (mode == 1)
   {
      _mm_storeu_si128((__m128i*)tag, mac);
   }
   else
   {
      status = sharkssl_ccp_mismatch(mac, tag);
      if (status)
      {
         sharkssl_clear(output, len);
      }
      else if (mode == 0)
      {
         sharkssl_ccp_xor(input, output, stream + 64, len);
      }
   }
   sharkssl_clear(stream, sizeof(stream));
   return status;
}
#undef SHARKSSL_CCP_TARGET


/**
 * Generate counter zero with the first data blocks on short records.
 * On long records, overlap the integer MAC with eight parallel ChaCha blocks.
 * Encryption authenticates the preceding group. Decryption authenticates the
 * current group while writing only to private storage until the tag matches.
 */
int sharkssl_chacha20_poly1305(const SharkSslChaChaCtx *ctx, const U8 nonce[12], const U8 *aad, U32 aadlen,
                               const U8 *input, U8 *output, U32 len, U8 tag[16], int mode)
{
   int encrypt = (mode == 1);
   U8 stream[416];
   SharkSslCcpJob job;
   SharkSslCcpJob *batch = NULL;
   U8 *scratch = NULL;
   U32 full = len & ~511U;
   U32 count = full ? 0 : len;
   int avx2 = sharkssl_x86_avx2Available();
   int status = 0;
   __m128i mac;

   if (avx2)
   {
      if (len <= 64)
      {
         return sharkssl_ccp_short(ctx, nonce, aad, aadlen, input, output, len, tag, mode);
      }
      if (count > 320)
      {
         count = 320;
      }
      sharkssl_ccp_stream(ctx, nonce, 0, stream, count + 64);
   }
   if (full || !avx2)
   {
      memcpy(job.cipher.state, ctx->state, 48);
      SharkSslChaChaCtx_setIV(&job.cipher, nonce);
      if (!avx2)
      {
         memset(stream, 0, 32);
         SharkSslChaChaCtx_crypt(&job.cipher, stream, stream, 32);
      }
      else
      {
         job.cipher.state[12] = 1;
         job.groups = full >> 9;
         if (encrypt)
         {
            SharkSslChaChaCtx_crypt(&job.cipher, input, output, 512);
            if (--job.groups)
            {
               job.src = input + 512;
               job.dst = output + 512;
               batch = &job;
            }
         }
         else if (mode == SHARKSSL_CCP_DECRYPT_STAGED)
         {
            /* The provider already owns a disjoint, private output buffer. */
            job.src = input;
            job.dst = output;
            batch = &job;
         }
         #if (!defined(SHARKSSL_CRYPTO_USE_HEAP) || SHARKSSL_CRYPTO_USE_HEAP)
         else if (full <= 16384)
         {
            /* If allocation fails, authenticate first and decrypt in a separate pass. */
            scratch = (U8*)baMalloc(full);
            if (scratch)
            {
               job.src = input;
               job.dst = scratch;
               batch = &job;
            }
         }
         #endif
      }
   }

   if (!encrypt)
   {
      mac = sharkssl_ccp_tag_x64(stream, aad, aadlen, input, len, batch);
      status = sharkssl_ccp_mismatch(mac, tag);
   }
   if (status)
   {
      sharkssl_clear(output, len);
   }
   else
   {
      if (avx2)
      {
         if (!full)
         {
            sharkssl_ccp_xor(input, output, stream + 64, count);
         }
         else if (!encrypt)
         {
            if (scratch)
            {
               memcpy(output, scratch, full);
            }
            else if (!batch)
            {
               SharkSslChaChaCtx_crypt(&job.cipher, input, output, full);
            }
         }
         if (full + count < len)
         {
            sharkssl_ccp_tail(ctx, nonce, input, output, full + count, len, stream + 32);
         }
      }
      else if (len)
      {
         SharkSslChaChaCtx_crypt(&job.cipher, input, output, len);
      }
      if (encrypt)
      {
         mac = sharkssl_ccp_tag_x64(stream, aad, aadlen, output, len, batch);
         _mm_storeu_si128((__m128i*)tag, mac);
      }
   }
   if (full || !avx2)
   {
      SharkSslChaChaCtx_destructor(&job.cipher);
   }
   #if (!defined(SHARKSSL_CRYPTO_USE_HEAP) || SHARKSSL_CRYPTO_USE_HEAP)
   if (scratch)
   {
      sharkssl_clear(scratch, full);
      baFree(scratch);
   }
   #endif
   if ((len == full) || !avx2)
   {
      sharkssl_clear(stream, 128);
   }
   else
   {
      sharkssl_clear(stream, (U32)sizeof(stream));
   }
   return status;
}

#endif  /* SHARKSSL_CHACHA_POLY_X64_H */
