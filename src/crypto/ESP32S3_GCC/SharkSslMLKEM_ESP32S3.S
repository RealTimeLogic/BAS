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
 *   $Id: SharkSslMLKEM_ESP32S3.S 6880 2026-11-21 22:24:58Z gianluca $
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
 * FIPS 203 Algorithms 9-12. Transform inputs and outputs are canonical.
 * For each nonnegative product or dot product x <= 2*3328^2+3328,
 * floor(ceil(x/2)*315/2^19) is floor(x/3329) or one greater:
 * 315*3329 = 2^20+59. The sign mask adds q back for an overestimate.
 * The addresses and branches depend only on stage, group and operation. 
 */
/* The low 16 bytes are scratch. Call0 preserves a12-a15 explicitly. */
.macro MLK_ENTER
#if defined(__XTENSA_CALL0_ABI__)
        addi sp, sp, -32
        s32i a12, sp, 16
        s32i a13, sp, 20
        s32i a14, sp, 24
        s32i a15, sp, 28
#else
        entry sp, 48
#endif
.endm
.macro MLK_RETURN
#if defined(__XTENSA_CALL0_ABI__)
        l32i a12, sp, 16
        l32i a13, sp, 20
        l32i a14, sp, 24
        l32i a15, sp, 28
        addi sp, sp, 32
        ret
#else
        retw
#endif
.endm
	.text
	.literal_position
	.literal .Lproduct_q, 3329
	.align	4
.global sharkssl_mlkem_mul, sharkssl_mlkem_mac
.type sharkssl_mlkem_mul, @function
.type sharkssl_mlkem_mac, @function
sharkssl_mlkem_mul:
        MLK_ENTER
        movi a6, 0
        j base_product
sharkssl_mlkem_mac:
        MLK_ENTER
        movi a6, 1
base_product:
	l32r	a15, .Lproduct_q
	mov.n	a7, a5
	movi.n	a14, 0
	mov.n	a5, a6
	movi	a6, 0x80
factor_pair:
	extui	a8, a14, 2, 16
	addx2	a8, a8, a7
	l16ui	a10, a8, 128
	movi.n	a8, 2
	l16ui	a11, a4, 2
	and	a8, a14, a8
	sub	a9, a15, a10
	movnez	a10, a9, a8
	mull	a10, a10, a11
	l16ui	a9, a3, 0
	addi.n	a8, a10, 1
	srli	a8, a8, 1
	addx4	a8, a8, a8
	slli	a12, a8, 6
	sub	a12, a12, a8
	extui	a12, a12, 19, 13
	addx2	a8, a12, a12
	addx4	a8, a8, a12
	slli	a8, a8, 8
	add.n	a8, a8, a12
	sub	a13, a10, a8
	srai	a8, a13, 31
	l16ui	a10, a3, 2
	l16ui	a12, a4, 0
	and	a8, a8, a15
	add.n	a8, a8, a13
	mull	a8, a8, a10
	mul16u	a13, a9, a12
	mul16u	a10, a10, a12
	mul16u	a9, a9, a11
	add.n	a8, a8, a13
	add.n	a9, a9, a10
	beqz.n	a5, store_pair
	l16ui	a11, a2, 0
	l16ui	a10, a2, 2
	add.n	a8, a8, a11
	add.n	a9, a9, a10
store_pair:
	addi.n	a13, a8, 1
	addi.n	a12, a9, 1
	srli	a13, a13, 1
	srli	a12, a12, 1
	addx4	a13, a13, a13
	addx4	a12, a12, a12
	slli	a11, a13, 6
	slli	a10, a12, 6
	sub	a11, a11, a13
	sub	a10, a10, a12
	extui	a11, a11, 19, 13
	extui	a10, a10, 19, 13
	addx2	a13, a11, a11
	addx2	a12, a10, a10
	addx4	a13, a13, a11
	addx4	a12, a12, a10
	slli	a13, a13, 8
	slli	a12, a12, 8
	add.n	a11, a13, a11
	add.n	a10, a12, a10
	sub	a8, a8, a11
	sub	a9, a9, a10
	srai	a11, a8, 31
	srai	a10, a9, 31
	and	a11, a11, a15
	and	a10, a10, a15
	add.n	a11, a11, a8
	add.n	a8, a10, a9
	s16i	a11, a2, 0
	s16i	a8, a2, 2
	addi.n	a14, a14, 2
	addi.n	a2, a2, 4
	addi.n	a3, a3, 4
	addi.n	a4, a4, 4
	addi.n	a6, a6, -1
	bnez.n	a6, factor_pair
	MLK_RETURN

.section .rodata.sharkssl_mlkem,"a",@progbits
.p2align 2
.globl sharkssl_mlkem_roots
sharkssl_mlkem_roots:
#define MLK_ROOT(v) .short v
#include "../SharkSslMLKEMRoots.inc"
.section .note.GNU-stack,"",@progbits
