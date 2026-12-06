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
 *   $Id: SharkSslKeccakRisc32.inc 6880 2026-11-21 22:24:58Z gianluca $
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

/**
 * Shared assembly body of the 24-round Keccak-f[1600] permutation.
 * MIPS32/o32 and RV32I process each 64-bit lane as two 32-bit words.
 * Their load/store and three-register logical instructions let them share
 * theta, rho/pi, chi and iota. Rho/pi uses SharkSslKeccakRhoPi.inc.
 *
 * This file lives in src/crypto because the MIPS_GCC and RISCV_GCC
 * entry files both include it. They supply the ABI register assignments,
 * low/high word offsets, shifts, return sequence and branch delay slots.
 * The five column parities are saved on the stack in native word order. 
 */
        KADDI KS, KS, -48
        KADDI RCEND, RC, 192
.Lkeccak_round:
        KMOV PTR, STATE
        KMOV COUT, KS
        KADDI STOP, STATE, 40
#ifdef KPARITY_PIE
        KPARITY_PIE
#endif
.Lkeccak_parity:
        lw B0, 0(PTR)
        lw TEMP, 40(PTR)
        xor B0, B0, TEMP
        lw TEMP, 80(PTR)
        xor B0, B0, TEMP
        lw TEMP, 120(PTR)
        xor B0, B0, TEMP
        lw TEMP, 160(PTR)
        xor B0, B0, TEMP
        sw B0, 0(COUT)
        KADDI PTR, PTR, 4
        KADDI COUT, COUT, 4
        bne PTR, STOP, .Lkeccak_parity
        KDELAY

.macro KXOR pos
        lw TEMP, (\pos + LO)(STATE)
        lw TEMP2, (\pos + HI)(STATE)
        xor TEMP, TEMP, B2
        xor TEMP2, TEMP2, B3
        sw TEMP, (\pos + LO)(STATE)
        sw TEMP2, (\pos + HI)(STATE)
.endm
.macro KTHETA pos, prev, next
        lw B0, (\next + LO)(KS)
        lw B1, (\next + HI)(KS)
        KSHL B2, B0, 1
        KSHR TEMP, B1, 31
        or B2, B2, TEMP
        KSHL B3, B1, 1
        KSHR TEMP, B0, 31
        or B3, B3, TEMP
        lw TEMP, (\prev + LO)(KS)
        lw TEMP2, (\prev + HI)(KS)
        xor B2, B2, TEMP
        xor B3, B3, TEMP2
        KXOR \pos
        KXOR (\pos+40)
        KXOR (\pos+80)
        KXOR (\pos+120)
        KXOR (\pos+160)
.endm
        KTHETA 0, 32, 8
        KTHETA 8, 0, 16
        KTHETA 16, 8, 24
        KTHETA 24, 16, 32
        KTHETA 32, 24, 0

/* Load the next lane before overwriting it. Swapping output registers
 * accounts for the extra 32 bits in rotations 33..63. */
.macro KROT pos, bits, lowreg, highreg
        KSHL B2, B0, \bits
        KSHR TEMP, B1, (32-\bits)
        or B2, B2, TEMP
        KSHL B3, B1, \bits
        KSHR TEMP, B0, (32-\bits)
        or B3, B3, TEMP
        lw B0, (\pos + LO)(STATE)
        lw B1, (\pos + HI)(STATE)
        sw \lowreg, (\pos + LO)(STATE)
        sw \highreg, (\pos + HI)(STATE)
.endm
.macro KRHO pos, bits
        KROT \pos, \bits, B2, B3
.endm
.macro KRHO32 pos, bits
        KROT \pos, \bits, B3, B2
.endm
        lw B0, (8 + LO)(STATE)
        lw B1, (8 + HI)(STATE)
#include "SharkSslKeccakRhoPi.inc"

.macro KCHI pos, a, b, c
        not TEMP, \b
        and TEMP, TEMP, \c
        xor TEMP, TEMP, \a
        sw TEMP, \pos(PTR)
.endm
.macro KHALF pos
        lw B0, (\pos+0)(PTR)
        lw B1, (\pos+8)(PTR)
        lw B2, (\pos+16)(PTR)
        lw B3, (\pos+24)(PTR)
        lw B4, (\pos+32)(PTR)
        KCHI (\pos+0), B0, B1, B2
        KCHI (\pos+8), B1, B2, B3
        KCHI (\pos+16), B2, B3, B4
        KCHI (\pos+24), B3, B4, B0
        KCHI (\pos+32), B4, B0, B1
.endm
        KMOV PTR, STATE
        KADDI STOP, STATE, 200
.Lkeccak_chi:
        KHALF 0
        KHALF 4
        KADDI PTR, PTR, 40
        bne PTR, STOP, .Lkeccak_chi
        KDELAY
        lw B0, 0(RC)
        lw B1, 4(RC)
        lw B2, 0(STATE)
        lw B3, 4(STATE)
        xor B2, B2, B0
        xor B3, B3, B1
        sw B2, 0(STATE)
        sw B3, 4(STATE)
        KADDI RC, RC, 8
        bne RC, RCEND, .Lkeccak_round
        KDELAY

        KMOV COUT, KS
        KADDI STOP, KS, 40
.Lkeccak_clear:
        sw ZERO, 0(COUT)
        KADDI COUT, COUT, 4
        bne COUT, STOP, .Lkeccak_clear
        KDELAY
        KMOV B0, ZERO
        KMOV B1, ZERO
        KMOV B2, ZERO
        KMOV B3, ZERO
        KMOV B4, ZERO
        KMOV TEMP, ZERO
        KMOV TEMP2, ZERO
        KADDI KS, KS, 48
