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
 *   $Id: SharkSSL_opts.h 7195 2026-12-15 01:44:42Z wini $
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

/**
 *
 * Define only the options you want to change in SharkSSL_opts.h.
 * SharkSSL_cfg.h supplies defaults for the rest.
 *
 */

/**
 * Leave SHARKSSL_TINY undefined for a normal build. The #ifdef below
 * activates this preset even if you define SHARKSSL_TINY as 0. We advise
 * against this preset for production TLS because it disables ECC point
 * verification and removes algorithms and features that some TLS
 * configurations require. See \ref minimalbuild for ways to reduce the
 * build size while retaining security protections.
 */

#ifdef SHARKSSL_TINY                                  /* DEFAULT value in SharkSsl_cfg.h */  

#define SHARKSSL_USE_AES_256 0                        /* 1 */
#define SHARKSSL_ENABLE_AES_GCM 0                     /* 1 */
#define SHARKSSL_USE_SHA_384 0                        /* 1 */
#define SHARKSSL_USE_SHA_512 0                        /* 0 */ 
#define SHARKSSL_SSL_SERVER_CODE 0                    /* 1 */
#define SHARKSSL_ENABLE_CLIENT_AUTH 0                 /* 1 */ 
#define SHARKSSL_ENABLE_SNI 1                         /* 1 */
#define SHARKSSL_ENABLE_RSA 0                         /* 1 */
#define SHARKSSL_ENABLE_SESSION_CACHE 0               /* 1 */  
#define SHARKSSL_ENABLE_SECURE_RENEGOTIATION 0        /* 1 */
#define SHARKSSL_ENABLE_DHE_RSA 0                     /* 1 */
#define SHARKSSL_ENABLE_SELECT_CIPHERSUITE 0          /* 1 */
#define SHARKSSL_ENABLE_ALPN_EXTENSION 1              /* 1 */
#define SHARKSSL_ENABLE_RSA_API 0                     /* 0 */
#define SHARKSSL_ENABLE_RSA_PKCS1 0                   /* 1 */
#define SHARKSSL_ENABLE_ECDSA_API 0                   /* 1 */
#define SHARKSSL_ENABLE_PEM_API 0                     /* 1 */
#define SHARKSSL_ENABLE_INFO_API 0                    /* 1 */
#define SHARKSSL_ENABLE_CERT_CHAIN 0                  /* 1 */
#define SHARKSSL_ENABLE_CA_LIST 1                     /* 1 */
#define SHARKSSL_ENABLE_CERTSTORE_API 0               /* 0 */
#define SHARKSSL_SHA256_SMALL_FOOTPRINT 1             /* 0 */
#define SHARKSSL_BIGINT_EXP_SLIDING_WINDOW_K 1        /* 4 */
#define SHARKSSL_ENABLE_AES_CTR_MODE 0                /* 1 */ 
#define SHARKSSL_AES_CIPHER_LOOP_UNROLL 0             /* 1 */
#define SHARKSSL_UNALIGNED_ACCESS 1                   /* nd */
#define SHARKSSL_USE_ECC 1                            /* 1 */ 
#define SHARKSSL_ENABLE_ECDSA 1                       /* 1 */
#define SHARKSSL_ECC_VERIFY_POINT 0                   /* 1 */
#define SHARKSSL_ECC_FIXED_BASE_COMB 0                /* 1 */
#define SHARKSSL_ECC_MULT_FIXED_WINDOW 0              /* 4 */
#define SHARKSSL_ECC_USE_SECP521R1 0                  /* 1 */
#define SHARKSSL_ECC_USE_BRAINPOOLP512R1 0            /* 1 */
#define SHARKSSL_ENABLE_ECDHE_RSA 0                   /* 1 */


#ifndef BASIC_TRUST_CHECK
#define BASIC_TRUST_CHECK
#endif

#endif
