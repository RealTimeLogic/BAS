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
 *   $Id: SharkSslKeccak_RISCV.S 7280 2026-12-30 21:45:56Z wini $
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

#include "../SharkSslPQCAsm.h"

#if SHARKSSL_PQC_HAS_KECCAK
#if defined(__riscv_32e) || defined(__riscv_abi_rve)
#error SharkSslKeccak_RISCV.S requires the full integer register set
#endif
.text
.p2align 2
.globl sharkssl_keccak_f1600
.type sharkssl_keccak_f1600, @function
sharkssl_keccak_f1600:
#define STATE a0
#define RC a1
#define RCEND a2
#define PTR a3
#define B0 t0
#define B1 t1
#define B2 t2
#define B3 t3
#define B4 t4
#define TEMP t5
#define TEMP2 t6
#define STOP a4
#define COUT a5
#define KS sp
#define ZERO zero
#define KADDI addi
#define KMOV mv
#define KSHL slli
#define KSHR srli
#define KDELAY 
#if defined(__MIPSEB__) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#define LO 4
#define HI 0
#else
#define LO 0
#define HI 4
#endif
/* XOR the first four lanes of each row in pairs. The last lane uses two words. */
#define KPARITY_PIE keccak_parity_pie
.macro keccak_parity_pie
        andi t0, a0, 7
        bnez t0, .Lkeccak_parity
        .rept 2
        esp.vld.l.64.ip q0, a3, 8
        esp.vld.h.64.ip q0, a3, 0
        addi a3, a3, 32
        .rept 4
        esp.vld.l.64.ip q1, a3, 8
        esp.vld.h.64.ip q1, a3, 0
        esp.xorq q0, q0, q1
        addi a3, a3, 32
        .endr
        esp.vst.128.ip q0, a5, 16
        addi a3, a3, -184
        .endr
        esp.zero.q q0
        esp.zero.q q1
.endm
#include "../SharkSslKeccakRisc32.inc"
        ret
.size sharkssl_keccak_f1600, .-sharkssl_keccak_f1600
#endif
.section .note.GNU-stack,"",@progbits
