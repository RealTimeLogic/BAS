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
 *   $Id: SharkSslCrypto_X64_AVX2.S 7260 2026-12-26 11:34:48Z gianluca $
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

/*  SharkSSL ChaCha20 AVX2 backend for x86-64 ELF/GAS. */

/*  SharkSslCrypto.c dispatches to this kernel only after a CPUID probe */
/*  reports AVX2, OSXSAVE and XMM/YMM state support. */

/*  U32 sharkssl_chacha_crypt_avx2(SharkSslChaChaCtx *ctx, const U8 *input, */
/*                                 U8 *output, U32 len); */
/*    Processes all len bytes and returns len. Eight-block batches use YMM */
/*    registers; short messages and remainders use a single block in XMM registers. */
/*    Input and output may alias. */


.section .rodata
.balign 16
chacha_counter_increment: .long 0, 1, 2, 3, 4, 5, 6, 7
chacha_rol16_shuf: .byte 2,3,0,1, 6,7,4,5, 10,11,8,9, 14,15,12,13
.byte 2,3,0,1, 6,7,4,5, 10,11,8,9, 14,15,12,13
chacha_rol8_shuf: .byte 3,0,1,2, 7,4,5,6, 11,8,9,10, 15,12,13,14
.byte 3,0,1,2, 7,4,5,6, 11,8,9,10, 15,12,13,14

.text

/*  Rotate ymm&reg left by 16 or 8 bits: byte shuffles, no temp register. */
.macro CHACHA_ROT16 reg
    vpshufb ymm\reg, ymm\reg, YMMWORD PTR [rip+chacha_rol16_shuf]
.endm

.macro CHACHA_ROT8 reg
    vpshufb ymm\reg, ymm\reg, YMMWORD PTR [rip+chacha_rol8_shuf]
.endm

/*  Rotate four independent B words with one saved helper for the whole group. */
/*  The fused loop uses YMM0. The pure loop saves YMM2 earlier for the shuffle mask. */
.macro CHACHA_ROT4 b0, b1, b2, b3, n, tmp
    .if !\tmp
    vmovdqu YMMWORD PTR [rsp+512], ymm\tmp
    .endif
    vpslld ymm\tmp, ymm\b0, \n
    vpsrld ymm\b0, ymm\b0, (32 - \n)
    vpor ymm\b0, ymm\b0, ymm\tmp
    vpslld ymm\tmp, ymm\b1, \n
    vpsrld ymm\b1, ymm\b1, (32 - \n)
    vpor ymm\b1, ymm\b1, ymm\tmp
    vpslld ymm\tmp, ymm\b2, \n
    vpsrld ymm\b2, ymm\b2, (32 - \n)
    vpor ymm\b2, ymm\b2, ymm\tmp
    vpslld ymm\tmp, ymm\b3, \n
    vpsrld ymm\b3, ymm\b3, (32 - \n)
    vpor ymm\b3, ymm\b3, ymm\tmp
    vmovdqu ymm\tmp, YMMWORD PTR [rsp+512]
.endm

/*  Execute each phase of four independent quarter-rounds before moving on. */
.macro CHACHA_QR4 b0, b1, b2, b3, c0, c1, c2, c3, d0, d1, d2, d3, tmp=0
    vpaddd ymm0, ymm0, ymm\b0
    vpaddd ymm1, ymm1, ymm\b1
    vpaddd ymm2, ymm2, ymm\b2
    vpaddd ymm3, ymm3, ymm\b3
    vpxor ymm\d0, ymm\d0, ymm0
    vpxor ymm\d1, ymm\d1, ymm1
    vpxor ymm\d2, ymm\d2, ymm2
    vpxor ymm\d3, ymm\d3, ymm3
    .if \tmp
    vmovdqu YMMWORD PTR [rsp+512], ymm\tmp
    vmovdqu ymm\tmp, YMMWORD PTR [rip+chacha_rol16_shuf]
    vpshufb ymm\d0, ymm\d0, ymm\tmp
    vpshufb ymm\d1, ymm\d1, ymm\tmp
    vpshufb ymm\d2, ymm\d2, ymm\tmp
    vpshufb ymm\d3, ymm\d3, ymm\tmp
    .else
    CHACHA_ROT16 \d0
    CHACHA_ROT16 \d1
    CHACHA_ROT16 \d2
    CHACHA_ROT16 \d3
    .endif
    vpaddd ymm\c0, ymm\c0, ymm\d0
    vpaddd ymm\c1, ymm\c1, ymm\d1
    vpaddd ymm\c2, ymm\c2, ymm\d2
    vpaddd ymm\c3, ymm\c3, ymm\d3
    vpxor ymm\b0, ymm\b0, ymm\c0
    vpxor ymm\b1, ymm\b1, ymm\c1
    vpxor ymm\b2, ymm\b2, ymm\c2
    vpxor ymm\b3, ymm\b3, ymm\c3
    CHACHA_ROT4 \b0, \b1, \b2, \b3, 12, \tmp
    vpaddd ymm0, ymm0, ymm\b0
    vpaddd ymm1, ymm1, ymm\b1
    vpaddd ymm2, ymm2, ymm\b2
    vpaddd ymm3, ymm3, ymm\b3
    vpxor ymm\d0, ymm\d0, ymm0
    vpxor ymm\d1, ymm\d1, ymm1
    vpxor ymm\d2, ymm\d2, ymm2
    vpxor ymm\d3, ymm\d3, ymm3
    .if \tmp
    vmovdqu YMMWORD PTR [rsp+512], ymm\tmp
    vmovdqu ymm\tmp, YMMWORD PTR [rip+chacha_rol8_shuf]
    vpshufb ymm\d0, ymm\d0, ymm\tmp
    vpshufb ymm\d1, ymm\d1, ymm\tmp
    vpshufb ymm\d2, ymm\d2, ymm\tmp
    vpshufb ymm\d3, ymm\d3, ymm\tmp
    .else
    CHACHA_ROT8 \d0
    CHACHA_ROT8 \d1
    CHACHA_ROT8 \d2
    CHACHA_ROT8 \d3
    .endif
    vpaddd ymm\c0, ymm\c0, ymm\d0
    vpaddd ymm\c1, ymm\c1, ymm\d1
    vpaddd ymm\c2, ymm\c2, ymm\d2
    vpaddd ymm\c3, ymm\c3, ymm\d3
    vpxor ymm\b0, ymm\b0, ymm\c0
    vpxor ymm\b1, ymm\b1, ymm\c1
    vpxor ymm\b2, ymm\b2, ymm\c2
    vpxor ymm\b3, ymm\b3, ymm\c3
    CHACHA_ROT4 \b0, \b1, \b2, \b3, 7, \tmp
.endm

.macro CHACHA_DOUBLE_ROUND
    CHACHA_QR4 4,5,6,7, 8,9,10,11, 12,13,14,15, 2
    CHACHA_QR4 5,6,7,4, 10,11,8,9, 15,12,13,14, 2
.endm

/*  Transpose word group g (words 4g..4g+3, word-major across 8 blocks). */
/*  Inputs are read from the spill slots; results are stored back so that */
/*  slot [rsp+128*g+32*k] holds words 4g..4g+3 of block k in the low half */
/*  and of block k+4 in the high half. */
.macro CHACHA_TRANSPOSE_GROUP g
    vmovdqu ymm0, YMMWORD PTR [rsp+128*(\g)+0]
    vmovdqu ymm1, YMMWORD PTR [rsp+128*(\g)+32]
    vmovdqu ymm2, YMMWORD PTR [rsp+128*(\g)+64]
    vmovdqu ymm3, YMMWORD PTR [rsp+128*(\g)+96]
    vpunpckldq ymm4, ymm0, ymm1
    vpunpckhdq ymm5, ymm0, ymm1
    vpunpckldq ymm6, ymm2, ymm3
    vpunpckhdq ymm7, ymm2, ymm3
    vpunpcklqdq ymm8, ymm4, ymm6
    vpunpckhqdq ymm9, ymm4, ymm6
    vpunpcklqdq ymm10, ymm5, ymm7
    vpunpckhqdq ymm11, ymm5, ymm7
    vmovdqu YMMWORD PTR [rsp+128*(\g)+0], ymm8
    vmovdqu YMMWORD PTR [rsp+128*(\g)+32], ymm9
    vmovdqu YMMWORD PTR [rsp+128*(\g)+64], ymm10
    vmovdqu YMMWORD PTR [rsp+128*(\g)+96], ymm11
.endm

/*  Emit blocks k and k+4 from the transposed spill layout. rdx=input, */
/*  r8=output. Slots [rsp+32*k], [rsp+128+32*k], [rsp+256+32*k], */
/*  [rsp+384+32*k] hold word groups 0..3 of block k (low) and k+4 (high). */
.macro CHACHA_EMIT_BLOCK k
    vmovdqu ymm0, YMMWORD PTR [rsp+32*\k]
    vmovdqu ymm1, YMMWORD PTR [rsp+128+32*\k]
    vmovdqu ymm2, YMMWORD PTR [rsp+256+32*\k]
    vmovdqu ymm3, YMMWORD PTR [rsp+384+32*\k]
    vperm2i128 ymm4, ymm0, ymm1, 0x20
    vperm2i128 ymm5, ymm2, ymm3, 0x20
    vperm2i128 ymm6, ymm0, ymm1, 0x31
    vperm2i128 ymm7, ymm2, ymm3, 0x31
    vmovdqu ymm0, YMMWORD PTR [rdx+64*\k]
    vpxor ymm4, ymm4, ymm0
    vmovdqu YMMWORD PTR [r8+64*\k], ymm4
    vmovdqu ymm0, YMMWORD PTR [rdx+64*\k+32]
    vpxor ymm5, ymm5, ymm0
    vmovdqu YMMWORD PTR [r8+64*\k+32], ymm5
    vmovdqu ymm0, YMMWORD PTR [rdx+256+64*\k]
    vpxor ymm6, ymm6, ymm0
    vmovdqu YMMWORD PTR [r8+256+64*\k], ymm6
    vmovdqu ymm0, YMMWORD PTR [rdx+256+64*\k+32]
    vpxor ymm7, ymm7, ymm0
    vmovdqu YMMWORD PTR [r8+256+64*\k+32], ymm7
.endm

/*  ymm0..ymm15 hold the 16 ChaCha words across 8 blocks: lane j of ymm_i is */
/*  word i of block j. Stack layout after the prologue: */
/*    [rsp+0..512)    16 x 32-byte spill slots, i at [rsp+32*i] */
/*    [rsp+512..544)  rotate scratch slot */
/*  All XMM and YMM registers are caller-saved on SysV. */
/*  [rsp+32*i] first holds the original state word i, then the final */
/*  keystream word i during the transpose. */

/*  Public dispatcher and short-block path use only volatile registers. The */
/*  72-byte frame supplies shadow space for the bulk call, a 64-byte tail buffer, */
/*  and the original length at +64. No nonvolatile XMM saves on short calls. */
.globl sharkssl_chacha_crypt_avx2
.type sharkssl_chacha_crypt_avx2, @function
sharkssl_chacha_crypt_avx2:
.cfi_startproc
    sub rsp, 40
.cfi_adjust_cfa_offset 40
    mov r10, rcx
    mov r11, rdx
    mov rcx, rdi
    mov rdx, rsi
    mov r8, r11
    mov r9, r10
    call .Lsharkssl_chacha_crypt_avx2
    add rsp, 40
.cfi_adjust_cfa_offset -40
    ret
.cfi_endproc
.size sharkssl_chacha_crypt_avx2, .-sharkssl_chacha_crypt_avx2
.type .Lsharkssl_chacha_crypt_avx2, @function
.Lsharkssl_chacha_crypt_avx2:
.cfi_startproc
    sub rsp, 72
.cfi_adjust_cfa_offset 72
    mov DWORD PTR [rsp+64], r9d
    cmp r9d, 512
    jb small_dispatch
    call .Lchacha_bulk
    small_dispatch:
    test r9d, r9d
    jz small_done
/*  Four rows stay in xmm0-3 for all rounds; xmm4 supplies rotate scratch. */
    small_block:
    vmovdqu xmm0, XMMWORD PTR [rcx+0]
    vmovdqu xmm1, XMMWORD PTR [rcx+16]
    vmovdqu xmm2, XMMWORD PTR [rcx+32]
    vmovdqu xmm3, XMMWORD PTR [rcx+48]
    mov r10d, 10
    small_round:
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [rip+chacha_rol16_shuf]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 12
    vpsrld xmm1, xmm1, 20
    vpor xmm1, xmm1, xmm4
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [rip+chacha_rol8_shuf]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 7
    vpsrld xmm1, xmm1, 25
    vpor xmm1, xmm1, xmm4
    vpshufd xmm1, xmm1, 0x39
    vpshufd xmm2, xmm2, 0x4E
    vpshufd xmm3, xmm3, 0x93
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [rip+chacha_rol16_shuf]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 12
    vpsrld xmm1, xmm1, 20
    vpor xmm1, xmm1, xmm4
    vpaddd xmm0, xmm0, xmm1
    vpxor xmm3, xmm3, xmm0
    vpshufb xmm3, xmm3, XMMWORD PTR [rip+chacha_rol8_shuf]
    vpaddd xmm2, xmm2, xmm3
    vpxor xmm1, xmm1, xmm2
    vpslld xmm4, xmm1, 7
    vpsrld xmm1, xmm1, 25
    vpor xmm1, xmm1, xmm4
    vpshufd xmm1, xmm1, 0x93
    vpshufd xmm2, xmm2, 0x4E
    vpshufd xmm3, xmm3, 0x39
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
/*  Wipe the tail keystream; SysV keeps no vector register, so clear all. */
    vpxor xmm0, xmm0, xmm0
    vmovdqu YMMWORD PTR [rsp+0], ymm0
    vmovdqu YMMWORD PTR [rsp+32], ymm0
    vzeroall
    add rsp, 72
.cfi_adjust_cfa_offset -72
    ret
.cfi_endproc
.size .Lsharkssl_chacha_crypt_avx2, .-.Lsharkssl_chacha_crypt_avx2

/* Transpose four words per block in place using four temporary registers. */
.macro CHACHA_LANES a,b,c,d, t,u,v,w
    vpunpckldq ymm\t, ymm\a, ymm\b
    vpunpckhdq ymm\u, ymm\a, ymm\b
    vpunpckldq ymm\v, ymm\c, ymm\d
    vpunpckhdq ymm\w, ymm\c, ymm\d
    vpunpcklqdq ymm\a, ymm\t, ymm\v
    vpunpckhqdq ymm\b, ymm\t, ymm\v
    vpunpcklqdq ymm\c, ymm\u, ymm\w
    vpunpckhqdq ymm\d, ymm\u, ymm\w
.endm

/* Emit one half of blocks k and k+4 at the requested byte offset. */
.macro CHACHA_HALF a,b, t,u, offset
    vperm2i128 ymm\t, ymm\a, ymm\b, 0x20
    vperm2i128 ymm\u, ymm\a, ymm\b, 0x31
    vpxor ymm\t, ymm\t, YMMWORD PTR [rdx+\offset]
    vmovdqu YMMWORD PTR [r8+\offset], ymm\t
    vpxor ymm\u, ymm\u, YMMWORD PTR [rdx+256+\offset]
    vmovdqu YMMWORD PTR [r8+256+\offset], ymm\u
.endm

.type .Lchacha_bulk, @function
.Lchacha_bulk:
.cfi_startproc
    push rbp
.cfi_adjust_cfa_offset 8
.cfi_offset rbp,-16
    mov rbp, rsp
.cfi_def_cfa_register rbp
    and rsp, -32
    sub rsp, 544

    xor eax, eax
    cmp r9d, 512
    jb chacha_done

    /* Keep the broadcast constants and key across all batches. */
    .irp i,0,1,2,3,4,5,6,7,8,9,10,11
        vpbroadcastd ymm\i, DWORD PTR [rcx+4*\i]
        vmovdqu YMMWORD PTR [rsp+32*\i], ymm\i
    .endr

    jmp .Lchacha_first
.p2align 5
    chacha_loop:
    .irp i,0,1,2,3,4,5,6,7,8,9,10,11
        vmovdqu ymm\i, YMMWORD PTR [rsp+32*\i]
    .endr
.Lchacha_first:
    vpbroadcastd ymm12, DWORD PTR [rcx+48]
    vpaddd ymm12, ymm12, YMMWORD PTR [rip+chacha_counter_increment]
    vmovdqu YMMWORD PTR [rsp+384], ymm12
    vpbroadcastd ymm13, DWORD PTR [rcx+52]
/*  Usually no lane wraps the low counter word. For the last seven */
/*  starting values, propagate each lane's carry into state word 13, */
/*  matching the existing portable 64-bit counter convention. */
    cmp DWORD PTR [rcx+48], 0x0fffffff8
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

    /* Run one double round per iteration. */
    mov r11d, 10
.p2align 6
.Lchacha_pair:
    CHACHA_DOUBLE_ROUND
    dec r11d
    jnz .Lchacha_pair

/*  Add the original state, counter included. */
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

    /* Spill only the last four words. Reuse emitted registers for the second half. */
    .irp i,12,13,14,15
        vmovdqu YMMWORD PTR [rsp+32*\i], ymm\i
    .endr
    CHACHA_LANES 0,1,2,3, 12,13,14,15
    CHACHA_LANES 4,5,6,7, 12,13,14,15
    CHACHA_HALF 0,4, 12,13, 0
    CHACHA_HALF 1,5, 12,13, 64
    CHACHA_HALF 2,6, 12,13, 128
    CHACHA_HALF 3,7, 12,13, 192

    .irp i,12,13,14,15
        vmovdqu ymm\i, YMMWORD PTR [rsp+32*\i]
    .endr
    CHACHA_LANES 8,9,10,11, 0,1,2,3
    CHACHA_LANES 12,13,14,15, 0,1,2,3
    CHACHA_HALF 8,12, 0,1, 32
    CHACHA_HALF 9,13, 0,1, 96
    CHACHA_HALF 10,14, 0,1, 160
    CHACHA_HALF 11,15, 0,1, 224

/*  Advance the 64-bit block counter at ctx->state[12..13]. */
    add DWORD PTR [rcx+48], 8
    adc DWORD PTR [rcx+52], 0

    add rdx, 512
    add r8, 512
    add eax, 512
    sub r9d, 512
    cmp r9d, 512
    jae chacha_loop

    chacha_done:
/*  Wipe the state, keystream and rotate scratch slots. */
    vzeroall
.irp off, 0,32,64,96,128,160,192,224,256,288,320,352,384,416,448,480,512
    vmovdqu YMMWORD PTR [rsp+\off], ymm0
.endr
    mov rsp, rbp
    pop rbp
.cfi_def_cfa rsp,8
.cfi_restore rbp
    ret
.cfi_endproc
.size .Lchacha_bulk, .-.Lchacha_bulk


/* RFC 8439 always pads the input segments to full 16-byte blocks.
 * r8:r9:r10 are the low, middle and top limbs. Clamping makes r1 a
 * multiple of four. Its coefficient at bit 128 becomes 5 * (r1 / 4).
 * The top limb is at most four after folding and six before multiplication.
 * With both key limbs below 2^60 all intermediate sums fit their registers. */
.macro CCP_MUL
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
    lea rax, [rbx+4*rbx]
    mov r8, r14
    mov r9, r15
    add r8, rax
    adc r9, 0
    adc r10, 0
.endm

/* Process one public-length segment, reading only its available bytes. */
.macro CCP_SEGMENT
    cmp ecx, 16
    jb .Lccp_tail\@
.p2align 4
.Lccp_loop\@:
    add r8, QWORD PTR [rsi]
    adc r9, QWORD PTR [rsi+8]
    adc r10, 1
    CCP_MUL
    add rsi, 16
    sub ecx, 16
    cmp ecx, 16
    jae .Lccp_loop\@
.Lccp_tail\@:
    test ecx, ecx
    jz .Lccp_done\@
    cmp ecx, 5
    je .Lccp_five\@
    cmp ecx, 13
    je .Lccp_thirteen\@
    pxor xmm5, xmm5
    movdqu XMMWORD PTR [rsp], xmm5
    mov rdi, rsp
    rep movsb
    mov rax, QWORD PTR [rsp]
    mov rdx, QWORD PTR [rsp+8]
    jmp .Lccp_add\@
.Lccp_five\@:
    movzx eax, BYTE PTR [rsi+4]
    shl rax, 32
    mov edx, DWORD PTR [rsi]
    or rax, rdx
    xor edx, edx
    jmp .Lccp_add\@
.Lccp_thirteen\@:
    movzx edx, BYTE PTR [rsi+12]
    shl rdx, 32
    mov eax, DWORD PTR [rsi+8]
    or rdx, rax
    mov rax, QWORD PTR [rsi]
.Lccp_add\@:
    add r8, rax
    adc r9, rdx
    adc r10, 1
    CCP_MUL
.Lccp_done\@:
.endm

.macro CCP_BLOCK
    add r8, QWORD PTR [rsi]
    adc r9, QWORD PTR [rsi+8]
    adc r10, 1
    CCP_MUL
    add rsi, 16
.endm

/* SysV: key, AAD, AAD length, ciphertext, ciphertext length, optional job.
 * Return the tag in XMM0. A null job needs only scalar integer and SSE2
 * instructions. The caller checks AVX2 support before passing a job.
 * [rsp..rsp+543] is the usual ChaCha spill area, also used to pad a
 * partial MAC block. Above it are the job, pad and public lengths. */
/* Keep the original alignment of the fused entry point. */
.p2align 5
.skip 16,0x90
.globl sharkssl_ccp_tag_x64
.type sharkssl_ccp_tag_x64, @function
sharkssl_ccp_tag_x64:
.cfi_startproc
    push rbx
.cfi_adjust_cfa_offset 8
.cfi_offset rbx, -16
    push r12
.cfi_adjust_cfa_offset 8
.cfi_offset r12, -24
    push r13
.cfi_adjust_cfa_offset 8
.cfi_offset r13, -32
    push r14
.cfi_adjust_cfa_offset 8
.cfi_offset r14, -40
    push r15
.cfi_adjust_cfa_offset 8
.cfi_offset r15, -48
    sub rsp, 592
.cfi_adjust_cfa_offset 592
    mov QWORD PTR [rsp+544], r9

    movdqu xmm0, XMMWORD PTR [rdi+16]
    movq xmm1, rcx
    movd xmm2, edx
    movd xmm3, r8d
    mov ecx, edx
    movabs r11, 0x0ffffffc0fffffff
    movabs r12, 0x0ffffffc0ffffffc
    and r11, QWORD PTR [rdi]
    and r12, QWORD PTR [rdi+8]
    mov r13, r12
    shr r13, 2
    add r13, r12
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    CCP_SEGMENT
    movq rsi, xmm1
    movd ecx, xmm3
    mov rdi, QWORD PTR [rsp+544]
    test rdi, rdi
    jz .Lccp_scalar
    movdqu XMMWORD PTR [rsp+560], xmm0
    movd DWORD PTR [rsp+576], xmm2
    movd DWORD PTR [rsp+580], xmm3
    mov DWORD PTR [rsp+584], ecx
.p2align 5
.Lccp_group:
    .irp i,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
        vpbroadcastd ymm\i, DWORD PTR [rdi+4*\i]
    .endr
    vpaddd ymm12, ymm12, YMMWORD PTR [rip+chacha_counter_increment]
    .irp i,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
        vmovdqu YMMWORD PTR [rsp+32*\i], ymm\i
    .endr
    /* Ten double rounds overlap 30 MAC blocks. Fold the last two blocks
     * during feed-forward, before emitting any ciphertext for this group. */
    mov ecx, 5
.p2align 5
.Lccp_round:
    .rept 2
        CHACHA_QR4 4,5,6,7, 8,9,10,11, 12,13,14,15
        CCP_BLOCK
        CCP_BLOCK
        CHACHA_QR4 5,6,7,4, 10,11,8,9, 15,12,13,14
        CCP_BLOCK
    .endr
    dec ecx
    jnz .Lccp_round
    CCP_BLOCK
    .irp i,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
        vpaddd ymm\i, ymm\i, YMMWORD PTR [rsp+32*\i]
        vmovdqu YMMWORD PTR [rsp+32*\i], ymm\i
    .endr
    CCP_BLOCK
    .irp i,0,1,2,3
        CHACHA_TRANSPOSE_GROUP \i
    .endr
    /* Preserve the low limb while CHACHA_EMIT_BLOCK uses r8 for output. */
    mov rax, r8
    mov rdx, QWORD PTR [rdi+64]
    mov r8, QWORD PTR [rdi+72]
    .irp i,0,1,2,3
        CHACHA_EMIT_BLOCK \i
    .endr
    mov r8, rax
    add QWORD PTR [rdi+64], 512
    add QWORD PTR [rdi+72], 512
    add DWORD PTR [rdi+48], 8
    sub DWORD PTR [rsp+584], 512
    sub DWORD PTR [rdi+80], 1
    jnz .Lccp_group
    vzeroall
    .irp i,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16
        vmovdqu YMMWORD PTR [rsp+32*\i], ymm0
    .endr
    movdqu xmm0, XMMWORD PTR [rsp+560]
    movdqu XMMWORD PTR [rsp+560], xmm1
    movd xmm2, DWORD PTR [rsp+576]
    movd xmm3, DWORD PTR [rsp+580]
    mov ecx, DWORD PTR [rsp+584]
.Lccp_scalar:
    CCP_SEGMENT
    movd eax, xmm2
    movd edx, xmm3
    add r8, rax
    adc r9, rdx
    adc r10, 1
    CCP_MUL

    /* Select h or h - (2^130 - 5) with a carry mask, then add the pad. */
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
    add rsp, 592
.cfi_adjust_cfa_offset -592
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
    pop rbx
.cfi_adjust_cfa_offset -8
.cfi_restore rbx
    ret
.cfi_endproc
.size sharkssl_ccp_tag_x64, .-sharkssl_ccp_tag_x64

.section .note.GNU-stack,"",@progbits
