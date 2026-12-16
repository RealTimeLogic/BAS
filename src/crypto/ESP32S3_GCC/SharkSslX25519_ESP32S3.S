/**
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / /  __/ /___/ /_/ / /_/ / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/\___/_____/\_____/\__, /_/\___/
 *                                                       /____/
 *
 *                 SharkSSL Embedded SSL/TLS Stack
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: SharkSslX25519_ESP32S3.S 7164 2026-12-12 22:14:05Z gianluca $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2014 - 2026
 *
 *   This software is copyrighted by and is the sole property of Real
 *   Time Logic LLC. All rights, title, ownership, or other interests in
 *   the software remain the property of Real Time Logic LLC. This
 *   software may only be used in accordance with the terms and conditions
 *   stipulated in the corresponding license agreement under which the
 *   software has been supplied. Any unauthorized use, duplication,
 *   transmission, distribution, or disclosure is expressly forbidden.
 *
 *   This Copyright notice may not be removed or modified without prior
 *   written consent of Real Time Logic LLC.
 *
 *   Real Time Logic LLC reserves the right to modify this software
 *   without notice.
 *
 *               http://www.realtimelogic.com
 *               http://www.sharkssl.com
 ****************************************************************************
 */

/**
 * X25519 ladder operations on ten signed limbs, alternately 26 and 25
 * bits. Both possible swaps access the same words. The product by the
 * ladder constant uses the signed high and low halves of the LX7 multiply.
 */
#include "../../../inc/SharkSSL_cfg.h"
#if SHARKSSL_X25519_ASM
#include <xtensa/config/core-isa.h>
#if (!XCHAL_HAVE_MUL32_HIGH) || XCHAL_HAVE_BE
#error This backend requires little-endian Xtensa with MUL32_HIGH
#endif
    .macro ENTER_FUNC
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

    .macro RETURN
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

    .text
    .literal_position
    .literal .Lfactor, 121666
    .p2align 2
    .global sharkssl_x25519_prepare_s3
    .type sharkssl_x25519_prepare_s3, @function
sharkssl_x25519_prepare_s3:
    ENTER_FUNC
    l32i a4, a2, 0       /* x2 */
    l32i a5, a2, 4       /* z2 */
    l32i a6, a2, 8       /* x3 */
    l32i a7, a2, 12      /* z3 */
    l32i a8, a2, 16      /* t0 */
    l32i a9, a2, 20      /* t1 */
    .irp off,0,4,8,12,16,20,24,28,32,36
    l32i a10, a4, \off
    l32i a11, a5, \off
    l32i a12, a6, \off
    l32i a13, a7, \off
    add a14, a10, a11
    sub a10, a10, a11
    add a15, a12, a13
    sub a12, a12, a13
    xor a11, a14, a15
    and a11, a11, a3
    xor a14, a14, a11
    xor a15, a15, a11
    xor a13, a10, a12
    and a13, a13, a3
    xor a10, a10, a13
    xor a12, a12, a13
    s32i a14, a4, \off
    s32i a15, a5, \off
    s32i a12, a8, \off
    s32i a10, a9, \off
    .endr
    RETURN
    .size sharkssl_x25519_prepare_s3, .-sharkssl_x25519_prepare_s3

    .p2align 2
    .global sharkssl_x25519_sumdiff_s3
    .type sharkssl_x25519_sumdiff_s3, @function
sharkssl_x25519_sumdiff_s3:
    ENTER_FUNC
    .irp off,0,4,8,12,16,20,24,28,32,36
    l32i a6, a4, \off
    l32i a7, a5, \off
    add a8, a6, a7
    sub a6, a6, a7
    s32i a8, a2, \off
    s32i a6, a3, \off
    .endr
    RETURN
    .size sharkssl_x25519_sumdiff_s3, .-sharkssl_x25519_sumdiff_s3

    .macro LIMB offset, width
    l32i a7, a3, \offset
    mulsh a8, a7, a4
    mull a7, a7, a4
    /**
     * Add the incoming signed carry and the rounding bias. Their sum
     * fits one signed word. Add its sign and the unsigned carry to hi.
     */
    slli a9, a5, (\width-1)
    add a6, a6, a9
    srai a10, a6, 31
    add a7, a7, a6
    saltu a11, a7, a6
    add a8, a8, a10
    add a8, a8, a11
    ssai \width
    src a6, a8, a7
    slli a7, a7, (32-\width)
    srli a7, a7, (32-\width)
    sub a7, a7, a9
    s32i a7, a2, \offset
    .endm

    .p2align 2
    .global sharkssl_x25519_mul121666_s3
    .type sharkssl_x25519_mul121666_s3, @function
sharkssl_x25519_mul121666_s3:
    ENTER_FUNC
    l32r a4, .Lfactor
    movi a5, 1
    movi a6, 0
    .irp offset,0,8,16,24,32
    LIMB \offset, 26
    LIMB (\offset+4), 25
    .endr
    /* Top carry fits 18 bits. Fold into limb zero, then recenter it. */
    movi a4, 19
    mull a6, a6, a4
    l32i a7, a2, 0
    slli a9, a5, 25
    add a7, a7, a6
    add a6, a7, a9
    srai a6, a6, 26
    slli a9, a6, 26
    sub a7, a7, a9
    s32i a7, a2, 0
    l32i a8, a2, 4
    add a8, a8, a6
    s32i a8, a2, 4
    RETURN
    .size sharkssl_x25519_mul121666_s3, .-sharkssl_x25519_mul121666_s3

    /**
     * Keep left limbs 1 through 9 in a6..a14 and limb zero on the stack. Right
     * limbs that wrap around bit 255 are prescaled by 19 on the stack.
     * a5:a15 is the signed column sum and then the rounded carry.
     */
    .macro PROD_ENTER
#if defined(__XTENSA_CALL0_ABI__)
    addi sp, sp, -128
    s32i a12, sp, 112
    s32i a13, sp, 116
    s32i a14, sp, 120
    s32i a15, sp, 124
#else
    entry sp, 128
#endif
    s32i a2, sp, 20
    .endm

    .macro RIGHT slot, index, scale
    l32i a2, a4, (\index*4)
    .if \scale != 1
    movi a5, \scale
    mull a2, a2, a5
    .endif
    s32i a2, sp, \slot
    .endm

    .macro TERM left, right, twice=0
    l32i a2, sp, \right
    .ifc \left,fzero
    l32i a3, sp, 16
    .if \twice
    slli a3, a3, 1
    .endif
    mulsh a4, a3, a2
    mull a3, a3, a2
    .else
    .if \twice
    slli a3, \left, 1
    mulsh a4, a3, a2
    mull a3, a3, a2
    .else
    mulsh a4, \left, a2
    mull a3, \left, a2
    .endif
    .endif
    add a15, a15, a3
    saltu a3, a15, a3
    add a5, a5, a4
    add a5, a5, a3
    .endm

    .macro ROUND_CARRY width, off
    movi a2, 1
    slli a2, a2, (\width-1)
    add a15, a15, a2
    saltu a3, a15, a2
    add a5, a5, a3
    slli a3, a15, (32-\width)
    srli a3, a3, (32-\width)
    sub a3, a3, a2
    l32i a4, sp, 20
    s32i a3, a4, \off
    ssai \width
    src a15, a5, a15
    srai a5, a5, \width
    .endm

    .macro PROD_RETURN
    /* a15 is the signed carry out of bit 255. */
    movi a2, 19
    mulsh a5, a15, a2
    mull a15, a15, a2
    l32i a4, sp, 20
    l32i a3, a4, 0
    movi a2, 1
    slli a2, a2, 25
    add a3, a3, a2
    add a15, a15, a3
    saltu a3, a15, a3
    add a5, a5, a3
    ssai 26
    src a3, a5, a15
    slli a15, a15, 6
    srli a15, a15, 6
    sub a15, a15, a2
    s32i a15, a4, 0
    l32i a2, a4, 4
    add a2, a2, a3
    s32i a2, a4, 4
    movi a3, 0
    s32i a3, sp, 16
    .irp off,24,28,32,36,40,44,48,52,56,60,64,68,72,76,80,84,88,92,96
    s32i a3, sp, \off
    .endr
#if defined(__XTENSA_CALL0_ABI__)
    l32i a12, sp, 112
    l32i a13, sp, 116
    l32i a14, sp, 120
    l32i a15, sp, 124
    addi sp, sp, 64
    addi sp, sp, 64
    ret
#else
    retw
#endif
    .endm

    .p2align 2
    .global sharkssl_x25519_multiply_s3
    .type sharkssl_x25519_multiply_s3, @function
sharkssl_x25519_multiply_s3:
    PROD_ENTER
    .set multiply_g0, 24
    RIGHT multiply_g0, 0, 1
    .set multiply_g9_19, 28
    RIGHT multiply_g9_19, 9, 19
    .set multiply_g8_19, 32
    RIGHT multiply_g8_19, 8, 19
    .set multiply_g7_19, 36
    RIGHT multiply_g7_19, 7, 19
    .set multiply_g6_19, 40
    RIGHT multiply_g6_19, 6, 19
    .set multiply_g5_19, 44
    RIGHT multiply_g5_19, 5, 19
    .set multiply_g4_19, 48
    RIGHT multiply_g4_19, 4, 19
    .set multiply_g3_19, 52
    RIGHT multiply_g3_19, 3, 19
    .set multiply_g2_19, 56
    RIGHT multiply_g2_19, 2, 19
    .set multiply_g1_19, 60
    RIGHT multiply_g1_19, 1, 19
    .set multiply_g1, 64
    RIGHT multiply_g1, 1, 1
    .set multiply_g2, 68
    RIGHT multiply_g2, 2, 1
    .set multiply_g3, 72
    RIGHT multiply_g3, 3, 1
    .set multiply_g4, 76
    RIGHT multiply_g4, 4, 1
    .set multiply_g5, 80
    RIGHT multiply_g5, 5, 1
    .set multiply_g6, 84
    RIGHT multiply_g6, 6, 1
    .set multiply_g7, 88
    RIGHT multiply_g7, 7, 1
    .set multiply_g8, 92
    RIGHT multiply_g8, 8, 1
    .set multiply_g9, 96
    RIGHT multiply_g9, 9, 1
    l32i a5, a3, 0
    s32i a5, sp, 16
    l32i a6, a3, 4
    l32i a7, a3, 8
    l32i a8, a3, 12
    l32i a9, a3, 16
    l32i a10, a3, 20
    l32i a11, a3, 24
    l32i a12, a3, 28
    l32i a13, a3, 32
    l32i a14, a3, 36
    movi a5, 0
    movi a15, 0

    /* Column 0. */
    TERM fzero, multiply_g0
    TERM a6, multiply_g9_19, 1
    TERM a7, multiply_g8_19
    TERM a8, multiply_g7_19, 1
    TERM a9, multiply_g6_19
    TERM a10, multiply_g5_19, 1
    TERM a11, multiply_g4_19
    TERM a12, multiply_g3_19, 1
    TERM a13, multiply_g2_19
    TERM a14, multiply_g1_19, 1
    ROUND_CARRY 26, 0

    /* Column 1. */
    TERM fzero, multiply_g1
    TERM a6, multiply_g0
    TERM a7, multiply_g9_19
    TERM a8, multiply_g8_19
    TERM a9, multiply_g7_19
    TERM a10, multiply_g6_19
    TERM a11, multiply_g5_19
    TERM a12, multiply_g4_19
    TERM a13, multiply_g3_19
    TERM a14, multiply_g2_19
    ROUND_CARRY 25, 4

    /* Column 2. */
    TERM fzero, multiply_g2
    TERM a6, multiply_g1, 1
    TERM a7, multiply_g0
    TERM a8, multiply_g9_19, 1
    TERM a9, multiply_g8_19
    TERM a10, multiply_g7_19, 1
    TERM a11, multiply_g6_19
    TERM a12, multiply_g5_19, 1
    TERM a13, multiply_g4_19
    TERM a14, multiply_g3_19, 1
    ROUND_CARRY 26, 8

    /* Column 3. */
    TERM fzero, multiply_g3
    TERM a6, multiply_g2
    TERM a7, multiply_g1
    TERM a8, multiply_g0
    TERM a9, multiply_g9_19
    TERM a10, multiply_g8_19
    TERM a11, multiply_g7_19
    TERM a12, multiply_g6_19
    TERM a13, multiply_g5_19
    TERM a14, multiply_g4_19
    ROUND_CARRY 25, 12

    /* Column 4. */
    TERM fzero, multiply_g4
    TERM a6, multiply_g3, 1
    TERM a7, multiply_g2
    TERM a8, multiply_g1, 1
    TERM a9, multiply_g0
    TERM a10, multiply_g9_19, 1
    TERM a11, multiply_g8_19
    TERM a12, multiply_g7_19, 1
    TERM a13, multiply_g6_19
    TERM a14, multiply_g5_19, 1
    ROUND_CARRY 26, 16

    /* Column 5. */
    TERM fzero, multiply_g5
    TERM a6, multiply_g4
    TERM a7, multiply_g3
    TERM a8, multiply_g2
    TERM a9, multiply_g1
    TERM a10, multiply_g0
    TERM a11, multiply_g9_19
    TERM a12, multiply_g8_19
    TERM a13, multiply_g7_19
    TERM a14, multiply_g6_19
    ROUND_CARRY 25, 20

    /* Column 6. */
    TERM fzero, multiply_g6
    TERM a6, multiply_g5, 1
    TERM a7, multiply_g4
    TERM a8, multiply_g3, 1
    TERM a9, multiply_g2
    TERM a10, multiply_g1, 1
    TERM a11, multiply_g0
    TERM a12, multiply_g9_19, 1
    TERM a13, multiply_g8_19
    TERM a14, multiply_g7_19, 1
    ROUND_CARRY 26, 24

    /* Column 7. */
    TERM fzero, multiply_g7
    TERM a6, multiply_g6
    TERM a7, multiply_g5
    TERM a8, multiply_g4
    TERM a9, multiply_g3
    TERM a10, multiply_g2
    TERM a11, multiply_g1
    TERM a12, multiply_g0
    TERM a13, multiply_g9_19
    TERM a14, multiply_g8_19
    ROUND_CARRY 25, 28

    /* Column 8. */
    TERM fzero, multiply_g8
    TERM a6, multiply_g7, 1
    TERM a7, multiply_g6
    TERM a8, multiply_g5, 1
    TERM a9, multiply_g4
    TERM a10, multiply_g3, 1
    TERM a11, multiply_g2
    TERM a12, multiply_g1, 1
    TERM a13, multiply_g0
    TERM a14, multiply_g9_19, 1
    ROUND_CARRY 26, 32

    /* Column 9. */
    TERM fzero, multiply_g9
    TERM a6, multiply_g8
    TERM a7, multiply_g7
    TERM a8, multiply_g6
    TERM a9, multiply_g5
    TERM a10, multiply_g4
    TERM a11, multiply_g3
    TERM a12, multiply_g2
    TERM a13, multiply_g1
    TERM a14, multiply_g0
    ROUND_CARRY 25, 36
    PROD_RETURN
    .size sharkssl_x25519_multiply_s3, .-sharkssl_x25519_multiply_s3

    .p2align 2
    .global sharkssl_x25519_square_s3
    .type sharkssl_x25519_square_s3, @function
sharkssl_x25519_square_s3:
    PROD_ENTER
    mov a4, a3
    .set square_f0, 24
    RIGHT square_f0, 0, 1
    .set square_f9_38, 28
    RIGHT square_f9_38, 9, 38
    .set square_f8_19, 32
    RIGHT square_f8_19, 8, 19
    .set square_f7_38, 36
    RIGHT square_f7_38, 7, 38
    .set square_f6_19, 40
    RIGHT square_f6_19, 6, 19
    .set square_f5_38, 44
    RIGHT square_f5_38, 5, 38
    .set square_f1, 48
    RIGHT square_f1, 1, 1
    .set square_f2, 52
    RIGHT square_f2, 2, 1
    .set square_f3, 56
    RIGHT square_f3, 3, 1
    .set square_f4, 60
    RIGHT square_f4, 4, 1
    .set square_f3_2, 64
    RIGHT square_f3_2, 3, 2
    .set square_f5, 68
    RIGHT square_f5, 5, 1
    .set square_f6, 72
    RIGHT square_f6, 6, 1
    .set square_f5_2, 76
    RIGHT square_f5_2, 5, 2
    .set square_f7, 80
    RIGHT square_f7, 7, 1
    .set square_f8, 84
    RIGHT square_f8, 8, 1
    .set square_f7_2, 88
    RIGHT square_f7_2, 7, 2
    .set square_f9, 92
    RIGHT square_f9, 9, 1
    l32i a5, a3, 0
    s32i a5, sp, 16
    l32i a6, a3, 4
    l32i a7, a3, 8
    l32i a8, a3, 12
    l32i a9, a3, 16
    l32i a10, a3, 20
    l32i a11, a3, 24
    l32i a12, a3, 28
    l32i a13, a3, 32
    l32i a14, a3, 36
    movi a5, 0
    movi a15, 0

    /* Column 0. */
    TERM fzero, square_f0
    TERM a6, square_f9_38, 1
    TERM a7, square_f8_19, 1
    TERM a8, square_f7_38, 1
    TERM a9, square_f6_19, 1
    TERM a10, square_f5_38
    ROUND_CARRY 26, 0

    /* Column 1. */
    TERM fzero, square_f1, 1
    TERM a7, square_f9_38
    TERM a8, square_f8_19, 1
    TERM a9, square_f7_38
    TERM a10, square_f6_19, 1
    ROUND_CARRY 25, 4

    /* Column 2. */
    TERM fzero, square_f2, 1
    TERM a6, square_f1, 1
    TERM a8, square_f9_38, 1
    TERM a9, square_f8_19, 1
    TERM a10, square_f7_38, 1
    TERM a11, square_f6_19
    ROUND_CARRY 26, 8

    /* Column 3. */
    TERM fzero, square_f3, 1
    TERM a6, square_f2, 1
    TERM a9, square_f9_38
    TERM a10, square_f8_19, 1
    TERM a11, square_f7_38
    ROUND_CARRY 25, 12

    /* Column 4. */
    TERM fzero, square_f4, 1
    TERM a6, square_f3_2, 1
    TERM a7, square_f2
    TERM a10, square_f9_38, 1
    TERM a11, square_f8_19, 1
    TERM a12, square_f7_38
    ROUND_CARRY 26, 16

    /* Column 5. */
    TERM fzero, square_f5, 1
    TERM a6, square_f4, 1
    TERM a7, square_f3, 1
    TERM a11, square_f9_38
    TERM a12, square_f8_19, 1
    ROUND_CARRY 25, 20

    /* Column 6. */
    TERM fzero, square_f6, 1
    TERM a6, square_f5_2, 1
    TERM a7, square_f4, 1
    TERM a8, square_f3, 1
    TERM a12, square_f9_38, 1
    TERM a13, square_f8_19
    ROUND_CARRY 26, 24

    /* Column 7. */
    TERM fzero, square_f7, 1
    TERM a6, square_f6, 1
    TERM a7, square_f5, 1
    TERM a8, square_f4, 1
    TERM a13, square_f9_38
    ROUND_CARRY 25, 28

    /* Column 8. */
    TERM fzero, square_f8, 1
    TERM a6, square_f7_2, 1
    TERM a7, square_f6, 1
    TERM a8, square_f5_2, 1
    TERM a9, square_f4
    TERM a14, square_f9_38
    ROUND_CARRY 26, 32

    /* Column 9. */
    TERM fzero, square_f9, 1
    TERM a6, square_f8, 1
    TERM a7, square_f7, 1
    TERM a8, square_f6, 1
    TERM a9, square_f5, 1
    ROUND_CARRY 25, 36
    PROD_RETURN
    .size sharkssl_x25519_square_s3, .-sharkssl_x25519_square_s3
#endif
