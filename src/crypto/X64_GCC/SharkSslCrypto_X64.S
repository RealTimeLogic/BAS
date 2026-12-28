/*
 **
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
 *   $Id: SharkSslCrypto_X64.S 7259 2026-12-24 09:12:25Z gianluca $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2010 - 2026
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
 *
 */

/* Linux x86-64 ELF/GAS port of the corresponding X64_MSVC file.
 * The public SysV entry adapts arguments to the private kernel schedule.
 * No compiler ABI attributes are needed in common C. */
.intel_syntax noprefix

/*  SharkSSL AES-GCM acceleration for x86-64 ELF/GAS. */

/*  Full GCM blocks use AES-NI for CTR encryption and PCLMULQDQ for GHASH. */


#ifndef SHARKSSL_GCM_M0
#define SHARKSSL_GCM_M0 244
#endif

.equ SHARKSSL_AES_NR, SHARKSSL_GCM_M0 - 4

.section .rodata
.balign 16
reverse_key_words: .byte 3,2,1,0, 7,6,5,4, 11,10,9,8, 15,14,13,12
byte_swap_mask: .byte 15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0

.text

.if SHARKSSL_GCM_M0 == 244
.globl sharkssl_x86_64_gcm_layout_244
.type sharkssl_x86_64_gcm_layout_244, @function
sharkssl_x86_64_gcm_layout_244:
.cfi_startproc
    ret
.cfi_endproc
.size sharkssl_x86_64_gcm_layout_244, .-sharkssl_x86_64_gcm_layout_244
.elseif SHARKSSL_GCM_M0 == 212
.globl sharkssl_x86_64_gcm_layout_212
.type sharkssl_x86_64_gcm_layout_212, @function
sharkssl_x86_64_gcm_layout_212:
.cfi_startproc
    ret
.cfi_endproc
.size sharkssl_x86_64_gcm_layout_212, .-sharkssl_x86_64_gcm_layout_212
.elseif SHARKSSL_GCM_M0 == 180
.globl sharkssl_x86_64_gcm_layout_180
.type sharkssl_x86_64_gcm_layout_180, @function
sharkssl_x86_64_gcm_layout_180:
.cfi_startproc
    ret
.cfi_endproc
.size sharkssl_x86_64_gcm_layout_180, .-sharkssl_x86_64_gcm_layout_180
.else
.error "Invalid SHARKSSL_GCM_M0"
.endif

.macro CLMUL_ACCUM8 powerOffset
    movdqu xmm1, XMMWORD PTR [rcx+\powerOffset]
    movdqa xmm2, xmm0
    pclmulqdq xmm2, xmm1, 0x00
    movdqa xmm3, xmm0
    pclmulqdq xmm3, xmm1, 0x11
    movdqa xmm4, xmm0
    pshufd xmm5, xmm0, 0x4e
    pxor xmm4, xmm5
    movdqa xmm5, xmm1
    pshufd xmm0, xmm1, 0x4e
    pxor xmm5, xmm0
    pclmulqdq xmm4, xmm5, 0x00
    pxor xmm4, xmm2
    pxor xmm4, xmm3
    movdqa xmm5, xmm4
    pslldq xmm4, 8
    psrldq xmm5, 8
    pxor xmm2, xmm4
    pxor xmm3, xmm5
    pxor xmm6, xmm2
    pxor xmm7, xmm3
.endm

.macro REDUCE_BSWAP_ACCUM
    movdqa xmm0, xmm6
    movdqa xmm1, xmm7
    psrld xmm0, 31
    psrld xmm1, 31
    pslld xmm6, 1
    pslld xmm7, 1
    movdqa xmm2, xmm0
    pslldq xmm0, 4
    psrldq xmm2, 12
    pslldq xmm1, 4
    por xmm7, xmm2
    por xmm6, xmm0
    por xmm7, xmm1
    movdqa xmm0, xmm6
    movdqa xmm1, xmm6
    movdqa xmm2, xmm6
    pslld xmm0, 31
    pslld xmm1, 30
    pslld xmm2, 25
    pxor xmm0, xmm1
    pxor xmm0, xmm2
    movdqa xmm1, xmm0
    psrldq xmm1, 4
    pslldq xmm0, 12
    pxor xmm6, xmm0
    movdqa xmm2, xmm6
    movdqa xmm3, xmm6
    movdqa xmm0, xmm6
    psrld xmm2, 1
    psrld xmm3, 2
    psrld xmm0, 7
    pxor xmm2, xmm3
    pxor xmm2, xmm0
    pxor xmm2, xmm1
    pxor xmm2, xmm6
    pxor xmm7, xmm2
.endm

/*  Clear the registers that held round keys, H powers and GHASH products. */
.macro CLEAR_XMM0_5
    pxor xmm0, xmm0
    pxor xmm1, xmm1
    pxor xmm2, xmm2
    pxor xmm3, xmm3
    pxor xmm4, xmm4
    pxor xmm5, xmm5
.endm

/*  Multiply two byte-swapped GHASH field elements. rcx=a, rdx=b, r8=result. */
.type .Lsharkssl_gcm_mul_reflected, @function
.Lsharkssl_gcm_mul_reflected:
.cfi_startproc
    movdqu xmm0, XMMWORD PTR [rcx]
    movdqu xmm1, XMMWORD PTR [rdx]
    movdqa xmm4, xmm0
    movdqa xmm5, xmm1
    movdqa xmm2, xmm0
    pclmulqdq xmm2, xmm1, 0x00
    movdqa xmm3, xmm0
    pclmulqdq xmm3, xmm1, 0x11
    pclmulqdq xmm4, xmm1, 0x01
    pclmulqdq xmm0, xmm5, 0x10
    pxor xmm4, xmm0
    movdqa xmm5, xmm4
    pslldq xmm4, 8
    psrldq xmm5, 8
    pxor xmm2, xmm4
    pxor xmm3, xmm5

    movdqa xmm0, xmm2
    movdqa xmm1, xmm3
    psrld xmm0, 31
    psrld xmm1, 31
    pslld xmm2, 1
    pslld xmm3, 1
    movdqa xmm4, xmm0
    pslldq xmm0, 4
    psrldq xmm4, 12
    pslldq xmm1, 4
    por xmm3, xmm4
    por xmm2, xmm0
    por xmm3, xmm1
    movdqa xmm0, xmm2
    movdqa xmm1, xmm2
    movdqa xmm4, xmm2
    pslld xmm0, 31
    pslld xmm1, 30
    pslld xmm4, 25
    pxor xmm0, xmm1
    pxor xmm0, xmm4
    movdqa xmm1, xmm0
    psrldq xmm1, 4
    pslldq xmm0, 12
    pxor xmm2, xmm0
    movdqa xmm4, xmm2
    movdqa xmm5, xmm2
    movdqa xmm0, xmm2
    psrld xmm4, 1
    psrld xmm5, 2
    psrld xmm0, 7
    pxor xmm4, xmm5
    pxor xmm4, xmm0
    pxor xmm4, xmm1
    pxor xmm4, xmm2
    pxor xmm3, xmm4
    movdqu XMMWORD PTR [r8], xmm3
    ret
.cfi_endproc
.size .Lsharkssl_gcm_mul_reflected, .-.Lsharkssl_gcm_mul_reflected

/*  Replace the nibble table with byte-swapped H powers. This is called */
/*  once by SharkSslAesGcmCtx_constructor after the generic table is created. */
.globl sharkssl_gcm_prepare32M0
.type sharkssl_gcm_prepare32M0, @function
sharkssl_gcm_prepare32M0:
.cfi_startproc
    sub rsp, 40
.cfi_adjust_cfa_offset 40
    mov r10, rcx
    mov r11, rdx
    mov rcx, rdi
    mov rdx, rsi
    mov r8, r11
    mov r9, r10
    call .Lsharkssl_gcm_prepare32M0
    CLEAR_XMM0_5
    add rsp, 40
.cfi_adjust_cfa_offset -40
    ret
.cfi_endproc
.size sharkssl_gcm_prepare32M0, .-sharkssl_gcm_prepare32M0
.type .Lsharkssl_gcm_prepare32M0, @function
.Lsharkssl_gcm_prepare32M0:
.cfi_startproc
    push rbx
.cfi_adjust_cfa_offset 8
.cfi_offset rbx, -(8+8)
    sub rsp, 32
.cfi_adjust_cfa_offset 32

    mov rbx, rcx
    movdqu xmm0, XMMWORD PTR [rbx+128]
    movdqa xmm1, XMMWORD PTR [rip+reverse_key_words]
    pshufb xmm0, xmm1
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    movdqu XMMWORD PTR [rbx], xmm0

    mov rcx, rbx
    mov rdx, rbx
    lea r8, [rbx+16]
    call .Lsharkssl_gcm_mul_reflected
    lea rcx, [rbx+16]
    mov rdx, rbx
    lea r8, [rbx+32]
    call .Lsharkssl_gcm_mul_reflected
    lea rcx, [rbx+16]
    mov rdx, rcx
    lea r8, [rbx+48]
    call .Lsharkssl_gcm_mul_reflected
    lea rcx, [rbx+48]
    mov rdx, rbx
    lea r8, [rbx+64]
    call .Lsharkssl_gcm_mul_reflected
    lea rcx, [rbx+64]
    mov rdx, rbx
    lea r8, [rbx+80]
    call .Lsharkssl_gcm_mul_reflected
    lea rcx, [rbx+80]
    mov rdx, rbx
    lea r8, [rbx+96]
    call .Lsharkssl_gcm_mul_reflected
    lea rcx, [rbx+96]
    mov rdx, rbx
    lea r8, [rbx+112]
    call .Lsharkssl_gcm_mul_reflected

    add rsp, 32
.cfi_adjust_cfa_offset -32
    pop rbx
.cfi_adjust_cfa_offset -8
.cfi_restore rbx
    ret
.cfi_endproc
.size .Lsharkssl_gcm_prepare32M0, .-.Lsharkssl_gcm_prepare32M0

/*  Fold four ciphertext blocks into tag. rcx=H powers, rdx=tag, r8=blocks. */
.type .Lsharkssl_gcm_gmult4_pclmul, @function
.Lsharkssl_gcm_gmult4_pclmul:
.cfi_startproc
    pxor xmm6, xmm6
    pxor xmm7, xmm7

    movdqu xmm0, XMMWORD PTR [r8]
    movdqu xmm1, XMMWORD PTR [rdx]
    pxor xmm0, xmm1
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 48

    movdqu xmm0, XMMWORD PTR [r8+16]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 32

    movdqu xmm0, XMMWORD PTR [r8+32]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 16

    movdqu xmm0, XMMWORD PTR [r8+48]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 0
    REDUCE_BSWAP_ACCUM
    pshufb xmm7, XMMWORD PTR [rip+byte_swap_mask]
    movdqu XMMWORD PTR [rdx], xmm7
    ret
.cfi_endproc
.size .Lsharkssl_gcm_gmult4_pclmul, .-.Lsharkssl_gcm_gmult4_pclmul

.type .Lsharkssl_gcm_gmult8_pclmul, @function
.Lsharkssl_gcm_gmult8_pclmul:
.cfi_startproc
    pxor xmm6, xmm6
    pxor xmm7, xmm7
    movdqu xmm0, XMMWORD PTR [r8]
    movdqu xmm1, XMMWORD PTR [rdx]
    pxor xmm0, xmm1
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 112
    movdqu xmm0, XMMWORD PTR [r8+16]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 96
    movdqu xmm0, XMMWORD PTR [r8+32]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 80
    movdqu xmm0, XMMWORD PTR [r8+48]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 64
    movdqu xmm0, XMMWORD PTR [r8+64]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 48
    movdqu xmm0, XMMWORD PTR [r8+80]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 32
    movdqu xmm0, XMMWORD PTR [r8+96]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 16
    movdqu xmm0, XMMWORD PTR [r8+112]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    CLMUL_ACCUM8 0
    REDUCE_BSWAP_ACCUM
    pshufb xmm7, XMMWORD PTR [rip+byte_swap_mask]
    movdqu XMMWORD PTR [rdx], xmm7
    ret
.cfi_endproc
.size .Lsharkssl_gcm_gmult8_pclmul, .-.Lsharkssl_gcm_gmult8_pclmul

/*  Multiply x by the byte-swapped H stored in M0[0]. */
.globl sharkssl_gcm_gmult32M0
.type sharkssl_gcm_gmult32M0, @function
sharkssl_gcm_gmult32M0:
.cfi_startproc
    sub rsp, 40
.cfi_adjust_cfa_offset 40
    mov r10, rcx
    mov r11, rdx
    mov rcx, rdi
    mov rdx, rsi
    mov r8, r11
    mov r9, r10
    call .Lsharkssl_gcm_gmult32M0
    CLEAR_XMM0_5
    add rsp, 40
.cfi_adjust_cfa_offset -40
    ret
.cfi_endproc
.size sharkssl_gcm_gmult32M0, .-sharkssl_gcm_gmult32M0
.type .Lsharkssl_gcm_gmult32M0, @function
.Lsharkssl_gcm_gmult32M0:
.cfi_startproc
    movdqu xmm0, XMMWORD PTR [rdx]
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    movdqu xmm1, XMMWORD PTR [rcx]

/*  128x128 carry-less multiplication. xmm2:xmm3 becomes the 256-bit */
/*  product, with xmm2 holding its low half. */
    movdqa xmm4, xmm0
    movdqa xmm5, xmm1
    movdqa xmm2, xmm0
    pclmulqdq xmm2, xmm1, 0x00
    movdqa xmm3, xmm0
    pclmulqdq xmm3, xmm1, 0x11
    pclmulqdq xmm4, xmm1, 0x01
    pclmulqdq xmm0, xmm5, 0x10
    pxor xmm4, xmm0
    movdqa xmm5, xmm4
    pslldq xmm4, 8
    psrldq xmm5, 8
    pxor xmm2, xmm4
    pxor xmm3, xmm5

    movdqa xmm0, xmm2
    movdqa xmm1, xmm3
    psrld xmm0, 31
    psrld xmm1, 31
    pslld xmm2, 1
    pslld xmm3, 1
    movdqa xmm4, xmm0
    pslldq xmm0, 4
    psrldq xmm4, 12
    pslldq xmm1, 4
    por xmm3, xmm4
    por xmm2, xmm0
    por xmm3, xmm1
    movdqa xmm0, xmm2
    movdqa xmm1, xmm2
    movdqa xmm4, xmm2
    pslld xmm0, 31
    pslld xmm1, 30
    pslld xmm4, 25
    pxor xmm0, xmm1
    pxor xmm0, xmm4
    movdqa xmm1, xmm0
    psrldq xmm1, 4
    pslldq xmm0, 12
    pxor xmm2, xmm0
    movdqa xmm4, xmm2
    movdqa xmm5, xmm2
    movdqa xmm0, xmm2
    psrld xmm4, 1
    psrld xmm5, 2
    psrld xmm0, 7
    pxor xmm4, xmm5
    pxor xmm4, xmm0
    pxor xmm4, xmm1
    pxor xmm4, xmm2
    pxor xmm3, xmm4
    pshufb xmm3, XMMWORD PTR [rip+byte_swap_mask]
    movdqu XMMWORD PTR [rdx], xmm3
    ret
.cfi_endproc
.size .Lsharkssl_gcm_gmult32M0, .-.Lsharkssl_gcm_gmult32M0

/*  void sharkssl_gcm_crypt_blocks(SharkSslAesGcmCtx *ctx, U8 counter[16], */
/*                                 U8 tag[16], const U8 *input, U8 *output, */
/*                                 U32 len, SharkSslAesCtx_Type type); */

/*  Windows x64 arguments: */
/*    rcx=ctx, rdx=counter, r8=tag, r9=input */
/*    [rsp+40]=output, [rsp+48]=len, [rsp+56]=type */

/*  len must be a non-zero multiple of 16, as guaranteed by SharkSslCrypto.c. */
.globl sharkssl_gcm_crypt_blocks
.type sharkssl_gcm_crypt_blocks, @function
sharkssl_gcm_crypt_blocks:
.cfi_startproc
    sub rsp, 56
.cfi_adjust_cfa_offset 56
    mov QWORD PTR [rsp+32], r8
    mov QWORD PTR [rsp+40], r9
    mov rax, QWORD PTR [rsp+64]
    mov QWORD PTR [rsp+48], rax
    mov r10, rcx
    mov r11, rdx
    mov rcx, rdi
    mov rdx, rsi
    mov r8, r11
    mov r9, r10
    call .Lsharkssl_gcm_crypt_blocks
    add rsp, 56
.cfi_adjust_cfa_offset -56
    ret
.cfi_endproc
.size sharkssl_gcm_crypt_blocks, .-sharkssl_gcm_crypt_blocks
.type .Lsharkssl_gcm_crypt_blocks, @function
.Lsharkssl_gcm_crypt_blocks:
.cfi_startproc
    push rbx
.cfi_adjust_cfa_offset 8
.cfi_offset rbx, -(8+8)
    push rsi
.cfi_adjust_cfa_offset 8
.cfi_offset rsi, -(16+8)
    push rdi
.cfi_adjust_cfa_offset 8
.cfi_offset rdi, -(24+8)
    push r12
.cfi_adjust_cfa_offset 8
.cfi_offset r12, -(32+8)
    push r13
.cfi_adjust_cfa_offset 8
.cfi_offset r13, -(40+8)
    push r14
.cfi_adjust_cfa_offset 8
.cfi_offset r14, -(48+8)
    push r15
.cfi_adjust_cfa_offset 8
.cfi_offset r15, -(56+8)
    sub rsp, 128
.cfi_adjust_cfa_offset 128

    mov r12, rcx
    mov r13, rdx
    mov r14, r8
    mov r15, r9
    mov rdi, QWORD PTR [rsp+224]
    mov esi, DWORD PTR [rsp+232]
    mov ebx, DWORD PTR [rsp+240]

    cmp esi, 128
    jb gcm_four_block_entry

    xor r11d, r11d
gcm_eight_block_loop:
    /* Reverse for inc32. Only the low word changes, even at wraparound. */
    movdqu xmm8, XMMWORD PTR [r13]
    pshufb xmm8, XMMWORD PTR [rip+byte_swap_mask]
    mov eax, 1
    movd xmm9, eax
    paddd xmm8, xmm9
    movdqa xmm0, xmm8
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm1, xmm8
    pshufb xmm1, XMMWORD PTR [rip+byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm2, xmm8
    pshufb xmm2, XMMWORD PTR [rip+byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm3, xmm8
    pshufb xmm3, XMMWORD PTR [rip+byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm4, xmm8
    pshufb xmm4, XMMWORD PTR [rip+byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm5, xmm8
    pshufb xmm5, XMMWORD PTR [rip+byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm6, xmm8
    pshufb xmm6, XMMWORD PTR [rip+byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm7, xmm8
    pshufb xmm7, XMMWORD PTR [rip+byte_swap_mask]
    movdqu XMMWORD PTR [r13], xmm7

    movdqu xmm8, XMMWORD PTR [r12]
    pshufb xmm8, XMMWORD PTR [rip+reverse_key_words]
    pxor xmm0, xmm8
    pxor xmm1, xmm8
    pxor xmm2, xmm8
    pxor xmm3, xmm8
    pxor xmm4, xmm8
    pxor xmm5, xmm8
    pxor xmm6, xmm8
    pxor xmm7, xmm8

    lea r10, [r12+16]
    movzx eax, WORD PTR [r12+SHARKSSL_AES_NR]
    cmp eax, 7
    ja aes_eight_round_count_ready
    lea eax, [rax+rax+1]
aes_eight_round_count_ready:
    /* Overlap the first eight AES rounds with GHASH of the preceding ciphertext. */
    test r11d, r11d
    jz aes_eight_rounds
    lea r8, [rsp+0]
    lea rdx, [r12+SHARKSSL_GCM_M0+112]
    movdqu xmm12, XMMWORD PTR [r14]
    pxor xmm12, XMMWORD PTR [r8]
    movdqa XMMWORD PTR [r8], xmm12
    pxor xmm9, xmm9
    pxor xmm10, xmm10
    pxor xmm11, xmm11
    mov ecx, 8
gcm_hash_round:
    movdqa xmm12, XMMWORD PTR [r8]
    pshufb xmm12, XMMWORD PTR [rip+byte_swap_mask]
    movdqu xmm13, XMMWORD PTR [rdx]
    pshufd xmm14, xmm12, 0x4e
    pshufd xmm15, xmm13, 0x4e
    pxor xmm14, xmm12
    pxor xmm15, xmm13
    pclmulqdq xmm14, xmm15, 0
    movdqa xmm15, xmm12
    pclmulqdq xmm12, xmm13, 0
    pclmulqdq xmm15, xmm13, 0x11
    movdqu xmm8, XMMWORD PTR [r10]
    pshufb xmm8, XMMWORD PTR [rip+reverse_key_words]
    aesenc xmm0, xmm8
    aesenc xmm1, xmm8
    aesenc xmm2, xmm8
    aesenc xmm3, xmm8
    aesenc xmm4, xmm8
    aesenc xmm5, xmm8
    aesenc xmm6, xmm8
    aesenc xmm7, xmm8
    add r10, 16
    pxor xmm9, xmm12
    pxor xmm10, xmm15
    pxor xmm11, xmm14
    add r8, 16
    sub rdx, 16
    dec ecx
    jnz gcm_hash_round
    sub eax, 8
aes_eight_rounds:
    movdqu xmm8, XMMWORD PTR [r10]
    pshufb xmm8, XMMWORD PTR [rip+reverse_key_words]
    aesenc xmm0, xmm8
    aesenc xmm1, xmm8
    aesenc xmm2, xmm8
    aesenc xmm3, xmm8
    aesenc xmm4, xmm8
    aesenc xmm5, xmm8
    aesenc xmm6, xmm8
    aesenc xmm7, xmm8
    add r10, 16
    dec eax
    jnz aes_eight_rounds

    movdqu xmm8, XMMWORD PTR [r10]
    pshufb xmm8, XMMWORD PTR [rip+reverse_key_words]
    aesenclast xmm0, xmm8
    aesenclast xmm1, xmm8
    aesenclast xmm2, xmm8
    aesenclast xmm3, xmm8
    aesenclast xmm4, xmm8
    aesenclast xmm5, xmm8
    aesenclast xmm6, xmm8
    aesenclast xmm7, xmm8

    movdqu xmm8, XMMWORD PTR [r15]
    movdqu XMMWORD PTR [rsp], xmm8
    pxor xmm0, xmm8
    movdqu XMMWORD PTR [rdi], xmm0
    movdqu xmm8, XMMWORD PTR [r15+16]
    movdqu XMMWORD PTR [rsp+16], xmm8
    pxor xmm1, xmm8
    movdqu XMMWORD PTR [rdi+16], xmm1
    movdqu xmm8, XMMWORD PTR [r15+32]
    movdqu XMMWORD PTR [rsp+32], xmm8
    pxor xmm2, xmm8
    movdqu XMMWORD PTR [rdi+32], xmm2
    movdqu xmm8, XMMWORD PTR [r15+48]
    movdqu XMMWORD PTR [rsp+48], xmm8
    pxor xmm3, xmm8
    movdqu XMMWORD PTR [rdi+48], xmm3
    movdqu xmm8, XMMWORD PTR [r15+64]
    movdqu XMMWORD PTR [rsp+64], xmm8
    pxor xmm4, xmm8
    movdqu XMMWORD PTR [rdi+64], xmm4
    movdqu xmm8, XMMWORD PTR [r15+80]
    movdqu XMMWORD PTR [rsp+80], xmm8
    pxor xmm5, xmm8
    movdqu XMMWORD PTR [rdi+80], xmm5
    movdqu xmm8, XMMWORD PTR [r15+96]
    movdqu XMMWORD PTR [rsp+96], xmm8
    pxor xmm6, xmm8
    movdqu XMMWORD PTR [rdi+96], xmm6
    movdqu xmm8, XMMWORD PTR [r15+112]
    movdqu XMMWORD PTR [rsp+112], xmm8
    pxor xmm7, xmm8
    movdqu XMMWORD PTR [rdi+112], xmm7

    cmp ebx, 1
    jne gcm_eight_auth_ready
    movdqu XMMWORD PTR [rsp], xmm0
    movdqu XMMWORD PTR [rsp+16], xmm1
    movdqu XMMWORD PTR [rsp+32], xmm2
    movdqu XMMWORD PTR [rsp+48], xmm3
    movdqu XMMWORD PTR [rsp+64], xmm4
    movdqu XMMWORD PTR [rsp+80], xmm5
    movdqu XMMWORD PTR [rsp+96], xmm6
    movdqu XMMWORD PTR [rsp+112], xmm7
gcm_eight_auth_ready:
    test r11d, r11d
    jz gcm_eight_first
    /* Combine all eight Karatsuba products before the single reduction. */
    pxor xmm11, xmm9
    pxor xmm11, xmm10
    movdqa xmm6, xmm11
    pslldq xmm6, 8
    pxor xmm6, xmm9
    movdqa xmm7, xmm11
    psrldq xmm7, 8
    pxor xmm7, xmm10
    REDUCE_BSWAP_ACCUM
    pshufb xmm7, XMMWORD PTR [rip+byte_swap_mask]
    movdqu XMMWORD PTR [r14], xmm7
gcm_eight_first:
    mov r11d, 1
    add r15, 128
    add rdi, 128
    sub esi, 128
    cmp esi, 128
    jae gcm_eight_block_loop
    /* Authenticate the last eight blocks before processing any tail. */
    lea rcx, [r12+SHARKSSL_GCM_M0]
    mov rdx, r14
    lea r8, [rsp]
    call .Lsharkssl_gcm_gmult8_pclmul

gcm_four_block_entry:
    test esi, esi
    jz gcm_blocks_done
    cmp esi, 64
    jb gcm_block_loop

gcm_four_block_loop:
    /* Reverse for inc32. Only the low word changes, even at wraparound. */
    movdqu xmm4, XMMWORD PTR [r13]
    pshufb xmm4, XMMWORD PTR [rip+byte_swap_mask]
    mov eax, 1
    movd xmm5, eax
    paddd xmm4, xmm5
    movdqa xmm0, xmm4
    pshufb xmm0, XMMWORD PTR [rip+byte_swap_mask]
    paddd xmm4, xmm5
    movdqa xmm1, xmm4
    pshufb xmm1, XMMWORD PTR [rip+byte_swap_mask]
    paddd xmm4, xmm5
    movdqa xmm2, xmm4
    pshufb xmm2, XMMWORD PTR [rip+byte_swap_mask]
    paddd xmm4, xmm5
    movdqa xmm3, xmm4
    pshufb xmm3, XMMWORD PTR [rip+byte_swap_mask]
    movdqu XMMWORD PTR [r13], xmm3

    movdqa xmm5, XMMWORD PTR [rip+reverse_key_words]
    movdqu xmm4, XMMWORD PTR [r12]
    pshufb xmm4, xmm5
    pxor xmm0, xmm4
    pxor xmm1, xmm4
    pxor xmm2, xmm4
    pxor xmm3, xmm4

    lea r10, [r12+16]
    movzx eax, WORD PTR [r12+SHARKSSL_AES_NR]
    cmp eax, 7
    ja aes_four_round_count_ready
    lea eax, [rax+rax+1]

    aes_four_round_count_ready:
    movdqu xmm4, XMMWORD PTR [r10]
    pshufb xmm4, xmm5
    aesenc xmm0, xmm4
    aesenc xmm1, xmm4
    aesenc xmm2, xmm4
    aesenc xmm3, xmm4
    add r10, 16
    dec eax
    jnz aes_four_round_count_ready

    movdqu xmm4, XMMWORD PTR [r10]
    pshufb xmm4, xmm5
    aesenclast xmm0, xmm4
    aesenclast xmm1, xmm4
    aesenclast xmm2, xmm4
    aesenclast xmm3, xmm4

    movdqu xmm4, XMMWORD PTR [r15]
    movdqu XMMWORD PTR [rsp+32], xmm4
    pxor xmm0, xmm4
    movdqu XMMWORD PTR [rdi], xmm0
    movdqu xmm4, XMMWORD PTR [r15+16]
    movdqu XMMWORD PTR [rsp+48], xmm4
    pxor xmm1, xmm4
    movdqu XMMWORD PTR [rdi+16], xmm1
    movdqu xmm4, XMMWORD PTR [r15+32]
    movdqu XMMWORD PTR [rsp+64], xmm4
    pxor xmm2, xmm4
    movdqu XMMWORD PTR [rdi+32], xmm2
    movdqu xmm4, XMMWORD PTR [r15+48]
    movdqu XMMWORD PTR [rsp+80], xmm4
    pxor xmm3, xmm4
    movdqu XMMWORD PTR [rdi+48], xmm3

    cmp ebx, 1
    jne gcm_four_auth_ready
    movdqu XMMWORD PTR [rsp+32], xmm0
    movdqu XMMWORD PTR [rsp+48], xmm1
    movdqu XMMWORD PTR [rsp+64], xmm2
    movdqu XMMWORD PTR [rsp+80], xmm3

    gcm_four_auth_ready:
    lea rcx, [r12+SHARKSSL_GCM_M0]
    mov rdx, r14
    lea r8, [rsp+32]
    call .Lsharkssl_gcm_gmult4_pclmul

    add r15, 64
    add rdi, 64
    sub esi, 64
    cmp esi, 64
    jae gcm_four_block_loop
    test esi, esi
    jz gcm_blocks_done

    gcm_block_loop:
/*  Increment the low 32 bits of the big-endian GCM counter. */
    mov eax, DWORD PTR [r13+12]
    bswap eax
    inc eax
    bswap eax
    mov DWORD PTR [r13+12], eax

/*  SharkSSL stores each expanded-key word in host byte order. Reverse the */
/*  bytes in every 32-bit word before feeding round keys to AES-NI. */
    movdqu xmm0, XMMWORD PTR [r13]
    movdqa xmm2, XMMWORD PTR [rip+reverse_key_words]
    movdqu xmm1, XMMWORD PTR [r12]
    pshufb xmm1, xmm2
    pxor xmm0, xmm1

    lea r10, [r12+16]
    movzx eax, WORD PTR [r12+SHARKSSL_AES_NR]

/*  With SHARKSSL_AES_CIPHER_LOOP_UNROLL, nr is stored in compressed form. */
    cmp eax, 7
    ja aes_round_count_ready
    lea eax, [rax+rax+1]

    aes_round_count_ready:
    movdqu xmm1, XMMWORD PTR [r10]
    pshufb xmm1, xmm2
    aesenc xmm0, xmm1
    add r10, 16
    dec eax
    jnz aes_round_count_ready

    movdqu xmm1, XMMWORD PTR [r10]
    pshufb xmm1, xmm2
    aesenclast xmm0, xmm1

    movdqu xmm3, XMMWORD PTR [r15]
    pxor xmm0, xmm3
    movdqu XMMWORD PTR [rdi], xmm0

    movdqu xmm1, XMMWORD PTR [r14]
    cmp ebx, 1
    jne gcm_decrypt_auth
    pxor xmm1, xmm0
    jmp gcm_authenticate

    gcm_decrypt_auth:
    pxor xmm1, xmm3

    gcm_authenticate:
    movdqu XMMWORD PTR [r14], xmm1
    lea rcx, [r12+SHARKSSL_GCM_M0]
    mov rdx, r14
    call .Lsharkssl_gcm_gmult32M0

    add r15, 16
    add rdi, 16
    sub esi, 16
    jnz gcm_block_loop

    gcm_blocks_done:
/*  Wipe the block scratch and GHASH accumulators, then the registers. */
    CLEAR_XMM0_5
    movdqu XMMWORD PTR [rsp+0], xmm0
    movdqu XMMWORD PTR [rsp+16], xmm0
    movdqu XMMWORD PTR [rsp+32], xmm0
    movdqu XMMWORD PTR [rsp+48], xmm0
    movdqu XMMWORD PTR [rsp+64], xmm0
    movdqu XMMWORD PTR [rsp+80], xmm0
    movdqu XMMWORD PTR [rsp+96], xmm0
    movdqu XMMWORD PTR [rsp+112], xmm0
    pxor xmm6, xmm6
    pxor xmm7, xmm7
    pxor xmm8, xmm8
    pxor xmm9, xmm9
    pxor xmm10, xmm10
    pxor xmm11, xmm11
    pxor xmm12, xmm12
    pxor xmm13, xmm13
    pxor xmm14, xmm14
    pxor xmm15, xmm15
    add rsp, 128
.cfi_adjust_cfa_offset -128
    pop r15
.cfi_adjust_cfa_offset -8
.cfi_restore r15
    pop r14
.cfi_adjust_cfa_offset -8
.cfi_restore r14
    pop r13
.cfi_adjust_cfa_offset -8
.cfi_restore r13
    pop r12
.cfi_adjust_cfa_offset -8
.cfi_restore r12
    pop rdi
.cfi_adjust_cfa_offset -8
.cfi_restore rdi
    pop rsi
.cfi_adjust_cfa_offset -8
.cfi_restore rsi
    pop rbx
.cfi_adjust_cfa_offset -8
.cfi_restore rbx
    ret
.cfi_endproc
.size .Lsharkssl_gcm_crypt_blocks, .-.Lsharkssl_gcm_crypt_blocks


/* Eight-block AES-NI GCM for AVX2 hosts. VEX AES instructions use 128-bit lanes. */
.section .rodata
.balign 16
.Lgcm_mod: .quad 1,0xc200000000000000
.Lgcm_poly: .quad 0xc200000000000000,0
.Lgcm_inc:
.irp i,1,2,3,4,5,6,7
    .long \i,0,0,0
.endr

.text
/* xor the big-endian counter into the nonce already combined with key 0. */
.macro GCM_CTR8
    vmovdqa xmm13, XMMWORD PTR [rip+byte_swap_mask]
    vmovd xmm0, r11d
    .irp i,1,2,3,4,5,6,7
        vpaddd xmm\i, xmm0, XMMWORD PTR [rip+.Lgcm_inc+16*(\i-1)]
    .endr
    .irp i,0,1,2,3,4,5,6,7
        vpshufb xmm\i, xmm\i, xmm13
        vpxor xmm\i, xmm\i, xmm15
    .endr
    add r11d, 8
.endm

.macro GCM_ROUND8 n
    vmovdqa xmm8, XMMWORD PTR [rax+16*(\n-8)]
    .irp j,0,1,2,3,4,5,6,7
        vaesenc xmm\j, xmm\j, xmm8
    .endr
.endm

/* Fold the three Karatsuba products over eight blocks before reduction.
 * RDI points to the fifth scaled power. The next 64 bytes after H^8 hold
 * the xor of the two halves of each power, two per aligned vector. */
.macro GCM_ACC8 i
    vmovdqu xmm12, XMMWORD PTR [r10+16*\i]
    vpshufb xmm12, xmm12, XMMWORD PTR [rip+byte_swap_mask]
    .if \i == 0
        vpxor xmm12, xmm12, xmm8
    .endif
    vmovdqu xmm13, XMMWORD PTR [rdi+16*(3-\i)]
    .if \i == 0
        vpclmulqdq xmm9, xmm12, xmm13, 0
        vpclmulqdq xmm11, xmm12, xmm13, 0x11
    .else
        vpclmulqdq xmm14, xmm12, xmm13, 0
        vpxor xmm9, xmm9, xmm14
        vpclmulqdq xmm14, xmm12, xmm13, 0x11
        vpxor xmm11, xmm11, xmm14
    .endif
    vpshufd xmm14, xmm12, 0x4e
    vpxor xmm12, xmm12, xmm14
    .if \i == 0
        vpclmulqdq xmm10, xmm12, XMMWORD PTR [rdi+64+16*((7-\i)/2)], 16*((7-\i)&1)
    .else
        vpclmulqdq xmm12, xmm12, XMMWORD PTR [rdi+64+16*((7-\i)/2)], 16*((7-\i)&1)
        vpxor xmm10, xmm10, xmm12
    .endif
.endm

/* Same reduction as the VAES backend for one 128-bit lane. */
.macro GCM_REDUCE8
    vpxor xmm10, xmm10, xmm9
    vpxor xmm10, xmm10, xmm11
    vpclmulqdq xmm12, xmm9, XMMWORD PTR [rip+.Lgcm_poly], 0
    vpshufd xmm13, xmm9, 0x4e
    vpxor xmm10, xmm10, xmm12
    vpxor xmm10, xmm10, xmm13
    vpclmulqdq xmm12, xmm10, XMMWORD PTR [rip+.Lgcm_poly], 0
    vpshufd xmm13, xmm10, 0x4e
    vpxor xmm11, xmm11, xmm12
    vpxor xmm8, xmm11, xmm13
.endm

/* SysV: RDI = context, XMM0 = nonce xor key 0, XMM1 = reversed GHASH,
 * RSI = input, RDX = output, ECX = nonzero length divisible by 128,
 * R8D = encrypt, R9D = decoded round count. Return reversed GHASH in XMM0.
 * All memory addresses and branches depend only on public parameters. */
.globl sharkssl_x86_64_gcm_bulk
.type sharkssl_x86_64_gcm_bulk, @function
sharkssl_x86_64_gcm_bulk:
.cfi_startproc
    vmovdqa xmm15, xmm0
    vmovdqa xmm8, xmm1
    /* Scratch: 14 round keys, eight scaled powers, eight cross terms, padding. */
    sub rsp, 424
.cfi_adjust_cfa_offset 424
    vbroadcasti128 ymm5, XMMWORD PTR [rip+reverse_key_words]
    .irp i,1,3,5,7,9,11,13
        vmovdqu ymm2, YMMWORD PTR [rdi+16*\i]
        vpshufb ymm2, ymm2, ymm5
        vmovdqu YMMWORD PTR [rsp+16*(\i-1)], ymm2
        .if (\i == 9) || (\i == 11)
            cmp r9d, \i+1
            je .Lgcm_keys_ready
        .endif
    .endr
.Lgcm_keys_ready:
    /* Use the same offset for the final key for all three key sizes. */
    vextracti128 XMMWORD PTR [rsp+208], ymm2, 1
    lea rax, [rsp+112]
    /* Scale byte-reversed powers as in GCM VAES without changing M0. */
    vbroadcasti128 ymm6, XMMWORD PTR [rip+.Lgcm_mod]
    .irp i,0,2,4,6
        vmovdqu ymm2, YMMWORD PTR [rdi+SHARKSSL_GCM_M0+16*\i]
        vpshufd ymm3, ymm2, 0xff
        vpsrad ymm3, ymm3, 31
        vpand ymm3, ymm3, ymm6
        vpsrlq ymm4, ymm2, 63
        vpslldq ymm4, ymm4, 8
        vpsllq ymm2, ymm2, 1
        vpxor ymm3, ymm3, ymm4
        vpxor ymm2, ymm2, ymm3
        vpshufd ymm3, ymm2, 0x4e
        vpxor ymm3, ymm2, ymm3
        vmovdqu YMMWORD PTR [rsp+224+16*\i], ymm2
        vpermq ymm3, ymm3, 0xd8
        vmovdqa XMMWORD PTR [rsp+352+8*\i], xmm3
    .endr
    lea rdi, [rsp+288]
    mov r11d, 2
    /* Decrypt hashes this input before any in-place stores. Encrypt reads
     * the previous output, with one initial batch of AES only. */
    mov r10, rsi
    test r8d, r8d
    jz .Lgcm_pipe
    lea r10, [rdx-128]
    GCM_CTR8
    vmovdqa xmm9, xmm8
    .irp i,1,2,3,4,5,6,7,8
        GCM_ROUND8 \i
    .endr
    jmp .Lgcm_round9
.p2align 5
.Lgcm_pipe:
    GCM_CTR8
    .irp i,0,1,2,3,4,5,6,7
        GCM_ACC8 \i
        GCM_ROUND8 (\i+1)
    .endr
    GCM_REDUCE8
    vmovdqa xmm9, xmm8
.Lgcm_round9:
    GCM_ROUND8 9
    cmp r9d, 10
    je .Lgcm_last
    GCM_ROUND8 10
    GCM_ROUND8 11
    cmp r9d, 12
    je .Lgcm_last
    GCM_ROUND8 12
    GCM_ROUND8 13
.Lgcm_last:
    vmovdqa xmm8, XMMWORD PTR [rsp+208]
    .irp i,0,1,2,3,4,5,6,7
        vaesenclast xmm\i, xmm\i, xmm8
    .endr
    vmovdqa xmm8, xmm9
    .irp i,0,1,2,3,4,5,6,7
        vpxor xmm\i, xmm\i, XMMWORD PTR [rsi+16*\i]
        vmovdqu XMMWORD PTR [rdx+16*\i], xmm\i
    .endr
    add rsi, 128
    add rdx, 128
    add r10, 128
    sub ecx, 128
    jnz .Lgcm_pipe
    test r8d, r8d
    jz .Lgcm_result
    /* Authenticate the last encryption output. */
    .irp i,0,1,2,3,4,5,6,7
        GCM_ACC8 \i
    .endr
    GCM_REDUCE8
.Lgcm_result:
    /* Clear the scratch, all other vector registers and upper lanes. */
    vmovdqa xmm0, xmm8
    .irp i,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
        vpxor xmm\i, xmm\i, xmm\i
    .endr
    .irp i,0,1,2,3,4,5,6,7,8,9,10,11,12
        vmovdqu YMMWORD PTR [rsp+32*\i], ymm1
    .endr
    vzeroupper
    add rsp, 424
.cfi_adjust_cfa_offset -424
    ret
.cfi_endproc
.size sharkssl_x86_64_gcm_bulk, .-sharkssl_x86_64_gcm_bulk

.section .note.GNU-stack,"",@progbits
