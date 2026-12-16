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
 *   $Id: SharkSslBigInt_ESP32S3.S 7164 2026-12-12 22:14:05Z gianluca $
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
 * Add a scalar multiple to an array of native words, most significant
 * first. Both pointers start one past the least significant word.
 * Only the public limb count controls branches.
 */
#include "../../../inc/SharkSSL_cfg.h"
#if SHARKSSL_OPTIMIZED_BIGINT_ASM || SHARKSSL_ECC_P256_ASM || SHARKSSL_ECC_P384_ASM
#include <xtensa/config/core-isa.h>
#if (!XCHAL_HAVE_MUL32_HIGH) || XCHAL_HAVE_BE
#error The ESP32-S3 backend requires little-endian Xtensa with MUL32_HIGH
#endif

    .macro ENTER_FUNC
#if !defined(__XTENSA_CALL0_ABI__)
    entry sp, 32
#endif
    .endm

    .macro RETURN
#if defined(__XTENSA_CALL0_ABI__)
    ret
#else
    retw
#endif
    .endm

    .macro MAC offset
    l32i    a7, a3, \offset
    l32i    a8, a2, \offset
    muluh   a9, a7, a5
    mull    a7, a7, a5
    add     a8, a8, a6
    saltu   a6, a8, a6
    add     a6, a6, a9
    add     a7, a7, a8
    saltu   a8, a7, a8
    add     a6, a6, a8
    s32i    a7, a2, \offset
    .endm

    .text
    .p2align 2
    .global sharkssl_muladd_words
    .type sharkssl_muladd_words, @function
sharkssl_muladd_words:
    ENTER_FUNC
    movi    a6, 0
    blti    a4, 4, .Lmaw_tail
.Lmaw_four:
    addi    a2, a2, -16
    addi    a3, a3, -16
    MAC 12
    MAC 8
    MAC 4
    MAC 0
    addi    a4, a4, -4
    bgei    a4, 4, .Lmaw_four
.Lmaw_tail:
    beqz    a4, .Lmaw_done
.Lmaw_single:
    addi    a2, a2, -4
    addi    a3, a3, -4
    MAC 0
    addi    a4, a4, -1
    bnez    a4, .Lmaw_single
.Lmaw_done:
    mov     a2, a6
    RETURN
    .size sharkssl_muladd_words, .-sharkssl_muladd_words


#if defined(ESP_PLATFORM)
#include "sdkconfig.h"
#endif

#if SHARKSSL_ECC_P256_ASM || SHARKSSL_ECC_P384_ASM
#if defined(ESP_PLATFORM) && defined(CONFIG_IDF_TARGET_ESP32S3) && CONFIG_IDF_TARGET_ESP32S3
    /**
     * The two operands have opposite digit orders in the Q registers.
     * For column k, align the second operand so lane i multiplies
     * digits a[i] and b[k-i]. Each VMULAS accumulates eight unsigned
     * products. Even for P-384 the column sum including its incoming
     * carry is below 24*2^32, well within the signed 40-bit ACCX range.
     */
    .macro FIELD_PACK n, chunk, qa, qb
    .irp i,0,1,2,3
    l32i    a6, a3, (4*(\n-1-4*\chunk-\i))
    s32i    a6, a5, (4*\i)
    .endr
    ee.vld.128.ip \qa, a5, 0
    .irp i,0,1,2,3
    l32i    a6, a4, (4*(4*\chunk+\i))
    src     a6, a6, a6
    s32i    a6, a5, (4*\i)
    .endr
    ee.vld.128.ip \qb, a5, 0
    .endm

    .macro FIELD_DOT qa, lower, upper
    ee.src.q q7, \lower, \upper
    ee.vmulas.u16.accx \qa, q7
    .endm

    /**
     * Eight successive columns share the same source registers.
     * q6 supplies zero digits beyond either end of the operand.
     */
    .macro FIELD_DIGIT lo0, hi0, lo1, hi1, lo2, hi2, offset
    wur.sar_byte a3
    .ifnc \lo0\hi0,q6q6
    FIELD_DOT q0, \lo0, \hi0
    .endif
    .ifnc \lo1\hi1,q6q6
    FIELD_DOT q1, \lo1, \hi1
    .endif
    .ifnc \lo2\hi2,q6q6
    FIELD_DOT q2, \lo2, \hi2
    .endif
    rur.accx_0 a6
    ee.srs.accx a7, a8, 0
    s16i    a6, a2, \offset
    addi    a3, a3, -2
    .endm

    .macro FIELD_GROUP lo0, hi0, lo1=q6, hi1=q6, lo2=q6, hi2=q6
    movi    a3, 14
    movi    a4, 4
.Ldot\@:
    FIELD_DIGIT \lo0, \hi0, \lo1, \hi1, \lo2, \hi2, 0
    FIELD_DIGIT \lo0, \hi0, \lo1, \hi1, \lo2, \hi2, 2
    addi    a2, a2, -4
    addi    a4, a4, -1
    bnez    a4, .Ldot\@
    .endm

    .macro FIELD_PRODUCT name, n
    .p2align 2
    .global \name
    .type \name, @function
\name:
    ENTER_FUNC
    /* Stage aligned vector loads inside the still-unused product. */
    addi    a5, a2, 15
    movi    a6, -16
    and     a5, a5, a6
    ssai    16
    FIELD_PACK \n, 0, q0, q3
    FIELD_PACK \n, 1, q1, q4
    .if \n == 12
    FIELD_PACK \n, 2, q2, q5
    .endif
    ee.zero.q q6
    ee.zero.accx
    movi    a8, 16
    addi    a2, a2, (8*\n-4)
    .if \n == 8
    FIELD_GROUP q4,q6
    FIELD_GROUP q3,q4, q4,q6
    FIELD_GROUP q6,q3, q3,q4
    FIELD_GROUP q6,q6, q6,q3
    .else
    FIELD_GROUP q5,q6
    FIELD_GROUP q4,q5, q5,q6
    FIELD_GROUP q3,q4, q4,q5, q5,q6
    FIELD_GROUP q6,q3, q3,q4, q4,q5
    FIELD_GROUP q6,q6, q6,q3, q3,q4
    FIELD_GROUP q6,q6, q6,q6, q6,q3
    .endif
    .irp qr,q0,q1,q3,q4,q7
    ee.zero.q \qr
    .endr
    .if \n == 12
    ee.zero.q q2
    ee.zero.q q5
    .endif
    RETURN
    .size \name, .-\name
    .endm

    #if SHARKSSL_ECC_P256_ASM
    FIELD_PRODUCT sharkssl_p256_product_xtensa, 8
    #endif
    #if SHARKSSL_ECC_P384_ASM
    FIELD_PRODUCT sharkssl_p384_product_xtensa, 12
    #endif
#endif

    /**
     * The product is MSW first, each limb little endian. Fold its upper
     * half using the sparse prime relation, one 16-bit lane at a time.
     * Signed column sums fit in 32 bits. Cache the eight most frequently
     * reused high limbs in registers. a13 is zero for the upper lane and
     * eight for the lower lane, supplying the column biases of -8*(R-p).
     */
    .macro FIELD_TERM op, limb
    .if \limb == 0
    \op     a14, a14, a6
    .elseif \limb == 1
    \op     a14, a14, a7
    .elseif \limb == 2
    \op     a14, a14, a8
    .elseif \limb == 3
    \op     a14, a14, a9
    .elseif \limb == 4
    \op     a14, a14, a10
    .elseif \limb == 5
    \op     a14, a14, a11
    .elseif \limb == 6
    \op     a14, a14, a12
    .elseif \limb == 7
    \op     a14, a14, a4
    .else
    l16ui   a15, a3, (4*\limb)
    \op     a14, a14, a15
    .endif
    .endm

    .macro FIELD_COLUMN n, index, plus, minus, bias=0
    l16ui   a14, a3, (4*(\n+\index))
    .irp limb,\plus
    FIELD_TERM add, \limb
    .endr
    .irp limb,\minus
    FIELD_TERM sub, \limb
    .endr
    .if \bias < 0
    sub     a14, a14, a13
    .elseif \bias > 0
    add     a14, a14, a13
    .endif
    s32i    a14, a5, (4*\index)
    .endm

    /* Update the borrow of L - (R-m*C), from least significant limb up. */
    .macro FIELD_COMPARE index, threshold
    l32i    a7, a2, (4*\index)
    saltu   a8, a7, \threshold
    xor     a7, a7, \threshold
    movnez  a6, a8, a7
    .endm

    .macro FIELD_ADD index, amount
    l32i    a7, a2, (4*\index)
    add     a8, a7, \amount
    saltu   a6, a8, a7
    s32i    a8, a2, (4*\index)
    .endm

    .macro FIELD_SUB index, amount
    l32i    a7, a2, (4*\index)
    sub     a8, a7, \amount
    saltu   a6, a7, \amount
    s32i    a8, a2, (4*\index)
    .endm

    .macro FIELD_REDUCE name, n
    .p2align 2
    .global \name
    .type \name, @function
\name:
    ENTER_FUNC
#if defined(__XTENSA_CALL0_ABI__)
    addi    sp, sp, -16
    s32i    a12, sp, 0
    s32i    a13, sp, 4
    s32i    a14, sp, 8
    s32i    a15, sp, 12
#endif
    movi    a13, 0
    addi    a3, a3, 2
    mov     a5, a2
.Llane\@:
    l16ui   a6, a3, 0
    l16ui   a7, a3, 4
    l16ui   a8, a3, 8
    l16ui   a9, a3, 12
    l16ui   a10, a3, 16
    l16ui   a11, a3, 20
    l16ui   a12, a3, 24
    l16ui   a4, a3, 28
    .if \n == 8
    FIELD_COLUMN 8, 7, "7,6", "4,3,2,1", -1
    FIELD_COLUMN 8, 6, "6,5", "3,2,1,0"
    FIELD_COLUMN 8, 5, "5,4", "2,1,0"
    FIELD_COLUMN 8, 4, "4,4,3,3,2", "7,6,0", 1
    FIELD_COLUMN 8, 3, "3,3,2,2,1", "6,5"
    FIELD_COLUMN 8, 2, "2,2,1,1,0", "5,4"
    FIELD_COLUMN 8, 1, "2,1,1,1,0,0", "7,6", 1
    FIELD_COLUMN 8, 0, "7,0,0,0", "5,4,3,2", -1
    .else
    FIELD_COLUMN 12, 11, "11,3,2", "0", -1
    FIELD_COLUMN 12, 10, "10,1,0", "11,3", 1
    FIELD_COLUMN 12,  9, "9,0", "10,2"
    FIELD_COLUMN 12,  8, "11,8,3,2", "9,1,0", -1
    FIELD_COLUMN 12,  7, "11,10,7,3,2,2,1", "8,0,0", -1
    FIELD_COLUMN 12,  6, "10,9,6,2,1,1,0", "7"
    FIELD_COLUMN 12,  5, "9,8,5,1,0,0", "6"
    FIELD_COLUMN 12,  4, "8,7,4,0", "5"
    FIELD_COLUMN 12,  3, "7,6,3", "4"
    FIELD_COLUMN 12,  2, "6,5,2", "3"
    FIELD_COLUMN 12,  1, "5,4,1", "2"
    FIELD_COLUMN 12,  0, "4,3,0", "1"
    .endif
    bnez    a13, .Lcombine\@
    addi    a3, a3, -2
    addi    a5, a3, (4*\n)
    movi    a13, 8
    j       .Llane\@

    /* Upper sums are in r. Lower sums reuse the consumed product limbs. */
.Lcombine\@:
    addi    a5, a5, (4*(\n-1))
    addi    a4, a2, (4*(\n-1))
    movi    a6, 0
    movi    a3, \n
.Lcarry\@:
    l32i    a7, a5, 0
    l32i    a9, a4, 0
    add     a7, a7, a6
    srai    a8, a7, 16
    add     a9, a9, a8
    srai    a6, a9, 16
    s16i    a7, a4, 0
    s16i    a9, a4, 2
    addi    a4, a4, -4
    addi    a5, a5, -4
    addi    a3, a3, -1
    bnez    a3, .Lcarry\@

    /**
     * With R = 2^(32*n) and C = R-p, the biased sum is L+h*R.
     * The top column bounds give 4 <= m = h+9 <= 14. Consequently
     * 0 <= L+(m-1)*C < 2*p. Add m*C if L >= R-m*C, (m-1)*C
     * otherwise. Discarding the high word gives the canonical residue.
     */
    addi    a4, a6, 9
    neg     a3, a4
    addi    a5, a4, -1
    movi    a9, -1
    movi    a10, 0
    movi    a6, 0
    .if \n == 8
    /* R-m*C, MSW first, is [-m,m,0,0,m-1,-1,-1,-m]. */
    FIELD_COMPARE 7, a3
    FIELD_COMPARE 6, a9
    FIELD_COMPARE 5, a9
    FIELD_COMPARE 4, a5
    FIELD_COMPARE 3, a10
    FIELD_COMPARE 2, a10
    FIELD_COMPARE 1, a4
    FIELD_COMPARE 0, a3
    sub     a4, a4, a6
    /* C = B^7-B^6-B^3+1, B = 2^32. */
    FIELD_ADD 7, a4
    FIELD_ADD 6, a6
    FIELD_ADD 5, a6
    sub     a6, a4, a6
    FIELD_SUB 4, a6
    FIELD_SUB 3, a6
    FIELD_SUB 2, a6
    add     a6, a4, a6
    FIELD_SUB 1, a6
    sub     a6, a4, a6
    .else
    /* R-m*C has seven leading -1 words, then -m-1,-m,0,m-1,-m. */
    FIELD_COMPARE 11, a3
    FIELD_COMPARE 10, a5
    FIELD_COMPARE 9, a10
    FIELD_COMPARE 8, a3
    addi    a3, a3, -1
    FIELD_COMPARE 7, a3
    .irp index,6,5,4,3,2,1,0
    FIELD_COMPARE \index, a9
    .endr
    sub     a4, a4, a6
    /* C = B^4+B^3-B+1. */
    FIELD_ADD 11, a4
    sub     a6, a4, a6
    FIELD_SUB 10, a6
    FIELD_SUB 9, a6
    sub     a6, a4, a6
    FIELD_ADD 8, a6
    add     a6, a4, a6
    .irp index,7,6,5,4,3,2,1
    FIELD_ADD \index, a6
    .endr
    .endif
    l32i    a7, a2, 0
    add     a7, a7, a6
    s32i    a7, a2, 0
#if defined(__XTENSA_CALL0_ABI__)
    l32i    a12, sp, 0
    l32i    a13, sp, 4
    l32i    a14, sp, 8
    l32i    a15, sp, 12
    addi    sp, sp, 16
#endif
    RETURN
    .size \name, .-\name
    .endm

    #if SHARKSSL_ECC_P256_ASM
    FIELD_REDUCE sharkssl_p256_reduce_xtensa, 8
    #endif
    #if SHARKSSL_ECC_P384_ASM
    FIELD_REDUCE sharkssl_p384_reduce_xtensa, 12
    #endif
#endif

#if SHARKSSL_OPTIMIZED_BIGINT_ASM
    .p2align 2
    .global SharkSslBigInt_add
    .type SharkSslBigInt_add, @function
SharkSslBigInt_add:
    ENTER_FUNC
    l16ui   a4, a2, 8
    l16ui   a5, a3, 8
    l32i    a2, a2, 4
    l32i    a3, a3, 4
    addx4   a2, a4, a2
    addx4   a3, a5, a3
    minu    a5, a4, a5
    sub     a4, a4, a5
    movi    a6, 0
    beqz    a5, 2f
1:
    addi    a2, a2, -4
    addi    a3, a3, -4
    l32i    a7, a2, 0
    l32i    a8, a3, 0
    add     a9, a7, a8
    saltu   a8, a9, a8
    add     a7, a9, a6
    saltu   a6, a7, a9
    or      a6, a6, a8
    s32i    a7, a2, 0
    addi    a5, a5, -1
    bnez    a5, 1b
2:
    beqz    a4, 4f
3:
    addi    a2, a2, -4
    l32i    a7, a2, 0
    add     a8, a7, a6
    saltu   a6, a8, a7
    s32i    a8, a2, 0
    addi    a4, a4, -1
    bnez    a4, 3b
4:
    mov     a2, a6
    RETURN
    .size SharkSslBigInt_add, .-SharkSslBigInt_add

    .p2align 2
    .global SharkSslBigInt_sub
    .type SharkSslBigInt_sub, @function
SharkSslBigInt_sub:
    ENTER_FUNC
    l16ui   a4, a2, 8
    l16ui   a5, a3, 8
    l32i    a2, a2, 4
    l32i    a3, a3, 4
    addx4   a2, a4, a2
    addx4   a3, a5, a3
    minu    a5, a4, a5
    sub     a4, a4, a5
    movi    a6, 0
    beqz    a5, 2f
1:
    addi    a2, a2, -4
    addi    a3, a3, -4
    l32i    a7, a2, 0
    l32i    a8, a3, 0
    sub     a9, a7, a8
    saltu   a8, a7, a8
    sub     a7, a9, a6
    saltu   a6, a9, a6
    or      a6, a6, a8
    s32i    a7, a2, 0
    addi    a5, a5, -1
    bnez    a5, 1b
2:
    beqz    a4, 4f
3:
    addi    a2, a2, -4
    l32i    a7, a2, 0
    sub     a8, a7, a6
    saltu   a6, a7, a6
    s32i    a8, a2, 0
    addi    a4, a4, -1
    bnez    a4, 3b
4:
    neg     a2, a6
    RETURN
    .size SharkSslBigInt_sub, .-SharkSslBigInt_sub

    .p2align 2
    .global SharkSslBigInt_shiftr
    .type SharkSslBigInt_shiftr, @function
SharkSslBigInt_shiftr:
    ENTER_FUNC
    l16ui   a3, a2, 8
    l32i    a2, a2, 4
    movi    a4, 0
    beqz    a3, 2f
1:
    l32i    a5, a2, 0
    srli    a6, a5, 1
    or      a6, a6, a4
    slli    a4, a5, 31
    s32i    a6, a2, 0
    addi    a2, a2, 4
    addi    a3, a3, -1
    bnez    a3, 1b
2:
    RETURN
    .size SharkSslBigInt_shiftr, .-SharkSslBigInt_shiftr
#endif
#endif
