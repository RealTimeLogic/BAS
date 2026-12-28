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
;*   $Id: SharkSslCrypto_X64_AVX2.asm 7260 2026-12-26 11:34:48Z gianluca $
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

; SharkSSL ChaCha20 AVX2 backend for Microsoft x64 MASM.
;
; SharkSslCrypto.c dispatches to this kernel only after a CPUID probe
; reports AVX2, OSXSAVE and XMM/YMM state support.
;
; U32 sharkssl_chacha_crypt_avx2(SharkSslChaChaCtx *ctx, const U8 *input,
;                                U8 *output, U32 len);
;   Processes all len bytes and returns len. Eight-block batches use YMM
;   registers; short messages and remainders use a single block in XMM registers.
;   Input and output may alias.

OPTION CASEMAP:NONE

.const
ALIGN 16
chacha_counter_increment DWORD 0, 1, 2, 3, 4, 5, 6, 7
chacha_rol16_shuf BYTE 2,3,0,1, 6,7,4,5, 10,11,8,9, 14,15,12,13
                  BYTE 2,3,0,1, 6,7,4,5, 10,11,8,9, 14,15,12,13
chacha_rol8_shuf  BYTE 3,0,1,2, 7,4,5,6, 11,8,9,10, 15,12,13,14
                  BYTE 3,0,1,2, 7,4,5,6, 11,8,9,10, 15,12,13,14

.code

; Rotate ymm&reg left by 16 or 8 bits: byte shuffles, no temp register.
CHACHA_ROT16 MACRO reg
    vpshufb ymm&reg, ymm&reg, YMMWORD PTR [chacha_rol16_shuf]
ENDM

CHACHA_ROT8 MACRO reg
    vpshufb ymm&reg, ymm&reg, YMMWORD PTR [chacha_rol8_shuf]
ENDM

; Rotate four independent B words with one saved helper for the whole group.
; ymm0 holds an A word; it is restored before the next arithmetic phase.
CHACHA_ROT4 MACRO b0, b1, b2, b3, n
    vmovdqu YMMWORD PTR [rsp+512], ymm0
    vpslld ymm0, ymm&b0, n
    vpsrld ymm&b0, ymm&b0, (32 - n)
    vpor ymm&b0, ymm&b0, ymm0
    vpslld ymm0, ymm&b1, n
    vpsrld ymm&b1, ymm&b1, (32 - n)
    vpor ymm&b1, ymm&b1, ymm0
    vpslld ymm0, ymm&b2, n
    vpsrld ymm&b2, ymm&b2, (32 - n)
    vpor ymm&b2, ymm&b2, ymm0
    vpslld ymm0, ymm&b3, n
    vpsrld ymm&b3, ymm&b3, (32 - n)
    vpor ymm&b3, ymm&b3, ymm0
    vmovdqu ymm0, YMMWORD PTR [rsp+512]
ENDM

; Execute each phase of four independent quarter-rounds before moving on.
CHACHA_QR4 MACRO b0, b1, b2, b3, c0, c1, c2, c3, d0, d1, d2, d3
    vpaddd ymm0, ymm0, ymm&b0
    vpaddd ymm1, ymm1, ymm&b1
    vpaddd ymm2, ymm2, ymm&b2
    vpaddd ymm3, ymm3, ymm&b3
    vpxor ymm&d0, ymm&d0, ymm0
    vpxor ymm&d1, ymm&d1, ymm1
    vpxor ymm&d2, ymm&d2, ymm2
    vpxor ymm&d3, ymm&d3, ymm3
    CHACHA_ROT16 d0
    CHACHA_ROT16 d1
    CHACHA_ROT16 d2
    CHACHA_ROT16 d3
    vpaddd ymm&c0, ymm&c0, ymm&d0
    vpaddd ymm&c1, ymm&c1, ymm&d1
    vpaddd ymm&c2, ymm&c2, ymm&d2
    vpaddd ymm&c3, ymm&c3, ymm&d3
    vpxor ymm&b0, ymm&b0, ymm&c0
    vpxor ymm&b1, ymm&b1, ymm&c1
    vpxor ymm&b2, ymm&b2, ymm&c2
    vpxor ymm&b3, ymm&b3, ymm&c3
    CHACHA_ROT4 b0, b1, b2, b3, 12
    vpaddd ymm0, ymm0, ymm&b0
    vpaddd ymm1, ymm1, ymm&b1
    vpaddd ymm2, ymm2, ymm&b2
    vpaddd ymm3, ymm3, ymm&b3
    vpxor ymm&d0, ymm&d0, ymm0
    vpxor ymm&d1, ymm&d1, ymm1
    vpxor ymm&d2, ymm&d2, ymm2
    vpxor ymm&d3, ymm&d3, ymm3
    CHACHA_ROT8 d0
    CHACHA_ROT8 d1
    CHACHA_ROT8 d2
    CHACHA_ROT8 d3
    vpaddd ymm&c0, ymm&c0, ymm&d0
    vpaddd ymm&c1, ymm&c1, ymm&d1
    vpaddd ymm&c2, ymm&c2, ymm&d2
    vpaddd ymm&c3, ymm&c3, ymm&d3
    vpxor ymm&b0, ymm&b0, ymm&c0
    vpxor ymm&b1, ymm&b1, ymm&c1
    vpxor ymm&b2, ymm&b2, ymm&c2
    vpxor ymm&b3, ymm&b3, ymm&c3
    CHACHA_ROT4 b0, b1, b2, b3, 7
ENDM

CHACHA_DOUBLE_ROUND MACRO
    CHACHA_QR4 4,5,6,7, 8,9,10,11, 12,13,14,15
    CHACHA_QR4 5,6,7,4, 10,11,8,9, 15,12,13,14
ENDM

; Transpose word group g (words 4g..4g+3, word-major across 8 blocks).
; Inputs are read from the spill slots; results are stored back so that
; slot [rsp+128*g+32*k] holds words 4g..4g+3 of block k in the low half
; and of block k+4 in the high half.
CHACHA_TRANSPOSE_GROUP MACRO g
    vmovdqu ymm0, YMMWORD PTR [rsp+128*(g)+0]
    vmovdqu ymm1, YMMWORD PTR [rsp+128*(g)+32]
    vmovdqu ymm2, YMMWORD PTR [rsp+128*(g)+64]
    vmovdqu ymm3, YMMWORD PTR [rsp+128*(g)+96]
    vpunpckldq ymm4, ymm0, ymm1
    vpunpckhdq ymm5, ymm0, ymm1
    vpunpckldq ymm6, ymm2, ymm3
    vpunpckhdq ymm7, ymm2, ymm3
    vpunpcklqdq ymm8, ymm4, ymm6
    vpunpckhqdq ymm9, ymm4, ymm6
    vpunpcklqdq ymm10, ymm5, ymm7
    vpunpckhqdq ymm11, ymm5, ymm7
    vmovdqu YMMWORD PTR [rsp+128*(g)+0], ymm8
    vmovdqu YMMWORD PTR [rsp+128*(g)+32], ymm9
    vmovdqu YMMWORD PTR [rsp+128*(g)+64], ymm10
    vmovdqu YMMWORD PTR [rsp+128*(g)+96], ymm11
ENDM

; Emit blocks k and k+4 from the transposed spill layout. rdx=input,
; r8=output. Slots [rsp+32*k], [rsp+128+32*k], [rsp+256+32*k],
; [rsp+384+32*k] hold word groups 0..3 of block k (low) and k+4 (high).
CHACHA_EMIT_BLOCK MACRO k
    vmovdqu ymm0, YMMWORD PTR [rsp+32*k]
    vmovdqu ymm1, YMMWORD PTR [rsp+128+32*k]
    vmovdqu ymm2, YMMWORD PTR [rsp+256+32*k]
    vmovdqu ymm3, YMMWORD PTR [rsp+384+32*k]
    vperm2i128 ymm4, ymm0, ymm1, 20h
    vperm2i128 ymm5, ymm2, ymm3, 20h
    vperm2i128 ymm6, ymm0, ymm1, 31h
    vperm2i128 ymm7, ymm2, ymm3, 31h
    vmovdqu ymm0, YMMWORD PTR [rdx+64*k]
    vpxor ymm4, ymm4, ymm0
    vmovdqu YMMWORD PTR [r8+64*k], ymm4
    vmovdqu ymm0, YMMWORD PTR [rdx+64*k+32]
    vpxor ymm5, ymm5, ymm0
    vmovdqu YMMWORD PTR [r8+64*k+32], ymm5
    vmovdqu ymm0, YMMWORD PTR [rdx+256+64*k]
    vpxor ymm6, ymm6, ymm0
    vmovdqu YMMWORD PTR [r8+256+64*k], ymm6
    vmovdqu ymm0, YMMWORD PTR [rdx+256+64*k+32]
    vpxor ymm7, ymm7, ymm0
    vmovdqu YMMWORD PTR [r8+256+64*k+32], ymm7
ENDM

; ymm0..ymm15 hold the 16 ChaCha words across 8 blocks: lane j of ymm_i is
; word i of block j. Stack layout after the prologue:
;   [rsp+0..512)    16 x 32-byte spill slots, i at [rsp+32*i]
;   [rsp+512..544)  rotate scratch slot
;   [rsp+544..704)  saved xmm6..xmm15
; [rsp+32*i] first holds the original state word i, then the final
; keystream word i during the transpose.

; Public dispatcher and short-block path use only volatile registers. The
; 72-byte frame supplies shadow space for the bulk call, a 64-byte tail buffer,
; and the original length at +64. No nonvolatile XMM saves on short calls.
PUBLIC sharkssl_chacha_crypt_avx2
sharkssl_chacha_crypt_avx2 PROC FRAME
    sub rsp, 72
    .allocstack 72
    .endprolog
    mov DWORD PTR [rsp+64], r9d
    cmp r9d, 512
    jb small_dispatch
    call chacha_bulk
small_dispatch:
    test r9d, r9d
    jz small_done
; Four rows stay in xmm0-3 for all rounds; xmm4 supplies rotate scratch.
small_block:
    vmovdqu xmm0, XMMWORD PTR [rcx+0]
    vmovdqu xmm1, XMMWORD PTR [rcx+16]
    vmovdqu xmm2, XMMWORD PTR [rcx+32]
    vmovdqu xmm3, XMMWORD PTR [rcx+48]
    mov r10d, 10
small_round:
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [chacha_rol16_shuf]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 12
    vpsrld xmm1, xmm1, 20
    vpor xmm1, xmm1, xmm4
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [chacha_rol8_shuf]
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
    vpshufb xmm3, xmm3, XMMWORD PTR [chacha_rol16_shuf]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 12
    vpsrld xmm1, xmm1, 20
    vpor xmm1, xmm1, xmm4
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [chacha_rol8_shuf]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 7
    vpsrld xmm1, xmm1, 25
    vpor xmm1, xmm1, xmm4
    vpshufd xmm1, xmm1, 93h
    vpshufd xmm2, xmm2, 4Eh
    vpshufd xmm3, xmm3, 39h
    dec r10d
    jnz small_round
    vpaddd xmm0, xmm0, XMMWORD PTR [rcx+0]
    vpaddd xmm1, xmm1, XMMWORD PTR [rcx+16]
    vpaddd xmm2, xmm2, XMMWORD PTR [rcx+32]
    vpaddd xmm3, xmm3, XMMWORD PTR [rcx+48]
    add DWORD PTR [rcx+48], 1
    adc DWORD PTR [rcx+52], 0
    cmp r9d, 64
    jb small_tail
    vpxor xmm0, xmm0, XMMWORD PTR [rdx+0]
    vmovdqu XMMWORD PTR [r8+0], xmm0
    vpxor xmm1, xmm1, XMMWORD PTR [rdx+16]
    vmovdqu XMMWORD PTR [r8+16], xmm1
    vpxor xmm2, xmm2, XMMWORD PTR [rdx+32]
    vmovdqu XMMWORD PTR [r8+32], xmm2
    vpxor xmm3, xmm3, XMMWORD PTR [rdx+48]
    vmovdqu XMMWORD PTR [r8+48], xmm3
    add rdx, 64
    add r8, 64
    sub r9d, 64
    jnz small_block
    jmp small_done
small_tail:
    vmovdqu XMMWORD PTR [rsp+0], xmm0
    vmovdqu XMMWORD PTR [rsp+16], xmm1
    vmovdqu XMMWORD PTR [rsp+32], xmm2
    vmovdqu XMMWORD PTR [rsp+48], xmm3
    xor r10d, r10d
    cmp r9d, 16
    jb small_bytes
small_vector:
    vmovdqu xmm0, XMMWORD PTR [rdx+r10]
    vpxor xmm0, xmm0, XMMWORD PTR [rsp+r10]
    vmovdqu XMMWORD PTR [r8+r10], xmm0
    add r10d, 16
    sub r9d, 16
    cmp r9d, 16
    jae small_vector
small_bytes:
    test r9d, r9d
    jz small_done
small_byte:
    mov al, [rdx+r10]
    xor al, [rsp+r10]
    mov [r8+r10], al
    inc r10d
    dec r9d
    jnz small_byte
small_done:
    mov eax, DWORD PTR [rsp+64]
    ; Wipe the tail keystream and the volatile registers; xmm6-xmm15 are
    ; restored by chacha_bulk and their upper halves cleared below.
    vpxor xmm0, xmm0, xmm0
    vmovdqu YMMWORD PTR [rsp+0], ymm0
    vmovdqu YMMWORD PTR [rsp+32], ymm0
    vpxor xmm1, xmm1, xmm1
    vpxor xmm2, xmm2, xmm2
    vpxor xmm3, xmm3, xmm3
    vpxor xmm4, xmm4, xmm4
    vpxor xmm5, xmm5, xmm5
    vzeroupper
    add rsp, 72
    ret
sharkssl_chacha_crypt_avx2 ENDP

chacha_bulk PROC FRAME
    sub rsp, 704
    .allocstack 704
    vmovdqu XMMWORD PTR [rsp+544], xmm6
    .savexmm128 xmm6, 544
    vmovdqu XMMWORD PTR [rsp+560], xmm7
    .savexmm128 xmm7, 560
    vmovdqu XMMWORD PTR [rsp+576], xmm8
    .savexmm128 xmm8, 576
    vmovdqu XMMWORD PTR [rsp+592], xmm9
    .savexmm128 xmm9, 592
    vmovdqu XMMWORD PTR [rsp+608], xmm10
    .savexmm128 xmm10, 608
    vmovdqu XMMWORD PTR [rsp+624], xmm11
    .savexmm128 xmm11, 624
    vmovdqu XMMWORD PTR [rsp+640], xmm12
    .savexmm128 xmm12, 640
    vmovdqu XMMWORD PTR [rsp+656], xmm13
    .savexmm128 xmm13, 656
    vmovdqu XMMWORD PTR [rsp+672], xmm14
    .savexmm128 xmm14, 672
    vmovdqu XMMWORD PTR [rsp+688], xmm15
    .savexmm128 xmm15, 688
    .endprolog

    xor eax, eax
    cmp r9d, 512
    jb chacha_done

chacha_loop:
    ; Broadcast the 16 state words across 8 lanes; word 12 receives the
    ; per-block counter increment. Keep the originals in the spill slots.
    vpbroadcastd ymm0, DWORD PTR [rcx]
    vmovdqu YMMWORD PTR [rsp], ymm0
    vpbroadcastd ymm1, DWORD PTR [rcx+4]
    vmovdqu YMMWORD PTR [rsp+32], ymm1
    vpbroadcastd ymm2, DWORD PTR [rcx+8]
    vmovdqu YMMWORD PTR [rsp+64], ymm2
    vpbroadcastd ymm3, DWORD PTR [rcx+12]
    vmovdqu YMMWORD PTR [rsp+96], ymm3
    vpbroadcastd ymm4, DWORD PTR [rcx+16]
    vmovdqu YMMWORD PTR [rsp+128], ymm4
    vpbroadcastd ymm5, DWORD PTR [rcx+20]
    vmovdqu YMMWORD PTR [rsp+160], ymm5
    vpbroadcastd ymm6, DWORD PTR [rcx+24]
    vmovdqu YMMWORD PTR [rsp+192], ymm6
    vpbroadcastd ymm7, DWORD PTR [rcx+28]
    vmovdqu YMMWORD PTR [rsp+224], ymm7
    vpbroadcastd ymm8, DWORD PTR [rcx+32]
    vmovdqu YMMWORD PTR [rsp+256], ymm8
    vpbroadcastd ymm9, DWORD PTR [rcx+36]
    vmovdqu YMMWORD PTR [rsp+288], ymm9
    vpbroadcastd ymm10, DWORD PTR [rcx+40]
    vmovdqu YMMWORD PTR [rsp+320], ymm10
    vpbroadcastd ymm11, DWORD PTR [rcx+44]
    vmovdqu YMMWORD PTR [rsp+352], ymm11
    vpbroadcastd ymm12, DWORD PTR [rcx+48]
    vpaddd ymm12, ymm12, YMMWORD PTR [chacha_counter_increment]
    vmovdqu YMMWORD PTR [rsp+384], ymm12
    vpbroadcastd ymm13, DWORD PTR [rcx+52]
    ; Usually no lane wraps the low counter word. For the last seven
    ; starting values, propagate each lane's carry into state word 13,
    ; matching the existing portable 64-bit counter convention.
    cmp DWORD PTR [rcx+48], 0fffffff8h
    jbe chacha_counter_ready
    vpcmpeqd ymm14, ymm14, ymm14
    vpsrld ymm14, ymm14, 31
    vpsrad ymm15, ymm12, 31
    vpaddd ymm15, ymm15, ymm14
    vpaddd ymm13, ymm13, ymm15
chacha_counter_ready:
    vmovdqu YMMWORD PTR [rsp+416], ymm13
    vpbroadcastd ymm14, DWORD PTR [rcx+56]
    vmovdqu YMMWORD PTR [rsp+448], ymm14
    vpbroadcastd ymm15, DWORD PTR [rcx+60]
    vmovdqu YMMWORD PTR [rsp+480], ymm15

    ; Run two double rounds per iteration to keep the loop compact.
    mov r11d, 5
    ALIGN 16
chacha_pair:
    CHACHA_DOUBLE_ROUND
    CHACHA_DOUBLE_ROUND
    dec r11d
    jnz chacha_pair

    ; Add the original state, counter included.
    vpaddd ymm0, ymm0, YMMWORD PTR [rsp]
    vpaddd ymm1, ymm1, YMMWORD PTR [rsp+32]
    vpaddd ymm2, ymm2, YMMWORD PTR [rsp+64]
    vpaddd ymm3, ymm3, YMMWORD PTR [rsp+96]
    vpaddd ymm4, ymm4, YMMWORD PTR [rsp+128]
    vpaddd ymm5, ymm5, YMMWORD PTR [rsp+160]
    vpaddd ymm6, ymm6, YMMWORD PTR [rsp+192]
    vpaddd ymm7, ymm7, YMMWORD PTR [rsp+224]
    vpaddd ymm8, ymm8, YMMWORD PTR [rsp+256]
    vpaddd ymm9, ymm9, YMMWORD PTR [rsp+288]
    vpaddd ymm10, ymm10, YMMWORD PTR [rsp+320]
    vpaddd ymm11, ymm11, YMMWORD PTR [rsp+352]
    vpaddd ymm12, ymm12, YMMWORD PTR [rsp+384]
    vpaddd ymm13, ymm13, YMMWORD PTR [rsp+416]
    vpaddd ymm14, ymm14, YMMWORD PTR [rsp+448]
    vpaddd ymm15, ymm15, YMMWORD PTR [rsp+480]

    ; Spill the final keystream words, then transpose word-major into
    ; block-major order.
    vmovdqu YMMWORD PTR [rsp], ymm0
    vmovdqu YMMWORD PTR [rsp+32], ymm1
    vmovdqu YMMWORD PTR [rsp+64], ymm2
    vmovdqu YMMWORD PTR [rsp+96], ymm3
    vmovdqu YMMWORD PTR [rsp+128], ymm4
    vmovdqu YMMWORD PTR [rsp+160], ymm5
    vmovdqu YMMWORD PTR [rsp+192], ymm6
    vmovdqu YMMWORD PTR [rsp+224], ymm7
    vmovdqu YMMWORD PTR [rsp+256], ymm8
    vmovdqu YMMWORD PTR [rsp+288], ymm9
    vmovdqu YMMWORD PTR [rsp+320], ymm10
    vmovdqu YMMWORD PTR [rsp+352], ymm11
    vmovdqu YMMWORD PTR [rsp+384], ymm12
    vmovdqu YMMWORD PTR [rsp+416], ymm13
    vmovdqu YMMWORD PTR [rsp+448], ymm14
    vmovdqu YMMWORD PTR [rsp+480], ymm15

    CHACHA_TRANSPOSE_GROUP 0
    CHACHA_TRANSPOSE_GROUP 1
    CHACHA_TRANSPOSE_GROUP 2
    CHACHA_TRANSPOSE_GROUP 3

    ; Emit the 8 blocks and XOR with the input.
    CHACHA_EMIT_BLOCK 0
    CHACHA_EMIT_BLOCK 1
    CHACHA_EMIT_BLOCK 2
    CHACHA_EMIT_BLOCK 3

    ; Advance the 64-bit block counter at ctx->state[12..13].
    add DWORD PTR [rcx+48], 8
    adc DWORD PTR [rcx+52], 0

    add rdx, 512
    add r8, 512
    add eax, 512
    sub r9d, 512
    cmp r9d, 512
    jae chacha_loop

chacha_done:
    ; Wipe the state, keystream and rotate scratch slots.
    vpxor xmm0, xmm0, xmm0
IRP off, <0,32,64,96,128,160,192,224,256,288,320,352,384,416,448,480,512>
    vmovdqu YMMWORD PTR [rsp+off], ymm0
ENDM
    vmovdqu xmm6, XMMWORD PTR [rsp+544]
    vmovdqu xmm7, XMMWORD PTR [rsp+560]
    vmovdqu xmm8, XMMWORD PTR [rsp+576]
    vmovdqu xmm9, XMMWORD PTR [rsp+592]
    vmovdqu xmm10, XMMWORD PTR [rsp+608]
    vmovdqu xmm11, XMMWORD PTR [rsp+624]
    vmovdqu xmm12, XMMWORD PTR [rsp+640]
    vmovdqu xmm13, XMMWORD PTR [rsp+656]
    vmovdqu xmm14, XMMWORD PTR [rsp+672]
    vmovdqu xmm15, XMMWORD PTR [rsp+688]
    vzeroupper
    add rsp, 704
    ret
chacha_bulk ENDP

; RFC 8439 authentication for one-shot ChaCha20-Poly1305.
; Both segments are padded to whole blocks. The accumulator occupies
; r8 (low), r9 (middle) and r10 (top). The clamped high key limb r12
; is a multiple of four, so r13 = 5 * (r12 / 4) folds its contribution
; at bit 128. The top limb is at most four after folding and six before
; multiplication. Both key limbs are below 2^60.
CCP_MUL MACRO
    mov rax, r8
    mul r11
    mov r14, rax
    mov r15, rdx
    mov rax, r9
    mul r13
    add r14, rax
    adc r15, rdx
    mov rbx, r10
    imul rbx, r11
    imul r10, r13
    add r15, r10
    mov rax, r8
    mul r12
    add r15, rax
    adc rbx, rdx
    mov rax, r9
    mul r11
    add r15, rax
    adc rbx, rdx

    mov r10, rbx
    and r10d, 3
    shr rbx, 2
    lea rax, [rbx+rbx*4]
    mov r8, r14
    mov r9, r15
    add r8, rax
    adc r9, 0
    adc r10, 0
ENDM

CCP_BLOCK MACRO
    add r8, QWORD PTR [rsi]
    adc r9, QWORD PTR [rsi+8]
    adc r10, 1
    CCP_MUL
    add rsi, 16
ENDM

; Read exactly ecx bytes from rsi. Only the public length selects a path.
CCP_SEGMENT MACRO
    LOCAL ccp_loop, ccp_tail, ccp_five, ccp_thirteen, ccp_add, ccp_done
    cmp ecx, 16
    jb ccp_tail
    ALIGN 16
ccp_loop:
    CCP_BLOCK
    sub ecx, 16
    cmp ecx, 16
    jae ccp_loop
ccp_tail:
    test ecx, ecx
    jz ccp_done
    cmp ecx, 5
    je ccp_five
    cmp ecx, 13
    je ccp_thirteen
    pxor xmm5, xmm5
    movdqu XMMWORD PTR [rsp], xmm5
    mov rdi, rsp
    rep movsb
    mov rax, QWORD PTR [rsp]
    mov rdx, QWORD PTR [rsp+8]
    jmp ccp_add
ccp_five:
    movzx eax, BYTE PTR [rsi+4]
    shl rax, 32
    mov edx, DWORD PTR [rsi]
    or rax, rdx
    xor edx, edx
    jmp ccp_add
ccp_thirteen:
    movzx edx, BYTE PTR [rsi+12]
    shl rdx, 32
    mov eax, DWORD PTR [rsi+8]
    or rdx, rax
    mov rax, QWORD PTR [rsi]
ccp_add:
    add r8, rax
    adc r9, rdx
    adc r10, 1
    CCP_MUL
ccp_done:
ENDM

; __m128i sharkssl_ccp_tag_x64(const U8 key[32], const U8 *aad, U32 aadlen,
;                             const U8 *data, U32 len, SharkSslCcpJob *job);
; A null job needs only baseline x64. With a job, the caller guarantees AVX2
; and at least one group of 512 bytes. Keep the wide register saves in the
; bulk routine. The scalar tail reuses the call's shadow space.
CCP_FRAME_BYTES EQU 64
CCP_LEN_OFFSET  EQU 40 + 7*8 + CCP_FRAME_BYTES
CCP_JOB_OFFSET  EQU CCP_LEN_OFFSET + 8
ALIGN 16
PUBLIC sharkssl_ccp_tag_x64
sharkssl_ccp_tag_x64 PROC FRAME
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
    sub rsp, CCP_FRAME_BYTES
    .allocstack CCP_FRAME_BYTES
    .endprolog

    movdqu xmm0, XMMWORD PTR [rcx+16]
    movq xmm1, r9
    movd xmm2, r8d
    movd xmm3, DWORD PTR [rsp+CCP_LEN_OFFSET]
    mov rsi, rdx
    mov r11, 0ffffffc0fffffffh
    mov r12, 0ffffffc0ffffffch
    and r11, QWORD PTR [rcx]
    and r12, QWORD PTR [rcx+8]
    mov r13, r12
    shr r13, 2
    add r13, r12
    mov ecx, r8d
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    CCP_SEGMENT
    movq rsi, xmm1
    movd ecx, xmm3
    mov rdi, QWORD PTR [rsp+CCP_JOB_OFFSET]
    test rdi, rdi
    jz ccp_scalar

    ; Preserve the tag pad, AAD length and remaining ciphertext length.
    movdqu XMMWORD PTR [rsp+32], xmm0
    movd DWORD PTR [rsp+48], xmm2
    mov eax, DWORD PTR [rdi+80]
    shl eax, 9
    sub ecx, eax
    mov DWORD PTR [rsp+52], ecx
    ; Do not spill intermediate products in the callee's register saves.
    xor ebx, ebx
    xor r14d, r14d
    xor r15d, r15d
    call ccp_bulk
    mov rsi, rax
    movdqu xmm0, XMMWORD PTR [rsp+32]
    movdqu XMMWORD PTR [rsp+32], xmm1  ; cleared by ccp_bulk
    movd xmm2, DWORD PTR [rsp+48]
    movd xmm3, DWORD PTR [rsp+CCP_LEN_OFFSET]
    mov ecx, DWORD PTR [rsp+52]
ccp_scalar:
    CCP_SEGMENT
    movd eax, xmm2
    movd edx, xmm3
    add r8, rax
    adc r9, rdx
    adc r10, 1
    CCP_MUL

    ; Select h or h - (2^130 - 5) with a carry mask, then add the pad.
    mov rax, r8
    mov rdx, r9
    add rax, 5
    adc rdx, 0
    adc r10, 0
    shr r10, 2
    neg r10
    xor rax, r8
    xor rdx, r9
    and rax, r10
    and rdx, r10
    xor rax, r8
    xor rdx, r9
    movq r8, xmm0
    psrldq xmm0, 8
    movq r9, xmm0
    add rax, r8
    adc rdx, r9
    movq xmm0, rax
    movq xmm1, rdx
    punpcklqdq xmm0, xmm1
    pxor xmm1, xmm1
    movdqu XMMWORD PTR [rsp], xmm1
    xor eax, eax
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d
    add rsp, CCP_FRAME_BYTES
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    ret
sharkssl_ccp_tag_x64 ENDP

; Interleave eight ChaCha20 blocks with 32 Poly1305 blocks per group.
; rdi points to SharkSslCcpJob (cipher, src, dst, groups), rsi to the
; ciphertext. r8..r10 hold the running accumulator and r11..r13 the
; clamped key and folded coefficient. Return the next ciphertext address
; in rax with the accumulator updated and xmm1 cleared.
; The spill layout is the same as chacha_bulk, plus eight alignment bytes.
CCP_BULK_BYTES EQU 712
ALIGN 16
ccp_bulk PROC PRIVATE FRAME
    push rbx
    .pushreg rbx
    push rsi
    .pushreg rsi
    push r14
    .pushreg r14
    push r15
    .pushreg r15
    sub rsp, CCP_BULK_BYTES
    .allocstack CCP_BULK_BYTES
IRP i, <6,7,8,9,10,11,12,13,14,15>
    vmovdqu XMMWORD PTR [rsp+544+16*(i-6)], xmm&i
    .savexmm128 xmm&i, 544+16*(i-6)
ENDM
    .endprolog

    ALIGN 16
ccp_group:
IRP i, <0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15>
    vpbroadcastd ymm&i, DWORD PTR [rdi+4*i]
ENDM
    vpaddd ymm12, ymm12, YMMWORD PTR [chacha_counter_increment]
IRP i, <0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15>
    vmovdqu YMMWORD PTR [rsp+32*i], ymm&i
ENDM

    mov ecx, 5
    ALIGN 16
ccp_round:
    REPT 2
        CHACHA_QR4 4,5,6,7, 8,9,10,11, 12,13,14,15
        CCP_BLOCK
        CCP_BLOCK
        CHACHA_QR4 5,6,7,4, 10,11,8,9, 15,12,13,14
        CCP_BLOCK
    ENDM
    dec ecx
    jnz ccp_round
    CCP_BLOCK
IRP i, <0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15>
    vpaddd ymm&i, ymm&i, YMMWORD PTR [rsp+32*i]
    vmovdqu YMMWORD PTR [rsp+32*i], ymm&i
ENDM
    CCP_BLOCK
IRP i, <0,1,2,3>
    CHACHA_TRANSPOSE_GROUP i
ENDM

    ; The shared emit macro uses r8 for output, so save the low limb.
    mov rax, r8
    mov rdx, QWORD PTR [rdi+64]
    mov r8, QWORD PTR [rdi+72]
IRP i, <0,1,2,3>
    CHACHA_EMIT_BLOCK i
ENDM
    mov r8, rax
    add QWORD PTR [rdi+64], 512
    add QWORD PTR [rdi+72], 512
    add DWORD PTR [rdi+48], 8
    sub DWORD PTR [rdi+80], 1
    jnz ccp_group

    mov rax, rsi
    vzeroall
IRP off, <0,32,64,96,128,160,192,224,256,288,320,352,384,416,448,480,512>
    vmovdqu YMMWORD PTR [rsp+off], ymm0
ENDM
IRP i, <6,7,8,9,10,11,12,13,14,15>
    vmovdqu xmm&i, XMMWORD PTR [rsp+544+16*(i-6)]
ENDM
    add rsp, CCP_BULK_BYTES
    pop r15
    pop r14
    pop rsi
    pop rbx
    ret
ccp_bulk ENDP

END
