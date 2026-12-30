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
 *   $Id: SharkSslKeccak.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2010 - 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

#ifndef SHARKSSL_KECCAK_H
#define SHARKSSL_KECCAK_H

#include <stddef.h>
#include "TargConfig.h"
#include "SharkSSL_cfg.h"

/**
 * \file SharkSslKeccak.h
 * \brief Byte-oriented SHA-3 and SHAKE sponge interface.
 * \ingroup SharkSslKeccakApi
 * The SHAKE, ML-KEM, ML-DSA and native Ed448 configurations enable this
 * interface. Initialize the context, absorb zero or more chunks
 * and finalize once. Squeeze the output and then clear the context.
 * You own the context and must serialize access to it. Calls are
 * synchronous. Keep buffers separate from the context. Choose the rate and
 * suffix for your algorithm. SHA3-256 requires exactly 32 output bytes and
 * SHA3-512 requires 64. With SHAKE, you can request more output in later
 * calls.
 * Only whole-byte messages and output lengths are supported.
 */

/**
 * Caller-owned sponge storage; treat all members as implementation details.
 * \ingroup SharkSslKeccakApi
 */
typedef struct SharkSslKeccak
{
   U64 state[25]; /**< Internal permutation lanes; do not modify directly. */
   U16 rate;      /**< Internal rate in bytes. */
   U16 pos;       /**< Internal byte position within the rate. */
   U8  squeezing; /**< Internal absorb/output phase flag. */
} SharkSslKeccak;

#if SHARKSSL_HAS_KECCAK
#ifdef __cplusplus
extern "C" {
#endif

/**
 * Rate and domain-separation constants for the supported sponge algorithms.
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
 * \param o Writable context. You need not initialize it first.
 * \param rate Rate in bytes. Use SHARKSSL_KECCAK_RATE_SHAKE128,
 * SHARKSSL_KECCAK_RATE_SHAKE256, SHARKSSL_KECCAK_RATE_SHA3_256, or
 * SHARKSSL_KECCAK_RATE_SHA3_512. There is no default.
 * \note This function returns no status.
 */
void SharkSslKeccak_init(SharkSslKeccak *o, U32 rate);
/**
 * Append message bytes before finalization.
 * \ingroup SharkSslKeccakApi
 * Calls on an inactive or finalized context do nothing.
 * \param o Required initialized context.
 * \param data Borrowed input buffer. It must not overlap o. Pass NULL only
 * if len is 0.
 * \param len Input length in bytes, which can be zero.
 * \note This function returns no status.
 */
void SharkSslKeccak_absorb(SharkSslKeccak *o, const U8 *data, size_t len);
/**
 * Apply padding and switch from message input to output.
 * \ingroup SharkSslKeccakApi
 * Repeated finalization, an inactive context, or an unsupported suffix does nothing.
 * \param o Required initialized context.
 * \param suffix SHARKSSL_KECCAK_SUFFIX_SHA3 for SHA-3, or
 * SHARKSSL_KECCAK_SUFFIX_SHAKE for SHAKE. Must match the selected algorithm.
 * \note This function returns no status.
 */
void SharkSslKeccak_finalize(SharkSslKeccak *o, U8 suffix);
/**
 * Read output bytes, continuing where the preceding call stopped.
 * \ingroup SharkSslKeccakApi
 * Before finalization or on an inactive context, this leaves out untouched.
 * The caller limits total SHA-3 output to its fixed digest size.
 * \param o Required initialized and finalized context.
 * \param out Caller-owned writable buffer of at least len bytes,
 * not overlapping o; NULL only if len is 0.
 * \param len Requested output length in bytes. Zero is allowed.
 * \note This function returns no status.
 */
void SharkSslKeccak_squeeze(SharkSslKeccak *o, U8 *out, size_t len);
/**
 * Erase the complete context and leave it inactive.
 * \ingroup SharkSslKeccakApi
 * May be called at any phase, including on an already cleared context.
 * \param o Required writable context.
 * \note This function returns no status.
 */
void SharkSslKeccak_clear(SharkSslKeccak *o);

#ifdef __cplusplus
}
#endif
#endif
#endif  /* SHARKSSL_KECCAK_H */
