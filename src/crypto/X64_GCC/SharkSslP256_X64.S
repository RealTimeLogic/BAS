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
 *   $Id: SharkSslP256_X64.S 6847 2026-11-16 21:57:55Z wini $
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
 * Multiply uses BMI2 MULX; the caller must probe BMI2 before entering.
 * Add/sub only use baseline x64 instructions. No vector state is used.
 *
 * Product uses four U64 limbs. Reduction treats it as 16 radix-2^32
 * digits, folds x^8 = x^7 - x^6 - x^3 + 1, then normalizes signed U64
 * coefficients. Their bounds, in multiples of (2^32-1), are
 * [-4,3], [-4,3], [-3,3], [-3,6], [-2,6], [-2,6], [-2,7], [-4,5].
 * Carry after normalization is in [-4,5]: -4R <= F < 6R for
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
   sub rsp, 104
   .cfi_def_cfa_offset 176
   mov rcx, rdx
   mov rbx, QWORD PTR [rsi + 24]
   ror rbx, 32
   mov rdx, QWORD PTR [rcx + 24]
   ror rdx, 32
   mov QWORD PTR [rsp + 64], rdx
   mov rbp, QWORD PTR [rsi + 16]
   ror rbp, 32
   mov rdx, QWORD PTR [rcx + 16]
   ror rdx, 32
   mov QWORD PTR [rsp + 72], rdx
   mov r13, QWORD PTR [rsi + 8]
   ror r13, 32
   mov rdx, QWORD PTR [rcx + 8]
   ror rdx, 32
   mov QWORD PTR [rsp + 80], rdx
   mov r14, QWORD PTR [rsi + 0]
   ror r14, 32
   mov rdx, QWORD PTR [rcx + 0]
   ror rdx, 32
   mov QWORD PTR [rsp + 88], rdx
// Operand A stays in registers; compare the public pointers after all rotates.
   cmp rsi, rcx
   je field_p256_square_product
/* Four full product rows; each incoming partial has four live words. */
   mov rdx, rbx
   mulx r9, r8, QWORD PTR [rsp + 64]
   mulx r11, r10, QWORD PTR [rsp + 72]
   add r9, r10
   mulx r12, r10, QWORD PTR [rsp + 80]
   adc r11, r10
   mulx r15, r10, QWORD PTR [rsp + 88]
   adc r12, r10
   adc r15, 0
   mov QWORD PTR [rsp + 0], r8
   mov QWORD PTR [rsp + 8], r9
   mov QWORD PTR [rsp + 16], r11
   mov QWORD PTR [rsp + 24], r12
   mov QWORD PTR [rsp + 32], r15
   mov rdx, rbp
   mulx r9, r8, QWORD PTR [rsp + 64]
   mulx r11, r10, QWORD PTR [rsp + 72]
   add r9, r10
   mulx r12, r10, QWORD PTR [rsp + 80]
   adc r11, r10
   mulx r15, r10, QWORD PTR [rsp + 88]
   adc r12, r10
   adc r15, 0
   add r8, QWORD PTR [rsp + 8]
   adc r9, QWORD PTR [rsp + 16]
   adc r11, QWORD PTR [rsp + 24]
   adc r12, QWORD PTR [rsp + 32]
   adc r15, 0
   mov QWORD PTR [rsp + 8], r8
   mov QWORD PTR [rsp + 16], r9
   mov QWORD PTR [rsp + 24], r11
   mov QWORD PTR [rsp + 32], r12
   mov QWORD PTR [rsp + 40], r15
   mov rdx, r13
   mulx r9, r8, QWORD PTR [rsp + 64]
   mulx r11, r10, QWORD PTR [rsp + 72]
   add r9, r10
   mulx r12, r10, QWORD PTR [rsp + 80]
   adc r11, r10
   mulx r15, r10, QWORD PTR [rsp + 88]
   adc r12, r10
   adc r15, 0
   add r8, QWORD PTR [rsp + 16]
   adc r9, QWORD PTR [rsp + 24]
   adc r11, QWORD PTR [rsp + 32]
   adc r12, QWORD PTR [rsp + 40]
   adc r15, 0
   mov QWORD PTR [rsp + 16], r8
   mov QWORD PTR [rsp + 24], r9
   mov QWORD PTR [rsp + 32], r11
   mov QWORD PTR [rsp + 40], r12
   mov QWORD PTR [rsp + 48], r15
   mov rdx, r14
   mulx r9, r8, QWORD PTR [rsp + 64]
   mulx r11, r10, QWORD PTR [rsp + 72]
   add r9, r10
   mulx r12, r10, QWORD PTR [rsp + 80]
   adc r11, r10
   mulx r15, r10, QWORD PTR [rsp + 88]
   adc r12, r10
   adc r15, 0
   add r8, QWORD PTR [rsp + 24]
   adc r9, QWORD PTR [rsp + 32]
   adc r11, QWORD PTR [rsp + 40]
   adc r12, QWORD PTR [rsp + 48]
   adc r15, 0
   mov QWORD PTR [rsp + 24], r8
   mov QWORD PTR [rsp + 32], r9
   mov QWORD PTR [rsp + 40], r11
   mov QWORD PTR [rsp + 48], r12
   mov QWORD PTR [rsp + 56], r15
   jmp field_p256_reduce
field_p256_square_product:
/* Accumulate the six off-diagonal products once, double the full
 * multiword result, then add the four diagonal squares. */
   mov rdx, rbx
   mulx r9, r8, QWORD PTR [rsp + 72]
   mov QWORD PTR [rsp + 8], r8
   mov r8, r9
   xor r9d, r9d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 80]
   add r8, r11
   adc r9, r12
   mov QWORD PTR [rsp + 16], r8
   mov r8, r9
   xor r9d, r9d
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 88]
   add r8, r11
   adc r9, r12
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 80]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 24], r8
   mov r8, r9
   mov r9, r10
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 88]
   add r8, r11
   adc r9, r12
   mov QWORD PTR [rsp + 32], r8
   mov r8, r9
   xor r9d, r9d
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 88]
   add r8, r11
   adc r9, r12
   mov QWORD PTR [rsp + 40], r8
   mov r8, r9
   xor r9d, r9d
   mov QWORD PTR [rsp + 48], r8
   mov r8, QWORD PTR [rsp + 8]
   add r8, r8
   mov QWORD PTR [rsp + 8], r8
   mov r8, QWORD PTR [rsp + 16]
   adc r8, r8
   mov QWORD PTR [rsp + 16], r8
   mov r8, QWORD PTR [rsp + 24]
   adc r8, r8
   mov QWORD PTR [rsp + 24], r8
   mov r8, QWORD PTR [rsp + 32]
   adc r8, r8
   mov QWORD PTR [rsp + 32], r8
   mov r8, QWORD PTR [rsp + 40]
   adc r8, r8
   mov QWORD PTR [rsp + 40], r8
   mov r8, QWORD PTR [rsp + 48]
   adc r8, r8
   mov QWORD PTR [rsp + 48], r8
   mov eax, 0
   adc rax, 0
   mov QWORD PTR [rsp + 56], rax
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 64]
   add r12, QWORD PTR [rsp + 8]
   mov QWORD PTR [rsp + 0], r11
   mov QWORD PTR [rsp + 8], r12
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 72]
   adc r11, QWORD PTR [rsp + 16]
   adc r12, QWORD PTR [rsp + 24]
   mov QWORD PTR [rsp + 16], r11
   mov QWORD PTR [rsp + 24], r12
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 80]
   adc r11, QWORD PTR [rsp + 32]
   adc r12, QWORD PTR [rsp + 40]
   mov QWORD PTR [rsp + 32], r11
   mov QWORD PTR [rsp + 40], r12
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 88]
   adc r11, QWORD PTR [rsp + 48]
   adc r12, QWORD PTR [rsp + 56]
   mov QWORD PTR [rsp + 48], r11
   mov QWORD PTR [rsp + 56], r12
field_p256_reduce:
   mov r8d, DWORD PTR [rsp + 0]
   mov r9d, DWORD PTR [rsp + 4]
   mov r10d, DWORD PTR [rsp + 8]
   mov r11d, DWORD PTR [rsp + 12]
   mov r12d, DWORD PTR [rsp + 16]
   mov r13d, DWORD PTR [rsp + 20]
   mov r14d, DWORD PTR [rsp + 24]
   mov r15d, DWORD PTR [rsp + 28]
   mov eax, DWORD PTR [rsp + 32]
   add r8, rax
   sub r11, rax
   sub r14, rax
   add r15, rax
   mov eax, DWORD PTR [rsp + 36]
   add r8, rax
   add r9, rax
   sub r11, rax
   sub r12, rax
   sub r14, rax
   mov eax, DWORD PTR [rsp + 40]
   add r9, rax
   add r10, rax
   sub r12, rax
   sub r13, rax
   sub r15, rax
   mov eax, DWORD PTR [rsp + 44]
   sub r8, rax
   add r10, rax
   add r11, rax
   add r11, rax
   sub r13, rax
   sub r15, rax
   mov eax, DWORD PTR [rsp + 48]
   sub r8, rax
   sub r9, rax
   add r11, rax
   add r11, rax
   add r12, rax
   add r12, rax
   sub r15, rax
   mov eax, DWORD PTR [rsp + 52]
   sub r8, rax
   sub r9, rax
   sub r10, rax
   add r11, rax
   add r12, rax
   add r12, rax
   add r13, rax
   add r13, rax
   add r14, rax
   sub r15, rax
   mov eax, DWORD PTR [rsp + 56]
   sub r8, rax
   sub r9, rax
   sub r10, rax
   add r12, rax
   add r13, rax
   add r13, rax
   add r14, rax
   add r14, rax
   add r14, rax
   mov eax, DWORD PTR [rsp + 60]
   sub r9, rax
   sub r10, rax
   sub r11, rax
   add r13, rax
   add r14, rax
   add r14, rax
   add r15, rax
   add r15, rax
   add r15, rax
   mov rax, r8
   sar rax, 32
   mov r8d, r8d
   add r9, rax
   mov rax, r9
   sar rax, 32
   mov r9d, r9d
   add r10, rax
   mov rax, r10
   sar rax, 32
   mov r10d, r10d
   add r11, rax
   mov rax, r11
   sar rax, 32
   mov r11d, r11d
   add r12, rax
   mov rax, r12
   sar rax, 32
   mov r12d, r12d
   add r13, rax
   mov rax, r13
   sar rax, 32
   mov r13d, r13d
   add r14, rax
   mov rax, r14
   sar rax, 32
   mov r14d, r14d
   add r15, rax
   mov rax, r15
   sar rax, 32
   mov r15d, r15d
/* Pack the signed-normalized digits. Add 6p to make the high
 * limb positive, fold it once, and include the carry in the final
 * conditional subtraction. The bounds above avoid a second fold. */
   shl r9, 32
   or r8, r9
   shl r11, 32
   or r10, r11
   shl r13, 32
   or r12, r13
   shl r15, 32
   or r14, r15
   mov rbx, 0x5ffffffff
   mov rcx, 0xfffffffa00000006
   add r8, -6
   adc r10, rbx
   adc r12, 0
   adc r14, rcx
   adc rax, 5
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
   mov QWORD PTR [rsp + 32], rax
   mov QWORD PTR [rsp + 40], rax
   mov QWORD PTR [rsp + 48], rax
   mov QWORD PTR [rsp + 56], rax
   mov QWORD PTR [rsp + 64], rax
   mov QWORD PTR [rsp + 72], rax
   mov QWORD PTR [rsp + 80], rax
   mov QWORD PTR [rsp + 88], rax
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
   add rsp, 104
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

/* P-256 Montgomery product for canonical a,b < p: r = a*b/R mod p,
 * R = 2^256. This is a separate domain from sharkssl_p256_mulmod64.
 * The public input-pointer equality selects squaring; no value-dependent
 * branch or address is used. Output may alias either input. All operands
 * are eight native U32 words, most significant first, aligned to four bytes.
 * 
 * With B=2^64 and b=2^32, p has limbs [B-1,b-1,0,B-b+1]. Therefore
 * -p^-1 mod B = 1. Four rounds choose the current low limb m and add
 * m*(p+1)/B to the remaining words: (p+1)/B = b + (B-b+1)*B^2.
 * Form u=m*(b-1); m*(B-b+1)=m*B-u. Then u+m=m*b supplies the low
 * two words. Carry propagates through the ninth word on every round.
 * For T=a*b<p^2, (T+q*p)/R<2p with 0<=q<R. One extended subtraction
 * of p and CMOV canonicalizes the result, including the ninth-word carry.
 * 
 * The full product/square schedule is the normal-domain kernel's schedule.
 * Its fixed 96-byte scratch is erased and nonvolatile registers restored;
 * the 176-byte frame includes the return address. BMI2 is the only added
 * instruction requirement relative to baseline x64, as for the normal kernel.
 */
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
   sub rsp, 104
   .cfi_def_cfa_offset 176
   mov rcx, rdx
   mov rbx, QWORD PTR [rsi + 24]
   ror rbx, 32
   mov rdx, QWORD PTR [rcx + 24]
   ror rdx, 32
   mov QWORD PTR [rsp + 64], rdx
   mov rbp, QWORD PTR [rsi + 16]
   ror rbp, 32
   mov rdx, QWORD PTR [rcx + 16]
   ror rdx, 32
   mov QWORD PTR [rsp + 72], rdx
   mov r13, QWORD PTR [rsi + 8]
   ror r13, 32
   mov rdx, QWORD PTR [rcx + 8]
   ror rdx, 32
   mov QWORD PTR [rsp + 80], rdx
   mov r14, QWORD PTR [rsi + 0]
   ror r14, 32
   mov rdx, QWORD PTR [rcx + 0]
   ror rdx, 32
   mov QWORD PTR [rsp + 88], rdx
// Operand A stays in registers; compare the public pointers after all rotates.
   cmp rsi, rcx
   je field_p256_mont_square_product
/* Four full product rows; each incoming partial has four live words. */
   mov rdx, rbx
   mulx r9, r8, QWORD PTR [rsp + 64]
   mulx r11, r10, QWORD PTR [rsp + 72]
   add r9, r10
   mulx r12, r10, QWORD PTR [rsp + 80]
   adc r11, r10
   mulx r15, r10, QWORD PTR [rsp + 88]
   adc r12, r10
   adc r15, 0
   mov QWORD PTR [rsp + 0], r8
   mov QWORD PTR [rsp + 8], r9
   mov QWORD PTR [rsp + 16], r11
   mov QWORD PTR [rsp + 24], r12
   mov QWORD PTR [rsp + 32], r15
   mov rdx, rbp
   mulx r9, r8, QWORD PTR [rsp + 64]
   mulx r11, r10, QWORD PTR [rsp + 72]
   add r9, r10
   mulx r12, r10, QWORD PTR [rsp + 80]
   adc r11, r10
   mulx r15, r10, QWORD PTR [rsp + 88]
   adc r12, r10
   adc r15, 0
   add r8, QWORD PTR [rsp + 8]
   adc r9, QWORD PTR [rsp + 16]
   adc r11, QWORD PTR [rsp + 24]
   adc r12, QWORD PTR [rsp + 32]
   adc r15, 0
   mov QWORD PTR [rsp + 8], r8
   mov QWORD PTR [rsp + 16], r9
   mov QWORD PTR [rsp + 24], r11
   mov QWORD PTR [rsp + 32], r12
   mov QWORD PTR [rsp + 40], r15
   mov rdx, r13
   mulx r9, r8, QWORD PTR [rsp + 64]
   mulx r11, r10, QWORD PTR [rsp + 72]
   add r9, r10
   mulx r12, r10, QWORD PTR [rsp + 80]
   adc r11, r10
   mulx r15, r10, QWORD PTR [rsp + 88]
   adc r12, r10
   adc r15, 0
   add r8, QWORD PTR [rsp + 16]
   adc r9, QWORD PTR [rsp + 24]
   adc r11, QWORD PTR [rsp + 32]
   adc r12, QWORD PTR [rsp + 40]
   adc r15, 0
   mov QWORD PTR [rsp + 16], r8
   mov QWORD PTR [rsp + 24], r9
   mov QWORD PTR [rsp + 32], r11
   mov QWORD PTR [rsp + 40], r12
   mov QWORD PTR [rsp + 48], r15
   mov rdx, r14
   mulx r9, r8, QWORD PTR [rsp + 64]
   mulx r11, r10, QWORD PTR [rsp + 72]
   add r9, r10
   mulx r12, r10, QWORD PTR [rsp + 80]
   adc r11, r10
   mulx r15, r10, QWORD PTR [rsp + 88]
   adc r12, r10
   adc r15, 0
   add r8, QWORD PTR [rsp + 24]
   adc r9, QWORD PTR [rsp + 32]
   adc r11, QWORD PTR [rsp + 40]
   adc r12, QWORD PTR [rsp + 48]
   adc r15, 0
   mov QWORD PTR [rsp + 24], r8
   mov QWORD PTR [rsp + 32], r9
   mov QWORD PTR [rsp + 40], r11
   mov QWORD PTR [rsp + 48], r12
   mov QWORD PTR [rsp + 56], r15
   jmp field_p256_mont_reduce
field_p256_mont_square_product:
/* Accumulate the six off-diagonal products once, double the full
 * multiword result, then add the four diagonal squares. */
   mov rdx, rbx
   mulx r9, r8, QWORD PTR [rsp + 72]
   mov QWORD PTR [rsp + 8], r8
   mov r8, r9
   xor r9d, r9d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 80]
   add r8, r11
   adc r9, r12
   mov QWORD PTR [rsp + 16], r8
   mov r8, r9
   xor r9d, r9d
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 88]
   add r8, r11
   adc r9, r12
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 80]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 24], r8
   mov r8, r9
   mov r9, r10
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 88]
   add r8, r11
   adc r9, r12
   mov QWORD PTR [rsp + 32], r8
   mov r8, r9
   xor r9d, r9d
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 88]
   add r8, r11
   adc r9, r12
   mov QWORD PTR [rsp + 40], r8
   mov r8, r9
   xor r9d, r9d
   mov QWORD PTR [rsp + 48], r8
   mov r8, QWORD PTR [rsp + 8]
   add r8, r8
   mov QWORD PTR [rsp + 8], r8
   mov r8, QWORD PTR [rsp + 16]
   adc r8, r8
   mov QWORD PTR [rsp + 16], r8
   mov r8, QWORD PTR [rsp + 24]
   adc r8, r8
   mov QWORD PTR [rsp + 24], r8
   mov r8, QWORD PTR [rsp + 32]
   adc r8, r8
   mov QWORD PTR [rsp + 32], r8
   mov r8, QWORD PTR [rsp + 40]
   adc r8, r8
   mov QWORD PTR [rsp + 40], r8
   mov r8, QWORD PTR [rsp + 48]
   adc r8, r8
   mov QWORD PTR [rsp + 48], r8
   mov eax, 0
   adc rax, 0
   mov QWORD PTR [rsp + 56], rax
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 64]
   add r12, QWORD PTR [rsp + 8]
   mov QWORD PTR [rsp + 0], r11
   mov QWORD PTR [rsp + 8], r12
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 72]
   adc r11, QWORD PTR [rsp + 16]
   adc r12, QWORD PTR [rsp + 24]
   mov QWORD PTR [rsp + 16], r11
   mov QWORD PTR [rsp + 24], r12
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 80]
   adc r11, QWORD PTR [rsp + 32]
   adc r12, QWORD PTR [rsp + 40]
   mov QWORD PTR [rsp + 32], r11
   mov QWORD PTR [rsp + 40], r12
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 88]
   adc r11, QWORD PTR [rsp + 48]
   adc r12, QWORD PTR [rsp + 56]
   mov QWORD PTR [rsp + 48], r11
   mov QWORD PTR [rsp + 56], r12
field_p256_mont_reduce:
   mov r8, QWORD PTR [rsp + 0]
   mov r9, QWORD PTR [rsp + 8]
   mov r10, QWORD PTR [rsp + 16]
   mov r11, QWORD PTR [rsp + 24]
   mov r12, QWORD PTR [rsp + 32]
   mov r13, QWORD PTR [rsp + 40]
   mov r14, QWORD PTR [rsp + 48]
   mov r15, QWORD PTR [rsp + 56]
   xor ebp, ebp
   mov rax, r8
   mov rcx, r8
   shl rax, 32
   shr rcx, 32
   sub rax, r8
   sbb rcx, 0
   mov rdx, rax
   neg rdx
   mov rsi, r8
   sbb rsi, rcx
   add rax, r8
   adc rcx, 0
   add r9, rax
   adc r10, rcx
   adc r11, rdx
   adc r12, rsi
   adc r13, 0
   adc r14, 0
   adc r15, 0
   adc rbp, 0
   mov rax, r9
   mov rcx, r9
   shl rax, 32
   shr rcx, 32
   sub rax, r9
   sbb rcx, 0
   mov rdx, rax
   neg rdx
   mov rsi, r9
   sbb rsi, rcx
   add rax, r9
   adc rcx, 0
   add r10, rax
   adc r11, rcx
   adc r12, rdx
   adc r13, rsi
   adc r14, 0
   adc r15, 0
   adc rbp, 0
   mov rax, r10
   mov rcx, r10
   shl rax, 32
   shr rcx, 32
   sub rax, r10
   sbb rcx, 0
   mov rdx, rax
   neg rdx
   mov rsi, r10
   sbb rsi, rcx
   add rax, r10
   adc rcx, 0
   add r11, rax
   adc r12, rcx
   adc r13, rdx
   adc r14, rsi
   adc r15, 0
   adc rbp, 0
   mov rax, r11
   mov rcx, r11
   shl rax, 32
   shr rcx, 32
   sub rax, r11
   sbb rcx, 0
   mov rdx, rax
   neg rdx
   mov rsi, r11
   sbb rsi, rcx
   add rax, r11
   adc rcx, 0
   add r12, rax
   adc r13, rcx
   adc r14, rdx
   adc r15, rsi
   adc rbp, 0
   mov r8, r12
   mov r10, r13
   mov r12, r14
   mov r14, r15
   mov rsi, rbp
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
   mov QWORD PTR [rsp + 32], rax
   mov QWORD PTR [rsp + 40], rax
   mov QWORD PTR [rsp + 48], rax
   mov QWORD PTR [rsp + 56], rax
   mov QWORD PTR [rsp + 64], rax
   mov QWORD PTR [rsp + 72], rax
   mov QWORD PTR [rsp + 80], rax
   mov QWORD PTR [rsp + 88], rax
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
   add rsp, 104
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
