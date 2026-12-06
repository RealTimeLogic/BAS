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
 *   $Id: SharkSslMLKEM_RISCV.S 6880 2026-11-21 22:24:58Z gianluca $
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

#include "../SharkSslPQCAsm.h"

/**
 * FIPS 203 Algorithms 9-12. Transform inputs and outputs are canonical.
 * For each nonnegative product or dot product x <= 2*3328^2+3328,
 * floor(ceil(x/2)*315/2^19) is floor(x/3329) or one greater:
 * 315*3329 = 2^20+59. The sign mask adds q back for an overestimate.
 * The addresses and branches depend only on stage, group and operation. 
 */
#if defined(__riscv_abi_rve)
#error ML-KEM uses the full RISC-V integer register set
#endif
#if SHARKSSL_PQC_HAS_PRODUCT
#if (__riscv_xespv >= 2001000) && (__riscv_xlen == 32)
#define MLK_PIE
#endif
/* Correct a signed residue in [-q,q) and reduce a product modulo q. */
.macro MLK_CORRECT value
        srai t4, \value, 31
        and t4, t4, t5
        add \value, \value, t4
.endm
#ifdef MLK_PIE
/* x <= 2*3328^2+3328. Rounding 2^40/q upwards adds less than 1/q
 * to x/q, so the high product shifted by eight gives the exact quotient. */
#define MLK_RECIPROCAL 330282857
.macro MLK_REDUCE value
        mulhu t4, \value, t6
        srli t4, t4, 8
        mul t4, t4, t5
        sub \value, \value, t4
.endm
#else
#define MLK_RECIPROCAL 315
.macro MLK_REDUCE value
        addi t4, \value, 1
        srli t4, t4, 1
        mul t4, t4, t6
        srli t4, t4, 19
        mul t4, t4, t5
        sub \value, \value, t4
        MLK_CORRECT \value
.endm
#endif
#ifdef MLK_PIE
#include "../ESP32P4_GCC/SharkSslMLKEM_PIE.inc"
#endif
.text
.p2align 2
.globl sharkssl_mlkem_ntt
.type sharkssl_mlkem_ntt, @function
.globl sharkssl_mlkem_invntt
.type sharkssl_mlkem_invntt, @function
.globl sharkssl_mlkem_mul
.type sharkssl_mlkem_mul, @function
.globl sharkssl_mlkem_mac
.type sharkssl_mlkem_mac, @function
sharkssl_mlkem_ntt:
        li t5, 3329
        li t6, MLK_RECIPROCAL
        addi a2, a0, 512
        addi a1, a1, 2
        li a3, 256
forward_stage:
        mv a4, a0
forward_group:
        add a5, a4, a3
        mv a6, a5
        lhu a7, 0(a1)
        addi a1, a1, 2
#ifdef MLK_PIE
        PIE_BUTTERFLY 0
#endif
forward_butterfly:
        lhu t0, 0(a4)
        lhu t1, 0(a5)
        mul t1, t1, a7
        MLK_REDUCE t1
        add t2, t0, t1
        sub t2, t2, t5
        MLK_CORRECT t2
        sub t1, t0, t1
        MLK_CORRECT t1
        sh t2, 0(a4)
        sh t1, 0(a5)
        addi a4, a4, 2
        addi a5, a5, 2
        bne a4, a6, forward_butterfly
forward_next:
        mv a4, a5
        bne a4, a2, forward_group
        srli a3, a3, 1
        li t4, 2
        bne a3, t4, forward_stage
        ret

sharkssl_mlkem_invntt:
        li t5, 3329
        li t6, MLK_RECIPROCAL
        addi a2, a0, 512
        addi a1, a1, 254
        li a3, 4
inverse_stage:
        mv a4, a0
inverse_group:
        add a5, a4, a3
        mv a6, a5
        lhu a7, 0(a1)
        addi a1, a1, -2
#ifdef MLK_PIE
        PIE_BUTTERFLY 1
#endif
inverse_butterfly:
        lhu t0, 0(a4)
        lhu t1, 0(a5)
        add t2, t0, t1
        sub t2, t2, t5
        MLK_CORRECT t2
        sub t1, t1, t0
        MLK_CORRECT t1
        mul t1, t1, a7
        MLK_REDUCE t1
        sh t2, 0(a4)
        sh t1, 0(a5)
        addi a4, a4, 2
        addi a5, a5, 2
        bne a4, a6, inverse_butterfly
inverse_next:
        mv a4, a5
        bne a4, a2, inverse_group
        slli a3, a3, 1
        li t4, 512
        bne a3, t4, inverse_stage
        li a7, 3303
inverse_scale:
        lhu t1, 0(a0)
        mul t1, t1, a7
        MLK_REDUCE t1
        sh t1, 0(a0)
        addi a0, a0, 2
        bne a0, a2, inverse_scale
        ret

sharkssl_mlkem_mul:
        li a4, 0
        j base_product
sharkssl_mlkem_mac:
        li a4, 1
base_product:
#ifdef MLK_PIE
        addi sp, sp, -16
        sw a4, 0(sp)
        esp.zero.q q0
        esp.zero.q q1
#endif
        li t5, 3329
        li t6, MLK_RECIPROCAL
        addi a3, a3, 128
        addi a5, a3, 128
factor_group:
        lhu a6, 0(a3)
        lhu a7, 0(a1)
        lhu t0, 2(a1)
        lhu t1, 0(a2)
        lhu t2, 2(a2)
        mul t3, a6, t2
        MLK_REDUCE t3
#ifdef MLK_PIE
        PIE_PRODUCT
#else
        mul t3, t3, t0
        mul t4, a7, t1
        add t3, t3, t4
        mul a7, a7, t2
        mul t0, t0, t1
        add a7, a7, t0
#endif
        beq a4, zero, store_pair0
        lhu t0, 0(a0)
        lhu t1, 2(a0)
        add t3, t3, t0
        add a7, a7, t1
store_pair0:
        MLK_REDUCE t3
        MLK_REDUCE a7
        sh t3, 0(a0)
        sh a7, 2(a0)
        addi a0, a0, 4
        addi a1, a1, 4
        addi a2, a2, 4
        sub a6, t5, a6
        lhu a7, 0(a1)
        lhu t0, 2(a1)
        lhu t1, 0(a2)
        lhu t2, 2(a2)
        mul t3, a6, t2
        MLK_REDUCE t3
#ifdef MLK_PIE
        PIE_PRODUCT
#else
        mul t3, t3, t0
        mul t4, a7, t1
        add t3, t3, t4
        mul a7, a7, t2
        mul t0, t0, t1
        add a7, a7, t0
#endif
        beq a4, zero, store_pair1
        lhu t0, 0(a0)
        lhu t1, 2(a0)
        add t3, t3, t0
        add a7, a7, t1
store_pair1:
        MLK_REDUCE t3
        MLK_REDUCE a7
        sh t3, 0(a0)
        sh a7, 2(a0)
        addi a0, a0, 4
        addi a1, a1, 4
        addi a2, a2, 4
        addi a3, a3, 2
        bne a3, a5, factor_group
#ifdef MLK_PIE
        esp.zero.q q0
        esp.zero.q q1
        esp.zero.xacc
        addi sp, sp, 16
#endif
        ret
.section .rodata.sharkssl_mlkem,"a",@progbits
.p2align 2
.globl sharkssl_mlkem_roots
sharkssl_mlkem_roots:
#define MLK_ROOT(v) .short v
#include "../SharkSslMLKEMRoots.inc"
#endif
.section .note.GNU-stack,"",@progbits
