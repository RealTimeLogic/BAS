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
 *   $Id: SharkSslSha256_X64.S 7172 2026-12-13 04:19:40Z gianluca $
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
.section .note.GNU-stack,"",@progbits
