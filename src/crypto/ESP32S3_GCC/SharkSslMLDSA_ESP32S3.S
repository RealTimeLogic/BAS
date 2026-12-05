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
 *   $Id: SharkSslMLDSA_ESP32S3.S 6976 2026-11-27 22:42:18Z gianluca $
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
 * RTL implementation from FIPS 204 Algorithms 41 and 42 and Shoup's
 * fixed-root multiplication (Harvey, arXiv:1205.2926).
 * MULUH provides the quotient estimate. Subtracting the corresponding
 * low product leaves a residue in [0, 2q). Conditional moves reduce each
 * coefficient without branching on it.
 */
.macro MLD_ENTER
#if defined(__XTENSA_CALL0_ABI__)
        addi sp, sp, -16
        s32i a12, sp, 0
        s32i a13, sp, 4
        s32i a14, sp, 8
        s32i a15, sp, 12
#else
        entry sp, 32
#endif
.endm

.macro MLD_RETURN
#if defined(__XTENSA_CALL0_ABI__)
        l32i a12, sp, 0
        l32i a13, sp, 4
        l32i a14, sp, 8
        l32i a15, sp, 12
        addi sp, sp, 16
        ret
#else
        retw
#endif
.endm

.macro MLD_REDUCE value, tmp
        sub \tmp, \value, a11
        movgez \value, \tmp, \tmp
.endm

.macro MLD_CORRECT value, tmp
        add \tmp, \value, a11
        movltz \value, \tmp, \value
.endm

.macro MLD_PRODUCT value, tmp
        muluh \tmp, \value, a10
        mull \value, \value, a9
        mull \tmp, \tmp, a11
        sub \value, \value, \tmp
        MLD_REDUCE \value, \tmp
.endm

        .text
        .literal_position
        .literal .Lmodulus, 8380417
        .p2align 2
        .global sharkssl_mldsa_stage_s3
        .type sharkssl_mldsa_stage_s3, @function
sharkssl_mldsa_stage_s3:
        MLD_ENTER
        l32r a11, .Lmodulus
        addmi a6, a2, 1024
        bltz a3, .Linverse

.Lforward_group:
        l32i a9, a4, 0
        l32i a10, a5, 0
        addi a4, a4, 4
        addi a5, a5, 4
        add a7, a2, a3
        mov a8, a7
.Lforward_loop:
        l32i a13, a8, 0
        l32i a12, a2, 0
        MLD_PRODUCT a13, a14
        add a15, a12, a13
        MLD_REDUCE a15, a14
        sub a12, a12, a13
        MLD_CORRECT a12, a14
        s32i a15, a2, 0
        s32i a12, a8, 0
        addi a2, a2, 4
        addi a8, a8, 4
        bne a2, a7, .Lforward_loop
        mov a2, a8
        bne a2, a6, .Lforward_group
        MLD_RETURN

.Linverse:
        neg a3, a3
.Linverse_group:
        l32i a9, a4, 0
        l32i a10, a5, 0
        addi a4, a4, -4
        addi a5, a5, -4
        add a7, a2, a3
        mov a8, a7
.Linverse_loop:
        l32i a12, a2, 0
        l32i a13, a8, 0
        add a15, a12, a13
        MLD_REDUCE a15, a14
        sub a13, a13, a12
        MLD_CORRECT a13, a14
        MLD_PRODUCT a13, a14
        s32i a15, a2, 0
        s32i a13, a8, 0
        addi a2, a2, 4
        addi a8, a8, 4
        bne a2, a7, .Linverse_loop
        mov a2, a8
        bne a2, a6, .Linverse_group
        MLD_RETURN
        .size sharkssl_mldsa_stage_s3, .-sharkssl_mldsa_stage_s3
        .section .note.GNU-stack,"",@progbits
