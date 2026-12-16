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
 *   $Id: SharkSslMLDSA_ESP32P4.S 7164 2026-12-12 22:14:05Z gianluca $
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

#if (__riscv_xespv < 2001000) || (__riscv_xlen != 32) || defined(__riscv_abi_rve)
#error ML-DSA PIE requires RV32 with xespv2p1 and the full integer register set
#endif

/**
 * RTL implementation from FIPS 204 Algorithms 41 and 42 and Shoup's
 * fixed-root multiplication (Harvey, arXiv:1205.2926). MULHU estimates
 * the quotient using the precomputed root quotient. The low-word
 * difference is in [0, 2q). One masked subtraction canonicalizes it.
 * The caller enables PIE and arranges for its state to be saved.
 */
        .text
        .p2align 2
        .global sharkssl_mldsa_stage_p4_pie
        .type sharkssl_mldsa_stage_p4_pie, @function

.macro MLD_CORRECT value
        srai t3, \value, 31
        and t3, t3, t4
        add \value, \value, t3
.endm

.macro MLD_PRODUCT value
        mulhu t3, \value, t0
        mul \value, \value, a7
        mul t3, t3, t4
        sub \value, \value, t3
.endm

.macro MLD_CORRECT4 value, mask
        esp.vcmp.lt.s32 \mask, \value, q7
        esp.andq \mask, \mask, q6
        esp.vadd.s32 \value, \value, \mask
.endm

.macro MLD_STAGE inverse, step
.Lgroup\@:
        lw a7, 0(a2)
        lw t0, 0(a3)
        addi a2, a2, \step
        addi a3, a3, \step
        add a6, a0, a1
        mv a5, a6
        andi t6, a6, -16
.Lhead\@:
        andi t1, a0, 15
        bnez t1, .Lone\@
        bgeu a0, t6, .Lone\@
        mv t5, sp
.Lvector\@:
        /**
         * The stride is a multiple of 16 here. Scalar butterflies
         * handle short groups and the ends of unaligned groups.
         */
        esp.vld.128.ip q0, a0, 0
.if \inverse
        esp.vld.128.ip q1, a5, 0
.else
        .irp offset,0,4,8,12
        lw t2, \offset(a5)
        MLD_PRODUCT t2
        sw t2, \offset(sp)
        .endr
        esp.vld.128.ip q1, t5, 0
        esp.vsub.s32 q1, q1, q6
        MLD_CORRECT4 q1, q4
.endif
        esp.vadd.s32 q2, q0, q1
        esp.vsub.s32 q2, q2, q6
.if \inverse
        esp.vsub.s32 q3, q1, q0
.else
        esp.vsub.s32 q3, q0, q1
.endif
        MLD_CORRECT4 q2, q4
        MLD_CORRECT4 q3, q5
        esp.vst.128.ip q2, a0, 16
.if \inverse
        esp.vst.128.ip q3, t5, 0
        .irp offset,0,4,8,12
        lw t2, \offset(sp)
        MLD_PRODUCT t2
        sub t2, t2, t4
        MLD_CORRECT t2
        sw t2, \offset(a5)
        .endr
        addi a5, a5, 16
.else
        esp.vst.128.ip q3, a5, 16
.endif
        bltu a0, t6, .Lvector\@
        beq a0, a6, .Lnext\@
.Lone\@:
        lw t1, 0(a0)
        lw t2, 0(a5)
.if \inverse
        add t5, t1, t2
        sub t5, t5, t4
        MLD_CORRECT t5
        sw t5, 0(a0)
        sub t2, t2, t1
        MLD_CORRECT t2
        MLD_PRODUCT t2
        sub t2, t2, t4
        MLD_CORRECT t2
        sw t2, 0(a5)
.else
        MLD_PRODUCT t2
        sub t2, t2, t4
        MLD_CORRECT t2
        add t5, t1, t2
        sub t5, t5, t4
        MLD_CORRECT t5
        sw t5, 0(a0)
        sub t1, t1, t2
        MLD_CORRECT t1
        sw t1, 0(a5)
.endif
        addi a0, a0, 4
        addi a5, a5, 4
        bne a0, a6, .Lhead\@
.Lnext\@:
        mv a0, a5
        bne a0, a4, .Lgroup\@
        j .Lms_clear
.endm

sharkssl_mldsa_stage_p4_pie:
        addi sp, sp, -16
        li t4, 8380417
        sw t4, 0(sp)
        mv t5, sp
        esp.vldbc.32.ip q6, t5, 0
        esp.zero.q q7
        addi a4, a0, 1024
        bltz a1, .Lms_inverse
        MLD_STAGE 0, 4
.Lms_inverse:
        neg a1, a1
        MLD_STAGE 1, -4
.Lms_clear:
        mv t5, sp
        esp.vst.128.ip q7, t5, 0
        addi sp, sp, 16
        ret
        .size sharkssl_mldsa_stage_p4_pie, .-sharkssl_mldsa_stage_p4_pie
        .section .note.GNU-stack,"",@progbits
