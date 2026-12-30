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
 *   $Id: SharkSslKeccakIota.inc 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               http://www.realtimelogic.com
 *               http://www.sharkssl.com
 ****************************************************************************
 *
 */

/**
 * FIPS 202 iota constants for the 24 Keccak-f[1600] rounds.
 * The includer supplies KECCAK_RC for its lane representation.
 */
   KECCAK_RC(0x0000000000000001), KECCAK_RC(0x0000000000008082),
   KECCAK_RC(0x800000000000808a), KECCAK_RC(0x8000000080008000),
   KECCAK_RC(0x000000000000808b), KECCAK_RC(0x0000000080000001),
   KECCAK_RC(0x8000000080008081), KECCAK_RC(0x8000000000008009),
   KECCAK_RC(0x000000000000008a), KECCAK_RC(0x0000000000000088),
   KECCAK_RC(0x0000000080008009), KECCAK_RC(0x000000008000000a),
   KECCAK_RC(0x000000008000808b), KECCAK_RC(0x800000000000008b),
   KECCAK_RC(0x8000000000008089), KECCAK_RC(0x8000000000008003),
   KECCAK_RC(0x8000000000008002), KECCAK_RC(0x8000000000000080),
   KECCAK_RC(0x000000000000800a), KECCAK_RC(0x800000008000000a),
   KECCAK_RC(0x8000000080008081), KECCAK_RC(0x8000000000008080),
   KECCAK_RC(0x0000000080000001), KECCAK_RC(0x8000000080008008)
