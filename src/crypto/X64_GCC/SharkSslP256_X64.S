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
 *   $Id: SharkSslP256_X64.S 7219 2026-12-18 09:17:09Z gianluca $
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
 * Original P-256 field arithmetic from the modulus in NIST SP 800-186,
 * p = 2^256 - 2^224 + 2^192 + 2^96 - 1.
 * https://doi.org/10.6028/NIST.SP.800-186
 * No third-party implementation is used.
 *
 * Raw operands/results: eight native U32 words, most significant first,
 * canonical in [0,p) for the field. For the order product a*b < n*R.
 * The full inputs are loaded before output stores:
 * r == a, r == b and a == b work. All schedules/addresses are fixed.
 * Multiply uses BMI2 MULX and RORX. The caller must probe BMI2 first.
 * Add/sub only use baseline x64 instructions. No vector state is used.
 *
 * Product uses four U64 limbs. Reduction treats it as 16 radix-2^32
 * digits. For b=2^32, fold b^8 = b^7 - b^6 - b^3 + 1. The signed
 * coefficients, including the low half, have bounds in units of b-1
 * [-4,3], [-4,3], [-3,3], [-3,6], [-2,6], [-2,6], [-2,7], [-4,5].
 * The folded value F satisfies -4R <= F < 6R for
 * R=2^256 and Q=R-p. Since 13Q<R, adding 6p gives R<F+6p<12R.
 * Its high limb c is in [1,11]. Fold L+cQ once; the nonnegative
 * result is below R+11Q<2p. One extended subtraction of p, including
 * the final carry limb, gives the canonical representative.
 *
 * The fixed scratch is erased, working registers cleared, and caller's
 * nonvolatile registers restored. This is not power/EM countermeasure.
 */
.intel_syntax noprefix
.text

/**
 * After the first product row, add odd then even columns. Each pass
 * adds non-overlapping MULX pairs with a single carry chain.
 */
.macro P256_ROW disp, w0, w1, w2, w3, w4
   rorx rdx, QWORD PTR [rcx + \disp], 32
   mulx rdi, rax, rbp
   add \w1, rax
   adc \w2, rdi
   mulx \w4, rax, r15
   adc \w3, rax
   adc \w4, 0
   mulx rdi, rax, rbx
   add \w0, rax
   adc \w1, rdi
   mulx rdi, rax, rsi
   adc \w2, rax
   adc \w3, rdi
   adc \w4, 0
.endm

/**
 * RORX preserves the comparison of the public operand pointers.
 * R8..R15 hold the full product, low limb first.
 */
.macro P256_PRODUCT
   mov QWORD PTR [rsp], rdi
   cmp rsi, rcx
   rorx rbx, QWORD PTR [rsi + 24], 32
   rorx rbp, QWORD PTR [rsi + 16], 32
   rorx r15, QWORD PTR [rsi], 32
   rorx rsi, QWORD PTR [rsi + 8], 32
   je .Lp256_square\@

   rorx rdx, QWORD PTR [rcx + 24], 32
   mulx r9, r8, rbx
   mulx r10, rax, rbp
   add r9, rax
   mulx r11, rax, rsi
   adc r10, rax
   mulx r12, rax, r15
   adc r11, rax
   adc r12, 0

   P256_ROW 16, r9, r10, r11, r12, r13
   P256_ROW 8, r10, r11, r12, r13, r14
   P256_ROW 0, r11, r12, r13, r14, r15
   jmp .Lp256_product_done\@

.Lp256_square\@:
/* Double the six cross-products before adding the diagonal squares. */
   mov rdx, rbx
   mulx r10, r9, rbp
   mulx r11, rax, rsi
   add r10, rax
   mulx r12, rax, r15
   adc r11, rax
   adc r12, 0
   mov rdx, rbp
   mulx rcx, rax, rsi
   mulx r13, rdi, r15
   add r11, rax
   adc r12, rcx
   adc r13, 0
   add r12, rdi
   adc r13, 0
   mov rdx, rsi
   mulx r14, rax, r15
   add r13, rax
   adc r14, 0

   add r9, r9
   adc r10, r10
   adc r11, r11
   adc r12, r12
   adc r13, r13
   adc r14, r14
   mov ecx, 0
   adc rcx, 0
   mov rdx, rbx
   mulx rax, r8, rdx
   add r9, rax
   mov rdx, rbp
   mulx rdi, rax, rdx
   adc r10, rax
   adc r11, rdi
   mov rdx, rsi
   mulx rdi, rax, rdx
   adc r12, rax
   adc r13, rdi
   mov rdx, r15
   mulx r15, rax, rdx
   adc r14, rax
   adc r15, rcx
.Lp256_product_done\@:
   mov rdi, QWORD PTR [rsp]
.endm

.p2align 4
.globl sharkssl_p256_mulmod64
.hidden sharkssl_p256_mulmod64
.type sharkssl_p256_mulmod64, @function
sharkssl_p256_mulmod64:
   .cfi_startproc
   push rdi
   .cfi_def_cfa_offset 16
   .cfi_offset rdi, -16
   push rsi
   .cfi_def_cfa_offset 24
   .cfi_offset rsi, -24
   push rbx
   .cfi_def_cfa_offset 32
   .cfi_offset rbx, -32
   push rbp
   .cfi_def_cfa_offset 40
   .cfi_offset rbp, -40
   push r12
   .cfi_def_cfa_offset 48
   .cfi_offset r12, -48
   push r13
   .cfi_def_cfa_offset 56
   .cfi_offset r13, -56
   push r14
   .cfi_def_cfa_offset 64
   .cfi_offset r14, -64
   push r15
   .cfi_def_cfa_offset 72
   .cfi_offset r15, -72
   sub rsp, 40
   .cfi_def_cfa_offset 112
   mov rcx, rdx
   P256_PRODUCT

   mov QWORD PTR [rsp + 0], r8
   mov QWORD PTR [rsp + 8], r9
   mov QWORD PTR [rsp + 16], r10
   mov QWORD PTR [rsp + 24], r11
   mov r8d, r12d
   mov r9, r12
   shr r9, 32
   mov r10d, r13d
   mov r11, r13
   shr r11, 32
   mov r12d, r14d
   mov r13, r14
   shr r13, 32
   mov r14d, r15d
   shr r15, 32

/**
 * R8..R15 hold the high digits h0..h7, low digit first. Let
 * A=h0+h1, B=h2+h3, C=h4+h5, D=h6+h7, E=h1+h2, F=h3+h4, G=h5+h6.
 * Folding b^8 = b^7 - b^6 - b^3 + 1 gives the following digits.
 *    d0 = A-F-G       d1 = E-C-D       d2 = B-h5-D    d3 = F-D-d0
 *    d4 = C-d1-h7     d5 = G-d2        d6 = G+2D-A    d7 = h0+3h7-B-C
 */
   lea rax, [r11 + r12]
   lea rbx, [r13 + r14]
   lea rcx, [r12 + r13]
   lea rdx, [r14 + r15]
   lea rsi, [r10 + r11]
   lea rbp, [r9 + r10]
   add r9, r8

   lea r8, [r8 + r15*2]
   add r8, r15
   sub r8, rsi
   sub r8, rcx
   mov r10, rsi
   sub r10, r13
   sub r10, rdx
   mov r13, rbx
   sub r13, r10
   mov rsi, rbp
   sub rsi, rcx
   sub rsi, rdx
   mov r12, rcx
   sub r12, rsi
   sub r12, r15
   lea r14, [rbx + rdx*2]
   sub r14, r9
   sub r9, rax
   sub r9, rbx
   sub rax, rdx
   sub rax, r9

/* Add 6p as 6*(b-1) per digit and 6*(b^3+b^6-b^7). */
/* The even digits are in R9, R10, R12, R14, the odd ones in RSI, RAX, R13, R8. */
   mov r11, 0x5fffffffa
   add r9, r11
   add rsi, r11
   add r10, r11
   lea rax, [rax + r11 + 6]
   add r12, r11
   add r13, r11
   lea r14, [r14 + r11 + 6]
   lea r8, [r8 + r11 - 6]

/* Each digit is nonnegative and below 13*b. Add the upper halves */
/* of the odd digits to the next even digits before packing. */
   mov rbx, rsi
   shr rsi, 32
   add r10, rsi
   shl rbx, 32
   mov rcx, rax
   shr rax, 32
   add r12, rax
   shl rcx, 32
   mov rdx, r13
   shr r13, 32
   add r14, r13
   shl rdx, 32
   mov rax, r8
   shr rax, 32
   shl r8, 32
   add r9, rbx
   adc r10, rcx
   adc r12, rdx
   adc r14, r8
   adc rax, 0
   mov r8, r9
   add r8, QWORD PTR [rsp + 0]
   adc r10, QWORD PTR [rsp + 8]
   adc r12, QWORD PTR [rsp + 16]
   adc r14, QWORD PTR [rsp + 24]
   adc rax, 0

/* Fold the high limb of F + 6p once. */
   mov rbx, rax
   shl rbx, 32
   mov rcx, rbx
   sub rcx, rax
   sub rcx, 1
   neg rbx
   add r8, rax
   adc r10, rbx
   adc r12, -1
   adc r14, rcx
   mov esi, 0
   adc rsi, 0
   mov rax, r8
   mov rcx, r10
   mov rdx, r12
   mov rbp, r14
   mov ebx, 0xffffffff
   sub rax, -1
   sbb rcx, rbx
   sbb rdx, 0
   mov rbx, 0xffffffff00000001
   sbb rbp, rbx
   sbb rsi, 0
   cmovnc r8, rax
   cmovnc r10, rcx
   cmovnc r12, rdx
   cmovnc r14, rbp
   ror r8, 32
   mov QWORD PTR [rdi + 24], r8
   ror r10, 32
   mov QWORD PTR [rdi + 16], r10
   ror r12, 32
   mov QWORD PTR [rdi + 8], r12
   ror r14, 32
   mov QWORD PTR [rdi + 0], r14
   xor eax, eax
   mov QWORD PTR [rsp + 0], rax
   mov QWORD PTR [rsp + 8], rax
   mov QWORD PTR [rsp + 16], rax
   mov QWORD PTR [rsp + 24], rax
   xor ecx, ecx
   xor edx, edx
   xor ebp, ebp
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor r12d, r12d
   xor r13d, r13d
   xor r14d, r14d
   xor r15d, r15d
   add rsp, 40
   .cfi_def_cfa_offset 72
   pop r15
   .cfi_restore r15
   .cfi_def_cfa_offset 64
   pop r14
   .cfi_restore r14
   .cfi_def_cfa_offset 56
   pop r13
   .cfi_restore r13
   .cfi_def_cfa_offset 48
   pop r12
   .cfi_restore r12
   .cfi_def_cfa_offset 40
   pop rbp
   .cfi_restore rbp
   .cfi_def_cfa_offset 32
   pop rbx
   .cfi_restore rbx
   .cfi_def_cfa_offset 24
   pop rsi
   .cfi_restore rsi
   .cfi_def_cfa_offset 16
   pop rdi
   .cfi_restore rdi
   .cfi_def_cfa_offset 8
   ret
   .cfi_endproc
.size sharkssl_p256_mulmod64, .-sharkssl_p256_mulmod64

.p2align 4
.globl sharkssl_p256_sqrmod64
.hidden sharkssl_p256_sqrmod64
.type sharkssl_p256_sqrmod64, @function
sharkssl_p256_sqrmod64:
   mov rdx, rsi
   jmp sharkssl_p256_mulmod64
.size sharkssl_p256_sqrmod64, .-sharkssl_p256_sqrmod64

.p2align 4
.globl sharkssl_p256_addmod64
.hidden sharkssl_p256_addmod64
.type sharkssl_p256_addmod64, @function
sharkssl_p256_addmod64:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   mov r8, QWORD PTR [rsi + 24]
   ror r8, 32
   mov r9, QWORD PTR [rsi + 16]
   ror r9, 32
   mov r10, QWORD PTR [rsi + 8]
   ror r10, 32
   mov r11, QWORD PTR [rsi + 0]
   ror r11, 32
   mov rax, QWORD PTR [rdx + 24]
   ror rax, 32
   mov rcx, QWORD PTR [rdx + 16]
   ror rcx, 32
   mov rbx, QWORD PTR [rdx + 8]
   ror rbx, 32
   mov rsi, QWORD PTR [rdx + 0]
   ror rsi, 32
   add r8, rax
   adc r9, rcx
   adc r10, rbx
   adc r11, rsi
   mov ebp, 0
   adc rbp, 0
   mov rax, r8
   mov rcx, r9
   mov rbx, r10
   mov rsi, r11
   mov edx, 0xffffffff
   sub rax, -1
   sbb rcx, rdx
   sbb rbx, 0
   mov rdx, 0xffffffff00000001
   sbb rsi, rdx
   sbb rbp, 0
   cmovnc r8, rax
   cmovnc r9, rcx
   cmovnc r10, rbx
   cmovnc r11, rsi
   ror r8, 32
   mov QWORD PTR [rdi + 24], r8
   ror r9, 32
   mov QWORD PTR [rdi + 16], r9
   ror r10, 32
   mov QWORD PTR [rdi + 8], r10
   ror r11, 32
   mov QWORD PTR [rdi + 0], r11
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor ebx, ebx
   xor ebp, ebp
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   pop rbp
   .cfi_restore rbp
   .cfi_def_cfa_offset 16
   pop rbx
   .cfi_restore rbx
   .cfi_def_cfa_offset 8
   ret
   .cfi_endproc
.size sharkssl_p256_addmod64, .-sharkssl_p256_addmod64

.p2align 4
.globl sharkssl_p256_submod64
.hidden sharkssl_p256_submod64
.type sharkssl_p256_submod64, @function
sharkssl_p256_submod64:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   mov r8, QWORD PTR [rsi + 24]
   ror r8, 32
   mov r9, QWORD PTR [rsi + 16]
   ror r9, 32
   mov r10, QWORD PTR [rsi + 8]
   ror r10, 32
   mov r11, QWORD PTR [rsi + 0]
   ror r11, 32
   mov rax, QWORD PTR [rdx + 24]
   ror rax, 32
   mov rcx, QWORD PTR [rdx + 16]
   ror rcx, 32
   mov rbx, QWORD PTR [rdx + 8]
   ror rbx, 32
   mov rsi, QWORD PTR [rdx + 0]
   ror rsi, 32
   sub r8, rax
   sbb r9, rcx
   sbb r10, rbx
   sbb r11, rsi
   sbb rdx, rdx
   mov eax, 0xffffffff
   and rax, rdx
   mov rcx, 0xffffffff00000001
   and rcx, rdx
   add r8, rdx
   adc r9, rax
   adc r10, 0
   adc r11, rcx
   ror r8, 32
   mov QWORD PTR [rdi + 24], r8
   ror r9, 32
   mov QWORD PTR [rdi + 16], r9
   ror r10, 32
   mov QWORD PTR [rdi + 8], r10
   ror r11, 32
   mov QWORD PTR [rdi + 0], r11
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor ebx, ebx
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   pop rbx
   .cfi_restore rbx
   .cfi_def_cfa_offset 8
   ret
   .cfi_endproc
.size sharkssl_p256_submod64, .-sharkssl_p256_submod64

.p2align 4
.globl sharkssl_p256_hw_probe
.hidden sharkssl_p256_hw_probe
.type sharkssl_p256_hw_probe, @function
sharkssl_p256_hw_probe:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   xor eax, eax
   cpuid
   cmp eax, 7
   jb 1f
   mov eax, 7
   xor ecx, ecx
   cpuid
   mov eax, ebx
   shr eax, 8
   and eax, 1
   jmp 2f
1:
   xor eax, eax
2:
   pop rbx
   .cfi_def_cfa_offset 8
   .cfi_restore rbx
   ret
   .cfi_endproc
.size sharkssl_p256_hw_probe, .-sharkssl_p256_hw_probe
/**
 * In-place (a + (a & 1)*p)/2 with a fixed carry and shift schedule.
 * The final ADC carry supplies the extra bit to the first RCR.
 */
.p2align 4
.globl sharkssl_p256_halfmod64
.hidden sharkssl_p256_halfmod64
.type sharkssl_p256_halfmod64, @function
sharkssl_p256_halfmod64:
   .cfi_startproc
   mov r8, QWORD PTR [rdi + 24]
   ror r8, 32
   mov r9, QWORD PTR [rdi + 16]
   ror r9, 32
   mov r10, QWORD PTR [rdi + 8]
   ror r10, 32
   mov r11, QWORD PTR [rdi + 0]
   ror r11, 32
   mov rax, r8
   and eax, 1
   neg rax
   mov ecx, 0xffffffff
   and rcx, rax
   mov rdx, 0xffffffff00000001
   and rdx, rax
   add r8, rax
   adc r9, rcx
   adc r10, 0
   adc r11, rdx
   rcr r11, 1
   rcr r10, 1
   rcr r9, 1
   rcr r8, 1
   ror r8, 32
   mov QWORD PTR [rdi + 24], r8
   ror r9, 32
   mov QWORD PTR [rdi + 16], r9
   ror r10, 32
   mov QWORD PTR [rdi + 8], r10
   ror r11, 32
   mov QWORD PTR [rdi + 0], r11
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   ret
   .cfi_endproc
.size sharkssl_p256_halfmod64, .-sharkssl_p256_halfmod64

/**
 * Montgomery multiplication, R = 2^256 and B = 2^64. Write a*b = L + H*R.
 * For each low limb m, replace L by (L + m*p)/B. Since m < B, p < R
 * and L < R, the new L still fits in four limbs. Add H only once.
 *
 * The low limb of p is -1 modulo B, so the discarded word is zero.
 * (p+1)/B = 2^32 + (B-2^32+1)*B^2. Two shifts and one MULX give
 * the four limbs to add. The result before subtraction is below 2p
 * since a*b < p^2 and the combined multiplier of p is below R.
 */
.macro P256_MONT_STEP w0, w1, w2, w3
   mov rdx, \w0
   shr \w0, 32
   mulx rax, rcx, rbx
   shl rdx, 32
   add \w1, rdx
   adc \w2, \w0
   adc \w3, rcx
   mov \w0, rax
   adc \w0, 0
.endm

/**
 * For the group order n use q = -w0/n[0] mod B. NEG of the
 * low product sets the carry of w0 + q*n[0]. Add the two even
 * columns, then the odd columns. As for p, (L + q*n)/B fits
 * in four limbs. Every product and carry runs for every input.
 */
.macro P256_ORDER_STEP w0, w1, w2, w3
   mov rdx, \w0
   imul rdx, rsi
   mulx rax, \w0, rbx
   neg \w0
   adc \w1, rax
   mulx rax, rbp, rcx
   adc \w2, rbp
   adc \w3, rax
   mov \w0, 0
   adc \w0, 0
   mov rbp, 0xbce6faada7179e84
   mulx rax, rbp, rbp
   add \w1, rbp
   adc \w2, rax
   mov rbp, 0xffffffff00000000
   mulx rax, rbp, rbp
   adc \w3, rbp
   adc \w0, rax
.endm

.macro P256_MONT_PRODUCT useOrder
   push rdi
   .cfi_def_cfa_offset 16
   .cfi_offset rdi, -16
   push rsi
   .cfi_def_cfa_offset 24
   .cfi_offset rsi, -24
   push rbx
   .cfi_def_cfa_offset 32
   .cfi_offset rbx, -32
   push rbp
   .cfi_def_cfa_offset 40
   .cfi_offset rbp, -40
   push r12
   .cfi_def_cfa_offset 48
   .cfi_offset r12, -48
   push r13
   .cfi_def_cfa_offset 56
   .cfi_offset r13, -56
   push r14
   .cfi_def_cfa_offset 64
   .cfi_offset r14, -64
   push r15
   .cfi_def_cfa_offset 72
   .cfi_offset r15, -72
   sub rsp, 8
   .cfi_def_cfa_offset 80
   mov rcx, rdx
   P256_PRODUCT

.if \useOrder
   mov rbx, 0xf3b9cac2fc632551
   mov rsi, 0xccd1c8aaee00bc4f
   mov rcx, -1
   P256_ORDER_STEP r8, r9, r10, r11
   P256_ORDER_STEP r9, r10, r11, r8
   P256_ORDER_STEP r10, r11, r8, r9
   P256_ORDER_STEP r11, r8, r9, r10
.else
   mov rbx, 0xffffffff00000001
   P256_MONT_STEP r8, r9, r10, r11
   P256_MONT_STEP r9, r10, r11, r8
   P256_MONT_STEP r10, r11, r8, r9
   P256_MONT_STEP r11, r8, r9, r10
.endif

   xor esi, esi
   add r8, r12
   adc r9, r13
   adc r10, r14
   adc r11, r15
   adc rsi, 0
   mov rax, r8
   mov rcx, r9
   mov rdx, r10
   mov rbp, r11
.if \useOrder
   mov r12, 0xbce6faada7179e84
   mov r13, 0xffffffff00000000
   sub rax, rbx
   sbb rcx, r12
   sbb rdx, -1
   sbb rbp, r13
.else
   mov r12d, 0xffffffff
   sub rax, -1
   sbb rcx, r12
   sbb rdx, 0
   sbb rbp, rbx
.endif
   sbb rsi, 0
   cmovnc r8, rax
   cmovnc r9, rcx
   cmovnc r10, rdx
   cmovnc r11, rbp
   ror r8, 32
   mov QWORD PTR [rdi + 24], r8
   ror r9, 32
   mov QWORD PTR [rdi + 16], r9
   ror r10, 32
   mov QWORD PTR [rdi + 8], r10
   ror r11, 32
   mov QWORD PTR [rdi], r11
   xor eax, eax
   mov QWORD PTR [rsp], rax
   xor ecx, ecx
   xor edx, edx
   xor ebp, ebp
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor r12d, r12d
   xor r13d, r13d
   xor r14d, r14d
   xor r15d, r15d
   add rsp, 8
   .cfi_def_cfa_offset 72
   pop r15
   .cfi_restore r15
   .cfi_def_cfa_offset 64
   pop r14
   .cfi_restore r14
   .cfi_def_cfa_offset 56
   pop r13
   .cfi_restore r13
   .cfi_def_cfa_offset 48
   pop r12
   .cfi_restore r12
   .cfi_def_cfa_offset 40
   pop rbp
   .cfi_restore rbp
   .cfi_def_cfa_offset 32
   pop rbx
   .cfi_restore rbx
   .cfi_def_cfa_offset 24
   pop rsi
   .cfi_restore rsi
   .cfi_def_cfa_offset 16
   pop rdi
   .cfi_restore rdi
   .cfi_def_cfa_offset 8
   ret
.endm

.p2align 4
.globl sharkssl_p256_montmul64
.hidden sharkssl_p256_montmul64
.type sharkssl_p256_montmul64, @function
sharkssl_p256_montmul64:
   .cfi_startproc
   P256_MONT_PRODUCT 0
   .cfi_endproc
.size sharkssl_p256_montmul64, .-sharkssl_p256_montmul64

.p2align 4
.globl sharkssl_p256_order64
.hidden sharkssl_p256_order64
.type sharkssl_p256_order64, @function
sharkssl_p256_order64:
   .cfi_startproc
   P256_MONT_PRODUCT 1
   .cfi_endproc
.size sharkssl_p256_order64, .-sharkssl_p256_order64
/* P256X GENERATED BEGIN */
/* Generated section: x64 P-256 point engine, BMI2 and ADX. */
.section .rodata
.p2align 3
p256x_p3:
   .quad 0xffffffff00000001
.section .rodata
.p2align 3
p256x_inv_p:
   .quad 0x0fffffffffffffff
   .quad 0x0000000fffffffff
   .quad 0x0000000000000000
   .quad 0x0ffff00000001000
   .quad 0x000000000000ffff
   .quad 0x0000000000000001
   .quad 0x0000000000000001
   .quad 0xffffffff00000000
   .quad 0xffffffffffffffff
   .quad 0x00000000fffffffe
   .quad 0xffffffffffffffff
   .quad 0x00000000ffffffff
   .quad 0x0000000000000000
   .quad 0xffffffff00000001
   .quad 0xfffffffffffffff0
   .quad 0x0000000fffffffff
   .quad 0x0000000000000000
   .quad 0xfffffff000000010
   .quad 0x000000000000000f
.section .rodata
.p2align 3
p256x_inv_n:
   .quad 0x03b9cac2fc632551
   .quad 0x0e6faada7179e84f
   .quad 0x0fffffffffffffbc
   .quad 0x0ffff00000000fff
   .quad 0x000000000000ffff
   .quad 0x0cd1c8aaee00bc4f
   .quad 0x0c46353d039cdaaf
   .quad 0x4319055258e8617b
   .quad 0x0000000000000000
   .quad 0x00000000ffffffff
   .quad 0xf3b9cac2fc632551
   .quad 0xbce6faada7179e84
   .quad 0xffffffffffffffff
   .quad 0xffffffff00000000
   .quad 0x3b9cac2fc6325510
   .quad 0xce6faada7179e84f
   .quad 0xfffffffffffffffb
   .quad 0xfffffff00000000f
   .quad 0x000000000000000f
.section .rodata
.p2align 3
p256x_inv_r3:
   .quad 0xfffffffd0000000a
   .quad 0xffffffedfffffff7
   .quad 0x00000005fffffffc
   .quad 0x0000001800000001
.text

/**
 * [rdi] = [rsi]*[rbx]/R mod p, R = 2^256. Rows interleave the products
 * and the reduction. p = -1 mod 2^64, so the reduction multiplier is
 * the low limb m itself and (m + m*p)/2^64 = m*2^32 + m*K*2^128 with
 * K = 2^64 - 2^32 + 1. The accumulator stays below 2p after every row,
 * so it fits four limbs plus one bit; one final subtraction of p gives
 * the canonical result. All inputs are read before the store.
 */
.p2align 4
.type p256x_mul, @function
p256x_mul:
   .cfi_startproc
   mov rdx, QWORD PTR [rbx]
   mulx r9, r8, QWORD PTR [rsi]
   mulx r10, rax, QWORD PTR [rsi + 8]
   add r9, rax
   mulx r11, rax, QWORD PTR [rsi + 16]
   adc r10, rax
   mulx r12, rax, QWORD PTR [rsi + 24]
   adc r11, rax
   adc r12, 0
   xor r13d, r13d
   xor r14d, r14d
   mov rdx, r8
   mulx rcx, rax, QWORD PTR [rip + p256x_p3]
   shl rdx, 32
   shr r8, 32
   add r9, rdx
   adc r10, r8
   adc r11, rax
   adc r12, rcx
   adc r13, 0
   mov rdx, QWORD PTR [rbx + 8]
   xor r8d, r8d
   mulx rcx, rax, QWORD PTR [rsi]
   adox r9, rax
   adcx r10, rcx
   mulx rcx, rax, QWORD PTR [rsi + 8]
   adox r10, rax
   adcx r11, rcx
   mulx rcx, rax, QWORD PTR [rsi + 16]
   adox r11, rax
   adcx r12, rcx
   mulx rcx, rax, QWORD PTR [rsi + 24]
   adox r12, rax
   adcx r13, rcx
   adox r13, r14
   adcx r8, r14
   adox r8, r14
   mov rdx, r9
   mulx rcx, rax, QWORD PTR [rip + p256x_p3]
   shl rdx, 32
   shr r9, 32
   add r10, rdx
   adc r11, r9
   adc r12, rax
   adc r13, rcx
   adc r8, 0
   mov rdx, QWORD PTR [rbx + 16]
   xor r9d, r9d
   mulx rcx, rax, QWORD PTR [rsi]
   adox r10, rax
   adcx r11, rcx
   mulx rcx, rax, QWORD PTR [rsi + 8]
   adox r11, rax
   adcx r12, rcx
   mulx rcx, rax, QWORD PTR [rsi + 16]
   adox r12, rax
   adcx r13, rcx
   mulx rcx, rax, QWORD PTR [rsi + 24]
   adox r13, rax
   adcx r8, rcx
   adox r8, r14
   adcx r9, r14
   adox r9, r14
   mov rdx, r10
   mulx rcx, rax, QWORD PTR [rip + p256x_p3]
   shl rdx, 32
   shr r10, 32
   add r11, rdx
   adc r12, r10
   adc r13, rax
   adc r8, rcx
   adc r9, 0
   mov rdx, QWORD PTR [rbx + 24]
   xor r10d, r10d
   mulx rcx, rax, QWORD PTR [rsi]
   adox r11, rax
   adcx r12, rcx
   mulx rcx, rax, QWORD PTR [rsi + 8]
   adox r12, rax
   adcx r13, rcx
   mulx rcx, rax, QWORD PTR [rsi + 16]
   adox r13, rax
   adcx r8, rcx
   mulx rcx, rax, QWORD PTR [rsi + 24]
   adox r8, rax
   adcx r9, rcx
   adox r9, r14
   adcx r10, r14
   adox r10, r14
   mov rdx, r11
   mulx rcx, rax, QWORD PTR [rip + p256x_p3]
   shl rdx, 32
   shr r11, 32
   add r12, rdx
   adc r13, r11
   adc r8, rax
   adc r9, rcx
   adc r10, 0
   mov r14d, 0xffffffff
   mov rax, r12
   mov rcx, r13
   mov rdx, r8
   mov rsi, r9
   sub rax, -1
   sbb rcx, r14
   sbb rdx, 0
   sbb rsi, QWORD PTR [rip + p256x_p3]
   sbb r10, 0
   cmovnc r12, rax
   cmovnc r13, rcx
   cmovnc r8, rdx
   cmovnc r9, rsi
   mov QWORD PTR [rdi], r12
   mov QWORD PTR [rdi + 8], r13
   mov QWORD PTR [rdi + 16], r8
   mov QWORD PTR [rdi + 24], r9
   ret
   .cfi_endproc
.size p256x_mul, .-p256x_mul

/**
 * [rdi] = [rsi]^2/R mod p. Six cross products are doubled before the
 * four squares are added; the 512-bit square is then reduced by four
 * Montgomery steps as in p256x_mul and one final subtraction of p.
 */
.p2align 4
.type p256x_sqr, @function
p256x_sqr:
   .cfi_startproc
   mov rdx, QWORD PTR [rsi]
   mulx r10, r9, QWORD PTR [rsi + 8]
   mulx r11, rax, QWORD PTR [rsi + 16]
   add r10, rax
   mulx r12, rax, QWORD PTR [rsi + 24]
   adc r11, rax
   adc r12, 0
   mov rdx, QWORD PTR [rsi + 8]
   mulx rcx, rax, QWORD PTR [rsi + 16]
   mulx r13, rbx, QWORD PTR [rsi + 24]
   add r11, rax
   adc r12, rcx
   adc r13, 0
   add r12, rbx
   adc r13, 0
   mov rdx, QWORD PTR [rsi + 16]
   mulx r14, rax, QWORD PTR [rsi + 24]
   add r13, rax
   adc r14, 0
   xor ebx, ebx
   add r9, r9
   adc r10, r10
   adc r11, r11
   adc r12, r12
   adc r13, r13
   adc r14, r14
   adc rbx, 0
   mov rdx, QWORD PTR [rsi]
   mulx rcx, r8, rdx
   add r9, rcx
   mov rdx, QWORD PTR [rsi + 8]
   mulx rcx, rax, rdx
   adc r10, rax
   adc r11, rcx
   mov rdx, QWORD PTR [rsi + 16]
   mulx rcx, rax, rdx
   adc r12, rax
   adc r13, rcx
   mov rdx, QWORD PTR [rsi + 24]
   mulx rcx, rax, rdx
   adc r14, rax
   adc rbx, rcx
   mov rsi, rbx
   xor ebx, ebx
   mov rdx, r8
   mulx rcx, rax, QWORD PTR [rip + p256x_p3]
   shl rdx, 32
   shr r8, 32
   add r9, rdx
   adc r10, r8
   adc r11, rax
   adc r12, rcx
   adc r13, 0
   adc r14, 0
   adc rsi, 0
   adc rbx, 0
   mov rdx, r9
   mulx rcx, rax, QWORD PTR [rip + p256x_p3]
   shl rdx, 32
   shr r9, 32
   add r10, rdx
   adc r11, r9
   adc r12, rax
   adc r13, rcx
   adc r14, 0
   adc rsi, 0
   adc rbx, 0
   mov rdx, r10
   mulx rcx, rax, QWORD PTR [rip + p256x_p3]
   shl rdx, 32
   shr r10, 32
   add r11, rdx
   adc r12, r10
   adc r13, rax
   adc r14, rcx
   adc rsi, 0
   adc rbx, 0
   mov rdx, r11
   mulx rcx, rax, QWORD PTR [rip + p256x_p3]
   shl rdx, 32
   shr r11, 32
   add r12, rdx
   adc r13, r11
   adc r14, rax
   adc rsi, rcx
   adc rbx, 0
   mov edx, 0xffffffff
   mov rax, r12
   mov rcx, r13
   mov r8, r14
   mov r9, rsi
   sub rax, -1
   sbb rcx, rdx
   sbb r8, 0
   sbb r9, QWORD PTR [rip + p256x_p3]
   sbb rbx, 0
   cmovnc r12, rax
   cmovnc r13, rcx
   cmovnc r14, r8
   cmovnc rsi, r9
   mov QWORD PTR [rdi], r12
   mov QWORD PTR [rdi + 8], r13
   mov QWORD PTR [rdi + 16], r14
   mov QWORD PTR [rdi + 24], rsi
   ret
   .cfi_endproc
.size p256x_sqr, .-p256x_sqr

/**
 * [rdi] = [rsi] + [rbx] mod p.
 */
.p2align 4
.type p256x_add, @function
p256x_add:
   .cfi_startproc
   xor eax, eax
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   add r8, QWORD PTR [rbx]
   adc r9, QWORD PTR [rbx + 8]
   adc r10, QWORD PTR [rbx + 16]
   adc r11, QWORD PTR [rbx + 24]
   adc rax, 0
   mov edx, 0xffffffff
   mov rcx, r8
   mov rsi, r9
   mov r12, r10
   mov r13, r11
   sub rcx, -1
   sbb rsi, rdx
   sbb r12, 0
   sbb r13, QWORD PTR [rip + p256x_p3]
   sbb rax, 0
   cmovnc r8, rcx
   cmovnc r9, rsi
   cmovnc r10, r12
   cmovnc r11, r13
   mov QWORD PTR [rdi], r8
   mov QWORD PTR [rdi + 8], r9
   mov QWORD PTR [rdi + 16], r10
   mov QWORD PTR [rdi + 24], r11
   ret
   .cfi_endproc
.size p256x_add, .-p256x_add

/**
 * [rdi] = [rsi] - [rbx] mod p. A borrow adds p back with masks.
 */
.p2align 4
.type p256x_sub, @function
p256x_sub:
   .cfi_startproc
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   sub r8, QWORD PTR [rbx]
   sbb r9, QWORD PTR [rbx + 8]
   sbb r10, QWORD PTR [rbx + 16]
   sbb r11, QWORD PTR [rbx + 24]
   sbb rax, rax
   mov ecx, eax
   mov rdx, QWORD PTR [rip + p256x_p3]
   and rdx, rax
   add r8, rax
   adc r9, rcx
   adc r10, 0
   adc r11, rdx
   mov QWORD PTR [rdi], r8
   mov QWORD PTR [rdi + 8], r9
   mov QWORD PTR [rdi + 16], r10
   mov QWORD PTR [rdi + 24], r11
   ret
   .cfi_endproc
.size p256x_sub, .-p256x_sub

/**
 * [rdi] = [rsi]/2 mod p: add p when odd, then shift the 257-bit sum.
 */
.p2align 4
.type p256x_half, @function
p256x_half:
   .cfi_startproc
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   mov eax, r8d
   and eax, 1
   neg rax
   mov ecx, eax
   mov rdx, QWORD PTR [rip + p256x_p3]
   and rdx, rax
   add r8, rax
   adc r9, rcx
   adc r10, 0
   adc r11, rdx
   rcr r11, 1
   rcr r10, 1
   rcr r9, 1
   rcr r8, 1
   mov QWORD PTR [rdi], r8
   mov QWORD PTR [rdi + 8], r9
   mov QWORD PTR [rdi + 16], r10
   mov QWORD PTR [rdi + 24], r11
   ret
   .cfi_endproc
.size p256x_half, .-p256x_half

/**
 * [rdi] = 3 [rsi] mod p.
 */
.p2align 4
.type p256x_mul3, @function
p256x_mul3:
   .cfi_startproc
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   xor r12d, r12d
   add r8, r8
   adc r9, r9
   adc r10, r10
   adc r11, r11
   adc r12, 0
   mov r14d, 0xffffffff
   mov rax, r8
   mov rcx, r9
   mov rdx, r10
   mov r13, r11
   sub rax, -1
   sbb rcx, r14
   sbb rdx, 0
   sbb r13, QWORD PTR [rip + p256x_p3]
   sbb r12, 0
   cmovnc r8, rax
   cmovnc r9, rcx
   cmovnc r10, rdx
   cmovnc r11, r13
   xor r12d, r12d
   add r8, QWORD PTR [rsi]
   adc r9, QWORD PTR [rsi + 8]
   adc r10, QWORD PTR [rsi + 16]
   adc r11, QWORD PTR [rsi + 24]
   adc r12, 0
   mov rax, r8
   mov rcx, r9
   mov rdx, r10
   mov r13, r11
   sub rax, -1
   sbb rcx, r14
   sbb rdx, 0
   sbb r13, QWORD PTR [rip + p256x_p3]
   sbb r12, 0
   cmovnc r8, rax
   cmovnc r9, rcx
   cmovnc r10, rdx
   cmovnc r11, r13
   mov QWORD PTR [rdi], r8
   mov QWORD PTR [rdi + 8], r9
   mov QWORD PTR [rdi + 16], r10
   mov QWORD PTR [rdi + 24], r11
   ret
   .cfi_endproc
.size p256x_mul3, .-p256x_mul3

/**
 * [rsi] = [rsi] - 2 [rbx], then [rbx] = [rbx] - [rsi], mod p: the X3 and
 * U1 H^2 - X3 steps of the point formulas. rsi and rbx differ.
 */
.p2align 4
.type p256x_xsub, @function
p256x_xsub:
   .cfi_startproc
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   sub r8, QWORD PTR [rbx]
   sbb r9, QWORD PTR [rbx + 8]
   sbb r10, QWORD PTR [rbx + 16]
   sbb r11, QWORD PTR [rbx + 24]
   sbb rax, rax
   mov ecx, eax
   mov rdx, QWORD PTR [rip + p256x_p3]
   and rdx, rax
   add r8, rax
   adc r9, rcx
   adc r10, 0
   adc r11, rdx
   sub r8, QWORD PTR [rbx]
   sbb r9, QWORD PTR [rbx + 8]
   sbb r10, QWORD PTR [rbx + 16]
   sbb r11, QWORD PTR [rbx + 24]
   sbb rax, rax
   mov ecx, eax
   mov rdx, QWORD PTR [rip + p256x_p3]
   and rdx, rax
   add r8, rax
   adc r9, rcx
   adc r10, 0
   adc r11, rdx
   mov QWORD PTR [rsi], r8
   mov QWORD PTR [rsi + 8], r9
   mov QWORD PTR [rsi + 16], r10
   mov QWORD PTR [rsi + 24], r11
   mov r12, QWORD PTR [rbx]
   mov r13, QWORD PTR [rbx + 8]
   mov r14, QWORD PTR [rbx + 16]
   mov rsi, QWORD PTR [rbx + 24]
   sub r12, r8
   sbb r13, r9
   sbb r14, r10
   sbb rsi, r11
   sbb rax, rax
   mov ecx, eax
   mov rdx, QWORD PTR [rip + p256x_p3]
   and rdx, rax
   add r12, rax
   adc r13, rcx
   adc r14, 0
   adc rsi, rdx
   mov QWORD PTR [rbx], r12
   mov QWORD PTR [rbx + 8], r13
   mov QWORD PTR [rbx + 16], r14
   mov QWORD PTR [rbx + 24], rsi
   ret
   .cfi_endproc
.size p256x_xsub, .-p256x_xsub

/**
 * [rdi] = 2 [rsi] - [rbx] mod p.
 */
.p2align 4
.type p256x_dblsub, @function
p256x_dblsub:
   .cfi_startproc
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   xor r12d, r12d
   add r8, r8
   adc r9, r9
   adc r10, r10
   adc r11, r11
   adc r12, 0
   mov r14d, 0xffffffff
   mov rax, r8
   mov rcx, r9
   mov rdx, r10
   mov r13, r11
   sub rax, -1
   sbb rcx, r14
   sbb rdx, 0
   sbb r13, QWORD PTR [rip + p256x_p3]
   sbb r12, 0
   cmovnc r8, rax
   cmovnc r9, rcx
   cmovnc r10, rdx
   cmovnc r11, r13
   sub r8, QWORD PTR [rbx]
   sbb r9, QWORD PTR [rbx + 8]
   sbb r10, QWORD PTR [rbx + 16]
   sbb r11, QWORD PTR [rbx + 24]
   sbb rax, rax
   mov ecx, eax
   mov rdx, QWORD PTR [rip + p256x_p3]
   and rdx, rax
   add r8, rax
   adc r9, rcx
   adc r10, 0
   adc r11, rdx
   mov QWORD PTR [rdi], r8
   mov QWORD PTR [rdi + 8], r9
   mov QWORD PTR [rdi + 16], r10
   mov QWORD PTR [rdi + 24], r11
   ret
   .cfi_endproc
.size p256x_dblsub, .-p256x_dblsub

/**
 * [rdi] = [rsi] + [rbx] and [rdi + 32] = [rsi] - [rbx], mod p. The
 * difference is stored first; rdi + 32 must not hold an input.
 */
.p2align 4
.type p256x_addsub, @function
p256x_addsub:
   .cfi_startproc
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   sub r8, QWORD PTR [rbx]
   sbb r9, QWORD PTR [rbx + 8]
   sbb r10, QWORD PTR [rbx + 16]
   sbb r11, QWORD PTR [rbx + 24]
   sbb rax, rax
   mov ecx, eax
   mov rdx, QWORD PTR [rip + p256x_p3]
   and rdx, rax
   add r8, rax
   adc r9, rcx
   adc r10, 0
   adc r11, rdx
   mov QWORD PTR [rdi + 32], r8
   mov QWORD PTR [rdi + 40], r9
   mov QWORD PTR [rdi + 48], r10
   mov QWORD PTR [rdi + 56], r11
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   xor r12d, r12d
   add r8, QWORD PTR [rbx]
   adc r9, QWORD PTR [rbx + 8]
   adc r10, QWORD PTR [rbx + 16]
   adc r11, QWORD PTR [rbx + 24]
   adc r12, 0
   mov r14d, 0xffffffff
   mov rax, r8
   mov rcx, r9
   mov rdx, r10
   mov r13, r11
   sub rax, -1
   sbb rcx, r14
   sbb rdx, 0
   sbb r13, QWORD PTR [rip + p256x_p3]
   sbb r12, 0
   cmovnc r8, rax
   cmovnc r9, rcx
   cmovnc r10, rdx
   cmovnc r11, r13
   mov QWORD PTR [rdi], r8
   mov QWORD PTR [rdi + 8], r9
   mov QWORD PTR [rdi + 16], r10
   mov QWORD PTR [rdi + 24], r11
   ret
   .cfi_endproc
.size p256x_addsub, .-p256x_addsub

/**
 * R = 2^r15 R in place (X, Y, Z at rbp), Jacobian, a = -3, r15 >= 1.
 * Y2 = 2Y, delta = Z^2, beta4 = X*Y2^2, alpha = 3(X - delta)(X + delta),
 * X3 = alpha^2 - 2 beta4, Z3 = Y2*Z, Y3 = alpha(beta4 - X3) - Y2^4/2.
 * 2Y3 = 2 alpha(beta4 - X3) - Y2^4 starts the next step without a half.
 * The loop count is public.
 */
.p2align 4
.type p256x_dbl, @function
p256x_dbl:
   .cfi_startproc
   lea rdi, [rbp + 192]
   lea rsi, [rbp + 32]
   lea rbx, [rbp + 32]
   call p256x_add
.Lp256x_dbl_loop:
   lea rdi, [rbp + 288]
   lea rsi, [rbp + 64]
   call p256x_sqr
   lea rdi, [rbp + 224]
   lea rsi, [rbp + 192]
   call p256x_sqr
   lea rdi, [rbp + 64]
   lea rsi, [rbp + 192]
   lea rbx, [rbp + 64]
   call p256x_mul
   lea rdi, [rbp + 288]
   lea rsi, [rbp + 0]
   lea rbx, [rbp + 288]
   call p256x_addsub
   lea rdi, [rbp + 256]
   lea rsi, [rbp + 0]
   lea rbx, [rbp + 224]
   call p256x_mul
   lea rdi, [rbp + 288]
   lea rsi, [rbp + 320]
   lea rbx, [rbp + 288]
   call p256x_mul
   lea rdi, [rbp + 224]
   lea rsi, [rbp + 224]
   call p256x_sqr
   lea rdi, [rbp + 192]
   lea rsi, [rbp + 288]
   call p256x_mul3
   lea rdi, [rbp + 0]
   lea rsi, [rbp + 192]
   call p256x_sqr
   lea rdi, [rbp + 0]
   lea rsi, [rbp + 0]
   lea rbx, [rbp + 256]
   call p256x_xsub
   lea rdi, [rbp + 256]
   lea rsi, [rbp + 192]
   lea rbx, [rbp + 256]
   call p256x_mul
   dec r15
   jz .Lp256x_dbl_last
   lea rdi, [rbp + 192]
   lea rsi, [rbp + 256]
   lea rbx, [rbp + 224]
   call p256x_dblsub
   jmp .Lp256x_dbl_loop
.Lp256x_dbl_last:
   lea rdi, [rbp + 224]
   lea rsi, [rbp + 224]
   call p256x_half
   lea rdi, [rbp + 32]
   lea rsi, [rbp + 256]
   lea rbx, [rbp + 224]
   call p256x_sub
   ret
   .cfi_endproc
.size p256x_dbl, .-p256x_dbl

/**
 * R = R + T in place, R Jacobian (X, Y, Z at rbp), T affine (TX, TY).
 * Not complete: R and T must be finite with R != +-T (proved for the
 * comb schedule). H = TX*Z^2 - X, r = TY*Z^3 - Y, X3 = r^2 - H^3 - 2X*H^2,
 * Y3 = r(X*H^2 - X3) - Y*H^3, Z3 = Z*H.
 */
.p2align 4
.type p256x_madd, @function
p256x_madd:
   .cfi_startproc
   lea rdi, [rbp + 192]
   lea rsi, [rbp + 64]
   call p256x_sqr
   lea rdi, [rbp + 256]
   lea rsi, [rbp + 192]
   lea rbx, [rbp + 96]
   call p256x_mul
   lea rdi, [rbp + 288]
   lea rsi, [rbp + 192]
   lea rbx, [rbp + 64]
   call p256x_mul
   lea rdi, [rbp + 256]
   lea rsi, [rbp + 256]
   lea rbx, [rbp + 0]
   call p256x_sub
   mov rax, QWORD PTR [rbp + 256]
   or rax, QWORD PTR [rbp + 264]
   or rax, QWORD PTR [rbp + 272]
   or rax, QWORD PTR [rbp + 280]
   sub rax, 1
   sbb rax, rax
   or QWORD PTR [rbp + 496], rax
   lea rdi, [rbp + 192]
   lea rsi, [rbp + 288]
   lea rbx, [rbp + 128]
   call p256x_mul
   lea rdi, [rbp + 224]
   lea rsi, [rbp + 256]
   call p256x_sqr
   lea rdi, [rbp + 192]
   lea rsi, [rbp + 192]
   lea rbx, [rbp + 32]
   call p256x_sub
   lea rdi, [rbp + 64]
   lea rsi, [rbp + 256]
   lea rbx, [rbp + 64]
   call p256x_mul
   lea rdi, [rbp + 352]
   lea rsi, [rbp + 224]
   lea rbx, [rbp + 256]
   call p256x_mul
   lea rdi, [rbp + 256]
   lea rsi, [rbp + 0]
   lea rbx, [rbp + 224]
   call p256x_mul
   lea rdi, [rbp + 0]
   lea rsi, [rbp + 192]
   call p256x_sqr
   lea rdi, [rbp + 288]
   lea rsi, [rbp + 352]
   lea rbx, [rbp + 32]
   call p256x_mul
   lea rdi, [rbp + 0]
   lea rsi, [rbp + 0]
   lea rbx, [rbp + 352]
   call p256x_sub
   lea rdi, [rbp + 0]
   lea rsi, [rbp + 0]
   lea rbx, [rbp + 256]
   call p256x_xsub
   lea rdi, [rbp + 32]
   lea rsi, [rbp + 256]
   lea rbx, [rbp + 192]
   call p256x_mul
   lea rdi, [rbp + 32]
   lea rsi, [rbp + 32]
   lea rbx, [rbp + 288]
   call p256x_sub
   ret
   .cfi_endproc
.size p256x_madd, .-p256x_madd

/**
 * TX, TY = +-T[edx] from 32 affine entries at rsi, each four little-endian
 * limbs of x, then of y; negated when ecx = 1. Every entry is loaded and
 * masked; only the public entry count drives the loop. Uses xmm0..7.
 */
.p2align 4
.type p256x_select6, @function
p256x_select6:
   .cfi_startproc
   movd xmm4, edx
   pshufd xmm4, xmm4, 0
   pxor xmm0, xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   xor eax, eax
.Lp256x_select6_loop:
   movd xmm5, eax
   pshufd xmm5, xmm5, 0
   pcmpeqd xmm5, xmm4
   movdqu xmm6, XMMWORD PTR [rsi + 0]
   movdqu xmm7, XMMWORD PTR [rsi + 16]
   pand xmm6, xmm5
   pand xmm7, xmm5
   por xmm0, xmm6
   por xmm1, xmm7
   movdqu xmm6, XMMWORD PTR [rsi + 32]
   movdqu xmm7, XMMWORD PTR [rsi + 48]
   pand xmm6, xmm5
   pand xmm7, xmm5
   por xmm2, xmm6
   por xmm3, xmm7
   inc eax
   movd xmm5, eax
   pshufd xmm5, xmm5, 0
   pcmpeqd xmm5, xmm4
   movdqu xmm6, XMMWORD PTR [rsi + 64]
   movdqu xmm7, XMMWORD PTR [rsi + 80]
   pand xmm6, xmm5
   pand xmm7, xmm5
   por xmm0, xmm6
   por xmm1, xmm7
   movdqu xmm6, XMMWORD PTR [rsi + 96]
   movdqu xmm7, XMMWORD PTR [rsi + 112]
   pand xmm6, xmm5
   pand xmm7, xmm5
   por xmm2, xmm6
   por xmm3, xmm7
   inc eax
   add rsi, 128
   cmp eax, 32
   jne .Lp256x_select6_loop
   movdqu XMMWORD PTR [rbp + 96], xmm0
   movdqu XMMWORD PTR [rbp + 112], xmm1
   movdqu XMMWORD PTR [rbp + 128], xmm2
   movdqu XMMWORD PTR [rbp + 144], xmm3
   neg rcx
   mov r8, -1
   mov r9d, 0xffffffff
   xor r10d, r10d
   mov r11, QWORD PTR [rip + p256x_p3]
   sub r8, QWORD PTR [rbp + 128]
   sbb r9, QWORD PTR [rbp + 136]
   sbb r10, QWORD PTR [rbp + 144]
   sbb r11, QWORD PTR [rbp + 152]
   xor r8, QWORD PTR [rbp + 128]
   and r8, rcx
   xor QWORD PTR [rbp + 128], r8
   xor r9, QWORD PTR [rbp + 136]
   and r9, rcx
   xor QWORD PTR [rbp + 136], r9
   xor r10, QWORD PTR [rbp + 144]
   and r10, rcx
   xor QWORD PTR [rbp + 144], r10
   xor r11, QWORD PTR [rbp + 152]
   and r11, rcx
   xor QWORD PTR [rbp + 152], r11
   ret
   .cfi_endproc
.size p256x_select6, .-p256x_select6

/**
 * p256x_select6 with AVX2: one entry is two 32-byte rows. Uses ymm0..6
 * and clears the upper halves before returning.
 */
.p2align 4
.type p256x_select6x, @function
p256x_select6x:
   .cfi_startproc
   vmovd xmm4, edx
   vpbroadcastd ymm4, xmm4
   vpxor xmm0, xmm0, xmm0
   vpxor xmm1, xmm1, xmm1
   vpxor xmm5, xmm5, xmm5
   vpcmpeqd ymm6, ymm6, ymm6
   mov eax, 16
.Lp256x_select6x_loop:
   vpcmpeqd ymm2, ymm5, ymm4
   vpand ymm3, ymm2, YMMWORD PTR [rsi + 0]
   vpor ymm0, ymm0, ymm3
   vpand ymm3, ymm2, YMMWORD PTR [rsi + 32]
   vpor ymm1, ymm1, ymm3
   vpsubd ymm5, ymm5, ymm6
   vpcmpeqd ymm2, ymm5, ymm4
   vpand ymm3, ymm2, YMMWORD PTR [rsi + 64]
   vpor ymm0, ymm0, ymm3
   vpand ymm3, ymm2, YMMWORD PTR [rsi + 96]
   vpor ymm1, ymm1, ymm3
   vpsubd ymm5, ymm5, ymm6
   add rsi, 128
   dec eax
   jnz .Lp256x_select6x_loop
   vmovdqu YMMWORD PTR [rbp + 96], ymm0
   vmovdqu YMMWORD PTR [rbp + 128], ymm1
   vzeroupper
   neg rcx
   mov r8, -1
   mov r9d, 0xffffffff
   xor r10d, r10d
   mov r11, QWORD PTR [rip + p256x_p3]
   sub r8, QWORD PTR [rbp + 128]
   sbb r9, QWORD PTR [rbp + 136]
   sbb r10, QWORD PTR [rbp + 144]
   sbb r11, QWORD PTR [rbp + 152]
   xor r8, QWORD PTR [rbp + 128]
   and r8, rcx
   xor QWORD PTR [rbp + 128], r8
   xor r9, QWORD PTR [rbp + 136]
   and r9, rcx
   xor QWORD PTR [rbp + 136], r9
   xor r10, QWORD PTR [rbp + 144]
   and r10, rcx
   xor QWORD PTR [rbp + 144], r10
   xor r11, QWORD PTR [rbp + 152]
   and r11, rcx
   xor QWORD PTR [rbp + 152], r11
   ret
   .cfi_endproc
.size p256x_select6x, .-p256x_select6x

/**
 * void sharkssl_p256x_comb6(U64 r[12], const U32 *table, const U8 *digits,
 *                           U64 *scratch)
 * Six-tooth split comb: four groups of 32 Montgomery affine points, the
 * initial digit 44, then 11 rows of one doubling and four mixed
 * additions. Digit bit 7 is the sign; bits 1..5 select the entry. The
 * schedule and every table address are public. r receives Jacobian
 * Montgomery X, Y, Z. Selects with SSE2.
 */
.p2align 4
.globl sharkssl_p256x_comb6
.hidden sharkssl_p256x_comb6
.type sharkssl_p256x_comb6, @function
sharkssl_p256x_comb6:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   push r12
   .cfi_def_cfa_offset 32
   .cfi_offset r12, -32
   push r13
   .cfi_def_cfa_offset 40
   .cfi_offset r13, -40
   push r14
   .cfi_def_cfa_offset 48
   .cfi_offset r14, -48
   push r15
   .cfi_def_cfa_offset 56
   .cfi_offset r15, -56
   mov rbp, rcx
   mov QWORD PTR [rbp + 488], 0
   call p256x_comb6
   pxor xmm0, xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   pxor xmm4, xmm4
   pxor xmm5, xmm5
   pxor xmm6, xmm6
   pxor xmm7, xmm7
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor edi, edi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   pop r15
   .cfi_def_cfa_offset 48
   .cfi_restore r15
   pop r14
   .cfi_def_cfa_offset 40
   .cfi_restore r14
   pop r13
   .cfi_def_cfa_offset 32
   .cfi_restore r13
   pop r12
   .cfi_def_cfa_offset 24
   .cfi_restore r12
   pop rbp
   .cfi_def_cfa_offset 16
   .cfi_restore rbp
   pop rbx
   .cfi_def_cfa_offset 8
   .cfi_restore rbx
   ret
   .cfi_endproc
.size sharkssl_p256x_comb6, .-sharkssl_p256x_comb6

/**
 * void sharkssl_p256x_comb6x(U64 r[12], const U32 *table, const U8 *digits,
 *                           U64 *scratch)
 * Six-tooth split comb: four groups of 32 Montgomery affine points, the
 * initial digit 44, then 11 rows of one doubling and four mixed
 * additions. Digit bit 7 is the sign; bits 1..5 select the entry. The
 * schedule and every table address are public. r receives Jacobian
 * Montgomery X, Y, Z. Selects with AVX2.
 */
.p2align 4
.globl sharkssl_p256x_comb6x
.hidden sharkssl_p256x_comb6x
.type sharkssl_p256x_comb6x, @function
sharkssl_p256x_comb6x:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   push r12
   .cfi_def_cfa_offset 32
   .cfi_offset r12, -32
   push r13
   .cfi_def_cfa_offset 40
   .cfi_offset r13, -40
   push r14
   .cfi_def_cfa_offset 48
   .cfi_offset r14, -48
   push r15
   .cfi_def_cfa_offset 56
   .cfi_offset r15, -56
   mov rbp, rcx
   mov QWORD PTR [rbp + 488], 1
   call p256x_comb6
   pxor xmm0, xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   pxor xmm4, xmm4
   pxor xmm5, xmm5
   pxor xmm6, xmm6
   pxor xmm7, xmm7
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor edi, edi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   pop r15
   .cfi_def_cfa_offset 48
   .cfi_restore r15
   pop r14
   .cfi_def_cfa_offset 40
   .cfi_restore r14
   pop r13
   .cfi_def_cfa_offset 32
   .cfi_restore r13
   pop r12
   .cfi_def_cfa_offset 24
   .cfi_restore r12
   pop rbp
   .cfi_def_cfa_offset 16
   .cfi_restore rbp
   pop rbx
   .cfi_def_cfa_offset 8
   .cfi_restore rbx
   ret
   .cfi_endproc
.size sharkssl_p256x_comb6x, .-sharkssl_p256x_comb6x

/**
 * Body of sharkssl_p256x_comb6 and sharkssl_p256x_comb6x.
 */
.p2align 4
.type p256x_comb6, @function
p256x_comb6:
   .cfi_startproc
   mov QWORD PTR [rbp + 448], rdi
   mov QWORD PTR [rbp + 456], rsi
   mov QWORD PTR [rbp + 464], rdx
   movzx eax, BYTE PTR [rdx + 44]
   mov ecx, eax
   shr ecx, 7
   and eax, 63
   shr eax, 1
   mov edx, eax
   add rsi, 6144
   cmp QWORD PTR [rbp + 488], 0
   jne .Lp256x_comb6_ax
   call p256x_select6
   jmp .Lp256x_comb6_ad
.Lp256x_comb6_ax:
   call p256x_select6x
.Lp256x_comb6_ad:
   mov rax, QWORD PTR [rbp + 96]
   mov QWORD PTR [rbp], rax
   mov rax, QWORD PTR [rbp + 104]
   mov QWORD PTR [rbp + 8], rax
   mov rax, QWORD PTR [rbp + 112]
   mov QWORD PTR [rbp + 16], rax
   mov rax, QWORD PTR [rbp + 120]
   mov QWORD PTR [rbp + 24], rax
   mov rax, QWORD PTR [rbp + 128]
   mov QWORD PTR [rbp + 32], rax
   mov rax, QWORD PTR [rbp + 136]
   mov QWORD PTR [rbp + 40], rax
   mov rax, QWORD PTR [rbp + 144]
   mov QWORD PTR [rbp + 48], rax
   mov rax, QWORD PTR [rbp + 152]
   mov QWORD PTR [rbp + 56], rax
   mov rax, 0x0000000000000001
   mov QWORD PTR [rbp + 64], rax
   mov rax, 0xffffffff00000000
   mov QWORD PTR [rbp + 72], rax
   mov rax, 0xffffffffffffffff
   mov QWORD PTR [rbp + 80], rax
   mov rax, 0x00000000fffffffe
   mov QWORD PTR [rbp + 88], rax
   mov QWORD PTR [rbp + 472], 10
.Lp256x_comb6_row:
   mov r15d, 1
   call p256x_dbl
   mov QWORD PTR [rbp + 480], 3
.Lp256x_comb6_group:
   mov rax, QWORD PTR [rbp + 480]
   imul rcx, rax, 11
   add rcx, QWORD PTR [rbp + 472]
   mov rsi, QWORD PTR [rbp + 464]
   movzx edx, BYTE PTR [rsi + rcx]
   mov ecx, edx
   shr ecx, 7
   and edx, 63
   shr edx, 1
   shl rax, 11
   mov rsi, QWORD PTR [rbp + 456]
   add rsi, rax
   cmp QWORD PTR [rbp + 488], 0
   jne .Lp256x_comb6_bx
   call p256x_select6
   jmp .Lp256x_comb6_bd
.Lp256x_comb6_bx:
   call p256x_select6x
.Lp256x_comb6_bd:
   call p256x_madd
   sub QWORD PTR [rbp + 480], 1
   jnc .Lp256x_comb6_group
   sub QWORD PTR [rbp + 472], 1
   jnc .Lp256x_comb6_row
   mov rdi, QWORD PTR [rbp + 448]
   mov rax, QWORD PTR [rbp]
   mov QWORD PTR [rdi], rax
   mov rax, QWORD PTR [rbp + 8]
   mov QWORD PTR [rdi + 8], rax
   mov rax, QWORD PTR [rbp + 16]
   mov QWORD PTR [rdi + 16], rax
   mov rax, QWORD PTR [rbp + 24]
   mov QWORD PTR [rdi + 24], rax
   mov rax, QWORD PTR [rbp + 32]
   mov QWORD PTR [rdi + 32], rax
   mov rax, QWORD PTR [rbp + 40]
   mov QWORD PTR [rdi + 40], rax
   mov rax, QWORD PTR [rbp + 48]
   mov QWORD PTR [rdi + 48], rax
   mov rax, QWORD PTR [rbp + 56]
   mov QWORD PTR [rdi + 56], rax
   mov rax, QWORD PTR [rbp + 64]
   mov QWORD PTR [rdi + 64], rax
   mov rax, QWORD PTR [rbp + 72]
   mov QWORD PTR [rdi + 72], rax
   mov rax, QWORD PTR [rbp + 80]
   mov QWORD PTR [rdi + 80], rax
   mov rax, QWORD PTR [rbp + 88]
   mov QWORD PTR [rdi + 88], rax
   ret
   .cfi_endproc
.size p256x_comb6, .-p256x_comb6

/**
 * R = R + T in place, both Jacobian (R at rbp, T at TX, TY, TZ). Not
 * complete: R and T must be finite with R != +-T (proved for the window
 * schedule). U1 = X*TZ^2, U2 = TX*Z^2, S1 = Y*TZ^3, S2 = TY*Z^3,
 * H = U2 - U1, r = S2 - S1, X3 = r^2 - H^3 - 2 U1 H^2,
 * Y3 = r(U1 H^2 - X3) - S1 H^3, Z3 = Z*TZ*H.
 */
.p2align 4
.type p256x_addj, @function
p256x_addj:
   .cfi_startproc
   lea rdi, [rbp + 192]
   lea rsi, [rbp + 64]
   call p256x_sqr
   lea rdi, [rbp + 224]
   lea rsi, [rbp + 160]
   call p256x_sqr
   lea rdi, [rbp + 256]
   lea rsi, [rbp + 0]
   lea rbx, [rbp + 224]
   call p256x_mul
   lea rdi, [rbp + 288]
   lea rsi, [rbp + 96]
   lea rbx, [rbp + 192]
   call p256x_mul
   lea rdi, [rbp + 320]
   lea rsi, [rbp + 192]
   lea rbx, [rbp + 64]
   call p256x_mul
   lea rdi, [rbp + 352]
   lea rsi, [rbp + 224]
   lea rbx, [rbp + 160]
   call p256x_mul
   lea rdi, [rbp + 320]
   lea rsi, [rbp + 320]
   lea rbx, [rbp + 128]
   call p256x_mul
   lea rdi, [rbp + 352]
   lea rsi, [rbp + 352]
   lea rbx, [rbp + 32]
   call p256x_mul
   lea rdi, [rbp + 288]
   lea rsi, [rbp + 288]
   lea rbx, [rbp + 256]
   call p256x_sub
   mov rax, QWORD PTR [rbp + 288]
   or rax, QWORD PTR [rbp + 296]
   or rax, QWORD PTR [rbp + 304]
   or rax, QWORD PTR [rbp + 312]
   sub rax, 1
   sbb rax, rax
   or QWORD PTR [rbp + 496], rax
   lea rdi, [rbp + 64]
   lea rsi, [rbp + 64]
   lea rbx, [rbp + 160]
   call p256x_mul
   lea rdi, [rbp + 320]
   lea rsi, [rbp + 320]
   lea rbx, [rbp + 352]
   call p256x_sub
   lea rdi, [rbp + 384]
   lea rsi, [rbp + 288]
   call p256x_sqr
   lea rdi, [rbp + 64]
   lea rsi, [rbp + 64]
   lea rbx, [rbp + 288]
   call p256x_mul
   lea rdi, [rbp + 0]
   lea rsi, [rbp + 320]
   call p256x_sqr
   lea rdi, [rbp + 416]
   lea rsi, [rbp + 288]
   lea rbx, [rbp + 384]
   call p256x_mul
   lea rdi, [rbp + 256]
   lea rsi, [rbp + 256]
   lea rbx, [rbp + 384]
   call p256x_mul
   lea rdi, [rbp + 0]
   lea rsi, [rbp + 0]
   lea rbx, [rbp + 416]
   call p256x_sub
   lea rdi, [rbp + 352]
   lea rsi, [rbp + 352]
   lea rbx, [rbp + 416]
   call p256x_mul
   lea rdi, [rbp + 0]
   lea rsi, [rbp + 0]
   lea rbx, [rbp + 256]
   call p256x_xsub
   lea rdi, [rbp + 384]
   lea rsi, [rbp + 320]
   lea rbx, [rbp + 256]
   call p256x_mul
   lea rdi, [rbp + 32]
   lea rsi, [rbp + 384]
   lea rbx, [rbp + 352]
   call p256x_sub
   ret
   .cfi_endproc
.size p256x_addj, .-p256x_addj

/**
 * TX, TY, TZ = +-T[edx] from 16 Jacobian entries at rsi, each four
 * little-endian limbs of x, y and z; negated when ecx = 1. Every entry
 * is loaded and masked in two passes (x and y, then z); only the public
 * entry count drives the loops. Uses xmm0..7.
 */
.p2align 4
.type p256x_selectj, @function
p256x_selectj:
   .cfi_startproc
   movd xmm4, edx
   pshufd xmm4, xmm4, 0
   pxor xmm0, xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   xor eax, eax
.Lp256x_selectj_xy:
   movd xmm5, eax
   pshufd xmm5, xmm5, 0
   pcmpeqd xmm5, xmm4
   movdqu xmm6, XMMWORD PTR [rsi + 0]
   movdqu xmm7, XMMWORD PTR [rsi + 16]
   pand xmm6, xmm5
   pand xmm7, xmm5
   por xmm0, xmm6
   por xmm1, xmm7
   movdqu xmm6, XMMWORD PTR [rsi + 32]
   movdqu xmm7, XMMWORD PTR [rsi + 48]
   pand xmm6, xmm5
   pand xmm7, xmm5
   por xmm2, xmm6
   por xmm3, xmm7
   inc eax
   add rsi, 96
   cmp eax, 16
   jne .Lp256x_selectj_xy
   movdqu XMMWORD PTR [rbp + 96], xmm0
   movdqu XMMWORD PTR [rbp + 112], xmm1
   movdqu XMMWORD PTR [rbp + 128], xmm2
   movdqu XMMWORD PTR [rbp + 144], xmm3
   sub rsi, 1536
   pxor xmm0, xmm0
   pxor xmm1, xmm1
   xor eax, eax
.Lp256x_selectj_z:
   movd xmm5, eax
   pshufd xmm5, xmm5, 0
   pcmpeqd xmm5, xmm4
   movdqu xmm6, XMMWORD PTR [rsi + 64]
   movdqu xmm7, XMMWORD PTR [rsi + 80]
   pand xmm6, xmm5
   pand xmm7, xmm5
   por xmm0, xmm6
   por xmm1, xmm7
   inc eax
   add rsi, 96
   cmp eax, 16
   jne .Lp256x_selectj_z
   movdqu XMMWORD PTR [rbp + 160], xmm0
   movdqu XMMWORD PTR [rbp + 176], xmm1
   neg rcx
   mov r8, -1
   mov r9d, 0xffffffff
   xor r10d, r10d
   mov r11, QWORD PTR [rip + p256x_p3]
   sub r8, QWORD PTR [rbp + 128]
   sbb r9, QWORD PTR [rbp + 136]
   sbb r10, QWORD PTR [rbp + 144]
   sbb r11, QWORD PTR [rbp + 152]
   xor r8, QWORD PTR [rbp + 128]
   and r8, rcx
   xor QWORD PTR [rbp + 128], r8
   xor r9, QWORD PTR [rbp + 136]
   and r9, rcx
   xor QWORD PTR [rbp + 136], r9
   xor r10, QWORD PTR [rbp + 144]
   and r10, rcx
   xor QWORD PTR [rbp + 144], r10
   xor r11, QWORD PTR [rbp + 152]
   and r11, rcx
   xor QWORD PTR [rbp + 152], r11
   ret
   .cfi_endproc
.size p256x_selectj, .-p256x_selectj

/**
 * p256x_selectj with AVX2: one entry is three 32-byte rows. Uses ymm0..7
 * and clears the upper halves before returning.
 */
.p2align 4
.type p256x_selectjx, @function
p256x_selectjx:
   .cfi_startproc
   vmovd xmm4, edx
   vpbroadcastd ymm4, xmm4
   vpxor xmm0, xmm0, xmm0
   vpxor xmm1, xmm1, xmm1
   vpxor xmm2, xmm2, xmm2
   vpxor xmm5, xmm5, xmm5
   vpcmpeqd ymm6, ymm6, ymm6
   mov eax, 16
.Lp256x_selectjx_loop:
   vpcmpeqd ymm3, ymm5, ymm4
   vpand ymm7, ymm3, YMMWORD PTR [rsi + 0]
   vpor ymm0, ymm0, ymm7
   vpand ymm7, ymm3, YMMWORD PTR [rsi + 32]
   vpor ymm1, ymm1, ymm7
   vpand ymm7, ymm3, YMMWORD PTR [rsi + 64]
   vpor ymm2, ymm2, ymm7
   vpsubd ymm5, ymm5, ymm6
   add rsi, 96
   dec eax
   jnz .Lp256x_selectjx_loop
   vmovdqu YMMWORD PTR [rbp + 96], ymm0
   vmovdqu YMMWORD PTR [rbp + 128], ymm1
   vmovdqu YMMWORD PTR [rbp + 160], ymm2
   vzeroupper
   neg rcx
   mov r8, -1
   mov r9d, 0xffffffff
   xor r10d, r10d
   mov r11, QWORD PTR [rip + p256x_p3]
   sub r8, QWORD PTR [rbp + 128]
   sbb r9, QWORD PTR [rbp + 136]
   sbb r10, QWORD PTR [rbp + 144]
   sbb r11, QWORD PTR [rbp + 152]
   xor r8, QWORD PTR [rbp + 128]
   and r8, rcx
   xor QWORD PTR [rbp + 128], r8
   xor r9, QWORD PTR [rbp + 136]
   and r9, rcx
   xor QWORD PTR [rbp + 136], r9
   xor r10, QWORD PTR [rbp + 144]
   and r10, rcx
   xor QWORD PTR [rbp + 144], r10
   xor r11, QWORD PTR [rbp + 152]
   and r11, rcx
   xor QWORD PTR [rbp + 152], r11
   ret
   .cfi_endproc
.size p256x_selectjx, .-p256x_selectjx

/**
 * void sharkssl_p256x_mulq(U64 r[12], const U64 q[8], const U8 *digits,
 *                          U64 *scratch)
 * k*Q for a finite affine Q (little-endian Montgomery x, y) with the
 * fixed five-bit window of SharkSslECC_windowX64: the table Q, 3Q, ...,
 * 31Q at scratch + 512, then 51 steps of five doublings and one
 * Jacobian addition from the top digit 1. Digit bit 7 is the sign;
 * bits 1..4 select the entry. The schedule and every table address are
 * public. scratch holds 256 U64. r receives Jacobian Montgomery X, Y, Z.
 * Selects with SSE2.
 */
.p2align 4
.globl sharkssl_p256x_mulq
.hidden sharkssl_p256x_mulq
.type sharkssl_p256x_mulq, @function
sharkssl_p256x_mulq:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   push r12
   .cfi_def_cfa_offset 32
   .cfi_offset r12, -32
   push r13
   .cfi_def_cfa_offset 40
   .cfi_offset r13, -40
   push r14
   .cfi_def_cfa_offset 48
   .cfi_offset r14, -48
   push r15
   .cfi_def_cfa_offset 56
   .cfi_offset r15, -56
   mov rbp, rcx
   mov QWORD PTR [rbp + 488], 0
   call p256x_mulq
   pxor xmm0, xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   pxor xmm4, xmm4
   pxor xmm5, xmm5
   pxor xmm6, xmm6
   pxor xmm7, xmm7
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor edi, edi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   pop r15
   .cfi_def_cfa_offset 48
   .cfi_restore r15
   pop r14
   .cfi_def_cfa_offset 40
   .cfi_restore r14
   pop r13
   .cfi_def_cfa_offset 32
   .cfi_restore r13
   pop r12
   .cfi_def_cfa_offset 24
   .cfi_restore r12
   pop rbp
   .cfi_def_cfa_offset 16
   .cfi_restore rbp
   pop rbx
   .cfi_def_cfa_offset 8
   .cfi_restore rbx
   ret
   .cfi_endproc
.size sharkssl_p256x_mulq, .-sharkssl_p256x_mulq

/**
 * void sharkssl_p256x_mulqx(U64 r[12], const U64 q[8], const U8 *digits,
 *                          U64 *scratch)
 * k*Q for a finite affine Q (little-endian Montgomery x, y) with the
 * fixed five-bit window of SharkSslECC_windowX64: the table Q, 3Q, ...,
 * 31Q at scratch + 512, then 51 steps of five doublings and one
 * Jacobian addition from the top digit 1. Digit bit 7 is the sign;
 * bits 1..4 select the entry. The schedule and every table address are
 * public. scratch holds 256 U64. r receives Jacobian Montgomery X, Y, Z.
 * Selects with AVX2.
 */
.p2align 4
.globl sharkssl_p256x_mulqx
.hidden sharkssl_p256x_mulqx
.type sharkssl_p256x_mulqx, @function
sharkssl_p256x_mulqx:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   push r12
   .cfi_def_cfa_offset 32
   .cfi_offset r12, -32
   push r13
   .cfi_def_cfa_offset 40
   .cfi_offset r13, -40
   push r14
   .cfi_def_cfa_offset 48
   .cfi_offset r14, -48
   push r15
   .cfi_def_cfa_offset 56
   .cfi_offset r15, -56
   mov rbp, rcx
   mov QWORD PTR [rbp + 488], 1
   call p256x_mulq
   pxor xmm0, xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   pxor xmm4, xmm4
   pxor xmm5, xmm5
   pxor xmm6, xmm6
   pxor xmm7, xmm7
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor edi, edi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   pop r15
   .cfi_def_cfa_offset 48
   .cfi_restore r15
   pop r14
   .cfi_def_cfa_offset 40
   .cfi_restore r14
   pop r13
   .cfi_def_cfa_offset 32
   .cfi_restore r13
   pop r12
   .cfi_def_cfa_offset 24
   .cfi_restore r12
   pop rbp
   .cfi_def_cfa_offset 16
   .cfi_restore rbp
   pop rbx
   .cfi_def_cfa_offset 8
   .cfi_restore rbx
   ret
   .cfi_endproc
.size sharkssl_p256x_mulqx, .-sharkssl_p256x_mulqx

/**
 * Body of sharkssl_p256x_mulq and sharkssl_p256x_mulqx.
 */
.p2align 4
.type p256x_mulq, @function
p256x_mulq:
   .cfi_startproc
   mov QWORD PTR [rbp + 448], rdi
   mov QWORD PTR [rbp + 464], rdx
   mov rax, QWORD PTR [rsi]
   mov QWORD PTR [rbp + 512], rax
   mov rax, QWORD PTR [rsi + 8]
   mov QWORD PTR [rbp + 520], rax
   mov rax, QWORD PTR [rsi + 16]
   mov QWORD PTR [rbp + 528], rax
   mov rax, QWORD PTR [rsi + 24]
   mov QWORD PTR [rbp + 536], rax
   mov rax, QWORD PTR [rsi + 32]
   mov QWORD PTR [rbp + 544], rax
   mov rax, QWORD PTR [rsi + 40]
   mov QWORD PTR [rbp + 552], rax
   mov rax, QWORD PTR [rsi + 48]
   mov QWORD PTR [rbp + 560], rax
   mov rax, QWORD PTR [rsi + 56]
   mov QWORD PTR [rbp + 568], rax
   mov rax, 0x0000000000000001
   mov QWORD PTR [rbp + 576], rax
   mov rax, 0xffffffff00000000
   mov QWORD PTR [rbp + 584], rax
   mov rax, 0xffffffffffffffff
   mov QWORD PTR [rbp + 592], rax
   mov rax, 0x00000000fffffffe
   mov QWORD PTR [rbp + 600], rax
   /* 2Q in T, then T[j] = T[j - 1] + 2Q for j = 1..15. */
   mov rax, QWORD PTR [rbp + 512]
   mov QWORD PTR [rbp], rax
   mov rax, QWORD PTR [rbp + 520]
   mov QWORD PTR [rbp + 8], rax
   mov rax, QWORD PTR [rbp + 528]
   mov QWORD PTR [rbp + 16], rax
   mov rax, QWORD PTR [rbp + 536]
   mov QWORD PTR [rbp + 24], rax
   mov rax, QWORD PTR [rbp + 544]
   mov QWORD PTR [rbp + 32], rax
   mov rax, QWORD PTR [rbp + 552]
   mov QWORD PTR [rbp + 40], rax
   mov rax, QWORD PTR [rbp + 560]
   mov QWORD PTR [rbp + 48], rax
   mov rax, QWORD PTR [rbp + 568]
   mov QWORD PTR [rbp + 56], rax
   mov rax, QWORD PTR [rbp + 576]
   mov QWORD PTR [rbp + 64], rax
   mov rax, QWORD PTR [rbp + 584]
   mov QWORD PTR [rbp + 72], rax
   mov rax, QWORD PTR [rbp + 592]
   mov QWORD PTR [rbp + 80], rax
   mov rax, QWORD PTR [rbp + 600]
   mov QWORD PTR [rbp + 88], rax
   mov r15d, 1
   call p256x_dbl
   mov rax, QWORD PTR [rbp]
   mov QWORD PTR [rbp + 96], rax
   mov rax, QWORD PTR [rbp + 8]
   mov QWORD PTR [rbp + 104], rax
   mov rax, QWORD PTR [rbp + 16]
   mov QWORD PTR [rbp + 112], rax
   mov rax, QWORD PTR [rbp + 24]
   mov QWORD PTR [rbp + 120], rax
   mov rax, QWORD PTR [rbp + 32]
   mov QWORD PTR [rbp + 128], rax
   mov rax, QWORD PTR [rbp + 40]
   mov QWORD PTR [rbp + 136], rax
   mov rax, QWORD PTR [rbp + 48]
   mov QWORD PTR [rbp + 144], rax
   mov rax, QWORD PTR [rbp + 56]
   mov QWORD PTR [rbp + 152], rax
   mov rax, QWORD PTR [rbp + 64]
   mov QWORD PTR [rbp + 160], rax
   mov rax, QWORD PTR [rbp + 72]
   mov QWORD PTR [rbp + 168], rax
   mov rax, QWORD PTR [rbp + 80]
   mov QWORD PTR [rbp + 176], rax
   mov rax, QWORD PTR [rbp + 88]
   mov QWORD PTR [rbp + 184], rax
   mov rax, QWORD PTR [rbp + 512]
   mov QWORD PTR [rbp], rax
   mov rax, QWORD PTR [rbp + 520]
   mov QWORD PTR [rbp + 8], rax
   mov rax, QWORD PTR [rbp + 528]
   mov QWORD PTR [rbp + 16], rax
   mov rax, QWORD PTR [rbp + 536]
   mov QWORD PTR [rbp + 24], rax
   mov rax, QWORD PTR [rbp + 544]
   mov QWORD PTR [rbp + 32], rax
   mov rax, QWORD PTR [rbp + 552]
   mov QWORD PTR [rbp + 40], rax
   mov rax, QWORD PTR [rbp + 560]
   mov QWORD PTR [rbp + 48], rax
   mov rax, QWORD PTR [rbp + 568]
   mov QWORD PTR [rbp + 56], rax
   mov rax, QWORD PTR [rbp + 576]
   mov QWORD PTR [rbp + 64], rax
   mov rax, QWORD PTR [rbp + 584]
   mov QWORD PTR [rbp + 72], rax
   mov rax, QWORD PTR [rbp + 592]
   mov QWORD PTR [rbp + 80], rax
   mov rax, QWORD PTR [rbp + 600]
   mov QWORD PTR [rbp + 88], rax
   mov QWORD PTR [rbp + 472], 15
   mov QWORD PTR [rbp + 480], 608
.Lp256x_mulq_table:
   call p256x_addj
   mov rdi, QWORD PTR [rbp + 480]
   add rdi, rbp
   mov rax, QWORD PTR [rbp]
   mov QWORD PTR [rdi], rax
   mov rax, QWORD PTR [rbp + 8]
   mov QWORD PTR [rdi + 8], rax
   mov rax, QWORD PTR [rbp + 16]
   mov QWORD PTR [rdi + 16], rax
   mov rax, QWORD PTR [rbp + 24]
   mov QWORD PTR [rdi + 24], rax
   mov rax, QWORD PTR [rbp + 32]
   mov QWORD PTR [rdi + 32], rax
   mov rax, QWORD PTR [rbp + 40]
   mov QWORD PTR [rdi + 40], rax
   mov rax, QWORD PTR [rbp + 48]
   mov QWORD PTR [rdi + 48], rax
   mov rax, QWORD PTR [rbp + 56]
   mov QWORD PTR [rdi + 56], rax
   mov rax, QWORD PTR [rbp + 64]
   mov QWORD PTR [rdi + 64], rax
   mov rax, QWORD PTR [rbp + 72]
   mov QWORD PTR [rdi + 72], rax
   mov rax, QWORD PTR [rbp + 80]
   mov QWORD PTR [rdi + 80], rax
   mov rax, QWORD PTR [rbp + 88]
   mov QWORD PTR [rdi + 88], rax
   add QWORD PTR [rbp + 480], 96
   sub QWORD PTR [rbp + 472], 1
   jnz .Lp256x_mulq_table
   /* R = Q for the top digit 1, then digits 50 down to 0. */
   mov rax, QWORD PTR [rbp + 512]
   mov QWORD PTR [rbp], rax
   mov rax, QWORD PTR [rbp + 520]
   mov QWORD PTR [rbp + 8], rax
   mov rax, QWORD PTR [rbp + 528]
   mov QWORD PTR [rbp + 16], rax
   mov rax, QWORD PTR [rbp + 536]
   mov QWORD PTR [rbp + 24], rax
   mov rax, QWORD PTR [rbp + 544]
   mov QWORD PTR [rbp + 32], rax
   mov rax, QWORD PTR [rbp + 552]
   mov QWORD PTR [rbp + 40], rax
   mov rax, QWORD PTR [rbp + 560]
   mov QWORD PTR [rbp + 48], rax
   mov rax, QWORD PTR [rbp + 568]
   mov QWORD PTR [rbp + 56], rax
   mov rax, QWORD PTR [rbp + 576]
   mov QWORD PTR [rbp + 64], rax
   mov rax, QWORD PTR [rbp + 584]
   mov QWORD PTR [rbp + 72], rax
   mov rax, QWORD PTR [rbp + 592]
   mov QWORD PTR [rbp + 80], rax
   mov rax, QWORD PTR [rbp + 600]
   mov QWORD PTR [rbp + 88], rax
   mov QWORD PTR [rbp + 472], 50
.Lp256x_mulq_digit:
   mov r15d, 5
   call p256x_dbl
   mov rax, QWORD PTR [rbp + 472]
   mov rsi, QWORD PTR [rbp + 464]
   movzx edx, BYTE PTR [rsi + rax]
   mov ecx, edx
   shr ecx, 7
   and edx, 63
   shr edx, 1
   lea rsi, [rbp + 512]
   cmp QWORD PTR [rbp + 488], 0
   jne .Lp256x_mulq_selx
   call p256x_selectj
   jmp .Lp256x_mulq_seld
.Lp256x_mulq_selx:
   call p256x_selectjx
.Lp256x_mulq_seld:
   call p256x_addj
   sub QWORD PTR [rbp + 472], 1
   jnc .Lp256x_mulq_digit
   mov rdi, QWORD PTR [rbp + 448]
   mov rax, QWORD PTR [rbp]
   mov QWORD PTR [rdi], rax
   mov rax, QWORD PTR [rbp + 8]
   mov QWORD PTR [rdi + 8], rax
   mov rax, QWORD PTR [rbp + 16]
   mov QWORD PTR [rdi + 16], rax
   mov rax, QWORD PTR [rbp + 24]
   mov QWORD PTR [rdi + 24], rax
   mov rax, QWORD PTR [rbp + 32]
   mov QWORD PTR [rdi + 32], rax
   mov rax, QWORD PTR [rbp + 40]
   mov QWORD PTR [rdi + 40], rax
   mov rax, QWORD PTR [rbp + 48]
   mov QWORD PTR [rdi + 48], rax
   mov rax, QWORD PTR [rbp + 56]
   mov QWORD PTR [rdi + 56], rax
   mov rax, QWORD PTR [rbp + 64]
   mov QWORD PTR [rdi + 64], rax
   mov rax, QWORD PTR [rbp + 72]
   mov QWORD PTR [rdi + 72], rax
   mov rax, QWORD PTR [rbp + 80]
   mov QWORD PTR [rdi + 80], rax
   mov rax, QWORD PTR [rbp + 88]
   mov QWORD PTR [rdi + 88], rax
   ret
   .cfi_endproc
.size p256x_mulq, .-p256x_mulq

/**
 * int sharkssl_p256x_verify(U64 r[12], const U64 q[8], const U32 *ops,
 *                           U64 *scratch)
 * u G + v Q for ECDSA verification, all inputs public. q is affine Q
 * (little-endian Montgomery x, y); Q, 3Q, ..., 15Q are built at
 * scratch + 512 in Jacobian coordinates. Each op: bits 16..31 doublings
 * first, then bit 9 ends the list; else bits 0..6 the odd magnitude of
 * the digit, bit 7 its sign, bit 8 the affine G table whose address is
 * at scratch + 456, bit 10 starts R at the entry instead of adding it.
 * scratch holds 160 U64. r receives Jacobian Montgomery X, Y, Z. Returns
 * 1 when an addition met equal or opposite points (r is then not the
 * sum), else 0.
 */
.p2align 4
.globl sharkssl_p256x_verify
.hidden sharkssl_p256x_verify
.type sharkssl_p256x_verify, @function
sharkssl_p256x_verify:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   push r12
   .cfi_def_cfa_offset 32
   .cfi_offset r12, -32
   push r13
   .cfi_def_cfa_offset 40
   .cfi_offset r13, -40
   push r14
   .cfi_def_cfa_offset 48
   .cfi_offset r14, -48
   push r15
   .cfi_def_cfa_offset 56
   .cfi_offset r15, -56
   mov rbp, rcx
   call p256x_verify
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor edi, edi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   pop r15
   .cfi_def_cfa_offset 48
   .cfi_restore r15
   pop r14
   .cfi_def_cfa_offset 40
   .cfi_restore r14
   pop r13
   .cfi_def_cfa_offset 32
   .cfi_restore r13
   pop r12
   .cfi_def_cfa_offset 24
   .cfi_restore r12
   pop rbp
   .cfi_def_cfa_offset 16
   .cfi_restore rbp
   pop rbx
   .cfi_def_cfa_offset 8
   .cfi_restore rbx
   ret
   .cfi_endproc
.size sharkssl_p256x_verify, .-sharkssl_p256x_verify

/**
 * Body of sharkssl_p256x_verify.
 */
.p2align 4
.type p256x_verify, @function
p256x_verify:
   .cfi_startproc
   mov QWORD PTR [rbp + 448], rdi
   mov QWORD PTR [rbp + 464], rdx
   mov rax, QWORD PTR [rsi]
   mov QWORD PTR [rbp + 512], rax
   mov rax, QWORD PTR [rsi + 8]
   mov QWORD PTR [rbp + 520], rax
   mov rax, QWORD PTR [rsi + 16]
   mov QWORD PTR [rbp + 528], rax
   mov rax, QWORD PTR [rsi + 24]
   mov QWORD PTR [rbp + 536], rax
   mov rax, QWORD PTR [rsi + 32]
   mov QWORD PTR [rbp + 544], rax
   mov rax, QWORD PTR [rsi + 40]
   mov QWORD PTR [rbp + 552], rax
   mov rax, QWORD PTR [rsi + 48]
   mov QWORD PTR [rbp + 560], rax
   mov rax, QWORD PTR [rsi + 56]
   mov QWORD PTR [rbp + 568], rax
   mov rax, 0x0000000000000001
   mov QWORD PTR [rbp + 576], rax
   mov rax, 0xffffffff00000000
   mov QWORD PTR [rbp + 584], rax
   mov rax, 0xffffffffffffffff
   mov QWORD PTR [rbp + 592], rax
   mov rax, 0x00000000fffffffe
   mov QWORD PTR [rbp + 600], rax
   /* 2Q in T, then T[j] = T[j - 1] + 2Q for j = 1..7. */
   mov rax, QWORD PTR [rbp + 512]
   mov QWORD PTR [rbp], rax
   mov rax, QWORD PTR [rbp + 520]
   mov QWORD PTR [rbp + 8], rax
   mov rax, QWORD PTR [rbp + 528]
   mov QWORD PTR [rbp + 16], rax
   mov rax, QWORD PTR [rbp + 536]
   mov QWORD PTR [rbp + 24], rax
   mov rax, QWORD PTR [rbp + 544]
   mov QWORD PTR [rbp + 32], rax
   mov rax, QWORD PTR [rbp + 552]
   mov QWORD PTR [rbp + 40], rax
   mov rax, QWORD PTR [rbp + 560]
   mov QWORD PTR [rbp + 48], rax
   mov rax, QWORD PTR [rbp + 568]
   mov QWORD PTR [rbp + 56], rax
   mov rax, QWORD PTR [rbp + 576]
   mov QWORD PTR [rbp + 64], rax
   mov rax, QWORD PTR [rbp + 584]
   mov QWORD PTR [rbp + 72], rax
   mov rax, QWORD PTR [rbp + 592]
   mov QWORD PTR [rbp + 80], rax
   mov rax, QWORD PTR [rbp + 600]
   mov QWORD PTR [rbp + 88], rax
   mov r15d, 1
   call p256x_dbl
   mov rax, QWORD PTR [rbp]
   mov QWORD PTR [rbp + 96], rax
   mov rax, QWORD PTR [rbp + 8]
   mov QWORD PTR [rbp + 104], rax
   mov rax, QWORD PTR [rbp + 16]
   mov QWORD PTR [rbp + 112], rax
   mov rax, QWORD PTR [rbp + 24]
   mov QWORD PTR [rbp + 120], rax
   mov rax, QWORD PTR [rbp + 32]
   mov QWORD PTR [rbp + 128], rax
   mov rax, QWORD PTR [rbp + 40]
   mov QWORD PTR [rbp + 136], rax
   mov rax, QWORD PTR [rbp + 48]
   mov QWORD PTR [rbp + 144], rax
   mov rax, QWORD PTR [rbp + 56]
   mov QWORD PTR [rbp + 152], rax
   mov rax, QWORD PTR [rbp + 64]
   mov QWORD PTR [rbp + 160], rax
   mov rax, QWORD PTR [rbp + 72]
   mov QWORD PTR [rbp + 168], rax
   mov rax, QWORD PTR [rbp + 80]
   mov QWORD PTR [rbp + 176], rax
   mov rax, QWORD PTR [rbp + 88]
   mov QWORD PTR [rbp + 184], rax
   mov rax, QWORD PTR [rbp + 512]
   mov QWORD PTR [rbp], rax
   mov rax, QWORD PTR [rbp + 520]
   mov QWORD PTR [rbp + 8], rax
   mov rax, QWORD PTR [rbp + 528]
   mov QWORD PTR [rbp + 16], rax
   mov rax, QWORD PTR [rbp + 536]
   mov QWORD PTR [rbp + 24], rax
   mov rax, QWORD PTR [rbp + 544]
   mov QWORD PTR [rbp + 32], rax
   mov rax, QWORD PTR [rbp + 552]
   mov QWORD PTR [rbp + 40], rax
   mov rax, QWORD PTR [rbp + 560]
   mov QWORD PTR [rbp + 48], rax
   mov rax, QWORD PTR [rbp + 568]
   mov QWORD PTR [rbp + 56], rax
   mov rax, QWORD PTR [rbp + 576]
   mov QWORD PTR [rbp + 64], rax
   mov rax, QWORD PTR [rbp + 584]
   mov QWORD PTR [rbp + 72], rax
   mov rax, QWORD PTR [rbp + 592]
   mov QWORD PTR [rbp + 80], rax
   mov rax, QWORD PTR [rbp + 600]
   mov QWORD PTR [rbp + 88], rax
   mov QWORD PTR [rbp + 472], 7
   mov QWORD PTR [rbp + 480], 608
.Lp256x_verify_table:
   call p256x_addj
   mov rdi, QWORD PTR [rbp + 480]
   add rdi, rbp
   mov rax, QWORD PTR [rbp]
   mov QWORD PTR [rdi], rax
   mov rax, QWORD PTR [rbp + 8]
   mov QWORD PTR [rdi + 8], rax
   mov rax, QWORD PTR [rbp + 16]
   mov QWORD PTR [rdi + 16], rax
   mov rax, QWORD PTR [rbp + 24]
   mov QWORD PTR [rdi + 24], rax
   mov rax, QWORD PTR [rbp + 32]
   mov QWORD PTR [rdi + 32], rax
   mov rax, QWORD PTR [rbp + 40]
   mov QWORD PTR [rdi + 40], rax
   mov rax, QWORD PTR [rbp + 48]
   mov QWORD PTR [rdi + 48], rax
   mov rax, QWORD PTR [rbp + 56]
   mov QWORD PTR [rdi + 56], rax
   mov rax, QWORD PTR [rbp + 64]
   mov QWORD PTR [rdi + 64], rax
   mov rax, QWORD PTR [rbp + 72]
   mov QWORD PTR [rdi + 72], rax
   mov rax, QWORD PTR [rbp + 80]
   mov QWORD PTR [rdi + 80], rax
   mov rax, QWORD PTR [rbp + 88]
   mov QWORD PTR [rdi + 88], rax
   add QWORD PTR [rbp + 480], 96
   sub QWORD PTR [rbp + 472], 1
   jnz .Lp256x_verify_table
   mov QWORD PTR [rbp + 496], 0
.Lp256x_verify_op:
   mov rsi, QWORD PTR [rbp + 464]
   mov eax, DWORD PTR [rsi]
   add rsi, 4
   mov QWORD PTR [rbp + 464], rsi
   mov QWORD PTR [rbp + 472], rax
   shr eax, 16
   jz .Lp256x_verify_entry
   mov r15d, eax
   call p256x_dbl
.Lp256x_verify_entry:
   mov rax, QWORD PTR [rbp + 472]
   test eax, 512
   jnz .Lp256x_verify_done
   mov edx, eax
   and edx, 127
   shr edx, 1
   test eax, 256
   jnz .Lp256x_verify_g
   imul edx, edx, 96
   lea rsi, [rbp + rdx + 512]
   mov rax, QWORD PTR [rsi]
   mov QWORD PTR [rbp + 96], rax
   mov rax, QWORD PTR [rsi + 8]
   mov QWORD PTR [rbp + 104], rax
   mov rax, QWORD PTR [rsi + 16]
   mov QWORD PTR [rbp + 112], rax
   mov rax, QWORD PTR [rsi + 24]
   mov QWORD PTR [rbp + 120], rax
   mov rax, QWORD PTR [rsi + 32]
   mov QWORD PTR [rbp + 128], rax
   mov rax, QWORD PTR [rsi + 40]
   mov QWORD PTR [rbp + 136], rax
   mov rax, QWORD PTR [rsi + 48]
   mov QWORD PTR [rbp + 144], rax
   mov rax, QWORD PTR [rsi + 56]
   mov QWORD PTR [rbp + 152], rax
   mov rax, QWORD PTR [rsi + 64]
   mov QWORD PTR [rbp + 160], rax
   mov rax, QWORD PTR [rsi + 72]
   mov QWORD PTR [rbp + 168], rax
   mov rax, QWORD PTR [rsi + 80]
   mov QWORD PTR [rbp + 176], rax
   mov rax, QWORD PTR [rsi + 88]
   mov QWORD PTR [rbp + 184], rax
   jmp .Lp256x_verify_sign
.Lp256x_verify_g:
   shl edx, 6
   add rdx, QWORD PTR [rbp + 456]
   mov rax, QWORD PTR [rdx]
   mov QWORD PTR [rbp + 96], rax
   mov rax, QWORD PTR [rdx + 8]
   mov QWORD PTR [rbp + 104], rax
   mov rax, QWORD PTR [rdx + 16]
   mov QWORD PTR [rbp + 112], rax
   mov rax, QWORD PTR [rdx + 24]
   mov QWORD PTR [rbp + 120], rax
   mov rax, QWORD PTR [rdx + 32]
   mov QWORD PTR [rbp + 128], rax
   mov rax, QWORD PTR [rdx + 40]
   mov QWORD PTR [rbp + 136], rax
   mov rax, QWORD PTR [rdx + 48]
   mov QWORD PTR [rbp + 144], rax
   mov rax, QWORD PTR [rdx + 56]
   mov QWORD PTR [rbp + 152], rax
   mov rax, 0x0000000000000001
   mov QWORD PTR [rbp + 160], rax
   mov rax, 0xffffffff00000000
   mov QWORD PTR [rbp + 168], rax
   mov rax, 0xffffffffffffffff
   mov QWORD PTR [rbp + 176], rax
   mov rax, 0x00000000fffffffe
   mov QWORD PTR [rbp + 184], rax
.Lp256x_verify_sign:
   /* TY = p - TY for a negative digit (TY is never zero). */
   test DWORD PTR [rbp + 472], 128
   jz .Lp256x_verify_add
   mov r8, -1
   mov r9d, 0xffffffff
   xor r10d, r10d
   mov r11, QWORD PTR [rip + p256x_p3]
   sub r8, QWORD PTR [rbp + 128]
   sbb r9, QWORD PTR [rbp + 136]
   sbb r10, QWORD PTR [rbp + 144]
   sbb r11, QWORD PTR [rbp + 152]
   mov QWORD PTR [rbp + 128], r8
   mov QWORD PTR [rbp + 136], r9
   mov QWORD PTR [rbp + 144], r10
   mov QWORD PTR [rbp + 152], r11
.Lp256x_verify_add:
   mov eax, DWORD PTR [rbp + 472]
   test eax, 1024
   jnz .Lp256x_verify_init
   test eax, 256
   jnz .Lp256x_verify_madd
   call p256x_addj
   jmp .Lp256x_verify_op
.Lp256x_verify_madd:
   call p256x_madd
   jmp .Lp256x_verify_op
.Lp256x_verify_init:
   mov rax, QWORD PTR [rbp + 96]
   mov QWORD PTR [rbp], rax
   mov rax, QWORD PTR [rbp + 104]
   mov QWORD PTR [rbp + 8], rax
   mov rax, QWORD PTR [rbp + 112]
   mov QWORD PTR [rbp + 16], rax
   mov rax, QWORD PTR [rbp + 120]
   mov QWORD PTR [rbp + 24], rax
   mov rax, QWORD PTR [rbp + 128]
   mov QWORD PTR [rbp + 32], rax
   mov rax, QWORD PTR [rbp + 136]
   mov QWORD PTR [rbp + 40], rax
   mov rax, QWORD PTR [rbp + 144]
   mov QWORD PTR [rbp + 48], rax
   mov rax, QWORD PTR [rbp + 152]
   mov QWORD PTR [rbp + 56], rax
   mov rax, QWORD PTR [rbp + 160]
   mov QWORD PTR [rbp + 64], rax
   mov rax, QWORD PTR [rbp + 168]
   mov QWORD PTR [rbp + 72], rax
   mov rax, QWORD PTR [rbp + 176]
   mov QWORD PTR [rbp + 80], rax
   mov rax, QWORD PTR [rbp + 184]
   mov QWORD PTR [rbp + 88], rax
   jmp .Lp256x_verify_op
.Lp256x_verify_done:
   mov rdi, QWORD PTR [rbp + 448]
   mov rax, QWORD PTR [rbp]
   mov QWORD PTR [rdi], rax
   mov rax, QWORD PTR [rbp + 8]
   mov QWORD PTR [rdi + 8], rax
   mov rax, QWORD PTR [rbp + 16]
   mov QWORD PTR [rdi + 16], rax
   mov rax, QWORD PTR [rbp + 24]
   mov QWORD PTR [rdi + 24], rax
   mov rax, QWORD PTR [rbp + 32]
   mov QWORD PTR [rdi + 32], rax
   mov rax, QWORD PTR [rbp + 40]
   mov QWORD PTR [rdi + 40], rax
   mov rax, QWORD PTR [rbp + 48]
   mov QWORD PTR [rdi + 48], rax
   mov rax, QWORD PTR [rbp + 56]
   mov QWORD PTR [rdi + 56], rax
   mov rax, QWORD PTR [rbp + 64]
   mov QWORD PTR [rdi + 64], rax
   mov rax, QWORD PTR [rbp + 72]
   mov QWORD PTR [rdi + 72], rax
   mov rax, QWORD PTR [rbp + 80]
   mov QWORD PTR [rdi + 80], rax
   mov rax, QWORD PTR [rbp + 88]
   mov QWORD PTR [rdi + 88], rax
   mov rax, QWORD PTR [rbp + 496]
   and eax, 1
   ret
   .cfi_endproc
.size p256x_verify, .-p256x_verify

/**
 * int sharkssl_p256x_probe(void): bit 0 when CPUID leaf 7 reports BMI2 and
 * ADX; bit 1 when AVX2 is reported and the OS saves the YMM state (OSXSAVE
 * and XCR0 bits 1 and 2).
 */
.p2align 4
.globl sharkssl_p256x_probe
.hidden sharkssl_p256x_probe
.type sharkssl_p256x_probe, @function
sharkssl_p256x_probe:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   xor eax, eax
   cpuid
   cmp eax, 7
   jb .Lp256x_probe_none
   mov eax, 1
   cpuid
   mov r8d, ecx
   mov eax, 7
   xor ecx, ecx
   cpuid
   mov eax, ebx
   mov r9d, ebx
   shr r9d, 19
   shr eax, 8
   and eax, r9d
   and eax, 1
   mov r9d, r8d
   shr r9d, 27
   shr r8d, 28
   and r8d, r9d
   shr ebx, 5
   and r8d, ebx
   test r8d, 1
   jz .Lp256x_probe_done
   mov r10d, eax
   xor ecx, ecx
   xgetbv
   and eax, 6
   cmp eax, 6
   mov eax, r10d
   jne .Lp256x_probe_done
   or eax, 2
   jmp .Lp256x_probe_done
.Lp256x_probe_none:
   xor eax, eax
.Lp256x_probe_done:
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor edi, edi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   pop rbx
   .cfi_def_cfa_offset 8
   .cfi_restore rbx
   ret
   .cfi_endproc
.size sharkssl_p256x_probe, .-sharkssl_p256x_probe

/**
 * void sharkssl_p256x_mul(U64 r[4], const U64 a[4], const U64 b[4])
 */
.p2align 4
.globl sharkssl_p256x_mul
.hidden sharkssl_p256x_mul
.type sharkssl_p256x_mul, @function
sharkssl_p256x_mul:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   push r12
   .cfi_def_cfa_offset 32
   .cfi_offset r12, -32
   push r13
   .cfi_def_cfa_offset 40
   .cfi_offset r13, -40
   push r14
   .cfi_def_cfa_offset 48
   .cfi_offset r14, -48
   push r15
   .cfi_def_cfa_offset 56
   .cfi_offset r15, -56
   mov rbx, rdx
   call p256x_mul
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor edi, edi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   pop r15
   .cfi_def_cfa_offset 48
   .cfi_restore r15
   pop r14
   .cfi_def_cfa_offset 40
   .cfi_restore r14
   pop r13
   .cfi_def_cfa_offset 32
   .cfi_restore r13
   pop r12
   .cfi_def_cfa_offset 24
   .cfi_restore r12
   pop rbp
   .cfi_def_cfa_offset 16
   .cfi_restore rbp
   pop rbx
   .cfi_def_cfa_offset 8
   .cfi_restore rbx
   ret
   .cfi_endproc
.size sharkssl_p256x_mul, .-sharkssl_p256x_mul

/**
 * void sharkssl_p256x_sqrn(U64 r[4], const U64 a[4], U32 n), n >= 1 public
 */
.p2align 4
.globl sharkssl_p256x_sqrn
.hidden sharkssl_p256x_sqrn
.type sharkssl_p256x_sqrn, @function
sharkssl_p256x_sqrn:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   push r12
   .cfi_def_cfa_offset 32
   .cfi_offset r12, -32
   push r13
   .cfi_def_cfa_offset 40
   .cfi_offset r13, -40
   push r14
   .cfi_def_cfa_offset 48
   .cfi_offset r14, -48
   push r15
   .cfi_def_cfa_offset 56
   .cfi_offset r15, -56
   mov r15d, edx
   call p256x_sqr
.Lp256x_sqrn_loop:
   dec r15d
   jz .Lp256x_sqrn_done
   mov rsi, rdi
   call p256x_sqr
   jmp .Lp256x_sqrn_loop
.Lp256x_sqrn_done:
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor edi, edi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   pop r15
   .cfi_def_cfa_offset 48
   .cfi_restore r15
   pop r14
   .cfi_def_cfa_offset 40
   .cfi_restore r14
   pop r13
   .cfi_def_cfa_offset 32
   .cfi_restore r13
   pop r12
   .cfi_def_cfa_offset 24
   .cfi_restore r12
   pop rbp
   .cfi_def_cfa_offset 16
   .cfi_restore rbp
   pop rbx
   .cfi_def_cfa_offset 8
   .cfi_restore rbx
   ret
   .cfi_endproc
.size sharkssl_p256x_sqrn, .-sharkssl_p256x_sqrn

/**
 * int sharkssl_p256x_inv(U64 r[4], const U64 a[4], U32 order)
 * order = 0: r = R^2/a mod p, the Montgomery inverse (R = 2^256, BMI2 and
 * ADX for the final product by R^3). order = 1: r = 1/a modulo the group
 * order. Returns 1, or 0 with r = 0 when a is not invertible. Bernstein and Yang,
 * Fast constant-time gcd computation and modular inversion, with delta
 * starting at 1/2: 590 divsteps suffice for 256-bit inputs, here ten
 * batches of 60. eta = -delta - 1/2. A batch runs two halves of 30 steps
 * on the low 60 bits of f and g. Each half packs its matrix rows as
 * u + v*2^32 and q + r*2^32, |u| + |v| <= 2^30. The product of both
 * halves, scaled by 2^60, is applied to f, g and to d, e with f = d*a and
 * g = e*a modulo m. Limbs hold 60 bits, the fifth is signed. Adding k*m
 * makes d, e divisible by 2^60,
 * so each batch increases their bound by at most m. The loop counts,
 * branches and addresses depend only on the public modulus choice.
 */
.p2align 4
.globl sharkssl_p256x_inv
.hidden sharkssl_p256x_inv
.type sharkssl_p256x_inv, @function
sharkssl_p256x_inv:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   push r12
   .cfi_def_cfa_offset 32
   .cfi_offset r12, -32
   push r13
   .cfi_def_cfa_offset 40
   .cfi_offset r13, -40
   push r14
   .cfi_def_cfa_offset 48
   .cfi_offset r14, -48
   push r15
   .cfi_def_cfa_offset 56
   .cfi_offset r15, -56
   sub rsp, 240
   .cfi_def_cfa_offset 296
   mov QWORD PTR [rsp + 168], rdi
   mov QWORD PTR [rsp + 224], rdx
   lea r14, [rip + p256x_inv_p]
   lea rax, [rip + p256x_inv_n]
   test edx, edx
   cmovnz r14, rax
   mov QWORD PTR [rsp + 176], r14
   mov rbp, 0x0fffffffffffffff
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   mov rax, r8
   and rax, rbp
   mov QWORD PTR [rsp + 40], rax
   shrd r8, r9, 60
   and r8, rbp
   mov QWORD PTR [rsp + 48], r8
   shrd r9, r10, 56
   and r9, rbp
   mov QWORD PTR [rsp + 56], r9
   shrd r10, r11, 52
   and r10, rbp
   mov QWORD PTR [rsp + 64], r10
   shr r11, 48
   mov QWORD PTR [rsp + 72], r11
   xor eax, eax
   mov rcx, QWORD PTR [r14]
   mov QWORD PTR [rsp + 0], rcx
   mov QWORD PTR [rsp + 80], rax
   mov QWORD PTR [rsp + 120], rax
   mov rcx, QWORD PTR [r14 + 8]
   mov QWORD PTR [rsp + 8], rcx
   mov QWORD PTR [rsp + 88], rax
   mov QWORD PTR [rsp + 128], rax
   mov rcx, QWORD PTR [r14 + 16]
   mov QWORD PTR [rsp + 16], rcx
   mov QWORD PTR [rsp + 96], rax
   mov QWORD PTR [rsp + 136], rax
   mov rcx, QWORD PTR [r14 + 24]
   mov QWORD PTR [rsp + 24], rcx
   mov QWORD PTR [rsp + 104], rax
   mov QWORD PTR [rsp + 144], rax
   mov rcx, QWORD PTR [r14 + 32]
   mov QWORD PTR [rsp + 32], rcx
   mov QWORD PTR [rsp + 112], rax
   mov QWORD PTR [rsp + 152], rax
   mov QWORD PTR [rsp + 120], 1
   mov QWORD PTR [rsp + 160], -1
   mov QWORD PTR [rsp + 184], 10
.Lp256x_inv_batch:
   mov r8, QWORD PTR [rsp + 0]
   mov r9, QWORD PTR [rsp + 40]
   mov r14, QWORD PTR [rsp + 160]
   mov r10d, 1
   mov r12, 0x100000000
   xor esi, esi
   mov r15d, 15
.Lp256x_inv_half1:
   lea rcx, [r9 + r8]
   mov rdx, r9
   sub rdx, r8
   lea rax, [r12 + r10]
   mov rbx, r12
   sub rbx, r10
   mov rdi, r14
   sar rdi, 63
   cmovs rcx, rdx
   cmovs rax, rbx
   test r9b, 1
   cmovz rcx, r9
   cmovz rax, r12
   cmovz rdi, rsi
   test rdi, rdi
   cmovnz r8, r9
   cmovnz r10, r12
   xor r14, rdi
   sub r14, 1
   shr rcx, 1
   add r10, r10
   lea r9, [rcx + r8]
   mov rdx, rcx
   sub rdx, r8
   lea r12, [rax + r10]
   mov rbx, rax
   sub rbx, r10
   mov rdi, r14
   sar rdi, 63
   cmovs r9, rdx
   cmovs r12, rbx
   test cl, 1
   cmovz r9, rcx
   cmovz r12, rax
   cmovz rdi, rsi
   test rdi, rdi
   cmovnz r8, rcx
   cmovnz r10, rax
   xor r14, rdi
   sub r14, 1
   shr r9, 1
   add r10, r10
   dec r15d
   jnz .Lp256x_inv_half1
   movsxd rax, r10d
   mov QWORD PTR [rsp + 192], rax
   sub r10, rax
   sar r10, 32
   mov QWORD PTR [rsp + 200], r10
   movsxd rax, r12d
   mov QWORD PTR [rsp + 208], rax
   sub r12, rax
   sar r12, 32
   mov QWORD PTR [rsp + 216], r12
   mov r10d, 1
   mov r12, 0x100000000
   xor esi, esi
   mov r15d, 15
.Lp256x_inv_half2:
   lea rcx, [r9 + r8]
   mov rdx, r9
   sub rdx, r8
   lea rax, [r12 + r10]
   mov rbx, r12
   sub rbx, r10
   mov rdi, r14
   sar rdi, 63
   cmovs rcx, rdx
   cmovs rax, rbx
   test r9b, 1
   cmovz rcx, r9
   cmovz rax, r12
   cmovz rdi, rsi
   test rdi, rdi
   cmovnz r8, r9
   cmovnz r10, r12
   xor r14, rdi
   sub r14, 1
   shr rcx, 1
   add r10, r10
   lea r9, [rcx + r8]
   mov rdx, rcx
   sub rdx, r8
   lea r12, [rax + r10]
   mov rbx, rax
   sub rbx, r10
   mov rdi, r14
   sar rdi, 63
   cmovs r9, rdx
   cmovs r12, rbx
   test cl, 1
   cmovz r9, rcx
   cmovz r12, rax
   cmovz rdi, rsi
   test rdi, rdi
   cmovnz r8, rcx
   cmovnz r10, rax
   xor r14, rdi
   sub r14, 1
   shr r9, 1
   add r10, r10
   dec r15d
   jnz .Lp256x_inv_half2
   /* Second half u, v, q, r = rax, r10, rcx, r12; multiply by the first. */
   mov QWORD PTR [rsp + 160], r14
   movsxd rax, r10d
   sub r10, rax
   sar r10, 32
   movsxd rcx, r12d
   sub r12, rcx
   sar r12, 32
   mov rbx, rax
   imul rbx, QWORD PTR [rsp + 192]
   mov rdx, r10
   imul rdx, QWORD PTR [rsp + 208]
   add rbx, rdx
   mov rsi, rax
   imul rsi, QWORD PTR [rsp + 200]
   mov rdx, r10
   imul rdx, QWORD PTR [rsp + 216]
   add rsi, rdx
   mov rdi, rcx
   imul rdi, QWORD PTR [rsp + 192]
   mov rdx, r12
   imul rdx, QWORD PTR [rsp + 208]
   add rdi, rdx
   mov r13, rcx
   imul r13, QWORD PTR [rsp + 200]
   mov rdx, r12
   imul rdx, QWORD PTR [rsp + 216]
   add r13, rdx
   mov r10, rbx
   mov r11, rsi
   mov r12, rdi
   mov rax, QWORD PTR [rsp + 0]
   imul r10
   mov rbx, rax
   mov rcx, rdx
   mov rax, QWORD PTR [rsp + 40]
   imul r11
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 0]
   imul r12
   mov rsi, rax
   mov rdi, rdx
   mov rax, QWORD PTR [rsp + 40]
   imul r13
   add rsi, rax
   adc rdi, rdx
   shrd rbx, rcx, 60
   shrd rsi, rdi, 60
   mov rcx, rbx
   sar rcx, 63
   mov rdi, rsi
   sar rdi, 63
   mov rax, QWORD PTR [rsp + 8]
   imul r10
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 48]
   imul r11
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 8]
   imul r12
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [rsp + 48]
   imul r13
   add rsi, rax
   adc rdi, rdx
   mov rax, rbx
   and rax, rbp
   mov QWORD PTR [rsp + 0], rax
   mov rax, rsi
   and rax, rbp
   mov QWORD PTR [rsp + 40], rax
   shrd rbx, rcx, 60
   shrd rsi, rdi, 60
   mov rcx, rbx
   sar rcx, 63
   mov rdi, rsi
   sar rdi, 63
   mov rax, QWORD PTR [rsp + 16]
   imul r10
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 56]
   imul r11
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 16]
   imul r12
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [rsp + 56]
   imul r13
   add rsi, rax
   adc rdi, rdx
   mov rax, rbx
   and rax, rbp
   mov QWORD PTR [rsp + 8], rax
   mov rax, rsi
   and rax, rbp
   mov QWORD PTR [rsp + 48], rax
   shrd rbx, rcx, 60
   shrd rsi, rdi, 60
   mov rcx, rbx
   sar rcx, 63
   mov rdi, rsi
   sar rdi, 63
   mov rax, QWORD PTR [rsp + 24]
   imul r10
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 64]
   imul r11
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 24]
   imul r12
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [rsp + 64]
   imul r13
   add rsi, rax
   adc rdi, rdx
   mov rax, rbx
   and rax, rbp
   mov QWORD PTR [rsp + 16], rax
   mov rax, rsi
   and rax, rbp
   mov QWORD PTR [rsp + 56], rax
   shrd rbx, rcx, 60
   shrd rsi, rdi, 60
   mov rcx, rbx
   sar rcx, 63
   mov rdi, rsi
   sar rdi, 63
   mov rax, QWORD PTR [rsp + 32]
   imul r10
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 72]
   imul r11
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 32]
   imul r12
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [rsp + 72]
   imul r13
   add rsi, rax
   adc rdi, rdx
   mov rax, rbx
   and rax, rbp
   mov QWORD PTR [rsp + 24], rax
   mov rax, rsi
   and rax, rbp
   mov QWORD PTR [rsp + 64], rax
   shrd rbx, rcx, 60
   shrd rsi, rdi, 60
   mov QWORD PTR [rsp + 32], rbx
   mov QWORD PTR [rsp + 72], rsi
   mov r14, QWORD PTR [rsp + 176]
   mov r8, QWORD PTR [rsp + 80]
   imul r8, r10
   mov rax, QWORD PTR [rsp + 120]
   imul rax, r11
   add r8, rax
   imul r8, QWORD PTR [r14 + 40]
   and r8, rbp
   mov r9, QWORD PTR [rsp + 80]
   imul r9, r12
   mov rax, QWORD PTR [rsp + 120]
   imul rax, r13
   add r9, rax
   imul r9, QWORD PTR [r14 + 40]
   and r9, rbp
   mov rax, QWORD PTR [rsp + 80]
   imul r10
   mov rbx, rax
   mov rcx, rdx
   mov rax, QWORD PTR [rsp + 120]
   imul r11
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [r14]
   imul r8
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 80]
   imul r12
   mov rsi, rax
   mov rdi, rdx
   mov rax, QWORD PTR [rsp + 120]
   imul r13
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [r14]
   imul r9
   add rsi, rax
   adc rdi, rdx
   shrd rbx, rcx, 60
   shrd rsi, rdi, 60
   mov rcx, rbx
   sar rcx, 63
   mov rdi, rsi
   sar rdi, 63
   mov rax, QWORD PTR [rsp + 88]
   imul r10
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 128]
   imul r11
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [r14 + 8]
   imul r8
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 88]
   imul r12
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [rsp + 128]
   imul r13
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [r14 + 8]
   imul r9
   add rsi, rax
   adc rdi, rdx
   mov rax, rbx
   and rax, rbp
   mov QWORD PTR [rsp + 80], rax
   mov rax, rsi
   and rax, rbp
   mov QWORD PTR [rsp + 120], rax
   shrd rbx, rcx, 60
   shrd rsi, rdi, 60
   mov rcx, rbx
   sar rcx, 63
   mov rdi, rsi
   sar rdi, 63
   mov rax, QWORD PTR [rsp + 96]
   imul r10
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 136]
   imul r11
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [r14 + 16]
   imul r8
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 96]
   imul r12
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [rsp + 136]
   imul r13
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [r14 + 16]
   imul r9
   add rsi, rax
   adc rdi, rdx
   mov rax, rbx
   and rax, rbp
   mov QWORD PTR [rsp + 88], rax
   mov rax, rsi
   and rax, rbp
   mov QWORD PTR [rsp + 128], rax
   shrd rbx, rcx, 60
   shrd rsi, rdi, 60
   mov rcx, rbx
   sar rcx, 63
   mov rdi, rsi
   sar rdi, 63
   mov rax, QWORD PTR [rsp + 104]
   imul r10
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 144]
   imul r11
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [r14 + 24]
   imul r8
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 104]
   imul r12
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [rsp + 144]
   imul r13
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [r14 + 24]
   imul r9
   add rsi, rax
   adc rdi, rdx
   mov rax, rbx
   and rax, rbp
   mov QWORD PTR [rsp + 96], rax
   mov rax, rsi
   and rax, rbp
   mov QWORD PTR [rsp + 136], rax
   shrd rbx, rcx, 60
   shrd rsi, rdi, 60
   mov rcx, rbx
   sar rcx, 63
   mov rdi, rsi
   sar rdi, 63
   mov rax, QWORD PTR [rsp + 112]
   imul r10
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 152]
   imul r11
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [r14 + 32]
   imul r8
   add rbx, rax
   adc rcx, rdx
   mov rax, QWORD PTR [rsp + 112]
   imul r12
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [rsp + 152]
   imul r13
   add rsi, rax
   adc rdi, rdx
   mov rax, QWORD PTR [r14 + 32]
   imul r9
   add rsi, rax
   adc rdi, rdx
   mov rax, rbx
   and rax, rbp
   mov QWORD PTR [rsp + 104], rax
   mov rax, rsi
   and rax, rbp
   mov QWORD PTR [rsp + 144], rax
   shrd rbx, rcx, 60
   shrd rsi, rdi, 60
   mov QWORD PTR [rsp + 112], rbx
   mov QWORD PTR [rsp + 152], rsi
   sub QWORD PTR [rsp + 184], 1
   jnz .Lp256x_inv_batch
   /* f = +-1 when a is invertible: its sign selects -d or d. */
   mov r8, QWORD PTR [rsp + 32]
   sar r8, 63
   mov rax, rbp
   xor rax, 1
   and rax, r8
   xor rax, 1
   xor rax, QWORD PTR [rsp + 0]
   mov rcx, rbp
   and rcx, r8
   mov rdx, QWORD PTR [rsp + 8]
   xor rdx, rcx
   or rax, rdx
   mov rdx, QWORD PTR [rsp + 16]
   xor rdx, rcx
   or rax, rdx
   mov rdx, QWORD PTR [rsp + 24]
   xor rdx, rcx
   or rax, rdx
   mov rdx, QWORD PTR [rsp + 32]
   xor rdx, r8
   or rax, rdx
   neg rax
   sbb r9, r9
   not r9
   /* r9 = valid mask. Pack d into five 64-bit limbs, negate when f < 0. */
   mov rbx, QWORD PTR [rsp + 88]
   mov rcx, rbx
   shl rbx, 60
   or rbx, QWORD PTR [rsp + 80]
   shr rcx, 4
   mov rsi, QWORD PTR [rsp + 96]
   mov rax, rsi
   shl rax, 56
   or rcx, rax
   shr rsi, 8
   mov rdi, QWORD PTR [rsp + 104]
   mov rax, rdi
   shl rax, 52
   or rsi, rax
   shr rdi, 12
   mov r10, QWORD PTR [rsp + 112]
   mov rax, r10
   shl rax, 48
   or rdi, rax
   sar r10, 16
   xor rbx, r8
   xor rcx, r8
   xor rsi, r8
   xor rdi, r8
   xor r10, r8
   and r8d, 1
   add rbx, r8
   adc rcx, 0
   adc rsi, 0
   adc rdi, 0
   adc r10, 0
   /* |d| < 11m: add 16m, fold the bits above 2^256 with c = 2^256 - m, */
   /* then subtract m once when not below it. */
   add rbx, QWORD PTR [r14 + 112]
   adc rcx, QWORD PTR [r14 + 120]
   adc rsi, QWORD PTR [r14 + 128]
   adc rdi, QWORD PTR [r14 + 136]
   adc r10, QWORD PTR [r14 + 144]
   mov rax, QWORD PTR [r14 + 48]
   mul r10
   add rbx, rax
   adc rcx, rdx
   mov r11d, 0
   adc r11, 0
   mov rax, QWORD PTR [r14 + 56]
   mul r10
   add rcx, rax
   adc rdx, r11
   add rsi, rdx
   mov r11d, 0
   adc r11, 0
   mov rax, QWORD PTR [r14 + 64]
   mul r10
   add rsi, rax
   adc rdx, r11
   add rdi, rdx
   mov r11d, 0
   adc r11, 0
   mov rax, QWORD PTR [r14 + 72]
   mul r10
   add rdi, rax
   adc rdx, r11
   mov r10, rdx
   mov rax, rbx
   mov rdx, rcx
   mov r11, rsi
   mov r12, rdi
   sub rax, QWORD PTR [r14 + 80]
   sbb rdx, QWORD PTR [r14 + 88]
   sbb r11, QWORD PTR [r14 + 96]
   sbb r12, QWORD PTR [r14 + 104]
   sbb r10, 0
   cmovnc rbx, rax
   cmovnc rcx, rdx
   cmovnc rsi, r11
   cmovnc rdi, r12
   and rbx, r9
   and rcx, r9
   and rsi, r9
   and rdi, r9
   mov rax, QWORD PTR [rsp + 168]
   mov QWORD PTR [rax], rbx
   mov QWORD PTR [rax + 8], rcx
   mov QWORD PTR [rax + 16], rsi
   mov QWORD PTR [rax + 24], rdi
   mov QWORD PTR [rsp + 160], r9
   cmp DWORD PTR [rsp + 224], 0
   jne .Lp256x_inv_plain
   mov rdi, rax
   mov rsi, rax
   lea rbx, [rip + p256x_inv_r3]
   call p256x_mul
.Lp256x_inv_plain:
   mov r9, QWORD PTR [rsp + 160]
   xor eax, eax
   mov QWORD PTR [rsp + 0], rax
   mov QWORD PTR [rsp + 8], rax
   mov QWORD PTR [rsp + 16], rax
   mov QWORD PTR [rsp + 24], rax
   mov QWORD PTR [rsp + 32], rax
   mov QWORD PTR [rsp + 40], rax
   mov QWORD PTR [rsp + 48], rax
   mov QWORD PTR [rsp + 56], rax
   mov QWORD PTR [rsp + 64], rax
   mov QWORD PTR [rsp + 72], rax
   mov QWORD PTR [rsp + 80], rax
   mov QWORD PTR [rsp + 88], rax
   mov QWORD PTR [rsp + 96], rax
   mov QWORD PTR [rsp + 104], rax
   mov QWORD PTR [rsp + 112], rax
   mov QWORD PTR [rsp + 120], rax
   mov QWORD PTR [rsp + 128], rax
   mov QWORD PTR [rsp + 136], rax
   mov QWORD PTR [rsp + 144], rax
   mov QWORD PTR [rsp + 152], rax
   mov QWORD PTR [rsp + 160], rax
   mov QWORD PTR [rsp + 168], rax
   mov QWORD PTR [rsp + 176], rax
   mov QWORD PTR [rsp + 184], rax
   mov QWORD PTR [rsp + 192], rax
   mov QWORD PTR [rsp + 200], rax
   mov QWORD PTR [rsp + 208], rax
   mov QWORD PTR [rsp + 216], rax
   mov QWORD PTR [rsp + 224], rax
   mov QWORD PTR [rsp + 232], rax
   mov eax, r9d
   and eax, 1
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor edi, edi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   add rsp, 240
   .cfi_def_cfa_offset 56
   pop r15
   .cfi_def_cfa_offset 48
   .cfi_restore r15
   pop r14
   .cfi_def_cfa_offset 40
   .cfi_restore r14
   pop r13
   .cfi_def_cfa_offset 32
   .cfi_restore r13
   pop r12
   .cfi_def_cfa_offset 24
   .cfi_restore r12
   pop rbp
   .cfi_def_cfa_offset 16
   .cfi_restore rbp
   pop rbx
   .cfi_def_cfa_offset 8
   .cfi_restore rbx
   ret
   .cfi_endproc
.size sharkssl_p256x_inv, .-sharkssl_p256x_inv
/* P256X GENERATED END */
.section .note.GNU-stack,"",@progbits
