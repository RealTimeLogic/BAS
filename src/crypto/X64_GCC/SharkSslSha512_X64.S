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
 *   $Id: SharkSslSha512_X64.S 7262 2026-12-27 21:12:29Z gianluca $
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
 * Original SHA-384/SHA-512 compression derived from FIPS 180-4 section 6.4.2.
 * SysV arguments are context, input, 80 constants, positive block count
 * and a writable 128-byte schedule (normally the SHA context buffer).
 * The schedule can alias the complete input block. Each pair is loaded
 * before its bytes are reused. The opad uses its own consumed key block.
 * State starts at byte 16. Inputs and constants need no vector alignment.
 * The probe requires BMI2, SSSE3, AVX and OS support for XMM/YMM state.
 * Branches and addresses depend only on public lengths and CPU features.
 */
.intel_syntax noprefix
.section .rodata
.balign 16
.Lswap:
.byte 7,6,5,4,3,2,1,0,15,14,13,12,11,10,9,8
.Lrr:
.byte 1,2,3,4,5,6,7,0,9,10,11,12,13,14,15,8
.text

/**
 * Two scalar rounds consume W[t..t+1] + K[t..t+1] from a 16-word ring.
 * Interleave the scalar work with the next two schedule words:
 *   W[t+16] = W[t] + sigma0(W[t+1]) + W[t+9] + sigma1(W[t+14]).
 * Each XMM register holds two consecutive 64-bit words. VPALIGNR instructions
 * select the two odd offsets. XMM15 rotates each lane by eight bits.
 * RCX starts with b ^ c. Keep a ^ b in RBP for the next round and use
 * Maj(a,b,c) = b ^ ((a ^ b) & (b ^ c)). The second round restores RCX.
 * The last 16 rounds consume the ring without expanding it.
 */
.macro SHA512_PAIR off, a, b, c, d, e, f, g, h, w, w1, w4, w5, w7, expand
   add \h, [rdx+\off]
   mov rdi, \f
   xor rdi, \g
   .if \expand
      vpalignr xmm8, \w1, \w, 8
   .endif
   rorx rax, \e, 14
   rorx rbx, \e, 18
   .if \expand
      vpalignr xmm9, \w5, \w4, 8
   .endif
   and rdi, \e
   xor rax, rbx
   .if \expand
      vpaddq \w, \w, xmm9
   .endif
   rorx rbx, \e, 41
   xor rdi, \g
   .if \expand
      vpsrlq xmm10, xmm8, 1
   .endif
   xor rax, rbx
   add \h, rdi
   .if \expand
      vpsllq xmm11, xmm8, 63
   .endif
   mov rbp, \a
   xor rbp, \b
   .if \expand
      vpxor xmm10, xmm10, xmm11
   .endif
   add \h, rax
   rorx rbx, \a, 28
   .if \expand
      vpshufb xmm11, xmm8, xmm15
   .endif
   rorx rdi, \a, 34
   and rcx, rbp
   .if \expand
      vpsrlq xmm8, xmm8, 7
   .endif
   xor rbx, rdi
   rorx rax, \a, 39
   .if \expand
      vpxor xmm10, xmm10, xmm11
   .endif
   xor rcx, \b
   xor rbx, rax
   .if \expand
      vpxor xmm8, xmm8, xmm10
   .endif
   add \d, \h
   add \h, rcx
   .if \expand
      vpaddq \w, \w, xmm8
   .endif
   add \h, rbx
   add \g, [rdx+\off+8]
   .if \expand
      vpsrlq xmm10, \w7, 19
   .endif
   mov rdi, \e
   xor rdi, \f
   .if \expand
      vpsllq xmm11, \w7, 45
   .endif
   rorx rax, \d, 14
   rorx rbx, \d, 18
   .if \expand
      vpxor xmm10, xmm10, xmm11
   .endif
   and rdi, \d
   xor rax, rbx
   .if \expand
      vpsrlq xmm11, \w7, 61
   .endif
   rorx rbx, \d, 41
   xor rdi, \f
   .if \expand
      vpsllq xmm12, \w7, 3
   .endif
   xor rax, rbx
   add \g, rdi
   .if \expand
      vpxor xmm11, xmm11, xmm12
   .endif
   mov rcx, \h
   xor rcx, \a
   .if \expand
      vpsrlq xmm8, \w7, 6
   .endif
   add \g, rax
   rorx rbx, \h, 28
   .if \expand
      vpxor xmm10, xmm10, xmm11
   .endif
   rorx rdi, \h, 34
   and rbp, rcx
   .if \expand
      vpxor xmm8, xmm8, xmm10
   .endif
   xor rbx, rdi
   rorx rax, \h, 39
   .if \expand
      vpaddq \w, \w, xmm8
   .endif
   xor rbp, \a
   xor rbx, rax
   .if \expand
      vpaddq xmm8, \w, [rsi+\off]
   .endif
   add \c, \g
   add \g, rbp
   add \g, rbx
   .if \expand
      vmovdqu [rdx+\off], xmm8
   .endif
.endm

.macro SHA512_GROUP expand
   SHA512_PAIR 0, r8, r9, r10, r11, r12, r13, r14, r15, xmm0, xmm1, xmm4, xmm5, xmm7, \expand
   SHA512_PAIR 16, r14, r15, r8, r9, r10, r11, r12, r13, xmm1, xmm2, xmm5, xmm6, xmm0, \expand
   SHA512_PAIR 32, r12, r13, r14, r15, r8, r9, r10, r11, xmm2, xmm3, xmm6, xmm7, xmm1, \expand
   SHA512_PAIR 48, r10, r11, r12, r13, r14, r15, r8, r9, xmm3, xmm4, xmm7, xmm0, xmm2, \expand
   SHA512_PAIR 64, r8, r9, r10, r11, r12, r13, r14, r15, xmm4, xmm5, xmm0, xmm1, xmm3, \expand
   SHA512_PAIR 80, r14, r15, r8, r9, r10, r11, r12, r13, xmm5, xmm6, xmm1, xmm2, xmm4, \expand
   SHA512_PAIR 96, r12, r13, r14, r15, r8, r9, r10, r11, xmm6, xmm7, xmm2, xmm3, xmm5, \expand
   SHA512_PAIR 112, r10, r11, r12, r13, r14, r15, r8, r9, xmm7, xmm0, xmm3, xmm4, xmm6, \expand
.endm

.p2align 6
.globl SharkSslSha384Ctx_processBMI2
.type SharkSslSha384Ctx_processBMI2, @function
SharkSslSha384Ctx_processBMI2:
   .cfi_startproc
   mov ecx, 1
   lea r8, [rdi+80]
   jmp .Lblocks
   .cfi_endproc
.size SharkSslSha384Ctx_processBMI2, .-SharkSslSha384Ctx_processBMI2

.globl SharkSslSha384Ctx_scheduleBMI2
.type SharkSslSha384Ctx_scheduleBMI2, @function
SharkSslSha384Ctx_scheduleBMI2:
.Lblocks:
   .cfi_startproc
   push rdi
   .cfi_def_cfa_offset 16
   .cfi_offset rdi, -16
   push r8
   .cfi_def_cfa_offset 24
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
   sub rsp, 24
   .cfi_def_cfa_offset 96

   /* Constants end at +0, count at +8, input at +16, ring pointer at +72. */
   mov [rsp+8], ecx
   mov [rsp+16], rsi
.Lnext:
   mov rax, [rsp+72]
   vmovdqa xmm15, [rip+.Lswap]
   .irp i,0,1,2,3,4,5,6,7
      vmovdqu xmm\i, [rsi+16*\i]
      vpshufb xmm\i, xmm\i, xmm15
      vpaddq xmm8, xmm\i, [rdx+16*\i]
      vmovdqu [rax+16*\i], xmm8
   .endr
   lea rsi, [rdx+128]
   add rdx, 640
   mov [rsp], rdx
   mov rdx, rax
   .irp i,8,9,10,11,12,13,14,15
      mov r\i, [rdi+16+8*(\i-8)]
   .endr
   vmovdqa xmm15, [rip+.Lrr]
   mov rcx, r9
   xor rcx, r10

.p2align 5
.Lloop:
   SHA512_GROUP 1
   add rsi, 128
   cmp rsi, [rsp]
   jne .Lloop
   SHA512_GROUP 0

   mov rdi, [rsp+80]
   .irp i,8,9,10,11,12,13,14,15
      add [rdi+16+8*(\i-8)], r\i
   .endr
   sub DWORD PTR [rsp+8], 1
   jz .Ldone
   lea rdx, [rsi-640]
   mov rsi, [rsp+16]
   add rsi, 128
   mov [rsp+16], rsi
   jmp .Lnext

.Ldone:
   /* Clear the message schedule and all caller-saved working registers. */
   vzeroall
   .irp off,0,32,64,96
      vmovdqu [rdx+\off], ymm0
   .endr
   xor eax, eax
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
   add rsp, 24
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
   add rsp, 8
   .cfi_def_cfa_offset 16
   pop rdi
   .cfi_restore rdi
   .cfi_def_cfa_offset 8
   ret
.cfi_endproc
.size SharkSslSha384Ctx_scheduleBMI2, .-SharkSslSha384Ctx_scheduleBMI2

.p2align 4
.globl sharkssl_sha512_bmi2_probe
.type sharkssl_sha512_bmi2_probe, @function
sharkssl_sha512_bmi2_probe:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   xor eax, eax
   cpuid
   cmp eax, 7
   jb 1f
   mov eax, 1
   cpuid
   /* SSSE3, OSXSAVE, AVX. Check XCR0 only after OSXSAVE. */
   and ecx, 0x18000200
   xor eax, eax
   cmp ecx, 0x18000200
   jne 1f
   xor ecx, ecx
   xgetbv
   and eax, 6
   cmp eax, 6
   mov eax, 0
   jne 1f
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
.size sharkssl_sha512_bmi2_probe, .-sharkssl_sha512_bmi2_probe
.section .note.GNU-stack,"",@progbits
