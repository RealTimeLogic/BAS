;****************************************************************************
;*     ____             _________                __                _
;*    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
;*   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
;*  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ /_/ / / /__/
;* /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
;*                                                       /____/
;*
;*                 SharkSSL Embedded SSL/TLS Stack
;****************************************************************************
;*   PROGRAM MODULE
;*
;*   $Id: SharkSslCrypto_X64.asm 7259 2026-12-24 09:12:25Z gianluca $
;*
;*   COPYRIGHT:  Real Time Logic LLC, 2010 - 2026
;*
;*   This software is copyrighted by and is the sole property of Real
;*   Time Logic LLC.  All rights, title, ownership, or other interests in
;*   the software remain the property of Real Time Logic LLC.  This
;*   software may only be used in accordance with the terms and
;*   conditions stipulated in the corresponding license agreement under
;*   which the software has been supplied.  Any unauthorized use,
;*   duplication, transmission, distribution, or disclosure of this
;*   software is expressly forbidden.
;*
;*   This Copyright notice may not be removed or modified without prior
;*   written consent of Real Time Logic LLC.
;*
;*   Real Time Logic LLC. reserves the right to modify this software
;*   without notice.
;*
;*               http://www.realtimelogic.com
;*               http://www.sharkssl.com
;****************************************************************************

; SharkSSL AES-GCM acceleration for Microsoft x64 MASM.
;
; Full GCM blocks use AES-NI for CTR encryption and PCLMULQDQ for GHASH.

OPTION CASEMAP:NONE

IFNDEF SHARKSSL_GCM_M0
SHARKSSL_GCM_M0 EQU 244
ENDIF

SHARKSSL_AES_NR EQU SHARKSSL_GCM_M0 - 4

.const
ALIGN 16
reverse_key_words BYTE 3,2,1,0, 7,6,5,4, 11,10,9,8, 15,14,13,12
byte_swap_mask BYTE 15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0
gcm_bulk_mod QWORD 1, 0C200000000000000h
gcm_bulk_poly QWORD 0C200000000000000h, 0
gcm_bulk_inc LABEL DWORD
IRP i, <1,2,3,4,5,6,7>
    DWORD i, 0, 0, 0
ENDM

.code

IF SHARKSSL_GCM_M0 EQ 244
PUBLIC sharkssl_x86_64_gcm_layout_244
sharkssl_x86_64_gcm_layout_244 PROC
    ret
sharkssl_x86_64_gcm_layout_244 ENDP
ELSEIF SHARKSSL_GCM_M0 EQ 212
PUBLIC sharkssl_x86_64_gcm_layout_212
sharkssl_x86_64_gcm_layout_212 PROC
    ret
sharkssl_x86_64_gcm_layout_212 ENDP
ELSEIF SHARKSSL_GCM_M0 EQ 180
PUBLIC sharkssl_x86_64_gcm_layout_180
sharkssl_x86_64_gcm_layout_180 PROC
    ret
sharkssl_x86_64_gcm_layout_180 ENDP
ELSE
.ERR <Invalid SHARKSSL_GCM_M0 value>
ENDIF

; Clear the volatile registers that held round keys, H powers and GHASH products.
CLEAR_XMM0_5 MACRO
    pxor xmm0, xmm0
    pxor xmm1, xmm1
    pxor xmm2, xmm2
    pxor xmm3, xmm3
    pxor xmm4, xmm4
    pxor xmm5, xmm5
ENDM

; Multiply two byte-swapped GHASH field elements. rcx=a, rdx=b, r8=result.
sharkssl_gcm_mul_reflected PROC
    movdqu xmm0, XMMWORD PTR [rcx]
    movdqu xmm1, XMMWORD PTR [rdx]
    movdqa xmm4, xmm0
    movdqa xmm5, xmm1
    movdqa xmm2, xmm0
    pclmulqdq xmm2, xmm1, 00h
    movdqa xmm3, xmm0
    pclmulqdq xmm3, xmm1, 11h
    pclmulqdq xmm4, xmm1, 01h
    pclmulqdq xmm0, xmm5, 10h
    pxor xmm4, xmm0
    movdqa xmm5, xmm4
    pslldq xmm4, 8
    psrldq xmm5, 8
    pxor xmm2, xmm4
    pxor xmm3, xmm5

    ; Shift the 256-bit product left once to reconcile PCLMUL bit order with
    ; the byte-swapped GHASH representation.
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

    ; Reduce modulo x^128+x^7+x^2+x+1.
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
sharkssl_gcm_mul_reflected ENDP

; Replace the nibble table with byte-swapped H powers. This is called
; once by SharkSslAesGcmCtx_constructor after the generic table is created.
PUBLIC sharkssl_gcm_prepare32M0
sharkssl_gcm_prepare32M0 PROC FRAME
    push rbx
    .pushreg rbx
    sub rsp, 32
    .allocstack 32
    .endprolog

    mov rbx, rcx
    movdqu xmm0, XMMWORD PTR [rbx+128]
    movdqa xmm1, XMMWORD PTR [reverse_key_words]
    pshufb xmm0, xmm1
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    movdqu XMMWORD PTR [rbx], xmm0

    mov rcx, rbx
    mov rdx, rbx
    lea r8, [rbx+16]
    call sharkssl_gcm_mul_reflected
    lea rcx, [rbx+16]
    mov rdx, rbx
    lea r8, [rbx+32]
    call sharkssl_gcm_mul_reflected
    lea rcx, [rbx+16]
    mov rdx, rcx
    lea r8, [rbx+48]
    call sharkssl_gcm_mul_reflected
    lea rcx, [rbx+48]
    mov rdx, rbx
    lea r8, [rbx+64]
    call sharkssl_gcm_mul_reflected
    lea rcx, [rbx+64]
    mov rdx, rbx
    lea r8, [rbx+80]
    call sharkssl_gcm_mul_reflected
    lea rcx, [rbx+80]
    mov rdx, rbx
    lea r8, [rbx+96]
    call sharkssl_gcm_mul_reflected
    lea rcx, [rbx+96]
    mov rdx, rbx
    lea r8, [rbx+112]
    call sharkssl_gcm_mul_reflected

    CLEAR_XMM0_5
    add rsp, 32
    pop rbx
    ret
sharkssl_gcm_prepare32M0 ENDP

CLMUL_ACCUM8 MACRO powerOffset
    movdqu xmm1, XMMWORD PTR [rcx+powerOffset]
    movdqa xmm2, xmm0
    pclmulqdq xmm2, xmm1, 00h
    movdqa xmm3, xmm0
    pclmulqdq xmm3, xmm1, 11h
    movdqa xmm4, xmm0
    pshufd xmm5, xmm0, 4eh
    pxor xmm4, xmm5
    movdqa xmm5, xmm1
    pshufd xmm0, xmm1, 4eh
    pxor xmm5, xmm0
    pclmulqdq xmm4, xmm5, 00h
    pxor xmm4, xmm2
    pxor xmm4, xmm3
    movdqa xmm5, xmm4
    pslldq xmm4, 8
    psrldq xmm5, 8
    pxor xmm2, xmm4
    pxor xmm3, xmm5
    pxor xmm6, xmm2
    pxor xmm7, xmm3
ENDM

; Reduce the accumulated 256-bit product in xmm6:xmm7, where xmm6 is the
; low half. The reduced byte-swapped field element is returned in xmm7.
REDUCE_BSWAP_ACCUM MACRO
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
ENDM

; Fold four ciphertext blocks into tag. rcx=H powers, rdx=tag, r8=blocks.
sharkssl_gcm_gmult4_pclmul PROC
    pxor xmm6, xmm6
    pxor xmm7, xmm7

    movdqu xmm0, XMMWORD PTR [r8]
    movdqu xmm1, XMMWORD PTR [rdx]
    pxor xmm0, xmm1
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 48

    movdqu xmm0, XMMWORD PTR [r8+16]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 32

    movdqu xmm0, XMMWORD PTR [r8+32]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 16

    movdqu xmm0, XMMWORD PTR [r8+48]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 0

    REDUCE_BSWAP_ACCUM
    pshufb xmm7, XMMWORD PTR [byte_swap_mask]
    movdqu XMMWORD PTR [rdx], xmm7
    ret
sharkssl_gcm_gmult4_pclmul ENDP

; Fold eight ciphertext blocks into tag. rcx=H powers, rdx=tag, r8=blocks.
sharkssl_gcm_gmult8_pclmul PROC
    pxor xmm6, xmm6
    pxor xmm7, xmm7

    movdqu xmm0, XMMWORD PTR [r8]
    movdqu xmm1, XMMWORD PTR [rdx]
    pxor xmm0, xmm1
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 112

    movdqu xmm0, XMMWORD PTR [r8+16]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 96
    movdqu xmm0, XMMWORD PTR [r8+32]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 80
    movdqu xmm0, XMMWORD PTR [r8+48]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 64
    movdqu xmm0, XMMWORD PTR [r8+64]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 48
    movdqu xmm0, XMMWORD PTR [r8+80]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 32
    movdqu xmm0, XMMWORD PTR [r8+96]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 16
    movdqu xmm0, XMMWORD PTR [r8+112]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    CLMUL_ACCUM8 0

    REDUCE_BSWAP_ACCUM
    pshufb xmm7, XMMWORD PTR [byte_swap_mask]
    movdqu XMMWORD PTR [rdx], xmm7
    ret
sharkssl_gcm_gmult8_pclmul ENDP

; Multiply x by the byte-swapped H stored in M0[0]. The public entry clears the
; registers; the block loop calls the core directly.
PUBLIC sharkssl_gcm_gmult32M0
sharkssl_gcm_gmult32M0 PROC FRAME
    sub rsp, 40
    .allocstack 40
    .endprolog
    call gcm_gmult32M0_core
    CLEAR_XMM0_5
    add rsp, 40
    ret
sharkssl_gcm_gmult32M0 ENDP

gcm_gmult32M0_core PROC
    movdqu xmm0, XMMWORD PTR [rdx]
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    movdqu xmm1, XMMWORD PTR [rcx]

    ; 128x128 carry-less multiplication. xmm2:xmm3 becomes the 256-bit
    ; product, with xmm2 holding its low half.
    movdqa xmm4, xmm0
    movdqa xmm5, xmm1
    movdqa xmm2, xmm0
    pclmulqdq xmm2, xmm1, 00h
    movdqa xmm3, xmm0
    pclmulqdq xmm3, xmm1, 11h
    pclmulqdq xmm4, xmm1, 01h
    pclmulqdq xmm0, xmm5, 10h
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
    pshufb xmm3, XMMWORD PTR [byte_swap_mask]
    movdqu XMMWORD PTR [rdx], xmm3
    ret
gcm_gmult32M0_core ENDP

; void sharkssl_gcm_crypt_blocks(SharkSslAesGcmCtx *ctx, U8 counter[16],
;                                U8 tag[16], const U8 *input, U8 *output,
;                                U32 len, SharkSslAesCtx_Type type);
;
; Windows x64 arguments:
;   rcx=ctx, rdx=counter, r8=tag, r9=input
;   [rsp+40]=output, [rsp+48]=len, [rsp+56]=type
;
; len must be a non-zero multiple of 16, as guaranteed by SharkSslCrypto.c.
PUBLIC sharkssl_gcm_crypt_blocks
sharkssl_gcm_crypt_blocks PROC FRAME
    push rbx
    .pushreg rbx
    push rsi
    .pushreg rsi
    push rdi
    .pushreg rdi
    push r12
    .pushreg r12
    push r13
    .pushreg r13
    push r14
    .pushreg r14
    push r15
    .pushreg r15
    sub rsp, 320
    .allocstack 320
    movdqu XMMWORD PTR [rsp+0], xmm6
    .savexmm128 xmm6, 0
    movdqu XMMWORD PTR [rsp+16], xmm7
    .savexmm128 xmm7, 16
    movdqu XMMWORD PTR [rsp+32], xmm8
    .savexmm128 xmm8, 32
    movdqu XMMWORD PTR [rsp+176], xmm9
    .savexmm128 xmm9, 176
    movdqu XMMWORD PTR [rsp+192], xmm10
    .savexmm128 xmm10, 192
    movdqu XMMWORD PTR [rsp+208], xmm11
    .savexmm128 xmm11, 208
    movdqu XMMWORD PTR [rsp+224], xmm12
    .savexmm128 xmm12, 224
    movdqu XMMWORD PTR [rsp+240], xmm13
    .savexmm128 xmm13, 240
    movdqu XMMWORD PTR [rsp+256], xmm14
    .savexmm128 xmm14, 256
    movdqu XMMWORD PTR [rsp+272], xmm15
    .savexmm128 xmm15, 272
    .endprolog

    mov r12, rcx
    mov r13, rdx
    mov r14, r8
    mov r15, r9
    mov rdi, QWORD PTR [rsp+416]
    mov esi, DWORD PTR [rsp+424]
    mov ebx, DWORD PTR [rsp+432]

    cmp esi, 128
    jb gcm_four_block_entry

    xor r11d, r11d
gcm_eight_block_loop:
    ; Reverse for inc32. Only the low word changes, even at wraparound.
    movdqu xmm8, XMMWORD PTR [r13]
    pshufb xmm8, XMMWORD PTR [byte_swap_mask]
    mov eax, 1
    movd xmm9, eax
    paddd xmm8, xmm9
    movdqa xmm0, xmm8
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm1, xmm8
    pshufb xmm1, XMMWORD PTR [byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm2, xmm8
    pshufb xmm2, XMMWORD PTR [byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm3, xmm8
    pshufb xmm3, XMMWORD PTR [byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm4, xmm8
    pshufb xmm4, XMMWORD PTR [byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm5, xmm8
    pshufb xmm5, XMMWORD PTR [byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm6, xmm8
    pshufb xmm6, XMMWORD PTR [byte_swap_mask]
    paddd xmm8, xmm9
    movdqa xmm7, xmm8
    pshufb xmm7, XMMWORD PTR [byte_swap_mask]
    movdqu XMMWORD PTR [r13], xmm7

    movdqu xmm8, XMMWORD PTR [r12]
    pshufb xmm8, XMMWORD PTR [reverse_key_words]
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
    ; Overlap the first eight AES rounds with GHASH of the preceding ciphertext.
    test r11d, r11d
    jz aes_eight_rounds
    lea r8, [rsp+48]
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
    pshufb xmm12, XMMWORD PTR [byte_swap_mask]
    movdqu xmm13, XMMWORD PTR [rdx]
    pshufd xmm14, xmm12, 04Eh
    pshufd xmm15, xmm13, 04Eh
    pxor xmm14, xmm12
    pxor xmm15, xmm13
    pclmulqdq xmm14, xmm15, 0
    movdqa xmm15, xmm12
    pclmulqdq xmm12, xmm13, 0
    pclmulqdq xmm15, xmm13, 011h
    movdqu xmm8, XMMWORD PTR [r10]
    pshufb xmm8, XMMWORD PTR [reverse_key_words]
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
    pshufb xmm8, XMMWORD PTR [reverse_key_words]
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
    pshufb xmm8, XMMWORD PTR [reverse_key_words]
    aesenclast xmm0, xmm8
    aesenclast xmm1, xmm8
    aesenclast xmm2, xmm8
    aesenclast xmm3, xmm8
    aesenclast xmm4, xmm8
    aesenclast xmm5, xmm8
    aesenclast xmm6, xmm8
    aesenclast xmm7, xmm8

    movdqu xmm8, XMMWORD PTR [r15]
    movdqu XMMWORD PTR [rsp+48], xmm8
    pxor xmm0, xmm8
    movdqu XMMWORD PTR [rdi], xmm0
    movdqu xmm8, XMMWORD PTR [r15+16]
    movdqu XMMWORD PTR [rsp+64], xmm8
    pxor xmm1, xmm8
    movdqu XMMWORD PTR [rdi+16], xmm1
    movdqu xmm8, XMMWORD PTR [r15+32]
    movdqu XMMWORD PTR [rsp+80], xmm8
    pxor xmm2, xmm8
    movdqu XMMWORD PTR [rdi+32], xmm2
    movdqu xmm8, XMMWORD PTR [r15+48]
    movdqu XMMWORD PTR [rsp+96], xmm8
    pxor xmm3, xmm8
    movdqu XMMWORD PTR [rdi+48], xmm3
    movdqu xmm8, XMMWORD PTR [r15+64]
    movdqu XMMWORD PTR [rsp+112], xmm8
    pxor xmm4, xmm8
    movdqu XMMWORD PTR [rdi+64], xmm4
    movdqu xmm8, XMMWORD PTR [r15+80]
    movdqu XMMWORD PTR [rsp+128], xmm8
    pxor xmm5, xmm8
    movdqu XMMWORD PTR [rdi+80], xmm5
    movdqu xmm8, XMMWORD PTR [r15+96]
    movdqu XMMWORD PTR [rsp+144], xmm8
    pxor xmm6, xmm8
    movdqu XMMWORD PTR [rdi+96], xmm6
    movdqu xmm8, XMMWORD PTR [r15+112]
    movdqu XMMWORD PTR [rsp+160], xmm8
    pxor xmm7, xmm8
    movdqu XMMWORD PTR [rdi+112], xmm7

    cmp ebx, 1
    jne gcm_eight_auth_ready
    movdqu XMMWORD PTR [rsp+48], xmm0
    movdqu XMMWORD PTR [rsp+64], xmm1
    movdqu XMMWORD PTR [rsp+80], xmm2
    movdqu XMMWORD PTR [rsp+96], xmm3
    movdqu XMMWORD PTR [rsp+112], xmm4
    movdqu XMMWORD PTR [rsp+128], xmm5
    movdqu XMMWORD PTR [rsp+144], xmm6
    movdqu XMMWORD PTR [rsp+160], xmm7

gcm_eight_auth_ready:
    test r11d, r11d
    jz gcm_eight_first
    ; Combine all eight Karatsuba products before the single reduction.
    pxor xmm11, xmm9
    pxor xmm11, xmm10
    movdqa xmm6, xmm11
    pslldq xmm6, 8
    pxor xmm6, xmm9
    movdqa xmm7, xmm11
    psrldq xmm7, 8
    pxor xmm7, xmm10
    REDUCE_BSWAP_ACCUM
    pshufb xmm7, XMMWORD PTR [byte_swap_mask]
    movdqu XMMWORD PTR [r14], xmm7
gcm_eight_first:
    mov r11d, 1
    add r15, 128
    add rdi, 128
    sub esi, 128
    cmp esi, 128
    jae gcm_eight_block_loop
    ; Authenticate the last eight blocks before processing any tail.
    lea rcx, [r12+SHARKSSL_GCM_M0]
    mov rdx, r14
    lea r8, [rsp+48]
    call sharkssl_gcm_gmult8_pclmul

gcm_four_block_entry:
    test esi, esi
    jz gcm_blocks_done
    cmp esi, 64
    jb gcm_block_loop

gcm_four_block_loop:
    ; Reverse for inc32. Only the low word changes, even at wraparound.
    movdqu xmm4, XMMWORD PTR [r13]
    pshufb xmm4, XMMWORD PTR [byte_swap_mask]
    mov eax, 1
    movd xmm5, eax
    paddd xmm4, xmm5
    movdqa xmm0, xmm4
    pshufb xmm0, XMMWORD PTR [byte_swap_mask]
    paddd xmm4, xmm5
    movdqa xmm1, xmm4
    pshufb xmm1, XMMWORD PTR [byte_swap_mask]
    paddd xmm4, xmm5
    movdqa xmm2, xmm4
    pshufb xmm2, XMMWORD PTR [byte_swap_mask]
    paddd xmm4, xmm5
    movdqa xmm3, xmm4
    pshufb xmm3, XMMWORD PTR [byte_swap_mask]
    movdqu XMMWORD PTR [r13], xmm3

    movdqa xmm5, XMMWORD PTR [reverse_key_words]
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
    movdqu XMMWORD PTR [rsp+48], xmm4
    pxor xmm0, xmm4
    movdqu XMMWORD PTR [rdi], xmm0
    movdqu xmm4, XMMWORD PTR [r15+16]
    movdqu XMMWORD PTR [rsp+64], xmm4
    pxor xmm1, xmm4
    movdqu XMMWORD PTR [rdi+16], xmm1
    movdqu xmm4, XMMWORD PTR [r15+32]
    movdqu XMMWORD PTR [rsp+80], xmm4
    pxor xmm2, xmm4
    movdqu XMMWORD PTR [rdi+32], xmm2
    movdqu xmm4, XMMWORD PTR [r15+48]
    movdqu XMMWORD PTR [rsp+96], xmm4
    pxor xmm3, xmm4
    movdqu XMMWORD PTR [rdi+48], xmm3

    cmp ebx, 1
    jne gcm_four_auth_ready
    movdqu XMMWORD PTR [rsp+48], xmm0
    movdqu XMMWORD PTR [rsp+64], xmm1
    movdqu XMMWORD PTR [rsp+80], xmm2
    movdqu XMMWORD PTR [rsp+96], xmm3

gcm_four_auth_ready:
    lea rcx, [r12+SHARKSSL_GCM_M0]
    mov rdx, r14
    lea r8, [rsp+48]
    call sharkssl_gcm_gmult4_pclmul

    add r15, 64
    add rdi, 64
    sub esi, 64
    cmp esi, 64
    jae gcm_four_block_loop
    test esi, esi
    jz gcm_blocks_done

gcm_block_loop:
    ; Increment the low 32 bits of the big-endian GCM counter.
    mov eax, DWORD PTR [r13+12]
    bswap eax
    inc eax
    bswap eax
    mov DWORD PTR [r13+12], eax

    ; SharkSSL stores each expanded-key word in host byte order. Reverse the
    ; bytes in every 32-bit word before feeding round keys to AES-NI.
    movdqu xmm0, XMMWORD PTR [r13]
    movdqa xmm2, XMMWORD PTR [reverse_key_words]
    movdqu xmm1, XMMWORD PTR [r12]
    pshufb xmm1, xmm2
    pxor xmm0, xmm1

    lea r10, [r12+16]
    movzx eax, WORD PTR [r12+SHARKSSL_AES_NR]

    ; With SHARKSSL_AES_CIPHER_LOOP_UNROLL, nr is stored in compressed form.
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
    call gcm_gmult32M0_core

    add r15, 16
    add rdi, 16
    sub esi, 16
    jnz gcm_block_loop

gcm_blocks_done:
    ; Wipe the block scratch and GHASH accumulators, then the registers.
    movdqu xmm6, XMMWORD PTR [rsp]
    movdqu xmm7, XMMWORD PTR [rsp+16]
    movdqu xmm8, XMMWORD PTR [rsp+32]
    movdqu xmm9, XMMWORD PTR [rsp+176]
    movdqu xmm10, XMMWORD PTR [rsp+192]
    movdqu xmm11, XMMWORD PTR [rsp+208]
    movdqu xmm12, XMMWORD PTR [rsp+224]
    movdqu xmm13, XMMWORD PTR [rsp+240]
    movdqu xmm14, XMMWORD PTR [rsp+256]
    movdqu xmm15, XMMWORD PTR [rsp+272]
    CLEAR_XMM0_5
    movdqu XMMWORD PTR [rsp+0], xmm0
    movdqu XMMWORD PTR [rsp+16], xmm0
    movdqu XMMWORD PTR [rsp+32], xmm0
    movdqu XMMWORD PTR [rsp+48], xmm0
    movdqu XMMWORD PTR [rsp+64], xmm0
    movdqu XMMWORD PTR [rsp+80], xmm0
    movdqu XMMWORD PTR [rsp+96], xmm0
    movdqu XMMWORD PTR [rsp+112], xmm0
    movdqu XMMWORD PTR [rsp+128], xmm0
    movdqu XMMWORD PTR [rsp+144], xmm0
    movdqu XMMWORD PTR [rsp+160], xmm0
    movdqu XMMWORD PTR [rsp+176], xmm0
    movdqu XMMWORD PTR [rsp+192], xmm0
    add rsp, 320
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    ret
sharkssl_gcm_crypt_blocks ENDP

; Process one or more complete 128-byte groups with the VEX.128 AES-NI path.
; Keep the key schedule in its native format and the running hash in xmm8.
; During encryption, authenticate the preceding output group. During
; decryption, authenticate the input before it is overwritten in place.

GCM_CTR8 MACRO
    vmovdqa xmm13, XMMWORD PTR [byte_swap_mask]
    vmovd xmm0, r11d
    IRP i, <1,2,3,4,5,6,7>
        vpaddd xmm&i, xmm0, XMMWORD PTR [gcm_bulk_inc+16*(i-1)]
    ENDM
    IRP i, <0,1,2,3,4,5,6,7>
        vpshufb xmm&i, xmm&i, xmm13
        vpxor xmm&i, xmm&i, xmm15
    ENDM
    add r11d, 8
ENDM

GCM_ROUND8 MACRO roundNo
    vmovdqa xmm8, XMMWORD PTR [rax+16*(roundNo-8)]
    IRP j, <0,1,2,3,4,5,6,7>
        vaesenc xmm&j, xmm&j, xmm8
    ENDM
ENDM

GCM_ACC8 MACRO blockNo
    vmovdqu xmm12, XMMWORD PTR [r10+16*blockNo]
    vpshufb xmm12, xmm12, XMMWORD PTR [byte_swap_mask]
    IF blockNo EQ 0
        vpxor xmm12, xmm12, xmm8
    ENDIF
    vmovdqu xmm13, XMMWORD PTR [rdi+16*(3-blockNo)]
    IF blockNo EQ 0
        vpclmulqdq xmm9, xmm12, xmm13, 00h
        vpclmulqdq xmm11, xmm12, xmm13, 11h
    ELSE
        vpclmulqdq xmm14, xmm12, xmm13, 00h
        vpxor xmm9, xmm9, xmm14
        vpclmulqdq xmm14, xmm12, xmm13, 11h
        vpxor xmm11, xmm11, xmm14
    ENDIF
    vpshufd xmm14, xmm12, 4Eh
    vpxor xmm12, xmm12, xmm14
    IF blockNo EQ 0
        vpclmulqdq xmm10, xmm12, XMMWORD PTR [rdi+64+16*((7-blockNo)/2)], 16*((7-blockNo) AND 1)
    ELSE
        vpclmulqdq xmm12, xmm12, XMMWORD PTR [rdi+64+16*((7-blockNo)/2)], 16*((7-blockNo) AND 1)
        vpxor xmm10, xmm10, xmm12
    ENDIF
ENDM

GCM_REDUCE8 MACRO
    vpxor xmm10, xmm10, xmm9
    vpxor xmm10, xmm10, xmm11
    vpclmulqdq xmm12, xmm9, XMMWORD PTR [gcm_bulk_poly], 00h
    vpshufd xmm13, xmm9, 4Eh
    vpxor xmm10, xmm10, xmm12
    vpxor xmm10, xmm10, xmm13
    vpclmulqdq xmm12, xmm10, XMMWORD PTR [gcm_bulk_poly], 00h
    vpshufd xmm13, xmm10, 4Eh
    vpxor xmm11, xmm11, xmm12
    vpxor xmm8, xmm11, xmm13
ENDM

; Windows x64 passes __m128i by reference. Return the updated hash in xmm0.
; Entry: rcx=ctx, rdx=&base, r8=&hash, r9=input, [rsp+40]=output,
; [rsp+48]=len, [rsp+56]=encrypt, [rsp+64]=nr.
; Frame: 416 bytes of scratch, 160 bytes for xmm6..15, 8 bytes of padding.
PUBLIC sharkssl_x86_64_gcm_bulk
sharkssl_x86_64_gcm_bulk PROC FRAME
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    sub rsp, 584
    .allocstack 584
    IRP i, <6,7,8,9,10,11,12,13,14,15>
        vmovdqa XMMWORD PTR [rsp+416+16*(i-6)], xmm&i
        .savexmm128 xmm&i, 416+16*(i-6)
    ENDM
    .endprolog

    vmovdqu xmm15, XMMWORD PTR [rdx]
    vmovdqu xmm8, XMMWORD PTR [r8]
    mov rdi, rcx
    mov rsi, r9
    mov rdx, QWORD PTR [rsp+640]
    mov ecx, DWORD PTR [rsp+648]
    mov r8d, DWORD PTR [rsp+656]
    mov r9d, DWORD PTR [rsp+664]

    ; Cache the shuffled round keys. Duplicate the last key at offset 208
    ; for AES-128 and AES-192 so the final round uses a fixed address.
    vbroadcasti128 ymm5, XMMWORD PTR [reverse_key_words]
    IRP i, <1,3,5,7,9,11,13>
        vmovdqu ymm2, YMMWORD PTR [rdi+16*i]
        vpshufb ymm2, ymm2, ymm5
        vmovdqu YMMWORD PTR [rsp+16*(i-1)], ymm2
        IF (i EQ 9) OR (i EQ 11)
            cmp r9d, i+1
            je gcm_bulk_keys_ready
        ENDIF
    ENDM
gcm_bulk_keys_ready:
    vextracti128 XMMWORD PTR [rsp+208], ymm2, 1
    lea rax, [rsp+112]

    ; Convert H powers in pairs and cache the two 64-bit cross terms together.
    vbroadcasti128 ymm6, XMMWORD PTR [gcm_bulk_mod]
    IRP i, <0,2,4,6>
        vmovdqu ymm2, YMMWORD PTR [rdi+SHARKSSL_GCM_M0+16*i]
        vpshufd ymm3, ymm2, 0FFh
        vpsrad ymm3, ymm3, 31
        vpand ymm3, ymm3, ymm6
        vpsrlq ymm4, ymm2, 63
        vpslldq ymm4, ymm4, 8
        vpsllq ymm2, ymm2, 1
        vpxor ymm3, ymm3, ymm4
        vpxor ymm2, ymm2, ymm3
        vpshufd ymm3, ymm2, 4Eh
        vpxor ymm3, ymm2, ymm3
        vmovdqu YMMWORD PTR [rsp+224+16*i], ymm2
        vpermq ymm3, ymm3, 0D8h
        vmovdqa XMMWORD PTR [rsp+352+8*i], xmm3
    ENDM
    lea rdi, [rsp+288]
    mov r11d, 2
    mov r10, rsi
    test r8d, r8d
    jz gcm_bulk_pipe

    lea r10, [rdx-128]
    GCM_CTR8
    vmovdqa xmm9, xmm8
    IRP i, <1,2,3,4,5,6,7,8>
        GCM_ROUND8 i
    ENDM
    jmp gcm_bulk_round9

ALIGN 16
gcm_bulk_pipe:
    GCM_CTR8
    IRP i, <0,1,2,3,4,5,6,7>
        GCM_ACC8 i
        GCM_ROUND8 (i+1)
    ENDM
    GCM_REDUCE8
    vmovdqa xmm9, xmm8
gcm_bulk_round9:
    GCM_ROUND8 9
    cmp r9d, 10
    je gcm_bulk_last
    GCM_ROUND8 10
    GCM_ROUND8 11
    cmp r9d, 12
    je gcm_bulk_last
    GCM_ROUND8 12
    GCM_ROUND8 13
gcm_bulk_last:
    vmovdqa xmm8, XMMWORD PTR [rsp+208]
    IRP i, <0,1,2,3,4,5,6,7>
        vaesenclast xmm&i, xmm&i, xmm8
    ENDM
    vmovdqa xmm8, xmm9
    IRP i, <0,1,2,3,4,5,6,7>
        vpxor xmm&i, xmm&i, XMMWORD PTR [rsi+16*i]
        vmovdqu XMMWORD PTR [rdx+16*i], xmm&i
    ENDM
    add rsi, 128
    add rdx, 128
    add r10, 128
    sub ecx, 128
    jnz gcm_bulk_pipe
    test r8d, r8d
    jz gcm_bulk_result
    IRP i, <0,1,2,3,4,5,6,7>
        GCM_ACC8 i
    ENDM
    GCM_REDUCE8
gcm_bulk_result:
    ; Preserve xmm0, clear volatile temporaries and wipe the whole scratch area.
    vmovdqa xmm0, xmm8
    IRP i, <1,2,3,4,5>
        vpxor xmm&i, xmm&i, xmm&i
    ENDM
    IRP i, <0,1,2,3,4,5,6,7,8,9,10,11,12>
        vmovdqu YMMWORD PTR [rsp+32*i], ymm1
    ENDM
    IRP i, <6,7,8,9,10,11,12,13,14,15>
        vmovdqa xmm&i, XMMWORD PTR [rsp+416+16*(i-6)]
    ENDM
    vzeroupper
    add rsp, 584
    pop rsi
    pop rdi
    ret
sharkssl_x86_64_gcm_bulk ENDP

END
