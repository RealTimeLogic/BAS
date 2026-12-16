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
 *   $Id: SharkSslP384_X64.S 7182 2026-12-14 06:53:10Z gianluca $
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
 * Original P-384 field arithmetic from NIST SP 800-186 parameters,
 * p = 2^384 - 2^128 - 2^96 + 2^32 - 1.
 * https://doi.org/10.6028/NIST.SP.800-186
 * No third-party implementation is used.
 *
 * Raw operands/results: twelve native U32 words, most significant first,
 * canonical in [0,p). Full inputs are loaded before stores: exact aliases
 * r == a, r == b and a == b work. All schedules/addresses are fixed.
 * Multiply uses BMI2 MULX and RORX. The caller must probe BMI2 first.
 * Add/sub use baseline x64 instructions; no vector state is used.
 *
 * Six U64 limbs form the product. With R=2^384 and
 * Q=R-p=1-2^32+2^96+2^128, split T=L+H*R and fold L+H*Q.
 * Since T<R^2, its new high part H' is at most Q<2^129.
 * The second fold gives L'+H'*Q < R+Q^2 < 2p. Subtract p
 * once, including the carry above bit 383. For this fold,
 * H'*Q=(H'<<128)+(H'<<96)-H'*(2^32-1); H' has three
 * U64 limbs, with its top limb at most one. No signed overflow,
 * variable iteration count, secret address or new ISA is used.
 *
 * Written scratch and working registers are erased before saved registers
 * are restored. This does not constitute a power/EM countermeasure.
 */
.intel_syntax noprefix
.text

/**
 * The low limb of each product row is final. Store it and rotate the
 * six remaining limbs in registers. Odd and even columns each form a
 * single carry chain of non-overlapping MULX pairs.
 */
.macro P384_ROW disp, slot, w0, w1, w2, w3, w4, w5, w6
   rorx rdx, QWORD PTR [rcx + \disp], 32
   mulx r15, rax, rbp
   add \w1, rax
   adc \w2, r15
   mulx r15, rax, rsi
   adc \w3, rax
   adc \w4, r15
   mulx \w6, rax, QWORD PTR [rsp + 56]
   adc \w5, rax
   adc \w6, 0
   mulx r15, rax, rbx
   add \w0, rax
   adc \w1, r15
   mulx r15, rax, rdi
   adc \w2, rax
   adc \w3, r15
   mulx r15, rax, QWORD PTR [rsp + 48]
   adc \w4, rax
   adc \w5, r15
   adc \w6, 0
   mov QWORD PTR [rsp + \slot], \w0
.endm

.p2align 4
.globl sharkssl_p384_mulmod64
.hidden sharkssl_p384_mulmod64
.type sharkssl_p384_mulmod64, @function
sharkssl_p384_mulmod64:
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
   sub rsp, 72
   .cfi_def_cfa_offset 144
   mov rcx, rdx
   mov QWORD PTR [rsp + 64], rdi

/* RORX preserves the comparison of the public operand pointers. */
   cmp rsi, rcx
   rorx rbx, QWORD PTR [rsi + 40], 32
   rorx rbp, QWORD PTR [rsi + 32], 32
   rorx rdi, QWORD PTR [rsi + 24], 32
   rorx rax, QWORD PTR [rsi + 8], 32
   rorx rdx, QWORD PTR [rsi], 32
   rorx rsi, QWORD PTR [rsi + 16], 32
   je field_p384_square_product
   mov QWORD PTR [rsp + 48], rax
   mov QWORD PTR [rsp + 56], rdx

/* First product row. */
   rorx rdx, QWORD PTR [rcx + 40], 32
   mulx r9, r8, rbx
   mulx r10, rax, rbp
   add r9, rax
   mulx r11, rax, rdi
   adc r10, rax
   mulx r12, rax, rsi
   adc r11, rax
   mulx r13, rax, QWORD PTR [rsp + 48]
   adc r12, rax
   mulx r14, rax, QWORD PTR [rsp + 56]
   adc r13, rax
   adc r14, 0
   mov QWORD PTR [rsp + 0], r8

   P384_ROW 32, 8, r9, r10, r11, r12, r13, r14, r8
   P384_ROW 24, 16, r10, r11, r12, r13, r14, r8, r9
   P384_ROW 16, 24, r11, r12, r13, r14, r8, r9, r10
   P384_ROW 8, 32, r12, r13, r14, r8, r9, r10, r11
   P384_ROW 0, 40, r13, r14, r8, r9, r10, r11, r12
   jmp field_p384_reduce

field_p384_square_product:
/* Form the 15 cross-products once, starting in limb 1. */
   mov rcx, rax
   mov r15, rdx
   mov rdx, rbx
   mulx r10, r9, rbp
   mulx r11, rax, rdi
   add r10, rax
   mulx r12, rax, rsi
   adc r11, rax
   mulx r13, rax, rcx
   adc r12, rax
   mulx r14, rax, r15
   adc r13, rax
   adc r14, 0
   mov QWORD PTR [rsp + 8], r9
   mov QWORD PTR [rsp + 16], r10

   mov rdx, rbp
   mulx r9, rax, rsi
   add r12, rax
   adc r13, r9
   mulx r8, rax, r15
   adc r14, rax
   adc r8, 0
   mulx r9, rax, rdi
   add r11, rax
   adc r12, r9
   mulx r9, rax, rcx
   adc r13, rax
   adc r14, r9
   adc r8, 0
   mov QWORD PTR [rsp + 24], r11
   mov QWORD PTR [rsp + 32], r12

   mov rdx, rdi
   mulx r10, rax, rsi
   add r13, rax
   adc r14, r10
   mulx r9, rax, r15
   adc r8, rax
   adc r9, 0
   mulx r10, rax, rcx
   add r14, rax
   adc r8, r10
   adc r9, 0
   mov QWORD PTR [rsp + 40], r13

   mov rdx, rsi
   mulx r10, rax, r15
   add r9, rax
   adc r10, 0
   mulx r11, rax, rcx
   add r8, rax
   adc r9, r11
   adc r10, 0

   mov rdx, rcx
   mulx r11, rax, r15
   add r10, rax
   adc r11, 0

/* Double the cross-products and add the six diagonal squares. */
   mov rax, QWORD PTR [rsp + 8]
   add rax, rax
   mov QWORD PTR [rsp + 8], rax
   mov rax, QWORD PTR [rsp + 16]
   adc rax, rax
   mov QWORD PTR [rsp + 16], rax
   mov rax, QWORD PTR [rsp + 24]
   adc rax, rax
   mov QWORD PTR [rsp + 24], rax
   mov rax, QWORD PTR [rsp + 32]
   adc rax, rax
   mov QWORD PTR [rsp + 32], rax
   mov rax, QWORD PTR [rsp + 40]
   adc rax, rax
   mov QWORD PTR [rsp + 40], rax
   adc r14, r14
   adc r8, r8
   adc r9, r9
   adc r10, r10
   adc r11, r11
   mov r12d, 0
   adc r12, 0
   mov rdx, rbx
   mulx r13, rax, rdx
   mov QWORD PTR [rsp + 0], rax
   add r13, QWORD PTR [rsp + 8]
   mov QWORD PTR [rsp + 8], r13
   mov rdx, rbp
   mulx r13, rax, rdx
   adc rax, QWORD PTR [rsp + 16]
   mov QWORD PTR [rsp + 16], rax
   adc r13, QWORD PTR [rsp + 24]
   mov QWORD PTR [rsp + 24], r13
   mov rdx, rdi
   mulx r13, rax, rdx
   adc rax, QWORD PTR [rsp + 32]
   mov QWORD PTR [rsp + 32], rax
   adc r13, QWORD PTR [rsp + 40]
   mov QWORD PTR [rsp + 40], r13
   mov rdx, rsi
   mulx r13, rax, rdx
   adc r14, rax
   adc r8, r13
   mov rdx, rcx
   mulx r13, rax, rdx
   adc r9, rax
   adc r10, r13
   mov rdx, r15
   mulx r13, rax, rdx
   adc r11, rax
   adc r12, r13

field_p384_reduce:
/* L is on the stack. R14 and R8..R12 hold H, low limb first. */
/* Start with L + H + (H << 128). */
   mov rdi, QWORD PTR [rsp + 0]
   mov rsi, QWORD PTR [rsp + 8]
   mov rbp, QWORD PTR [rsp + 16]
   mov rbx, QWORD PTR [rsp + 24]
   mov rax, QWORD PTR [rsp + 32]
   mov rcx, QWORD PTR [rsp + 40]
   mov r15, r14
   shl r15, 32
   mov QWORD PTR [rsp + 0], r15
   xor edx, edx
   xor r13d, r13d
   xor r15d, r15d
   add rdi, r14
   adc rsi, r8
   adc rbp, r9
   adc rbx, r10
   adc rax, r11
   adc rcx, r12
   adc rdx, 0
   add rbp, r14
   adc rbx, r8
   adc rax, r9
   adc rcx, r10
   adc rdx, r11
   adc r13, r12
   adc r15, 0

/* Form H << 32 once for both remaining terms of the first fold. */
   shrd r14, r8, 32
   shrd r8, r9, 32
   shrd r9, r10, 32
   shrd r10, r11, 32
   shrd r11, r12, 32
   shr r12, 32
   add rsi, QWORD PTR [rsp + 0]
   adc rbp, r14
   adc rbx, r8
   adc rax, r9
   adc rcx, r10
   adc rdx, r11
   adc r13, r12
   adc r15, 0
   sub rdi, QWORD PTR [rsp + 0]
   sbb rsi, r14
   sbb rbp, r8
   sbb rbx, r9
   sbb rax, r10
   sbb rcx, r11
   sbb rdx, r12
   sbb r13, 0
   sbb r15, 0

/* RDX, R13 and R15 hold the remaining 129 bits. */
   mov r8, rdx
   shl r8, 32
   mov r9, rdx
   shrd r9, r13, 32
   mov r10, r13
   shrd r10, r15, 32
   xor r11d, r11d
   add rbp, rdx
   adc rbx, r13
   adc rax, r15
   adc rcx, 0
   adc r11, 0
   add rsi, r8
   adc rbp, r9
   adc rbx, r10
   adc rax, 0
   adc rcx, 0
   adc r11, 0
   sub r8, rdx
   sbb r9, r13
   sbb r10, r15
   sub rdi, r8
   sbb rsi, r9
   sbb rbp, r10
   sbb rbx, 0
   sbb rax, 0
   sbb rcx, 0
   sbb r11, 0

/* Include the last carry in the conditional subtraction of p. */
   mov r8, rdi
   mov r9, rsi
   mov r10, rbp
   mov r12, rbx
   mov r13, rax
   mov r14, rcx
   mov edx, 0xffffffff
   sub r8, rdx
   not rdx
   sbb r9, rdx
   sbb r10, -2
   sbb r12, -1
   sbb r13, -1
   sbb r14, -1
   sbb r11, 0
   cmovnc rdi, r8
   cmovnc rsi, r9
   cmovnc rbp, r10
   cmovnc rbx, r12
   cmovnc rax, r13
   cmovnc rcx, r14
   mov rdx, QWORD PTR [rsp + 64]
   ror rdi, 32
   mov QWORD PTR [rdx + 40], rdi
   ror rsi, 32
   mov QWORD PTR [rdx + 32], rsi
   ror rbp, 32
   mov QWORD PTR [rdx + 24], rbp
   ror rbx, 32
   mov QWORD PTR [rdx + 16], rbx
   ror rax, 32
   mov QWORD PTR [rdx + 8], rax
   ror rcx, 32
   mov QWORD PTR [rdx], rcx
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
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor ebx, ebx
   xor ebp, ebp
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor r12d, r12d
   xor r13d, r13d
   xor r14d, r14d
   xor r15d, r15d
   add rsp, 72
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
.size sharkssl_p384_mulmod64, .-sharkssl_p384_mulmod64

.p2align 4
.globl sharkssl_p384_sqrmod64
.hidden sharkssl_p384_sqrmod64
.type sharkssl_p384_sqrmod64, @function
sharkssl_p384_sqrmod64:
   mov rdx, rsi
   jmp sharkssl_p384_mulmod64
.size sharkssl_p384_sqrmod64, .-sharkssl_p384_sqrmod64

.p2align 4
.globl sharkssl_p384_addmod64
.hidden sharkssl_p384_addmod64
.type sharkssl_p384_addmod64, @function
sharkssl_p384_addmod64:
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
   mov r8, QWORD PTR [rsi + 40]
   ror r8, 32
   mov r9, QWORD PTR [rsi + 32]
   ror r9, 32
   mov r10, QWORD PTR [rsi + 24]
   ror r10, 32
   mov r11, QWORD PTR [rsi + 16]
   ror r11, 32
   mov r12, QWORD PTR [rsi + 8]
   ror r12, 32
   mov r13, QWORD PTR [rsi + 0]
   ror r13, 32
   mov r14, QWORD PTR [rdx + 40]
   ror r14, 32
   mov r15, QWORD PTR [rdx + 32]
   ror r15, 32
   mov rbx, QWORD PTR [rdx + 24]
   ror rbx, 32
   mov rbp, QWORD PTR [rdx + 16]
   ror rbp, 32
   mov rcx, QWORD PTR [rdx + 8]
   ror rcx, 32
   mov rax, QWORD PTR [rdx + 0]
   ror rax, 32
   add r8, r14
   adc r9, r15
   adc r10, rbx
   adc r11, rbp
   adc r12, rcx
   adc r13, rax
   mov edx, 0
   adc rdx, 0
   mov r14, r8
   mov r15, r9
   mov rbx, r10
   mov rbp, r11
   mov rcx, r12
   mov rax, r13
   mov rsi, 0xffffffff
   sub r14, rsi
   mov rsi, 0xffffffff00000000
   sbb r15, rsi
   mov rsi, 0xfffffffffffffffe
   sbb rbx, rsi
   mov rsi, 0xffffffffffffffff
   sbb rbp, rsi
   mov rsi, 0xffffffffffffffff
   sbb rcx, rsi
   mov rsi, 0xffffffffffffffff
   sbb rax, rsi
   sbb rdx, 0
   cmovnc r8, r14
   cmovnc r9, r15
   cmovnc r10, rbx
   cmovnc r11, rbp
   cmovnc r12, rcx
   cmovnc r13, rax
   ror r8, 32
   mov QWORD PTR [rdi + 40], r8
   ror r9, 32
   mov QWORD PTR [rdi + 32], r9
   ror r10, 32
   mov QWORD PTR [rdi + 24], r10
   ror r11, 32
   mov QWORD PTR [rdi + 16], r11
   ror r12, 32
   mov QWORD PTR [rdi + 8], r12
   ror r13, 32
   mov QWORD PTR [rdi + 0], r13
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
.size sharkssl_p384_addmod64, .-sharkssl_p384_addmod64

.p2align 4
.globl sharkssl_p384_submod64
.hidden sharkssl_p384_submod64
.type sharkssl_p384_submod64, @function
sharkssl_p384_submod64:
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
   mov r8, QWORD PTR [rsi + 40]
   ror r8, 32
   mov r9, QWORD PTR [rsi + 32]
   ror r9, 32
   mov r10, QWORD PTR [rsi + 24]
   ror r10, 32
   mov r11, QWORD PTR [rsi + 16]
   ror r11, 32
   mov r12, QWORD PTR [rsi + 8]
   ror r12, 32
   mov r13, QWORD PTR [rsi + 0]
   ror r13, 32
   mov r14, QWORD PTR [rdx + 40]
   ror r14, 32
   mov r15, QWORD PTR [rdx + 32]
   ror r15, 32
   mov rbx, QWORD PTR [rdx + 24]
   ror rbx, 32
   mov rbp, QWORD PTR [rdx + 16]
   ror rbp, 32
   mov rcx, QWORD PTR [rdx + 8]
   ror rcx, 32
   mov rax, QWORD PTR [rdx + 0]
   ror rax, 32
   sub r8, r14
   sbb r9, r15
   sbb r10, rbx
   sbb r11, rbp
   sbb r12, rcx
   sbb r13, rax
   sbb rdx, rdx
   mov r14d, 0xffffffff
   and r14, rdx
   mov r15, 0xffffffff00000000
   and r15, rdx
   mov rbx, -2
   and rbx, rdx
   add r8, r14
   adc r9, r15
   adc r10, rbx
   adc r11, rdx
   adc r12, rdx
   adc r13, rdx
   ror r8, 32
   mov QWORD PTR [rdi + 40], r8
   ror r9, 32
   mov QWORD PTR [rdi + 32], r9
   ror r10, 32
   mov QWORD PTR [rdi + 24], r10
   ror r11, 32
   mov QWORD PTR [rdi + 16], r11
   ror r12, 32
   mov QWORD PTR [rdi + 8], r12
   ror r13, 32
   mov QWORD PTR [rdi + 0], r13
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
.size sharkssl_p384_submod64, .-sharkssl_p384_submod64

.p2align 4
.globl sharkssl_p384_hw_probe
.hidden sharkssl_p384_hw_probe
.type sharkssl_p384_hw_probe, @function
sharkssl_p384_hw_probe:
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
.size sharkssl_p384_hw_probe, .-sharkssl_p384_hw_probe
/**
 * In-place (a + (a & 1)*p)/2 with a fixed carry and shift schedule.
 * The final ADC carry supplies the extra bit to the first RCR.
 */
.p2align 4
.globl sharkssl_p384_halfmod64
.hidden sharkssl_p384_halfmod64
.type sharkssl_p384_halfmod64, @function
sharkssl_p384_halfmod64:
   .cfi_startproc
   push r12
   .cfi_def_cfa_offset 16
   .cfi_offset r12, -16
   push r13
   .cfi_def_cfa_offset 24
   .cfi_offset r13, -24
   mov r8, QWORD PTR [rdi + 40]
   ror r8, 32
   mov r9, QWORD PTR [rdi + 32]
   ror r9, 32
   mov r10, QWORD PTR [rdi + 24]
   ror r10, 32
   mov r11, QWORD PTR [rdi + 16]
   ror r11, 32
   mov r12, QWORD PTR [rdi + 8]
   ror r12, 32
   mov r13, QWORD PTR [rdi + 0]
   ror r13, 32
   mov rax, r8
   and eax, 1
   neg rax
   mov edx, 0xffffffff
   and rdx, rax
   mov rcx, 0xffffffff00000000
   and rcx, rax
   mov rsi, -2
   and rsi, rax
   add r8, rdx
   adc r9, rcx
   adc r10, rsi
   adc r11, rax
   adc r12, rax
   adc r13, rax
   rcr r13, 1
   rcr r12, 1
   rcr r11, 1
   rcr r10, 1
   rcr r9, 1
   rcr r8, 1
   ror r8, 32
   mov QWORD PTR [rdi + 40], r8
   ror r9, 32
   mov QWORD PTR [rdi + 32], r9
   ror r10, 32
   mov QWORD PTR [rdi + 24], r10
   ror r11, 32
   mov QWORD PTR [rdi + 16], r11
   ror r12, 32
   mov QWORD PTR [rdi + 8], r12
   ror r13, 32
   mov QWORD PTR [rdi + 0], r13
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor r12d, r12d
   xor r13d, r13d
   pop r13
   .cfi_restore r13
   .cfi_def_cfa_offset 16
   pop r12
   .cfi_restore r12
   .cfi_def_cfa_offset 8
   ret
   .cfi_endproc
.size sharkssl_p384_halfmod64, .-sharkssl_p384_halfmod64

.section .note.GNU-stack,"",@progbits
