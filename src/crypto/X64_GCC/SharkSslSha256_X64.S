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
 *   $Id: SharkSslSha256_X64.S 7219 2026-12-18 09:17:09Z gianluca $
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
 * Original SHA-256 compressor derived from FIPS 180-4 section 6.2.2 and
 * Intel SHA256RNDS2/SHA256MSG1/SHA256MSG2 instruction semantics.
 * https://doi.org/10.6028/NIST.FIPS.180-4
 * https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sha-extensions.html
 *
 * XMM4 and XMM5 carry the state across consecutive 64-byte blocks.
 * XMM1, XMM2, XMM3 and XMM6 hold the last 16 schedule words. Each
 * SHA_NEXT replaces the oldest four words after their last use.
 * The caller checks SHA, SSSE3 and SSE2. Only the block count controls
 * the loop. The context, input and round constants may be unaligned.
 */
.intel_syntax noprefix
.section .rodata
.p2align 4
.Lsha256_swap:
   .long 0x00010203, 0x04050607, 0x08090a0b, 0x0c0d0e0f

.text
.macro SHA_ROUNDS words, off
   movdqu xmm0, XMMWORD PTR [rdx + \off]
   paddd xmm0, \words
   sha256rnds2 xmm5, xmm4
   pshufd xmm0, xmm0, 0x0e
   sha256rnds2 xmm4, xmm5
.endm

.macro SHA_NEXT a, b, c, d, off
   sha256msg1 \a, \b
   movdqa xmm0, \d
   palignr xmm0, \c, 4
   paddd \a, xmm0
   sha256msg2 \a, \d
   SHA_ROUNDS \a, \off
.endm

.p2align 4
.globl SharkSslSha256Ctx_processSHA
.type SharkSslSha256Ctx_processSHA, @function
SharkSslSha256Ctx_processSHA:
   .cfi_startproc
   mov ecx, 1
   jmp SharkSslSha256Ctx_processBlocksSHA
   .cfi_endproc
.size SharkSslSha256Ctx_processSHA, .-SharkSslSha256Ctx_processSHA

/* RDI = context, RSI = input, RDX = constants, ECX = blocks. */
.p2align 4
.globl SharkSslSha256Ctx_processBlocksSHA
.type SharkSslSha256Ctx_processBlocksSHA, @function
SharkSslSha256Ctx_processBlocksSHA:
   .cfi_startproc
   test ecx, ecx
   jz .Lsha256_return

   /* Low to high lanes in XMM4 and XMM5 are F,E,B,A and H,G,D,C. */
   movdqu xmm1, XMMWORD PTR [rdi + 8]
   movdqu xmm2, XMMWORD PTR [rdi + 24]
   pshufd xmm1, xmm1, 0xb1
   pshufd xmm2, xmm2, 0x1b
   movdqa xmm4, xmm1
   palignr xmm4, xmm2, 8
   movdqa xmm5, xmm2
   psrldq xmm1, 8
   punpcklqdq xmm5, xmm1

.p2align 4
.Lsha256_block:
   movdqa xmm7, xmm4
   movdqa xmm8, xmm5
   movdqa xmm0, XMMWORD PTR [rip + .Lsha256_swap]
   movdqu xmm1, XMMWORD PTR [rsi]
   movdqu xmm2, XMMWORD PTR [rsi + 16]
   movdqu xmm3, XMMWORD PTR [rsi + 32]
   movdqu xmm6, XMMWORD PTR [rsi + 48]
   pshufb xmm1, xmm0
   pshufb xmm2, xmm0
   pshufb xmm3, xmm0
   pshufb xmm6, xmm0

   SHA_ROUNDS xmm1,   0
   SHA_ROUNDS xmm2,  16
   SHA_ROUNDS xmm3,  32
   SHA_ROUNDS xmm6,  48
   SHA_NEXT xmm1, xmm2, xmm3, xmm6,  64
   SHA_NEXT xmm2, xmm3, xmm6, xmm1,  80
   SHA_NEXT xmm3, xmm6, xmm1, xmm2,  96
   SHA_NEXT xmm6, xmm1, xmm2, xmm3, 112
   SHA_NEXT xmm1, xmm2, xmm3, xmm6, 128
   SHA_NEXT xmm2, xmm3, xmm6, xmm1, 144
   SHA_NEXT xmm3, xmm6, xmm1, xmm2, 160
   SHA_NEXT xmm6, xmm1, xmm2, xmm3, 176
   SHA_NEXT xmm1, xmm2, xmm3, xmm6, 192
   SHA_NEXT xmm2, xmm3, xmm6, xmm1, 208
   SHA_NEXT xmm3, xmm6, xmm1, xmm2, 224
   SHA_NEXT xmm6, xmm1, xmm2, xmm3, 240

   paddd xmm4, xmm7
   paddd xmm5, xmm8
   add rsi, 64
   dec ecx
   jnz .Lsha256_block

   /* Restore the native A,B,C,D,E,F,G,H layout. */
   pshufd xmm1, xmm4, 0x1b
   pshufd xmm2, xmm5, 0xb1
   psrldq xmm2, 8
   punpcklqdq xmm1, xmm2
   pshufd xmm4, xmm4, 0xb1
   pshufd xmm5, xmm5, 0x1b
   psrldq xmm5, 8
   punpcklqdq xmm4, xmm5
   movdqu XMMWORD PTR [rdi + 8], xmm1
   movdqu XMMWORD PTR [rdi + 24], xmm4

   pxor xmm0, xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   pxor xmm4, xmm4
   pxor xmm5, xmm5
   pxor xmm6, xmm6
   pxor xmm7, xmm7
   pxor xmm8, xmm8
.Lsha256_return:
   ret
   .cfi_endproc
.size SharkSslSha256Ctx_processBlocksSHA, .-SharkSslSha256Ctx_processBlocksSHA

/**
 * Public CPU dispatch: SHA (CPUID.7.0:EBX[29]), SSSE3 (1:ECX[9]) and
 * SSE2 (1:EDX[26]). No AVX or OSXSAVE state is used by this kernel.
 */
.p2align 4
.globl sharkssl_sha256_hw_probe
.type sharkssl_sha256_hw_probe, @function
sharkssl_sha256_hw_probe:
   .cfi_startproc
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   xor eax, eax
   cpuid
   cmp eax, 7
   jb .Lsha256_no
   mov eax, 1
   cpuid
   test edx, 0x04000000
   jz .Lsha256_no
   test ecx, 0x00000200
   jz .Lsha256_no
   mov eax, 7
   xor ecx, ecx
   cpuid
   shr ebx, 29
   and ebx, 1
   mov eax, ebx
   jmp .Lsha256_probe_return
.Lsha256_no:
   xor eax, eax
.Lsha256_probe_return:
   pop rbx
   .cfi_restore rbx
   .cfi_def_cfa_offset 8
   ret
   .cfi_endproc
.size sharkssl_sha256_hw_probe, .-sharkssl_sha256_hw_probe


/**
 * Hash_DRBG Hashgen (NIST SP 800-90A Rev. 1, section 10.1.1.4) for the
 * 440-bit SHA-256 data value. RSI points to one padded block: data in
 * bytes 0..54, 80h, five zero bytes and the bit length 000001B8h. Each
 * output is SHA-256(data); data is then incremented modulo 2^440.
 * R8..R11, RAX, RBX and RBP hold the first 56 block bytes as big-endian
 * quadwords; adding 100h to the last one increments data. Two blocks are
 * compressed in parallel: XMM2/XMM3 and XMM4/XMM5 hold their states,
 * XMM6..XMM9 and XMM10..XMM13 their schedules. Only the public block
 * count controls branches. The updated block is written back.
 * RDI = output (32 * blocks bytes), RSI = block, RDX = constants, ECX = blocks.
 */
.section .rodata
.p2align 4
.Lhashgen_iv:
   .long 0x9b05688c, 0x510e527f, 0xbb67ae85, 0x6a09e667
   .long 0x5be0cd19, 0x1f83d9ab, 0xa54ff53a, 0x3c6ef372
.Lhashgen_len:
   .quad 0x1b8, 0
.Lhashgen_swap:
   .quad 0x0001020304050607, 0x08090a0b0c0d0e0f

.text
.macro HASHGEN_ROUNDS a, b, off
   movdqu xmm1, XMMWORD PTR [rdx + \off]
   movdqa xmm0, xmm1
   paddd xmm0, \a
   paddd xmm1, \b
   sha256rnds2 xmm3, xmm2
   pshufd xmm0, xmm0, 0x0e
   sha256rnds2 xmm2, xmm3
   movdqa xmm0, xmm1
   sha256rnds2 xmm5, xmm4
   pshufd xmm0, xmm1, 0x0e
   sha256rnds2 xmm4, xmm5
.endm

.macro HASHGEN_NEXT a, b, c, d, e, f, g, h, off
   sha256msg1 \a, \b
   sha256msg1 \e, \f
   movdqa xmm0, \d
   movdqa xmm1, \h
   palignr xmm0, \c, 4
   palignr xmm1, \g, 4
   paddd \a, xmm0
   paddd \e, xmm1
   sha256msg2 \a, \d
   sha256msg2 \e, \h
   HASHGEN_ROUNDS \a, \e, \off
.endm

/* Schedule words W0..W15 of the current data value, W0 in the low lane. */
.macro HASHGEN_LOAD w0, w1, w2, w3
   movq \w0, r8
   movq xmm0, r9
   movq \w1, r10
   movq xmm1, r11
   punpcklqdq \w0, xmm0
   punpcklqdq \w1, xmm1
   movq \w2, rax
   movq xmm0, rbx
   movq \w3, rbp
   punpcklqdq \w2, xmm0
   punpcklqdq \w3, XMMWORD PTR [rip + .Lhashgen_len]
   pshufd \w0, \w0, 0xb1
   pshufd \w1, \w1, 0xb1
   pshufd \w2, \w2, 0xb1
   pshufd \w3, \w3, 0xb1
.endm

.macro HASHGEN_INC
   add rbp, 0x100
   adc rbx, 0
   adc rax, 0
   adc r11, 0
   adc r10, 0
   adc r9, 0
   adc r8, 0
.endm

/* Digest bytes A..H big-endian from the F,E,B,A and H,G,D,C lanes. */
.macro HASHGEN_STORE lo, hi, off
   movdqa xmm0, \lo
   punpckhqdq xmm0, \hi
   punpcklqdq \lo, \hi
   pshufb xmm0, xmm14
   pshufb \lo, xmm14
   movdqu XMMWORD PTR [rdi + \off], xmm0
   movdqu XMMWORD PTR [rdi + \off + 16], \lo
.endm

.p2align 4
.globl SharkSslSha256_hashgenSHA
.hidden SharkSslSha256_hashgenSHA
.type SharkSslSha256_hashgenSHA, @function
SharkSslSha256_hashgenSHA:
   .cfi_startproc
   test ecx, ecx
   jz .Lhashgen_return
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   mov rax, QWORD PTR [rsi + 32]
   mov rbx, QWORD PTR [rsi + 40]
   mov rbp, QWORD PTR [rsi + 48]
   bswap r8
   bswap r9
   bswap r10
   bswap r11
   bswap rax
   bswap rbx
   bswap rbp
   movdqa xmm14, XMMWORD PTR [rip + .Lhashgen_swap]

.p2align 4
.Lhashgen_pair:
   HASHGEN_LOAD xmm6, xmm7, xmm8, xmm9
   HASHGEN_INC
   HASHGEN_LOAD xmm10, xmm11, xmm12, xmm13
   cmp ecx, 2
   jb .Lhashgen_single
   HASHGEN_INC
.Lhashgen_single:
   movdqa xmm2, XMMWORD PTR [rip + .Lhashgen_iv]
   movdqa xmm3, XMMWORD PTR [rip + .Lhashgen_iv + 16]
   movdqa xmm4, xmm2
   movdqa xmm5, xmm3

   HASHGEN_ROUNDS xmm6, xmm10,   0
   HASHGEN_ROUNDS xmm7, xmm11,  16
   HASHGEN_ROUNDS xmm8, xmm12,  32
   HASHGEN_ROUNDS xmm9, xmm13,  48
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13,  64
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10,  80
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11,  96
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 112
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13, 128
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10, 144
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11, 160
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 176
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13, 192
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10, 208
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11, 224
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 240

   paddd xmm2, XMMWORD PTR [rip + .Lhashgen_iv]
   paddd xmm3, XMMWORD PTR [rip + .Lhashgen_iv + 16]
   paddd xmm4, XMMWORD PTR [rip + .Lhashgen_iv]
   paddd xmm5, XMMWORD PTR [rip + .Lhashgen_iv + 16]
   HASHGEN_STORE xmm2, xmm3, 0
   cmp ecx, 2
   jb .Lhashgen_done
   HASHGEN_STORE xmm4, xmm5, 32
   add rdi, 64
   sub ecx, 2
   jnz .Lhashgen_pair

.Lhashgen_done:
   bswap r8
   bswap r9
   bswap r10
   bswap r11
   bswap rax
   bswap rbx
   bswap rbp
   mov QWORD PTR [rsi], r8
   mov QWORD PTR [rsi + 8], r9
   mov QWORD PTR [rsi + 16], r10
   mov QWORD PTR [rsi + 24], r11
   mov QWORD PTR [rsi + 32], rax
   mov QWORD PTR [rsi + 40], rbx
   mov QWORD PTR [rsi + 48], rbp
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor eax, eax
   pxor xmm0, xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   pxor xmm4, xmm4
   pxor xmm5, xmm5
   pxor xmm6, xmm6
   pxor xmm7, xmm7
   pxor xmm8, xmm8
   pxor xmm9, xmm9
   pxor xmm10, xmm10
   pxor xmm11, xmm11
   pxor xmm12, xmm12
   pxor xmm13, xmm13
   pop rbp
   .cfi_restore rbp
   .cfi_def_cfa_offset 16
   pop rbx
   .cfi_restore rbx
   .cfi_def_cfa_offset 8
.Lhashgen_return:
   ret
   .cfi_endproc
.size SharkSslSha256_hashgenSHA, .-SharkSslSha256_hashgenSHA

/**
 * Two SHA-256 messages of equal length, compressed in parallel with the
 * HASHGEN_ROUNDS schedule. RSI points to the first padded message and the
 * second follows it after 64 * blocks bytes. The 32-byte digests of both
 * are stored at RDI and RDI + 32. Only the public block count controls
 * branches. The chaining values saved on the stack are erased.
 * RDI = output (64 bytes), RSI = messages, RDX = constants, ECX = blocks.
 */
.p2align 4
.globl SharkSslSha256_pairSHA
.hidden SharkSslSha256_pairSHA
.type SharkSslSha256_pairSHA, @function
SharkSslSha256_pairSHA:
   .cfi_startproc
   test ecx, ecx
   jz .Lpair_return
   sub rsp, 72
   .cfi_def_cfa_offset 80
   mov eax, ecx
   shl rax, 6
   movdqa xmm14, XMMWORD PTR [rip + .Lsha256_swap]
   movdqa xmm2, XMMWORD PTR [rip + .Lhashgen_iv]
   movdqa xmm3, XMMWORD PTR [rip + .Lhashgen_iv + 16]
   movdqa xmm4, xmm2
   movdqa xmm5, xmm3

.p2align 4
.Lpair_block:
   movdqu XMMWORD PTR [rsp], xmm2
   movdqu XMMWORD PTR [rsp + 16], xmm3
   movdqu XMMWORD PTR [rsp + 32], xmm4
   movdqu XMMWORD PTR [rsp + 48], xmm5
   movdqu xmm6, XMMWORD PTR [rsi]
   movdqu xmm7, XMMWORD PTR [rsi + 16]
   movdqu xmm8, XMMWORD PTR [rsi + 32]
   movdqu xmm9, XMMWORD PTR [rsi + 48]
   movdqu xmm10, XMMWORD PTR [rsi + rax]
   movdqu xmm11, XMMWORD PTR [rsi + rax + 16]
   movdqu xmm12, XMMWORD PTR [rsi + rax + 32]
   movdqu xmm13, XMMWORD PTR [rsi + rax + 48]
   pshufb xmm6, xmm14
   pshufb xmm7, xmm14
   pshufb xmm8, xmm14
   pshufb xmm9, xmm14
   pshufb xmm10, xmm14
   pshufb xmm11, xmm14
   pshufb xmm12, xmm14
   pshufb xmm13, xmm14

   HASHGEN_ROUNDS xmm6, xmm10,   0
   HASHGEN_ROUNDS xmm7, xmm11,  16
   HASHGEN_ROUNDS xmm8, xmm12,  32
   HASHGEN_ROUNDS xmm9, xmm13,  48
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13,  64
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10,  80
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11,  96
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 112
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13, 128
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10, 144
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11, 160
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 176
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13, 192
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10, 208
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11, 224
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 240

   movdqu xmm0, XMMWORD PTR [rsp]
   movdqu xmm1, XMMWORD PTR [rsp + 16]
   paddd xmm2, xmm0
   paddd xmm3, xmm1
   movdqu xmm0, XMMWORD PTR [rsp + 32]
   movdqu xmm1, XMMWORD PTR [rsp + 48]
   paddd xmm4, xmm0
   paddd xmm5, xmm1
   add rsi, 64
   dec ecx
   jnz .Lpair_block

   movdqa xmm14, XMMWORD PTR [rip + .Lhashgen_swap]
   HASHGEN_STORE xmm2, xmm3, 0
   HASHGEN_STORE xmm4, xmm5, 32
   pxor xmm0, xmm0
   movdqu XMMWORD PTR [rsp], xmm0
   movdqu XMMWORD PTR [rsp + 16], xmm0
   movdqu XMMWORD PTR [rsp + 32], xmm0
   movdqu XMMWORD PTR [rsp + 48], xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   pxor xmm4, xmm4
   pxor xmm5, xmm5
   pxor xmm6, xmm6
   pxor xmm7, xmm7
   pxor xmm8, xmm8
   pxor xmm9, xmm9
   pxor xmm10, xmm10
   pxor xmm11, xmm11
   pxor xmm12, xmm12
   pxor xmm13, xmm13
   pxor xmm14, xmm14
   add rsp, 72
   .cfi_def_cfa_offset 8
.Lpair_return:
   ret
   .cfi_endproc
.size SharkSslSha256_pairSHA, .-SharkSslSha256_pairSHA

.section .note.GNU-stack,"",@progbits
