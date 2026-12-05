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
 *   $Id: SharkSslBigInt_RISCV.S 7046 2026-12-01 03:46:36Z gianluca $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2014 - 2026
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
 * RV32IM BigInt backend. Branches depend only on operand lengths.
 */
#include "../../../inc/SharkSSL_cfg.h"

#if SHARKSSL_OPTIMIZED_BIGINT_ASM
#if !defined(__riscv) || (__riscv_xlen != 32) || !defined(__riscv_mul)
#error SharkSslBigInt_RISCV.S requires RV32 with the M extension
#endif

    /* with SHARKSSL_BIGINT_P4_PIE, these run only where the PIE code cannot */
#if SHARKSSL_BIGINT_P4_PIE
#define RV32_MULT sharkssl_rv32_mult
#define RV32_MONPRO sharkssl_rv32_monpro
#else
#define RV32_MULT SharkSslBigInt_mult_
#define RV32_MONPRO SharkSslBigInt_monpro
#endif

    /* offsets of SharkSslBigInt struct members */
    .equ BEG, 4
    .equ LEN, 8

    /* carry = hi(*(p + po) * m + *(r + ro) + carry), *(r + ro) = lo(...) */
    .macro MULACC m, carry, p, po, r, ro
    lw      t0, \po(\p)
    lw      t2, \ro(\r)
    mul     t1, t0, \m
    mulhu   t0, t0, \m
    add     t2, t2, t1
    add     \carry, \carry, t2
    sltu    t1, t2, t1
    sw      \carry, \ro(\r)
    sltu    t2, \carry, t2
    add     t0, t0, t1
    add     \carry, t0, t2
    .endm

    .macro MULACC4 m, carry, p, po, r, ro
    MULACC  \m, \carry, \p, \po, \r, \ro
    MULACC  \m, \carry, \p, \po-4, \r, \ro-4
    MULACC  \m, \carry, \p, \po-8, \r, \ro-8
    MULACC  \m, \carry, \p, \po-12, \r, \ro-12
    .endm

    /* multiply x words below p by m, accumulate below and at r */
    .macro MULACC_LOOP m, carry, p, r, x
    addi    \x, \x, -8
    bltz    \x, 2f
1:
    MULACC4 \m, \carry, \p, -4, \r, 0
    MULACC4 \m, \carry, \p, -20, \r, -16
    addi    \p, \p, -32
    addi    \r, \r, -32
    addi    \x, \x, -8
    bgez    \x, 1b
2:
    andi    t0, \x, 4
    beqz    t0, 3f
    MULACC4 \m, \carry, \p, -4, \r, 0
    addi    \p, \p, -16
    addi    \r, \r, -16
3:
    andi    \x, \x, 3
    beqz    \x, 5f
4:
    MULACC  \m, \carry, \p, -4, \r, 0
    addi    \p, \p, -4
    addi    \r, \r, -4
    addi    \x, \x, -1
    bnez    \x, 4b
5:
    .endm

    .text
    .balign 4
    .globl SharkSslBigInt_add
    .type SharkSslBigInt_add, @function
SharkSslBigInt_add:
    lhu     a2, LEN(a0)
    lhu     a3, LEN(a1)
    lw      a4, BEG(a0)
    lw      a5, BEG(a1)
    slli    t0, a2, 2
    add     a4, a4, t0
    slli    t0, a3, 2
    add     a5, a5, t0
    li      a0, 0
    bleu    a3, a2, 1f
    mv      a3, a2            /* words of o2 beyond o1 are ignored */
1:
    sub     a2, a2, a3
    beqz    a3, 3f
    slli    a3, a3, 2
    sub     a3, a4, a3        /* where the common words end */
2:
    lw      t0, -4(a4)
    lw      t1, -4(a5)
    add     t1, t1, t0
    sltu    t2, t1, t0
    add     t0, t1, a0
    sltu    a0, t0, t1
    or      a0, a0, t2
    sw      t0, -4(a4)
    addi    a4, a4, -4
    addi    a5, a5, -4
    bne     a4, a3, 2b
3:
    beqz    a2, 5f
4:
    lw      t0, -4(a4)
    add     t1, t0, a0
    sltu    a0, t1, t0
    sw      t1, -4(a4)
    addi    a4, a4, -4
    addi    a2, a2, -1
    bnez    a2, 4b
5:
    ret
    .size SharkSslBigInt_add, .-SharkSslBigInt_add

    .balign 4
    .globl SharkSslBigInt_sub
    .type SharkSslBigInt_sub, @function
SharkSslBigInt_sub:
    lhu     a2, LEN(a0)
    lhu     a3, LEN(a1)
    lw      a4, BEG(a0)
    lw      a5, BEG(a1)
    slli    t0, a2, 2
    add     a4, a4, t0
    slli    t0, a3, 2
    add     a5, a5, t0
    li      a0, 0
    bleu    a3, a2, 1f
    mv      a3, a2            /* words of o2 beyond o1 are ignored */
1:
    sub     a2, a2, a3
    beqz    a3, 3f
    slli    a3, a3, 2
    sub     a3, a4, a3        /* where the common words end */
2:
    lw      t0, -4(a4)
    lw      t1, -4(a5)
    sub     t2, t0, t1
    sltu    t1, t0, t1
    sub     t0, t2, a0
    sltu    t2, t2, a0
    or      a0, t1, t2
    sw      t0, -4(a4)
    addi    a4, a4, -4
    addi    a5, a5, -4
    bne     a4, a3, 2b
3:
    beqz    a2, 5f
4:
    lw      t0, -4(a4)
    sub     t1, t0, a0
    sltu    a0, t0, a0
    sw      t1, -4(a4)
    addi    a4, a4, -4
    addi    a2, a2, -1
    bnez    a2, 4b
5:
    neg     a0, a0
    ret
    .size SharkSslBigInt_sub, .-SharkSslBigInt_sub

    .balign 4
    .globl SharkSslBigInt_shiftr
    .type SharkSslBigInt_shiftr, @function
SharkSslBigInt_shiftr:
    lhu     a1, LEN(a0)
    lw      a2, BEG(a0)
    li      a3, 0
    beqz    a1, 2f
1:
    lw      t0, 0(a2)
    srli    t1, t0, 1
    or      t1, t1, a3
    slli    a3, t0, 31
    sw      t1, 0(a2)
    addi    a2, a2, 4
    addi    a1, a1, -1
    bnez    a1, 1b
2:
    ret
    .size SharkSslBigInt_shiftr, .-SharkSslBigInt_shiftr

    .balign 4
    .globl RV32_MULT
    .type RV32_MULT, @function
RV32_MULT:
    lw      t3, 0(a2)         /* result->beg = result->mem */
    sw      t3, BEG(a2)
    lhu     t4, LEN(a2)
    slli    t4, t4, 2
    add     a3, t3, t4        /* result end */
    mv      t4, t3
    beq     t4, a3, 2f
1:
    sw      zero, 0(t4)
    addi    t4, t4, 4
    bne     t4, a3, 1b
2:
    lw      a4, BEG(a0)
    lhu     a5, LEN(a0)
    slli    t0, a5, 2
    add     a4, a4, t0        /* o1 end */
    beq     a0, a1, .Lsquare

    lw      a6, BEG(a1)
    lhu     a7, LEN(a1)
    slli    t0, a7, 2
    add     a6, a6, t0        /* o2 end */
    beqz    a7, .Lmult_done
.Lmult_outer:
    addi    a6, a6, -4
    lw      a0, 0(a6)
    addi    a3, a3, -4
    mv      t3, a4
    mv      t4, a3
    mv      t5, a5
    li      t6, 0
    MULACC_LOOP a0, t6, t3, t4, t5
    sw      t6, 0(t4)
    addi    a7, a7, -1
    bnez    a7, .Lmult_outer
.Lmult_done:
    ret

.Lsquare:
    mv      a1, a4            /* o1 end, for the square terms */
    mv      a6, a4
    mv      a7, a5
    mv      a2, a3            /* result end, for the square terms */
    li      t0, 1
    bleu    a7, t0, .Lsquare_terms
.Lsquare_outer:               /* off-diagonal products */
    addi    a7, a7, -1
    addi    a6, a6, -4
    lw      a0, 0(a6)
    addi    a3, a3, -8
    mv      t3, a6
    mv      t4, a3
    mv      t5, a7
    li      t6, 0
    MULACC_LOOP a0, t6, t3, t4, t5
    sw      t6, 0(t4)
    li      t0, 1
    bgtu    a7, t0, .Lsquare_outer
.Lsquare_terms:               /* double the products and add the squares */
    li      t6, 0             /* carry */
    li      a6, 0             /* bit shifted out */
    beqz    a5, .Lsquare_done
1:
    addi    a1, a1, -4
    lw      a0, 0(a1)
    lw      t2, -4(a2)
    lw      t3, -8(a2)
    mul     t0, a0, a0
    mulhu   t1, a0, a0
    slli    a0, t2, 1
    or      a0, a0, a6
    srli    a6, t2, 31
    add     a0, a0, t0
    sltu    t0, a0, t0
    add     a0, a0, t6
    sltu    t2, a0, t6
    add     t6, t0, t2
    sw      a0, -4(a2)
    slli    a0, t3, 1
    or      a0, a0, a6
    srli    a6, t3, 31
    add     a0, a0, t1
    sltu    t0, a0, t1
    add     a0, a0, t6
    sltu    t2, a0, t6
    add     t6, t0, t2
    sw      a0, -8(a2)
    addi    a2, a2, -8
    addi    a5, a5, -1
    bnez    a5, 1b
.Lsquare_done:
    ret
    .size RV32_MULT, .-RV32_MULT

    .balign 4
    .globl RV32_MONPRO
    .type RV32_MONPRO, @function
RV32_MONPRO:
    addi    sp, sp, -16
    sw      ra, 12(sp)
    sw      a2, 8(sp)
    sw      a3, 4(sp)
    sw      a4, 0(sp)
    lhu     t0, LEN(a3)
    slli    t0, t0, 1
    addi    t0, t0, 1
    sh      t0, LEN(a2)       /* 2n + 1 */
    call    RV32_MULT
    lw      a4, 0(sp)         /* mu */
    lw      a3, 4(sp)
    lw      a2, 8(sp)
    lw      ra, 12(sp)
    addi    sp, sp, 16

    lhu     a5, LEN(a3)       /* n */
    lw      a6, BEG(a3)
    slli    t0, a5, 2
    add     a6, a6, t0        /* mod end */
    lw      t1, BEG(a2)
    slli    t0, a5, 3
    add     a0, t1, t0
    addi    a0, a0, 4         /* result end */
    li      a1, 0             /* carry out of the previous pass */
    mv      a7, a5
    beqz    a7, .Lmonpro_top
.Lreduce:
    addi    a0, a0, -4
    lw      t0, 0(a0)
    mul     a3, a4, t0
    mv      t3, a6
    mv      t4, a0
    mv      t5, a5
    li      t6, 0
    MULACC_LOOP a3, t6, t3, t4, t5
    lw      t0, 0(t4)
    add     t0, t0, t6
    sltu    t1, t0, t6
    add     t0, t0, a1
    sltu    t2, t0, a1
    add     a1, t1, t2
    sw      t0, 0(t4)
    addi    a7, a7, -1
    bnez    a7, .Lreduce
.Lmonpro_top:
    lw      a0, BEG(a2)
    lw      t0, 0(a0)
    add     t0, t0, a1
    sw      t0, 0(a0)

    /* subtract mod, then add it back on borrow, with no branch on data */
    slli    a7, a5, 2
    add     a7, a7, a0
    addi    a7, a7, 4         /* one past the n + 1 words */
    mv      t3, a7
    mv      t4, a6
    mv      t5, a5
    li      t6, 0
    beqz    t5, 2f
1:
    addi    t3, t3, -4
    addi    t4, t4, -4
    lw      t0, 0(t3)
    lw      t1, 0(t4)
    sub     t2, t0, t1
    sltu    t1, t0, t1
    sub     t0, t2, t6
    sltu    t2, t2, t6
    or      t6, t1, t2
    sw      t0, 0(t3)
    addi    t5, t5, -1
    bnez    t5, 1b
2:
    lw      t0, 0(a0)
    sub     t1, t0, t6
    sltu    t6, t0, t6
    sw      t1, 0(a0)
    neg     a3, t6            /* mask */
    mv      t3, a7
    mv      t4, a6
    mv      t5, a5
    li      t6, 0
    beqz    t5, 4f
3:
    addi    t3, t3, -4
    addi    t4, t4, -4
    lw      t1, 0(t4)
    and     t1, t1, a3
    lw      t0, 0(t3)
    add     t1, t1, t0
    sltu    t0, t1, t0
    add     t2, t1, t6
    sltu    t6, t2, t1
    or      t6, t6, t0
    sw      t2, 0(t3)
    addi    t5, t5, -1
    bnez    t5, 3b
4:
    lw      t0, 0(a0)
    add     t0, t0, t6
    sw      t0, 0(a0)
    addi    a0, a0, 4
    sw      a0, BEG(a2)
    sh      a5, LEN(a2)
    ret
    .size RV32_MONPRO, .-RV32_MONPRO

#endif
