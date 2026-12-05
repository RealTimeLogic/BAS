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
;*   $Id: SharkSslCrypto_X86_AVX2.asm 6818 2026-11-08 21:18:02Z gianluca $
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

; SharkSSL ChaCha20 AVX2 backend for Microsoft 32-bit x86
; MASM. SharkSslCrypto.c dispatches to these kernels only after a CPUID
; probe reports AVX2, OSXSAVE and XMM/YMM state support.
;
; U32 sharkssl_chacha_crypt_avx2(SharkSslChaChaCtx *ctx, const U8 *input,
;                                U8 *output, U32 len);
;   Processes all len bytes and returns len. Four-block batches use YMM
;   registers; short messages and remainders use a single block in XMM registers.
;   Input and output may alias.
;
.686P
.XMM
.model flat, C
OPTION CASEMAP:NONE

CHACHA_FRAME_BYTES EQU 120h

.const
ALIGN 16
chacha_rot16 BYTE 2,3,0,1, 6,7,4,5, 10,11,8,9, 14,15,12,13
             BYTE 2,3,0,1, 6,7,4,5, 10,11,8,9, 14,15,12,13
chacha_rot8  BYTE 3,0,1,2, 7,4,5,6, 11,8,9,10, 15,12,13,14
             BYTE 3,0,1,2, 7,4,5,6, 11,8,9,10, 15,12,13,14
chacha_ctr01 DWORD 0, 0, 0, 0, 1, 0, 0, 0
chacha_ctr23 DWORD 2, 0, 0, 0, 3, 0, 0, 0

.code

; Rotate ymm&reg left by 16 or 8 bits: byte shuffles, no temp register.
CHACHA_ROT16 MACRO reg
    vpshufb ymm&reg, ymm&reg, YMMWORD PTR [chacha_rot16]
ENDM

CHACHA_ROT8 MACRO reg
    vpshufb ymm&reg, ymm&reg, YMMWORD PTR [chacha_rot8]
ENDM

; The caller saves one scratch register per double round, not per rotate.
CHACHA_ROT12 MACRO reg, tmp
    vpsrld ymm&tmp, ymm&reg, 20
    vpslld ymm&reg, ymm&reg, 12
    vpor ymm&reg, ymm&reg, ymm&tmp
ENDM

; Shift/or rotate using the same double-round scratch register.
CHACHA_ROT7 MACRO reg, tmp
    vpsrld ymm&tmp, ymm&reg, 25
    vpslld ymm&reg, ymm&reg, 7
    vpor ymm&reg, ymm&reg, ymm&tmp
ENDM

; One double round for the block pair in ymm&a..ymm&d, rows 0..3.
CHACHA_DD MACRO a, b, c, d, tmp
    vmovdqu YMMWORD PTR [esp+100h], ymm&tmp
    ; column round
    vpaddd ymm&a, ymm&a, ymm&b
    vpxor ymm&d, ymm&d, ymm&a
    CHACHA_ROT16 d
    vpaddd ymm&c, ymm&c, ymm&d
    vpxor ymm&b, ymm&b, ymm&c
    CHACHA_ROT12 b, tmp
    vpaddd ymm&a, ymm&a, ymm&b
    vpxor ymm&d, ymm&d, ymm&a
    CHACHA_ROT8 d
    vpaddd ymm&c, ymm&c, ymm&d
    vpxor ymm&b, ymm&b, ymm&c
    CHACHA_ROT7 b, tmp
    ; diagonal round: align rows with word shuffles
    vpshufd ymm&b, ymm&b, 39h
    vpshufd ymm&c, ymm&c, 4Eh
    vpshufd ymm&d, ymm&d, 93h
    vpaddd ymm&a, ymm&a, ymm&b
    vpxor ymm&d, ymm&d, ymm&a
    CHACHA_ROT16 d
    vpaddd ymm&c, ymm&c, ymm&d
    vpxor ymm&b, ymm&b, ymm&c
    CHACHA_ROT12 b, tmp
    vpaddd ymm&a, ymm&a, ymm&b
    vpxor ymm&d, ymm&d, ymm&a
    CHACHA_ROT8 d
    vpaddd ymm&c, ymm&c, ymm&d
    vpxor ymm&b, ymm&b, ymm&c
    CHACHA_ROT7 b, tmp
    vpshufd ymm&b, ymm&b, 93h
    vpshufd ymm&c, ymm&c, 4Eh
    vpshufd ymm&d, ymm&d, 39h
    vmovdqu ymm&tmp, YMMWORD PTR [esp+100h]
ENDM

; Stack layout for the ChaCha20 kernel:
;   [esp+0x00..0x100) 8 x 32-byte slots, originals then final keystream
;   [esp+0x100..0x120) rotate scratch slot
PUBLIC sharkssl_chacha_crypt_avx2
sharkssl_chacha_crypt_avx2 PROC C
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, CHACHA_FRAME_BYTES

    mov ecx, DWORD PTR [ebp+8]    ; ctx
    mov esi, DWORD PTR [ebp+12]   ; input
    mov edi, DWORD PTR [ebp+16]   ; output
    mov ebx, DWORD PTR [ebp+20]   ; len

    xor eax, eax
    test ebx, ebx
    jz chacha_done
    cmp ebx, 256
    jb small_block

chacha_loop:
    ; Build the 4x4 rows for blocks 0..3. ymm0-3 hold blocks 0,1
    ; (low half = block 0, high half = block 1); ymm4-7 hold blocks 2,3.
    vbroadcasti128 ymm0, XMMWORD PTR [ecx]
    vbroadcasti128 ymm1, XMMWORD PTR [ecx+16]
    vbroadcasti128 ymm2, XMMWORD PTR [ecx+32]
    vmovdqu xmm3, XMMWORD PTR [ecx+48]
    vinsertf128 ymm3, ymm3, xmm3, 1
    ; Add to the full counter pair, carrying state[12] into state[13].
    vpaddq ymm3, ymm3, YMMWORD PTR [chacha_ctr01]
    vbroadcasti128 ymm4, XMMWORD PTR [ecx]
    vbroadcasti128 ymm5, XMMWORD PTR [ecx+16]
    vbroadcasti128 ymm6, XMMWORD PTR [ecx+32]
    vmovdqu xmm7, XMMWORD PTR [ecx+48]
    vinsertf128 ymm7, ymm7, xmm7, 1
    vpaddq ymm7, ymm7, YMMWORD PTR [chacha_ctr23]

    ; Save the originals for the final addition.
    vmovdqu YMMWORD PTR [esp], ymm0
    vmovdqu YMMWORD PTR [esp+20h], ymm1
    vmovdqu YMMWORD PTR [esp+40h], ymm2
    vmovdqu YMMWORD PTR [esp+60h], ymm3
    vmovdqu YMMWORD PTR [esp+80h], ymm4
    vmovdqu YMMWORD PTR [esp+0A0h], ymm5
    vmovdqu YMMWORD PTR [esp+0C0h], ymm6
    vmovdqu YMMWORD PTR [esp+0E0h], ymm7

    REPT 10
    CHACHA_DD 0, 1, 2, 3, 7
    CHACHA_DD 4, 5, 6, 7, 3
    ENDM

    vpaddd ymm0, ymm0, YMMWORD PTR [esp]
    vpaddd ymm1, ymm1, YMMWORD PTR [esp+20h]
    vpaddd ymm2, ymm2, YMMWORD PTR [esp+40h]
    vpaddd ymm3, ymm3, YMMWORD PTR [esp+60h]
    vpaddd ymm4, ymm4, YMMWORD PTR [esp+80h]
    vpaddd ymm5, ymm5, YMMWORD PTR [esp+0A0h]
    vpaddd ymm6, ymm6, YMMWORD PTR [esp+0C0h]
    vpaddd ymm7, ymm7, YMMWORD PTR [esp+0E0h]

    ; Spill the final keystream, then serialize and XOR with the input.
    vmovdqu YMMWORD PTR [esp], ymm0
    vmovdqu YMMWORD PTR [esp+20h], ymm1
    vmovdqu YMMWORD PTR [esp+40h], ymm2
    vmovdqu YMMWORD PTR [esp+60h], ymm3
    vmovdqu YMMWORD PTR [esp+80h], ymm4
    vmovdqu YMMWORD PTR [esp+0A0h], ymm5
    vmovdqu YMMWORD PTR [esp+0C0h], ymm6
    vmovdqu YMMWORD PTR [esp+0E0h], ymm7

    ; Block 0: low halves of slots 0..3.
    vmovdqu xmm0, XMMWORD PTR [esi]
    vpxor xmm0, xmm0, XMMWORD PTR [esp]
    vmovdqu XMMWORD PTR [edi], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+16]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+20h]
    vmovdqu XMMWORD PTR [edi+16], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+32]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+40h]
    vmovdqu XMMWORD PTR [edi+32], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+48]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+60h]
    vmovdqu XMMWORD PTR [edi+48], xmm0

    ; Block 1: high halves of slots 0..3.
    vmovdqu xmm0, XMMWORD PTR [esi+64]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+10h]
    vmovdqu XMMWORD PTR [edi+64], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+80]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+30h]
    vmovdqu XMMWORD PTR [edi+80], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+96]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+50h]
    vmovdqu XMMWORD PTR [edi+96], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+112]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+70h]
    vmovdqu XMMWORD PTR [edi+112], xmm0

    ; Block 2: low halves of slots 4..7.
    vmovdqu xmm0, XMMWORD PTR [esi+128]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+80h]
    vmovdqu XMMWORD PTR [edi+128], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+144]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+0A0h]
    vmovdqu XMMWORD PTR [edi+144], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+160]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+0C0h]
    vmovdqu XMMWORD PTR [edi+160], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+176]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+0E0h]
    vmovdqu XMMWORD PTR [edi+176], xmm0

    ; Block 3: high halves of slots 4..7.
    vmovdqu xmm0, XMMWORD PTR [esi+192]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+90h]
    vmovdqu XMMWORD PTR [edi+192], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+208]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+0B0h]
    vmovdqu XMMWORD PTR [edi+208], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+224]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+0D0h]
    vmovdqu XMMWORD PTR [edi+224], xmm0
    vmovdqu xmm0, XMMWORD PTR [esi+240]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+0F0h]
    vmovdqu XMMWORD PTR [edi+240], xmm0

    ; Advance the 64-bit block counter at ctx->state[12..13].
    add DWORD PTR [ecx+48], 4
    adc DWORD PTR [ecx+52], 0

    add esi, 256
    add edi, 256
    add eax, 256
    sub ebx, 256
    cmp ebx, 256
    jae chacha_loop

    test ebx, ebx
    jz chacha_done

; Keep the four rows in xmm0-3 throughout all 20 rounds. xmm4 is rotate
; scratch; unlike the four-block path, no live row spills in the rounds.
; Tail loads/stores are bounded to len; a partial block consumes a counter.
small_block:
    vmovdqu xmm0, XMMWORD PTR [ecx+0]
    vmovdqu xmm1, XMMWORD PTR [ecx+16]
    vmovdqu xmm2, XMMWORD PTR [ecx+32]
    vmovdqu xmm3, XMMWORD PTR [ecx+48]
    mov edx, 10
small_round:
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [chacha_rot16]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 12
    vpsrld xmm1, xmm1, 20
    vpor xmm1, xmm1, xmm4
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [chacha_rot8]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 7
    vpsrld xmm1, xmm1, 25
    vpor xmm1, xmm1, xmm4
    vpshufd xmm1, xmm1, 39h
    vpshufd xmm2, xmm2, 4Eh
    vpshufd xmm3, xmm3, 93h
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [chacha_rot16]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 12
    vpsrld xmm1, xmm1, 20
    vpor xmm1, xmm1, xmm4
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [chacha_rot8]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 7
    vpsrld xmm1, xmm1, 25
    vpor xmm1, xmm1, xmm4
    vpshufd xmm1, xmm1, 93h
    vpshufd xmm2, xmm2, 4Eh
    vpshufd xmm3, xmm3, 39h
    dec edx
    jnz small_round
    vpaddd xmm0, xmm0, XMMWORD PTR [ecx+0]
    vpaddd xmm1, xmm1, XMMWORD PTR [ecx+16]
    vpaddd xmm2, xmm2, XMMWORD PTR [ecx+32]
    vpaddd xmm3, xmm3, XMMWORD PTR [ecx+48]
    add DWORD PTR [ecx+48], 1
    adc DWORD PTR [ecx+52], 0
    cmp ebx, 64
    jb small_tail
    vpxor xmm0, xmm0, XMMWORD PTR [esi+0]
    vmovdqu XMMWORD PTR [edi+0], xmm0
    vpxor xmm1, xmm1, XMMWORD PTR [esi+16]
    vmovdqu XMMWORD PTR [edi+16], xmm1
    vpxor xmm2, xmm2, XMMWORD PTR [esi+32]
    vmovdqu XMMWORD PTR [edi+32], xmm2
    vpxor xmm3, xmm3, XMMWORD PTR [esi+48]
    vmovdqu XMMWORD PTR [edi+48], xmm3
    add esi, 64
    add edi, 64
    sub ebx, 64
    jnz small_block
    jmp chacha_done
small_tail:
    vmovdqu XMMWORD PTR [esp+0], xmm0
    vmovdqu XMMWORD PTR [esp+16], xmm1
    vmovdqu XMMWORD PTR [esp+32], xmm2
    vmovdqu XMMWORD PTR [esp+48], xmm3
    xor edx, edx
    cmp ebx, 16
    jb small_bytes
small_vector:
    vmovdqu xmm0, XMMWORD PTR [esi+edx]
    vpxor xmm0, xmm0, XMMWORD PTR [esp+edx]
    vmovdqu XMMWORD PTR [edi+edx], xmm0
    add edx, 16
    sub ebx, 16
    cmp ebx, 16
    jae small_vector
small_bytes:
    test ebx, ebx
    jz chacha_done
small_byte:
    mov al, [esi+edx]
    xor al, [esp+edx]
    mov [edi+edx], al
    inc edx
    dec ebx
    jnz small_byte

chacha_done:
    mov eax, DWORD PTR [ebp+20]
    ; Wipe the state, keystream and rotate scratch slots, then the registers.
    ; All YMM registers are volatile in the 32-bit ABI.
    vpxor xmm0, xmm0, xmm0
IRP off, <0,20h,40h,60h,80h,0A0h,0C0h,0E0h,100h>
    vmovdqu YMMWORD PTR [esp+off], ymm0
ENDM
    vzeroall
    add esp, CHACHA_FRAME_BYTES
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
sharkssl_chacha_crypt_avx2 ENDP

END
