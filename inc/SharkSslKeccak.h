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
 *   $Id: SharkSslKeccak.h 7039 2026-11-30 20:47:43Z wini $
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

#ifndef SHARKSSL_KECCAK_H
#define SHARKSSL_KECCAK_H

#include <stddef.h>
#include <stdint.h>
#include "TargConfig.h"
#include "SharkSSL_cfg.h"

/** \file SharkSslKeccak.h
 * \brief Byte-oriented SHA-3 and SHAKE sponge interface.
 * \ingroup SharkSslKeccakApi
 * Available when SHARKSSL_USE_SHAKE, SHARKSSL_USE_MLKEM, or SHARKSSL_USE_MLDSA
 * is enabled. Call init, absorb zero or more times, finalize once, squeeze,
 * then clear. Buffers must not overlap the context. Calls are synchronous;
 * the caller owns the context and serializes access to it.
 * Select the matching rate and suffix. SHA3-256 and SHA3-512 require exactly
 * 32 and 64 output bytes respectively; SHAKE permits further output calls.
 * Only whole-byte messages and output lengths are supported.
 */

/** Caller-owned sponge storage; treat all members as implementation details.
 * \ingroup SharkSslKeccakApi
 */
typedef struct SharkSslKeccak
{
   uint64_t state[25]; /**< Internal permutation lanes; do not modify directly. */
   uint16_t rate;      /**< Internal rate in bytes. */
   uint16_t pos;       /**< Internal byte position within the rate. */
   uint8_t  squeezing; /**< Internal absorb/output phase flag. */
} SharkSslKeccak;

#if (SHARKSSL_USE_SHAKE || SHARKSSL_USE_MLKEM || SHARKSSL_USE_MLDSA)
#ifdef __cplusplus
extern "C" {
#endif

/** Rate and domain-separation constants for the supported sponge algorithms.
 * \ingroup SharkSslKeccakApi
 */
enum
{
   SHARKSSL_KECCAK_RATE_SHAKE128 = 168, /**< SHAKE128 rate in bytes. */
   SHARKSSL_KECCAK_RATE_SHAKE256 = 136, /**< SHAKE256 rate in bytes. */
   SHARKSSL_KECCAK_RATE_SHA3_256 = 136, /**< SHA3-256 rate in bytes. */
   SHARKSSL_KECCAK_RATE_SHA3_512 = 72,  /**< SHA3-512 rate in bytes. */
   SHARKSSL_KECCAK_SUFFIX_SHA3   = 0x06, /**< SHA-3 domain suffix. */
   SHARKSSL_KECCAK_SUFFIX_SHAKE  = 0x1f  /**< SHAKE domain suffix. */
};


/**
 * Initialize or reset a FIPS 202 sponge for the selected algorithm.
 * \ingroup SharkSslKeccakApi
 * Clears any previous state. An unsupported rate leaves the object inactive.
 * \param o SharkSslKeccak *; required writable context; no prior initialization needed.
 * \param rate unsigned; rate in bytes: SHARKSSL_KECCAK_RATE_SHAKE128,
 * SHARKSSL_KECCAK_RATE_SHAKE256, SHARKSSL_KECCAK_RATE_SHA3_256, or
 * SHARKSSL_KECCAK_RATE_SHA3_512. There is no default.
 * \note This function returns no status.
 */
void SharkSslKeccak_init(SharkSslKeccak *o, unsigned rate);
/** Append message bytes before finalization.
 * \ingroup SharkSslKeccakApi
 * Calls on an inactive or finalized context do nothing.
 * \param o SharkSslKeccak *; required initialized context.
 * \param data const uint8_t *; borrowed input, not overlapping o; NULL only if len is 0.
 * \param len size_t; input length in bytes; 0 is allowed.
 * \note This function returns no status.
 */
void SharkSslKeccak_absorb(SharkSslKeccak *o, const uint8_t *data, size_t len);
/** Apply padding and switch from message input to output.
 * \ingroup SharkSslKeccakApi
 * Repeated finalization, an inactive context, or an unsupported suffix does nothing.
 * \param o SharkSslKeccak *; required initialized context.
 * \param suffix uint8_t; SHARKSSL_KECCAK_SUFFIX_SHA3 for SHA-3, or
 * SHARKSSL_KECCAK_SUFFIX_SHAKE for SHAKE. Must match the selected algorithm.
 * \note This function returns no status.
 */
void SharkSslKeccak_finalize(SharkSslKeccak *o, uint8_t suffix);
/** Read output bytes, continuing where the preceding call stopped.
 * \ingroup SharkSslKeccakApi
 * Before finalization or on an inactive context, this leaves out untouched.
 * The caller limits total SHA-3 output to its fixed digest size.
 * \param o SharkSslKeccak *; required initialized and finalized context.
 * \param out uint8_t *; caller-owned writable buffer of at least len bytes,
 * not overlapping o; NULL only if len is 0.
 * \param len size_t; requested output length in bytes; 0 is allowed.
 * \note This function returns no status.
 */
void SharkSslKeccak_squeeze(SharkSslKeccak *o, uint8_t *out, size_t len);
/** Erase the complete context and leave it inactive.
 * \ingroup SharkSslKeccakApi
 * May be called at any phase, including on an already cleared context.
 * \param o SharkSslKeccak *; required writable context.
 * \note This function returns no status.
 */
void SharkSslKeccak_clear(SharkSslKeccak *o);

#ifdef __cplusplus
}
#endif
#endif
#endif  /* SHARKSSL_KECCAK_H */
