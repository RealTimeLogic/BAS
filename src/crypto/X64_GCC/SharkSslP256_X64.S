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
 *   $Id: SharkSslP256_X64.S 7182 2026-12-14 06:53:10Z gianluca $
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
 * canonical in [0,p). The full inputs are loaded before output stores:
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

.p2align 4
.globl sharkssl_p256_montmul64
.hidden sharkssl_p256_montmul64
.type sharkssl_p256_montmul64, @function
sharkssl_p256_montmul64:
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
   sub rsp, 8
   .cfi_def_cfa_offset 80
   mov rcx, rdx
   P256_PRODUCT

   mov rbx, 0xffffffff00000001
   P256_MONT_STEP r8, r9, r10, r11
   P256_MONT_STEP r9, r10, r11, r8
   P256_MONT_STEP r10, r11, r8, r9
   P256_MONT_STEP r11, r8, r9, r10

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
   mov r12d, 0xffffffff
   sub rax, -1
   sbb rcx, r12
   sbb rdx, 0
   sbb rbp, rbx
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
   .cfi_endproc
.size sharkssl_p256_montmul64, .-sharkssl_p256_montmul64
.section .note.GNU-stack,"",@progbits
