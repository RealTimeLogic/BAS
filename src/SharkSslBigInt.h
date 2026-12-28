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
 *   $Id: SharkSslBigInt.h 7270 2026-12-28 15:24:18Z gianluca $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2010 - 2026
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
#ifndef _SharkSslBigInt_h
#define _SharkSslBigInt_h

#include "SharkSSL.h"

/**
 * The following are #defined in SharkSSL_cfg.h
 */
#ifndef SHARKSSL_BIGINT_EXP_SLIDING_WINDOW_K
#error UNDEFINED SHARKSSL_BIGINT_EXP_SLIDING_WINDOW_K
#endif
#if ((SHARKSSL_BIGINT_EXP_SLIDING_WINDOW_K < 1) || (SHARKSSL_BIGINT_EXP_SLIDING_WINDOW_K > 5))
#error SHARKSSL_BIGINT_EXP_SLIDING_WINDOW_K must be in the range 1..5
#endif

#ifndef SHARKSSL_BIGINT_MULT_LOOP_UNROLL
#error UNDEFINED SHARKSSL_BIGINT_MULT_LOOP_UNROLL
#endif

#define SHARKSSL_ECC_USE_NIST            (SHARKSSL_ECC_USE_SECP256R1 || SHARKSSL_ECC_USE_SECP384R1 || SHARKSSL_ECC_USE_SECP521R1)
#define SHARKSSL_ECC_USE_BRAINPOOL       (SHARKSSL_ECC_USE_BRAINPOOLP256R1 || SHARKSSL_ECC_USE_BRAINPOOLP384R1 || SHARKSSL_ECC_USE_BRAINPOOLP512R1)
#define SHARKSSL_ECC_USE_EDWARDS         (SHARKSSL_ECC_USE_CURVE25519 || SHARKSSL_ECC_USE_CURVE448)
/**
 * The generic BigInt Montgomery ladder is reachable only when Curve448 is
 * enabled or when the dedicated Curve25519 implementation is disabled.
 */
#define SHARKSSL_ECC_USE_EDWARDS_LADDER  (SHARKSSL_ECC_USE_CURVE448 || (SHARKSSL_ECC_USE_CURVE25519 && !SHARKSSL_X25519_DEDICATED))


/**
 * do not modify the code below
 */

/**
 * BigInt word size in bits. This is not a configuration option: the 8- and
 * 16-bit implementations have been removed. A definition left in a user
 * configuration must be 32.
 */
#ifndef SHARKSSL_BIGINT_WORDSIZE
#define SHARKSSL_BIGINT_WORDSIZE                         32
#elif (SHARKSSL_BIGINT_WORDSIZE != 32)
#error SHARKSSL_BIGINT_WORDSIZE must be 32 (8- and 16-bit BigInt words are no longer supported)
#endif
typedef U32 SharkSslBigIntWord;
typedef S32 SharkSslBigIntWordS;
typedef U64 SharkSslBigIntDoubleWord;
typedef S64 SharkSslBigIntDoubleWordS;

/**
 * SHARKSSL_VALUE_BARRIER(v): v, a mask computed from secret data, crosses a
 * point the optimizer cannot see through, so the code that follows keeps it
 * as a value. Without it Clang 18 -O3 turns some masked selections into
 * branches or jump tables on the secret (measured on ARMv7-A Thumb-2).
 * An empty assembler statement with v in a register: no instruction; other
 * compilers: a store to and a load from a volatile copy.
 */
#if (defined(__GNUC__) || defined(__clang__))
#define SHARKSSL_VALUE_BARRIER(v) __asm__ ("" : "+r"(v))
#elif defined(__ICCARM__)
#define SHARKSSL_VALUE_BARRIER(v) __asm("" : "+r"(v))
#else
#define SHARKSSL_VALUE_BARRIER(v) do { volatile SharkSslBigIntWord vb_ = (v); (v) = vb_; } while (0)
#endif


/**
 * Carries and borrows of single words, for code whose data is secret:
 *  SHARKSSL_BIGINT_ADDC(r, c, x, y):    r = x + y + c, c = the carry out (0 or 1)
 *  SHARKSSL_BIGINT_SUBB(r, b, x, y):    r = x - y - b, b = the borrow out (0 or 1)
 *  SHARKSSL_BIGINT_MULADDC(r, c, x, y): r = the low word of x * y + r + c,
 *                                       c = its high word (c any word)
 * x and y are evaluated once. SHARKSSL_BIGINT_CARRY selects how:
 *  0: a double-word sum, as the code always did (the default);
 *  1: logic operations on single words;
 *  2: comparisons of single words.
 * Xtensa GCC computes the carry of a double-word sum with a conditional
 * branch (bgeu, bltu): on cores without SALTU (ESP32) at every optimization
 * level, on the ESP32-S2 and S3 at -Os and -Og (measured on the ESP32-S3 at
 * -Os: the time of fastmod and of a P-256 ECDH depends on the data). It
 * compiles the comparisons of 2 to SALTU where the core has it, at every
 * level (GCC 15.2), and to branches where it does not. So the default is
 * 2 on Xtensa LX7 (ESP32-S2, S3), from which GCC uses SALTU, and 1 on
 * older Xtensa cores (ESP32). With 1 and 2 the signed sums of fastmod
 * (SharkSslECC.c) use 32-bit ints, and that code assumes that >> of a
 * negative signed int is arithmetic, as GCC and Clang document it.
 */
#ifndef SHARKSSL_BIGINT_CARRY
#if (defined(__XTENSA__) || defined(__xtensa__))
#if (defined(__XTENSA_MARCH_EARLIEST) && (__XTENSA_MARCH_EARLIEST >= 270000))
#define SHARKSSL_BIGINT_CARRY 2
#else
#define SHARKSSL_BIGINT_CARRY 1
#endif
#else
#define SHARKSSL_BIGINT_CARRY 0
#endif
#elif ((SHARKSSL_BIGINT_CARRY < 0) || (SHARKSSL_BIGINT_CARRY > 2))
#error SHARKSSL_BIGINT_CARRY must be 0, 1 or 2
#endif

#if (SHARKSSL_BIGINT_CARRY == 1)
#define SHARKSSL_BIGINT_ADDC(r, c, x, y) do {                                    \
   SharkSslBigIntWord x_cl = (x), y_cl = (y);                                    \
   SharkSslBigIntWord s_cl = (SharkSslBigIntWord)(x_cl + y_cl + (c));            \
   (c) = ((x_cl & y_cl) | ((x_cl | y_cl) & (SharkSslBigIntWord)~s_cl)) >> 31;    \
   (r) = s_cl;                                                                   \
} while (0)
#define SHARKSSL_BIGINT_SUBB(r, b, x, y) do {                                    \
   SharkSslBigIntWord x_cl = (x), y_cl = (y);                                    \
   SharkSslBigIntWord s_cl = (SharkSslBigIntWord)(x_cl - y_cl - (b));            \
   (b) = (((SharkSslBigIntWord)~x_cl & y_cl) |                                   \
          ((SharkSslBigIntWord)~(x_cl ^ y_cl) & s_cl)) >> 31;                    \
   (r) = s_cl;                                                                   \
} while (0)
#define SHARKSSL_BIGINT_MULADDC(r, c, x, y) do {                                 \
   SharkSslBigIntDoubleWord p_cl = sharkssl_mul32x32CT((x), (y));                \
   SharkSslBigIntWord l_cl = (SharkSslBigIntWord)p_cl;                           \
   SharkSslBigIntWord h_cl = (SharkSslBigIntWord)(p_cl >> 32);                   \
   SharkSslBigIntWord a_cl = (r), c_cl = 0;                                      \
   SHARKSSL_BIGINT_ADDC(l_cl, c_cl, l_cl, a_cl);                                 \
   h_cl += c_cl;                                                                 \
   c_cl = 0;                                                                     \
   SHARKSSL_BIGINT_ADDC(l_cl, c_cl, l_cl, (c));                                  \
   (c) = h_cl + c_cl;                                                            \
   (r) = l_cl;                                                                   \
} while (0)

#elif (SHARKSSL_BIGINT_CARRY == 2)
#define SHARKSSL_BIGINT_ADDC(r, c, x, y) do {                                    \
   SharkSslBigIntWord x_cl = (x), t_cl = (SharkSslBigIntWord)(x_cl + (y));       \
   SharkSslBigIntWord s_cl = (SharkSslBigIntWord)(t_cl + (c));                   \
   (c) = (SharkSslBigIntWord)((t_cl < x_cl) | (s_cl < t_cl));                    \
   (r) = s_cl;                                                                   \
} while (0)
#define SHARKSSL_BIGINT_SUBB(r, b, x, y) do {                                    \
   SharkSslBigIntWord x_cl = (x), y_cl = (y), b_cl = (b);                        \
   SharkSslBigIntWord t_cl = (SharkSslBigIntWord)(x_cl - y_cl);                  \
   (b) = (SharkSslBigIntWord)((x_cl < y_cl) | (t_cl < b_cl));                    \
   (r) = (SharkSslBigIntWord)(t_cl - b_cl);                                      \
} while (0)
#define SHARKSSL_BIGINT_MULADDC(r, c, x, y) do {                                 \
   SharkSslBigIntDoubleWord p_cl = sharkssl_mul32x32CT((x), (y));                \
   SharkSslBigIntWord l_cl = (SharkSslBigIntWord)p_cl;                           \
   SharkSslBigIntWord h_cl = (SharkSslBigIntWord)(p_cl >> 32);                   \
   SharkSslBigIntWord s_cl = (SharkSslBigIntWord)(l_cl + (r));                   \
   h_cl += (SharkSslBigIntWord)(s_cl < l_cl);                                    \
   l_cl = (SharkSslBigIntWord)(s_cl + (c));                                      \
   h_cl += (SharkSslBigIntWord)(l_cl < s_cl);                                    \
   (c) = h_cl;                                                                   \
   (r) = l_cl;                                                                   \
} while (0)

#else
#define SHARKSSL_BIGINT_ADDC(r, c, x, y) do {                                    \
   SharkSslBigIntDoubleWord s_cl = (SharkSslBigIntDoubleWord)(x) + (y) + (c);    \
   (r) = (SharkSslBigIntWord)s_cl;                                               \
   (c) = (SharkSslBigIntWord)(s_cl >> SHARKSSL_BIGINT_WORDSIZE);                 \
} while (0)
#define SHARKSSL_BIGINT_SUBB(r, b, x, y) do {                                    \
   SharkSslBigIntDoubleWord s_cl = (SharkSslBigIntDoubleWord)(x) - (y) - (b);    \
   (r) = (SharkSslBigIntWord)s_cl;                                               \
   (b) = (SharkSslBigIntWord)((s_cl >> SHARKSSL_BIGINT_WORDSIZE) & 1);           \
} while (0)
#define SHARKSSL_BIGINT_MULADDC(r, c, x, y) do {                                 \
   SharkSslBigIntDoubleWord s_cl = sharkssl_mul32x32CT((x), (y)) + (r) + (c);    \
   (r) = (SharkSslBigIntWord)s_cl;                                               \
   (c) = (SharkSslBigIntWord)(s_cl >> SHARKSSL_BIGINT_WORDSIZE);                 \
} while (0)
#endif


/**
 * ---------------------------------------------------------------------------------
 * http://std.dkuug.dk/JTC1/SC22/WG14/www/docs/n843.htm
 * 6.5.7 Bitwise shift operators
 * [#5] The result of E1 >> E2 is E1 right-shifted E2 bit positions.
 * If E1 has a signed  type and a negative  value, the resulting value is 
 * implementation-defined.
 * 
 * This macro shifts right a SharkSslBigIntDoubleWordS by SHARKSSL_BIGINT_WORDSIZE 
 * bits preserving the sign
 */
#if _MSC_VER == 1200  /* Visual Studio 6.0 */
#define signed_rshift(a) (a >>= SHARKSSL_BIGINT_WORDSIZE);  
#elif (((SharkSslBigIntDoubleWordS)-1LL >> SHARKSSL_BIGINT_WORDSIZE) & (1LL << SHARKSSL_BIGINT_WORDSIZE))  /* sign is preserved */
#define signed_rshift(a) (a >>= SHARKSSL_BIGINT_WORDSIZE);  
#else
#define signed_rshift(a) do {                                                                            \
   if (a < 0)                                                                                            \
   {                                                                                                     \
      a = ((SharkSslBigIntDoubleWord)-1LL ^ (SharkSslBigIntWord)-1L) | (a >> SHARKSSL_BIGINT_WORDSIZE);  \
   }                                                                                                     \
   else                                                                                                  \
   {                                                                                                     \
      a >>= SHARKSSL_BIGINT_WORDSIZE;                                                                    \
   }                                                                                                     \
} while (0)
#endif


/**
 * ---------------------------------------------------------------------------------
 * The Big Integer object
 *  -mem points to the allocated memory
 *  -beg points to the beginning of the number
 *  -len is the len in SharkSslBigIntWords
 *
 * A number is stored in 'len' SharkSslBigIntWords (see typedef's above)
 * starting from the memory location pointed by 'beg', most significant word first;
 * each word follows the machine endianness.
 * --------------------------------------------
 * SharkSslBigInt numbers are only non-negative
 * --------------------------------------------
 */
typedef struct SharkSslBigInt
{
   SharkSslBigIntWord *mem, *beg;
   U16  len;
} SharkSslBigInt;

/**
 * SHARKSSL__M  is the number of bytes for each SharkSslBigIntWord.
 * Used for internal operations.
 */
#define SHARKSSL__M (SHARKSSL_BIGINT_WORDSIZE / 8)


#define SHARKSSL_ECDSA_ORDER_CT (SHARKSSL_ENABLE_ECDSA && (!SHARKSSL_ECDSA_ONLY_VERIFY) && \
        (SHARKSSL_ECC_USE_SECP256R1 || SHARKSSL_ECC_USE_SECP384R1 || SHARKSSL_ECC_USE_SECP521R1 || SHARKSSL_ECC_USE_BRAINPOOL))

#ifdef __cplusplus
extern "C" {
#endif

/* the order reduction of NIST and Brainpool scalars uses Montgomery products */
#define SHARKSSL_ORDER_REDUCE_MONT ((SHARKSSL_USE_ECC || (SHARKSSL_ENABLE_ECDSA && (!SHARKSSL_ECDSA_ONLY_VERIFY))) && \
                                    (SHARKSSL_ECC_USE_NIST || SHARKSSL_ECC_USE_BRAINPOOL))

/* see SharkSslBigInt.c */
#if (SHARKSSL_ENABLE_RSA || SHARKSSL_ECDSA_ORDER_CT || SHARKSSL_ORDER_REDUCE_MONT || (SHARKSSL_USE_ECC && (SHARKSSL_ECC_USE_BRAINPOOL || SHARKSSL_ECC_USE_EDWARDS)))
SharkSslBigIntWord SharkSslBigInt_calcmu(const SharkSslBigInt *mod);

#if SHARKSSL_OPTIMIZED_BIGINT_ASM
extern
#endif
void SharkSslBigInt_monpro(const SharkSslBigInt *o1, const SharkSslBigInt *o2,
                           SharkSslBigInt *result,   const SharkSslBigInt *mod,
                           SharkSslBigIntWord mu);
#endif

#define SharkSslBigInt_constructor(o,bits,d) \
        SharkSslBigInt_constructor_w(o, (U16)((bits)/SHARKSSL_BIGINT_WORDSIZE),(void*)(d))

#define SharkSslBigInt_getDataPtr(o)     ((o)->beg)

#define SharkSslBigInt_getLengthWords(o) ((o)->len)

#define SharkSslBigInt_getLength(o)      (SharkSslBigInt_getLengthWords(o) * SHARKSSL__M)

#define SharkSslBigInt_even(o)           (!((o)->beg[(o)->len - 1] & 0x1))
        
void    SharkSslBigInt_zero(const SharkSslBigInt *o);

void    SharkSslBigInt_ltrim(SharkSslBigInt *o);

void    SharkSslBigInt_constructor_w(SharkSslBigInt *o, U16 words, void *data);

void    SharkSslBigInt_copy(const SharkSslBigInt *src, SharkSslBigInt *dest);

SharkSslBigIntWord SharkSslBigInt_add(SharkSslBigInt *o1, const SharkSslBigInt *o2);

SharkSslBigIntWord SharkSslBigInt_sub(SharkSslBigInt *o1, const SharkSslBigInt *o2);

void    SharkSslBigInt_addmod(SharkSslBigInt *o1, const SharkSslBigInt *o2,
                              const SharkSslBigInt *mod);

void    SharkSslBigInt_submod(SharkSslBigInt *o1, const SharkSslBigInt *o2,
                              const SharkSslBigInt *mod);

U8      SharkSslBigInt_ge(const SharkSslBigInt *o1, const SharkSslBigInt *o2);

void    SharkSslBigInt_mult(const SharkSslBigInt *o1, const SharkSslBigInt *o2, 
                            SharkSslBigInt *result);

void    SharkSslBigInt_modulo_(SharkSslBigInt *dividend, const SharkSslBigInt *mod, 
                               SharkSslBigIntWord *tmpBuf);

int     SharkSslBigInt_modulo(SharkSslBigInt *dividend, const SharkSslBigInt *mod);
#if (SHARKSSL_ENABLE_RSA || SHARKSSL_ENABLE_ECCKEY_CREATE || SHARKSSL_HAS_MLDSA_EDDSA_SIGN)
/**
 * Each scratch array has mod->len + 1 words. Inputs are nonnegative, independent,
 * and padded to their fixed widths. The modulus may be even.
 */
void    SharkSslBigInt_moduloRSACT(SharkSslBigInt *o, const SharkSslBigInt *mod,
                                   SharkSslBigIntWord *remainder, SharkSslBigIntWord *difference);
#endif

#if ((SHARKSSL_USE_ECC || (SHARKSSL_ENABLE_ECDSA && (!SHARKSSL_ECDSA_ONLY_VERIFY))) && (SHARKSSL_ECC_USE_NIST || SHARKSSL_ECC_USE_BRAINPOOL))
#if SHARKSSL_ECC_USE_SECP521R1
#define SHARKSSL_ORDER_FIXED_WORDS ((521 + SHARKSSL_BIGINT_WORDSIZE - 1) / SHARKSSL_BIGINT_WORDSIZE)
#elif SHARKSSL_ECC_USE_BRAINPOOLP512R1
#define SHARKSSL_ORDER_FIXED_WORDS (512 / SHARKSSL_BIGINT_WORDSIZE)
#elif (SHARKSSL_ECC_USE_SECP384R1 || SHARKSSL_ECC_USE_BRAINPOOLP384R1)
#define SHARKSSL_ORDER_FIXED_WORDS (384 / SHARKSSL_BIGINT_WORDSIZE)
#else
#define SHARKSSL_ORDER_FIXED_WORDS (256 / SHARKSSL_BIGINT_WORDSIZE)
#endif
void    SharkSslBigInt_reduceOrderFixed(SharkSslBigInt *o, const SharkSslBigInt *operand, const SharkSslBigInt *order);
#endif

#if SHARKSSL_ECDSA_ORDER_CT
int     SharkSslBigInt_invmodOrderFixed(SharkSslBigInt *o, const SharkSslBigInt *order);
void    SharkSslBigInt_moduloOrderFixed(SharkSslBigInt *o, const SharkSslBigInt *order);
void    SharkSslBigInt_addmodOrderFixed(SharkSslBigInt *o, const SharkSslBigInt *addend, const SharkSslBigInt *order);
#endif

int     SharkSslBigInt_expmod(const SharkSslBigInt *base, SharkSslBigInt *exp,
                              const SharkSslBigInt *mod,  SharkSslBigInt *res,
                              U8 window);

int     SharkSslBigInt_expmodPublicCT(const SharkSslBigInt *base, const SharkSslBigInt *exp,
                                      const SharkSslBigInt *mod, SharkSslBigInt *res);

/**
 * The x64 full backend keeps C structure adapters for its raw product
 * kernels. Other full backends supply these functions directly in ASM.
 */
#if (SHARKSSL_OPTIMIZED_BIGINT_ASM && ((defined(_MSC_VER) && defined(_M_X64) && (!defined(_M_ARM64EC))) || ((defined(__GNUC__) || defined(__clang__)) && defined(__x86_64__) && defined(__ELF__) && defined(__LP64__) && (!defined(__ILP32__)))))
#define SHARKSSL_BIGINT_X64_WRAPPERS 1
#else
#define SHARKSSL_BIGINT_X64_WRAPPERS 0
#endif

#if SHARKSSL_BIGINT_X64_WRAPPERS && SHARKSSL_ENABLE_RSA
#define SHARKSSL_BIGINT_RSA_VERIFY_MAX_BITS 4096
/**
 * For PSA signature verification only. The caller validates the public
 * exponent (odd and at least three) and the normalized odd modulus.
 * The output holds n words in wire order and must not alias signature.
 */
void SharkSslBigInt_verifyX64(U32 *base, U32 *modulus, const U8 *signature,
                              U32 exponent, U16 n);
#endif

/* RSA private key and DHE operations without data-dependent branches or addresses */
#define SHARKSSL_RSA_PRIVATE_CT (SHARKSSL_ENABLE_RSA &&                                       \
        (SHARKSSL_ENABLE_DHE_RSA || SHARKSSL_SSL_SERVER_CODE || SHARKSSL_ENABLE_RSA_API ||    \
         (SHARKSSL_SSL_CLIENT_CODE && SHARKSSL_ENABLE_CLIENT_AUTH) ||                         \
         (SHARKSSL_HAS_MLDSA_RSA_CERT && SHARKSSL_ENABLE_MLDSA_SIGN)))

#if (SHARKSSL_HAS_MLDSA_EDDSA_SIGN || SHARKSSL_RSA_PRIVATE_CT || SHARKSSL_ENABLE_ECDHE_RSA || SHARKSSL_ENABLE_ECDHE_ECDSA || (SHARKSSL_USE_ECC && SHARKSSL_ECC_USE_CURVE25519 && SHARKSSL_ENABLE_X25519_API))
void    SharkSslBigInt_submodCT(SharkSslBigInt *o1, const SharkSslBigInt *o2, const SharkSslBigInt *mod);
#endif

#if (SHARKSSL_RSA_PRIVATE_CT || SHARKSSL_ECDSA_ORDER_CT)
int     SharkSslBigInt_invmodOddCT(SharkSslBigInt *o, const SharkSslBigInt *mod);
#endif

#if (SHARKSSL_ENABLE_RSA || SHARKSSL_ECDSA_ORDER_CT || SHARKSSL_HAS_MLDSA_EDDSA_SIGN)
void    SharkSslBigInt_addmodCT(SharkSslBigInt *o1, const SharkSslBigInt *o2, const SharkSslBigInt *mod);
#endif

#if (SHARKSSL_ENABLE_RSA || SHARKSSL_ECDSA_ORDER_CT)
int     SharkSslBigInt_montR2CT(const SharkSslBigInt *mod, SharkSslBigInt *r2);

int     SharkSslBigInt_expmodCT(const SharkSslBigInt *base, const SharkSslBigInt *exp,
                                const SharkSslBigInt *mod,  const SharkSslBigInt *r2,
                                SharkSslBigInt *res);
#endif

void    SharkSslBigInt_invmod_buf(SharkSslBigInt *u, const SharkSslBigInt *mod,
                                  SharkSslBigIntWord *tmpBuf);

void    SharkSslBigInt_shiftr(SharkSslBigInt *o);

#if (SHARKSSL_ENABLE_RSA || SHARKSSL_ENABLE_ECDSA)
int     SharkSslBigInt_invmod(SharkSslBigInt *o, const SharkSslBigInt *mod);
#endif

#if SHARKSSL_ENABLE_ECDSA
U8      SharkSslBigInt_isZero(SharkSslBigInt *o);
#endif

#if SHARKSSL_ECC_USE_EDWARDS_LADDER
void    SharkSslBigInt_copyfull(const SharkSslBigInt *src, SharkSslBigInt *dest);
void    SharkSslBigInt_swapConditional(SharkSslBigInt *o1, SharkSslBigInt *o2, U32 swapFlag);
#endif

#if (SHARKSSL_ECC_USE_CURVE25519 && SHARKSSL_X25519_DEDICATED)
int     SharkSslBigInt_X25519_mult(SharkSslBigInt *result, const SharkSslBigInt *k, const SharkSslBigInt *u);
#endif


#if (SHARKSSL_ENABLE_RSA && SHARKSSL_ENABLE_RSAKEY_CREATE)
int     SharkSslBigInt_invmod65537CT(SharkSslBigInt *o, const SharkSslBigInt *mod);
int     SharkSslBigInt_genPrime(SharkSslBigInt *o);
int     SharkSslBigInt_GCD(const SharkSslBigInt *o1, const SharkSslBigInt *o2,
                           SharkSslBigInt *result);
#endif

#ifdef __cplusplus
}
#endif


#endif /* _SharkSslBigInt_h */
