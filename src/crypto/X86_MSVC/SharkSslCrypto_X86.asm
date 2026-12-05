;****************************************************************************
;*     ____             _________                __                _
;*    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
;*   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
;*  / _, _/  __/ /_/ / / / / / / / / / / / /  __/ /___/ /_/ /_/ / / /__/
;* /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
;*                                                       /____/
;*
;*                 SharkSSL Embedded SSL/TLS Stack
;****************************************************************************
;*   PROGRAM MODULE
;*
;*   $Id: SharkSslCrypto_X86.asm 6818 2026-11-08 21:18:02Z gianluca $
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

; SharkSSL AES-GCM acceleration for Microsoft 32-bit x86 MASM.

.686P
.XMM
.model flat, C
OPTION CASEMAP:NONE

IFNDEF SHARKSSL_GCM_M0
SHARKSSL_GCM_M0 EQU 244
ENDIF

SHARKSSL_AES_NR EQU SHARKSSL_GCM_M0 - 4
GCM_FRAME_BYTES EQU 100
GCM_REMAINING EQU 96

.const
ALIGN 16
reverse_key_words BYTE 3,2,1,0, 7,6,5,4, 11,10,9,8, 15,14,13,12
ghash_reverse_bytes BYTE 15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0
ghash_reciprocal QWORD 1, 0c200000000000000h
counter_one DWORD 1,0,0,0

.code

IF SHARKSSL_GCM_M0 EQ 244
PUBLIC sharkssl_x86_gcm_layout_244
sharkssl_x86_gcm_layout_244 PROC C
    ret
sharkssl_x86_gcm_layout_244 ENDP
ELSEIF SHARKSSL_GCM_M0 EQ 212
PUBLIC sharkssl_x86_gcm_layout_212
sharkssl_x86_gcm_layout_212 PROC C
    ret
sharkssl_x86_gcm_layout_212 ENDP
ELSEIF SHARKSSL_GCM_M0 EQ 180
PUBLIC sharkssl_x86_gcm_layout_180
sharkssl_x86_gcm_layout_180 PROC C
    ret
sharkssl_x86_gcm_layout_180 ENDP
ELSE
.ERR <Invalid SHARKSSL_GCM_M0 value>
ENDIF

 ; M0 holds x-scaled powers in the reciprocal field. Byte reversal replaces
; per-byte bit reflection. Three aggregate Karatsuba limbs are reduced once
; per four blocks; the context layout and public tag ordering are unchanged.
MONT_PRODUCT MACRO
    movdqa xmm6, xmm0
    pclmulqdq xmm6, xmm1, 00h
    movdqa xmm7, xmm0
    pclmulqdq xmm7, xmm1, 11h
    pshufd xmm4, xmm0, 4eh
    pxor xmm0, xmm4
    pshufd xmm4, xmm1, 4eh
    pxor xmm1, xmm4
    pclmulqdq xmm0, xmm1, 00h
    movdqa xmm5, xmm0
ENDM

MONT_REDUCE MACRO
    pxor xmm5, xmm6
    pxor xmm5, xmm7
    movdqa xmm4, XMMWORD PTR [ghash_reciprocal]
    movdqa xmm0, xmm4
    pclmulqdq xmm0, xmm6, 01h
    pshufd xmm1, xmm6, 4eh
    pxor xmm5, xmm0
    pxor xmm5, xmm1
    movdqa xmm0, xmm4
    pclmulqdq xmm0, xmm5, 01h
    pshufd xmm1, xmm5, 4eh
    pxor xmm7, xmm0
    pxor xmm7, xmm1
    movdqa xmm0, xmm7
ENDM

; Clear the registers that held round keys, H powers and GHASH products. All
; XMM registers are volatile in the 32-bit ABI.
CLEAR_XMM0_7 MACRO
    pxor xmm0, xmm0
    pxor xmm1, xmm1
    pxor xmm2, xmm2
    pxor xmm3, xmm3
    pxor xmm4, xmm4
    pxor xmm5, xmm5
    pxor xmm6, xmm6
    pxor xmm7, xmm7
ENDM

; Internal register ABI: eax=a, edx=b, ecx=result. Scaled powers in/out.
sharkssl_gcm_mul_scaled PROC
    movdqu xmm0, XMMWORD PTR [eax]
    movdqu xmm1, XMMWORD PTR [edx]
    MONT_PRODUCT
    MONT_REDUCE
    movdqu XMMWORD PTR [ecx], xmm0
    ret
sharkssl_gcm_mul_scaled ENDP

PUBLIC sharkssl_gcm_prepare32M0
sharkssl_gcm_prepare32M0 PROC C
    push ebx
    mov ebx, DWORD PTR [esp+8]
    movdqu xmm0, XMMWORD PTR [ebx+128]
    pshufb xmm0, XMMWORD PTR [reverse_key_words]
    pshufb xmm0, XMMWORD PTR [ghash_reverse_bytes]
    ; Scale the reversed H by x modulo x^128+x^127+x^126+x^121+1.
    pshufd xmm2, xmm0, 0ffh
    psrad xmm2, 31
    pand xmm2, XMMWORD PTR [ghash_reciprocal]
    movdqa xmm1, xmm0
    psrlq xmm1, 63
    pslldq xmm1, 8
    psllq xmm0, 1
    por xmm0, xmm1
    pxor xmm0, xmm2
    movdqu XMMWORD PTR [ebx], xmm0
    mov eax, ebx
    mov edx, ebx
    lea ecx, [ebx+16]
    call sharkssl_gcm_mul_scaled
    lea eax, [ebx+16]
    mov edx, ebx
    lea ecx, [ebx+32]
    call sharkssl_gcm_mul_scaled
    lea eax, [ebx+16]
    mov edx, eax
    lea ecx, [ebx+48]
    call sharkssl_gcm_mul_scaled
    CLEAR_XMM0_7
    pop ebx
    ret
sharkssl_gcm_prepare32M0 ENDP

CLMUL_ACCUM MACRO powerOffset
    movdqu xmm1, XMMWORD PTR [ecx+powerOffset]
    movdqa xmm2, xmm0
    pclmulqdq xmm2, xmm1, 00h
    movdqa xmm3, xmm0
    pclmulqdq xmm3, xmm1, 11h
    pshufd xmm4, xmm0, 4eh
    pxor xmm0, xmm4
    pshufd xmm4, xmm1, 4eh
    pxor xmm1, xmm4
    pclmulqdq xmm0, xmm1, 00h
    pxor xmm5, xmm0
    pxor xmm6, xmm2
    pxor xmm7, xmm3
ENDM

; ecx=scaled H powers, edx=tag, eax=the four ciphertext blocks.
sharkssl_gcm_gmult4_pclmul PROC
    pxor xmm5, xmm5
    pxor xmm6, xmm6
    pxor xmm7, xmm7
    movdqu xmm0, XMMWORD PTR [eax]
    movdqu xmm1, XMMWORD PTR [edx]
    pxor xmm0, xmm1
    pshufb xmm0, XMMWORD PTR [ghash_reverse_bytes]
    CLMUL_ACCUM 48
    movdqu xmm0, XMMWORD PTR [eax+16]
    pshufb xmm0, XMMWORD PTR [ghash_reverse_bytes]
    CLMUL_ACCUM 32
    movdqu xmm0, XMMWORD PTR [eax+32]
    pshufb xmm0, XMMWORD PTR [ghash_reverse_bytes]
    CLMUL_ACCUM 16
    movdqu xmm0, XMMWORD PTR [eax+48]
    pshufb xmm0, XMMWORD PTR [ghash_reverse_bytes]
    CLMUL_ACCUM 0
    MONT_REDUCE
    pshufb xmm0, XMMWORD PTR [ghash_reverse_bytes]
    movdqu XMMWORD PTR [edx], xmm0
    ret
sharkssl_gcm_gmult4_pclmul ENDP

; The public entry clears the registers; the block loop calls the core directly.
PUBLIC sharkssl_gcm_gmult32M0
sharkssl_gcm_gmult32M0 PROC C
    mov ecx, DWORD PTR [esp+4]
    mov edx, DWORD PTR [esp+8]
    call gcm_gmult32M0_core
    CLEAR_XMM0_7
    ret
sharkssl_gcm_gmult32M0 ENDP

; Internal register ABI: ecx=M0, edx=x.
gcm_gmult32M0_core PROC
    movdqu xmm0, XMMWORD PTR [edx]
    pshufb xmm0, XMMWORD PTR [ghash_reverse_bytes]
    movdqu xmm1, XMMWORD PTR [ecx]
    MONT_PRODUCT
    MONT_REDUCE
    pshufb xmm0, XMMWORD PTR [ghash_reverse_bytes]
    movdqu XMMWORD PTR [edx], xmm0
    ret
gcm_gmult32M0_core ENDP

PUBLIC sharkssl_gcm_crypt_blocks
sharkssl_gcm_crypt_blocks PROC C
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, GCM_FRAME_BYTES

    mov ebx, DWORD PTR [ebp+8]
    mov esi, DWORD PTR [ebp+20]
    mov edi, DWORD PTR [ebp+24]
    mov eax, DWORD PTR [ebp+28]
    mov DWORD PTR [esp+GCM_REMAINING], eax
    test eax, eax
    jz gcm_blocks_done
    cmp eax, 64
    jb gcm_block_loop

gcm_four_block_loop:
    mov ecx, DWORD PTR [ebp+12]
    movdqu xmm0, XMMWORD PTR [ecx]
    pshufb xmm0, XMMWORD PTR [ghash_reverse_bytes]
    movdqa xmm4, XMMWORD PTR [counter_one]
    paddd xmm0, xmm4
    movdqa xmm1, xmm0
    paddd xmm1, xmm4
    movdqa xmm2, xmm1
    paddd xmm2, xmm4
    movdqa xmm3, xmm2
    paddd xmm3, xmm4
    pshufb xmm0, XMMWORD PTR [ghash_reverse_bytes]
    pshufb xmm1, XMMWORD PTR [ghash_reverse_bytes]
    pshufb xmm2, XMMWORD PTR [ghash_reverse_bytes]
    pshufb xmm3, XMMWORD PTR [ghash_reverse_bytes]
    movdqu XMMWORD PTR [ecx], xmm3

    movdqa xmm5, XMMWORD PTR [reverse_key_words]
    movdqu xmm4, XMMWORD PTR [ebx]
    pshufb xmm4, xmm5
    pxor xmm0, xmm4
    pxor xmm1, xmm4
    pxor xmm2, xmm4
    pxor xmm3, xmm4
    lea edx, [ebx+16]
    movzx eax, WORD PTR [ebx+SHARKSSL_AES_NR]
    cmp eax, 7
    ja aes_four_round_count_ready
    lea eax, [eax+eax+1]
aes_four_round_count_ready:
    ; All keys perform nine full rounds, then zero, two or four extra rounds.
    REPT 9
    movdqu xmm4, XMMWORD PTR [edx]
    pshufb xmm4, xmm5
    aesenc xmm0, xmm4
    aesenc xmm1, xmm4
    aesenc xmm2, xmm4
    aesenc xmm3, xmm4
    add edx, 16
    ENDM
    cmp eax, 9
    je aes_four_last
    REPT 2
    movdqu xmm4, XMMWORD PTR [edx]
    pshufb xmm4, xmm5
    aesenc xmm0, xmm4
    aesenc xmm1, xmm4
    aesenc xmm2, xmm4
    aesenc xmm3, xmm4
    add edx, 16
    ENDM
    cmp eax, 11
    je aes_four_last
    REPT 2
    movdqu xmm4, XMMWORD PTR [edx]
    pshufb xmm4, xmm5
    aesenc xmm0, xmm4
    aesenc xmm1, xmm4
    aesenc xmm2, xmm4
    aesenc xmm3, xmm4
    add edx, 16
    ENDM
aes_four_last:
    movdqu xmm4, XMMWORD PTR [edx]
    pshufb xmm4, xmm5
    aesenclast xmm0, xmm4
    aesenclast xmm1, xmm4
    aesenclast xmm2, xmm4
    aesenclast xmm3, xmm4

    movdqu xmm4, XMMWORD PTR [esi]
    movdqu XMMWORD PTR [esp], xmm4
    pxor xmm0, xmm4
    movdqu XMMWORD PTR [edi], xmm0
    movdqu xmm4, XMMWORD PTR [esi+16]
    movdqu XMMWORD PTR [esp+16], xmm4
    pxor xmm1, xmm4
    movdqu XMMWORD PTR [edi+16], xmm1
    movdqu xmm4, XMMWORD PTR [esi+32]
    movdqu XMMWORD PTR [esp+32], xmm4
    pxor xmm2, xmm4
    movdqu XMMWORD PTR [edi+32], xmm2
    movdqu xmm4, XMMWORD PTR [esi+48]
    movdqu XMMWORD PTR [esp+48], xmm4
    pxor xmm3, xmm4
    movdqu XMMWORD PTR [edi+48], xmm3

    cmp DWORD PTR [ebp+32], 1
    jne gcm_four_auth_ready
    movdqu XMMWORD PTR [esp], xmm0
    movdqu XMMWORD PTR [esp+16], xmm1
    movdqu XMMWORD PTR [esp+32], xmm2
    movdqu XMMWORD PTR [esp+48], xmm3
gcm_four_auth_ready:
    lea ecx, [ebx+SHARKSSL_GCM_M0]
    mov edx, DWORD PTR [ebp+16]
    lea eax, [esp]
    call sharkssl_gcm_gmult4_pclmul
    add esi, 64
    add edi, 64
    sub DWORD PTR [esp+GCM_REMAINING], 64
    cmp DWORD PTR [esp+GCM_REMAINING], 64
    jae gcm_four_block_loop
    cmp DWORD PTR [esp+GCM_REMAINING], 0
    je gcm_blocks_done

gcm_block_loop:
    mov ecx, DWORD PTR [ebp+12]
    mov eax, DWORD PTR [ecx+12]
    bswap eax
    inc eax
    bswap eax
    mov DWORD PTR [ecx+12], eax
    movdqu xmm0, XMMWORD PTR [ecx]
    movdqa xmm2, XMMWORD PTR [reverse_key_words]
    movdqu xmm1, XMMWORD PTR [ebx]
    pshufb xmm1, xmm2
    pxor xmm0, xmm1
    lea edx, [ebx+16]
    movzx eax, WORD PTR [ebx+SHARKSSL_AES_NR]
    cmp eax, 7
    ja aes_round_count_ready
    lea eax, [eax+eax+1]
aes_round_count_ready:
    movdqu xmm1, XMMWORD PTR [edx]
    pshufb xmm1, xmm2
    aesenc xmm0, xmm1
    add edx, 16
    dec eax
    jnz aes_round_count_ready
    movdqu xmm1, XMMWORD PTR [edx]
    pshufb xmm1, xmm2
    aesenclast xmm0, xmm1

    movdqu xmm3, XMMWORD PTR [esi]
    pxor xmm0, xmm3
    movdqu XMMWORD PTR [edi], xmm0
    mov edx, DWORD PTR [ebp+16]
    movdqu xmm1, XMMWORD PTR [edx]
    cmp DWORD PTR [ebp+32], 1
    jne gcm_decrypt_auth
    pxor xmm1, xmm0
    jmp gcm_authenticate
gcm_decrypt_auth:
    pxor xmm1, xmm3
gcm_authenticate:
    movdqu XMMWORD PTR [edx], xmm1
    lea ecx, [ebx+SHARKSSL_GCM_M0]
    call gcm_gmult32M0_core
    add esi, 16
    add edi, 16
    sub DWORD PTR [esp+GCM_REMAINING], 16
    jnz gcm_block_loop

gcm_blocks_done:
    ; Wipe the block scratch and GHASH accumulators, then the registers.
    CLEAR_XMM0_7
    movdqu XMMWORD PTR [esp+0], xmm0
    movdqu XMMWORD PTR [esp+16], xmm0
    movdqu XMMWORD PTR [esp+32], xmm0
    movdqu XMMWORD PTR [esp+48], xmm0
    movdqu XMMWORD PTR [esp+64], xmm0
    movdqu XMMWORD PTR [esp+80], xmm0
    add esp, GCM_FRAME_BYTES
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
sharkssl_gcm_crypt_blocks ENDP

END
