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
 *   $Id: SharkSslECC.h 7218 2026-12-18 09:01:21Z gianluca $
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
#ifndef _SharkSslECC_h
#define _SharkSslECC_h

#include "SharkSslBigInt.h"
#include <SharkSslASN1.h>

#define SHARKSSL_SECP256R1_POINTLEN           32
#define SHARKSSL_SECP384R1_POINTLEN           48
#define SHARKSSL_SECP521R1_POINTLEN           66
#define SHARKSSL_BRAINPOOLP256R1_POINTLEN     32
#define SHARKSSL_BRAINPOOLP384R1_POINTLEN     48
#define SHARKSSL_BRAINPOOLP512R1_POINTLEN     64
#define SHARKSSL_CURVE25519_POINTLEN          32
#define SHARKSSL_CURVE448_POINTLEN            56

/* RFC 8032 EdDSA key and signature sizes; Ed448 differs from X448 */
#define SHARKSSL_ED25519_PUBLIC_KEY_LEN       32
#define SHARKSSL_ED448_PUBLIC_KEY_LEN         57

#define SHARKSSL_ED25519_SIGNATURE_LEN        64
#define SHARKSSL_ED448_SIGNATURE_LEN          114

#define SHARKSSL_ED25519_BITS                 255
#define SHARKSSL_ED448_BITS                   448
#define SHARKSSL_SECP521R1_BITS               521


#if SHARKSSL_USE_ECC
#define SHARKSSL_ECC_VERIFY_POINT_REQUIRED (SHARKSSL_ECC_VERIFY_POINT || SHARKSSL_TLS_1_3)

typedef struct  /* a point on EC */
{
   SharkSslBigInt x, y;
} SharkSslECPoint;


typedef struct SharkSslECCurve     /*  Elliptic Curve parameters */     
{
   #if SHARKSSL_ECC_USE_EDWARDS  /* virtual functions */
   int (*setPoint)(struct SharkSslECCurve*, SharkSslECPoint*);  
   int (*multiply)(struct SharkSslECCurve *, SharkSslBigInt *, SharkSslECPoint *);
   #endif
   SharkSslBigInt  prime;                /* prime */
   SharkSslBigInt  order;                /* order */
   SharkSslECPoint G;               /* base point */
   #if (SHARKSSL_ECC_USE_BRAINPOOL || SHARKSSL_ECC_USE_EDWARDS)
   SharkSslBigInt  a;              /* parameter a */
   #endif
   #if SHARKSSL_ECC_VERIFY_POINT_REQUIRED
   SharkSslBigInt  b;              /* parameter b */
   #endif
   U16 bits;     /* the size of the prime in bits */
} SharkSslECCurve;

#define SharkSslECCurve_bits_Montgomery_flag  0x8000


#define SHARKSSL_EC_SETPOINT_ALLOCATION_ERROR 3
/* Returned by SharkSslECCurve_multiply2 when its scratch allocation fails.   */
#define SHARKSSL_EC_MULTIPLY2_ALLOCATION_ERROR 2
/* The single-scalar multiplier returns 0, infinity 1, or allocation error 2. */
#define SHARKSSL_EC_MULTIPLY_ALLOCATION_ERROR  2

#ifdef __cplusplus
extern "C" {
#endif

/**
 * type parameter has to be one of SHARKSSL_EC_CURVE_ID_
 */
void    SharkSslECCurve_constructor(SharkSslECCurve *o, U16 type);

#if SHARKSSL_HAS_MLDSA_EDDSA_CERT
int SharkSslEdDSA_verify(const U8 *key, U16 keyLen, const U8 *signature, U16 signatureLen, const U8 *message, U32 messageLen);
#if SHARKSSL_ENABLE_MLDSA_SIGN
#if SHARKSSL_HAS_MLDSA_EDDSA_KEYGEN
int SharkSslEdDSA_publicKey(U8 *key, const U8 *seed, U16 keyLen);
#endif
int SharkSslEdDSA_sign(const U8 *seed, const U8 *key, U16 keyLen, U8 *signature, const U8 *message, U32 messageLen);
#endif
#endif

int     SharkSslECCurve_setPoint_NB(SharkSslECCurve *o, SharkSslECPoint *p);
#if SHARKSSL_ECC_USE_EDWARDS
int     SharkSslECCurve_setPoint_ED(SharkSslECCurve *o, SharkSslECPoint *p);
#define SharkSslECCurve_setPoint(o, p) (o)->setPoint(o, p)  /* virtualized function */
#else
#define SharkSslECCurve_setPoint(o, p) SharkSslECCurve_setPoint_NB(o, p)
#endif

int     SharkSslECCurve_multiply_NB(SharkSslECCurve *o, SharkSslBigInt *k, 
                                   SharkSslECPoint *result);
#if SHARKSSL_ECC_USE_EDWARDS
int     SharkSslECCurve_multiply_ED(SharkSslECCurve *o, SharkSslBigInt *k, 
                                   SharkSslECPoint *result);
#define SharkSslECCurve_multiply(o,k,r) (o)->multiply(o, k, r)  /* virtualized function */
#else
#define SharkSslECCurve_multiply(o,k,r) SharkSslECCurve_multiply_NB(o,k,r)
#endif

#if (SHARKSSL_ENABLE_ECDSA && SHARKSSL_ECC_USE_SECP256R1)
int SharkSslECCurve_addP256(SharkSslECCurve *curve, SharkSslECPoint *addend, SharkSslECPoint *result);
#endif

#define SHARKSSL_ECC_VERIFY_JOINT (SHARKSSL_ENABLE_ECDSA && SHARKSSL_ECC_VERIFY_POINT_REQUIRED && (SHARKSSL_BIGINT_WORDSIZE == 32) && \
                                   SHARKSSL_ECC_FIXED_BASE_COMB && (SHARKSSL_ECC_MULT_FIXED_WINDOW > 0) && (!SHARKSSL_ECC_SMALL_FOOTPRINT))
#define SHARKSSL_ECC_VERIFY_P256 (SHARKSSL_ECC_VERIFY_JOINT && SHARKSSL_ECC_P256_FAST_VERIFY && SHARKSSL_ECC_USE_SECP256R1)
#define SHARKSSL_ECC_VERIFY_P384 (SHARKSSL_ECC_VERIFY_JOINT && SHARKSSL_ECC_P384_FAST_VERIFY && SHARKSSL_ECC_USE_SECP384R1)
#define SHARKSSL_ECC_VERIFY_NIST (SHARKSSL_ECC_VERIFY_P256 || SHARKSSL_ECC_VERIFY_P384)
#if SHARKSSL_ECC_VERIFY_NIST
void SharkSslECC_verifyInverse(SharkSslBigInt *w, const SharkSslBigInt *mod);
int SharkSslECCurve_verifyNIST(SharkSslECCurve *base, const SharkSslBigInt *u, SharkSslECCurve *key,
                               const SharkSslBigInt *v, const SharkSslBigInt *r);
#endif

#if SHARKSSL_ENABLE_ECDSA
int     SharkSslECCurve_multiply2(SharkSslECCurve *S, SharkSslBigInt *d, 
                                  SharkSslECCurve *T, SharkSslBigInt *e, 
                                  SharkSslECPoint *result);
#endif

#define SharkSslECPoint_constructor_w(o,w,a,b) \
        SharkSslBigInt_constructor_w(&((o)->x),(w),(a)); SharkSslBigInt_constructor_w(&((o)->y),(w),(b))

#define SharkSslECPoint_constructor(o,t,a,b) \
        SharkSslBigInt_constructor(&((o)->x),(t),(a)); SharkSslBigInt_constructor(&((o)->y),(t),(b))

#define SharkSslECPoint_copy(s,d) \
        SharkSslBigInt_copy(&((s)->x), &((d)->x)); SharkSslBigInt_copy(&((s)->y), &((d)->y))

#ifdef __cplusplus
}
#endif

#endif  /* SHARKSSL_USE_ECC */
#endif /* _SharkSslECC_h */
