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
 *   $Id: SharkSslMLKEM_PIE.inc 6880 2026-11-21 22:24:58Z gianluca $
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
 * The stack holds eight reduced twiddle products and is 16-byte aligned.
 * Use scalar butterflies for short groups and unaligned polynomial buffers.
 */
.macro PIE_BUTTERFLY inverse
        or t0, a4, a5
        andi t0, t0, 15
        bnez t0, .Lscalar\@
        li t0, 16
        bltu a3, t0, .Lscalar\@
        addi sp, sp, -32
        sw a0, 16(sp)
        mv a0, sp
        sh t5, 0(sp)
        esp.vldbc.16.ip q6, a0, 0
        esp.zero.q q7
.Lvector\@:
        esp.vld.128.ip q0, a4, 0
.if \inverse
        esp.vld.128.ip q1, a5, 0
.else
        .irp pos,0,2,4,6,8,10,12,14
        lhu t1, \pos(a5)
        mul t1, t1, a7
        MLK_REDUCE t1
        sh t1, \pos(sp)
        .endr
        esp.vld.128.ip q1, a0, 0
.endif
        esp.vadd.s16 q2, q0, q1
        esp.vsub.s16 q2, q2, q6
.if \inverse
        esp.vsub.s16 q3, q1, q0
.else
        esp.vsub.s16 q3, q0, q1
.endif
        esp.vcmp.lt.s16 q4, q2, q7
        esp.vcmp.lt.s16 q5, q3, q7
        esp.andq q4, q4, q6
        esp.andq q5, q5, q6
        esp.vadd.s16 q2, q2, q4
        esp.vadd.s16 q3, q3, q5
        esp.vst.128.ip q2, a4, 16
.if \inverse
        esp.vst.128.ip q3, a0, 0
        .irp pos,0,2,4,6,8,10,12,14
        lhu t1, \pos(sp)
        mul t1, t1, a7
        MLK_REDUCE t1
        sh t1, \pos(a5)
        .endr
        addi a5, a5, 16
.else
        esp.vst.128.ip q3, a5, 16
.endif
        bne a4, a6, .Lvector\@
        esp.vst.128.ip q7, a0, 0
        lw a0, 16(sp)
        addi sp, sp, 32
.if \inverse
        j inverse_next
.else
        j forward_next
.endif
.Lscalar\@:
.endm

/* XACC sums a0*b0 + a1*(z*b1) and a0*b1 + a1*b0. */
.macro PIE_PRODUCT
        slli t4, t0, 16
        or a4, t4, a7
        esp.movi.32.q q0, a4, 0
        slli t4, t3, 16
        or a4, t4, t1
        esp.movi.32.q q1, a4, 0
        esp.zero.xacc
        esp.vmulas.u16.xacc q0, q1
        esp.movx.r.xacc.l a4
        mv t3, a4
        slli t4, t1, 16
        or a4, t4, t2
        esp.movi.32.q q1, a4, 0
        esp.zero.xacc
        esp.vmulas.u16.xacc q0, q1
        esp.movx.r.xacc.l a4
        mv a7, a4
        lw a4, 0(sp)
.endm
