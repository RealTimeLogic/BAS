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
 *   $Id: SharkSslCrypto_X64_Poly1305.S 7266 2026-12-28 09:56:55Z gianluca $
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

/* Linux x86-64 ELF/GAS port of the corresponding X64_MSVC file. */
.intel_syntax noprefix

/*  SharkSSL Poly1305 AVX2 backend for x86-64 ELF/GAS. */

/*  SharkSslCrypto.c dispatches to this kernel only after a CPUID probe */
/*  reports AVX2, OSXSAVE and XMM/YMM state support. */

/*  U32 sharkssl_poly1305_process_avx2(SharkSslPoly1305Ctx *ctx, */
/*                                     const U8 *msg, U32 msg_len); */
/*    Processes the largest multiple of 64 bytes in msg_len (msg_len >= 64) */
/*    and returns the byte count. Every processed block adds the hibit */
/*    (ctx->flag * 2^128). The accumulator is stored back in the portable */
/*    C format (five 32-bit limbs) so the caller can finish the remainder. */

/**
 * Four 16-byte blocks per group in lane order 0, 2, 1, 3. For successive
 * groups A and B the accumulator becomes (h + A) * r^8 + B * r^4.
 * A single interior group uses (h + A) * r^4. The last group uses
 * weights [r^4,r^2,r^3,r] before summing and normalizing the lanes.
 */

.equ POLY_FRAME_BYTES, 800

.section .rodata
.balign 16
poly_mask26: .quad 0x03ffffff, 0x03ffffff, 0x03ffffff, 0x03ffffff

.text

/*  h in ymm0..ymm4; powers addresses five vectors of 26-bit key limbs. */
/*  Default power storage is [rsp+160+32k] (k=0..4). */
/*  Clobbers ymm5..ymm15. Result (normalized 26-bit limbs) in ymm5..ymm9. */
.macro POLY_MUL powers=rsp+160
    vpmuludq ymm5, ymm0, YMMWORD PTR [\powers+0]
    vpmuludq ymm6, ymm0, YMMWORD PTR [\powers+32]
    vpmuludq ymm14, ymm1, YMMWORD PTR [\powers+0]
    vpaddq ymm6, ymm6, ymm14
    vpmuludq ymm7, ymm0, YMMWORD PTR [\powers+64]
    vpmuludq ymm14, ymm1, YMMWORD PTR [\powers+32]
    vpaddq ymm7, ymm7, ymm14
    vpmuludq ymm14, ymm2, YMMWORD PTR [\powers+0]
    vpaddq ymm7, ymm7, ymm14
    vpmuludq ymm8, ymm0, YMMWORD PTR [\powers+96]
    vpmuludq ymm14, ymm1, YMMWORD PTR [\powers+64]
    vpaddq ymm8, ymm8, ymm14
    vpmuludq ymm14, ymm2, YMMWORD PTR [\powers+32]
    vpaddq ymm8, ymm8, ymm14
    vpmuludq ymm14, ymm3, YMMWORD PTR [\powers+0]
    vpaddq ymm8, ymm8, ymm14
    vpmuludq ymm9, ymm0, YMMWORD PTR [\powers+128]
    vpmuludq ymm14, ymm1, YMMWORD PTR [\powers+96]
    vpaddq ymm9, ymm9, ymm14
    vpmuludq ymm14, ymm2, YMMWORD PTR [\powers+64]
    vpaddq ymm9, ymm9, ymm14
    vpmuludq ymm14, ymm3, YMMWORD PTR [\powers+32]
    vpaddq ymm9, ymm9, ymm14
    vpmuludq ymm14, ymm4, YMMWORD PTR [\powers+0]
    vpaddq ymm9, ymm9, ymm14
    vpmuludq ymm10, ymm1, YMMWORD PTR [\powers+128]
    vpmuludq ymm14, ymm2, YMMWORD PTR [\powers+96]
    vpaddq ymm10, ymm10, ymm14
    vpmuludq ymm14, ymm3, YMMWORD PTR [\powers+64]
    vpaddq ymm10, ymm10, ymm14
    vpmuludq ymm14, ymm4, YMMWORD PTR [\powers+32]
    vpaddq ymm10, ymm10, ymm14
    vpmuludq ymm11, ymm2, YMMWORD PTR [\powers+128]
    vpmuludq ymm14, ymm3, YMMWORD PTR [\powers+96]
    vpaddq ymm11, ymm11, ymm14
    vpmuludq ymm14, ymm4, YMMWORD PTR [\powers+64]
    vpaddq ymm11, ymm11, ymm14
    vpmuludq ymm12, ymm3, YMMWORD PTR [\powers+128]
    vpmuludq ymm14, ymm4, YMMWORD PTR [\powers+96]
    vpaddq ymm12, ymm12, ymm14
    vpmuludq ymm13, ymm4, YMMWORD PTR [\powers+128]

/*  fold t5..t8 into t0..t3 (2^130 = 5), 5x = (x << 2) + x */
    vpsllq ymm14, ymm10, 2
    vpaddq ymm14, ymm14, ymm10
    vpaddq ymm5, ymm5, ymm14
    vpsllq ymm14, ymm11, 2
    vpaddq ymm14, ymm14, ymm11
    vpaddq ymm6, ymm6, ymm14
    vpsllq ymm14, ymm12, 2
    vpaddq ymm14, ymm14, ymm12
    vpaddq ymm7, ymm7, ymm14
    vpsllq ymm14, ymm13, 2
    vpaddq ymm14, ymm14, ymm13
    vpaddq ymm8, ymm8, ymm14

/*  carry t0..t4, then fold t4's overflow */
    vpsrlq ymm14, ymm5, 26
    vpand ymm5, ymm5, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm6, ymm6, ymm14
    vpsrlq ymm14, ymm6, 26
    vpand ymm6, ymm6, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm7, ymm7, ymm14
    vpsrlq ymm14, ymm7, 26
    vpand ymm7, ymm7, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm8, ymm8, ymm14
    vpsrlq ymm14, ymm8, 26
    vpand ymm8, ymm8, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm9, ymm9, ymm14
    vpsrlq ymm14, ymm9, 26
    vpand ymm9, ymm9, YMMWORD PTR [rip+poly_mask26]
    vpsllq ymm15, ymm14, 2
    vpaddq ymm15, ymm15, ymm14
    vpaddq ymm5, ymm5, ymm15

/*  final carry chain */
    vpsrlq ymm14, ymm5, 26
    vpand ymm5, ymm5, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm6, ymm6, ymm14
    vpsrlq ymm14, ymm6, 26
    vpand ymm6, ymm6, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm7, ymm7, ymm14
    vpsrlq ymm14, ymm7, 26
    vpand ymm7, ymm7, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm8, ymm8, ymm14
    vpsrlq ymm14, ymm8, 26
    vpand ymm8, ymm8, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm9, ymm9, ymm14
    vpsrlq ymm14, ymm9, 26
    vpand ymm9, ymm9, YMMWORD PTR [rip+poly_mask26]
    vpsllq ymm15, ymm14, 2
    vpaddq ymm15, ymm15, ymm14
    vpaddq ymm5, ymm5, ymm15
    vpsrlq ymm14, ymm5, 26
    vpand ymm5, ymm5, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm6, ymm6, ymm14
    vpsrlq ymm14, ymm6, 26
    vpand ymm6, ymm6, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm7, ymm7, ymm14
    vpsrlq ymm14, ymm7, 26
    vpand ymm7, ymm7, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm8, ymm8, ymm14
    vpsrlq ymm14, ymm8, 26
    vpand ymm8, ymm8, YMMWORD PTR [rip+poly_mask26]
    vpaddq ymm9, ymm9, ymm14
.endm

/*  Initialize one limb of the product, or add into the previous product. */
.macro POLY_FIRST dst, coeff, accumulate
    .if \accumulate
        vpmuludq ymm15, ymm0, ymm\coeff
        vpaddq ymm\dst, ymm\dst, ymm15
    .else
        vpmuludq ymm\dst, ymm0, ymm\coeff
    .endif
.endm

/**
 * Multiply four inputs (ymm0..4) by a broadcast power. Terms above
 * bit 129 use precomputed coefficients multiplied by five. Accumulate
 * into ymm5..9 without reducing between the two groups of four blocks.
 */
.macro POLY_PRODUCT power, folded, accumulate
    vmovdqu ymm10, YMMWORD PTR [rsp+\power+0]
    vmovdqu ymm11, YMMWORD PTR [rsp+\power+32]
    vmovdqu ymm12, YMMWORD PTR [rsp+\power+64]
    vmovdqu ymm13, YMMWORD PTR [rsp+\power+96]
    vmovdqu ymm14, YMMWORD PTR [rsp+\power+128]
    POLY_FIRST 5, 10, \accumulate
    vpmuludq ymm15, ymm1, YMMWORD PTR [rsp+\folded+96]
    vpaddq ymm5, ymm5, ymm15
    vpmuludq ymm15, ymm2, YMMWORD PTR [rsp+\folded+64]
    vpaddq ymm5, ymm5, ymm15
    vpmuludq ymm15, ymm3, YMMWORD PTR [rsp+\folded+32]
    vpaddq ymm5, ymm5, ymm15
    vpmuludq ymm15, ymm4, YMMWORD PTR [rsp+\folded+0]
    vpaddq ymm5, ymm5, ymm15
    POLY_FIRST 8, 13, \accumulate
    vpmuludq ymm15, ymm1, ymm12
    vpaddq ymm8, ymm8, ymm15
    vpmuludq ymm15, ymm2, ymm11
    vpaddq ymm8, ymm8, ymm15
    vpmuludq ymm15, ymm3, ymm10
    vpaddq ymm8, ymm8, ymm15
    vpmuludq ymm15, ymm4, YMMWORD PTR [rsp+\folded+96]
    vpaddq ymm8, ymm8, ymm15
    POLY_FIRST 6, 11, \accumulate
    vpmuludq ymm15, ymm1, ymm10
    vpaddq ymm6, ymm6, ymm15
    vpmuludq ymm15, ymm2, YMMWORD PTR [rsp+\folded+96]
    vpaddq ymm6, ymm6, ymm15
    vpmuludq ymm15, ymm3, YMMWORD PTR [rsp+\folded+64]
    vpaddq ymm6, ymm6, ymm15
    vpmuludq ymm15, ymm4, YMMWORD PTR [rsp+\folded+32]
    vpaddq ymm6, ymm6, ymm15
    POLY_FIRST 9, 14, \accumulate
    vpmuludq ymm15, ymm1, ymm13
    vpaddq ymm9, ymm9, ymm15
    vpmuludq ymm15, ymm2, ymm12
    vpaddq ymm9, ymm9, ymm15
    vpmuludq ymm15, ymm3, ymm11
    vpaddq ymm9, ymm9, ymm15
    vpmuludq ymm15, ymm4, ymm10
    vpaddq ymm9, ymm9, ymm15
    POLY_FIRST 7, 12, \accumulate
    vpmuludq ymm15, ymm1, ymm11
    vpaddq ymm7, ymm7, ymm15
    vpmuludq ymm15, ymm2, ymm10
    vpaddq ymm7, ymm7, ymm15
    vpmuludq ymm15, ymm3, YMMWORD PTR [rsp+\folded+96]
    vpaddq ymm7, ymm7, ymm15
    vpmuludq ymm15, ymm4, YMMWORD PTR [rsp+\folded+64]
    vpaddq ymm7, ymm7, ymm15
.endm

/**
 * Frame offsets in bytes
 *   0..127    5 times limbs 1..4 of r^4
 * 128..159    saved length and padding
 * 160..319    per-lane weights, one vector per limb
 * 320..479    r^4 broadcast, initially scratch for r
 * 480..511    hibit broadcast
 * 512..639    5 times limbs 1..4 of r^8
 * 640..799    r^8 broadcast
 */
.globl sharkssl_poly1305_process_avx2
.type sharkssl_poly1305_process_avx2, @function
sharkssl_poly1305_process_avx2:
.cfi_startproc
    mov r8d, edx
    mov rcx, rdi
    mov rdx, rsi
    push rbx
.cfi_adjust_cfa_offset 8
.cfi_offset rbx, -(8+8)
    push rbp
.cfi_adjust_cfa_offset 8
.cfi_offset rbp, -24
    mov rbp, rsp
.cfi_def_cfa_register rbp
    and rsp, -32
    sub rsp, POLY_FRAME_BYTES

    and r8d, -64
    mov DWORD PTR [rsp+128], r8d

/*  Convert the key, already clamped by the C constructor, to 26-bit limbs. */
    mov r10d, DWORD PTR [rcx+20]
    mov r11d, DWORD PTR [rcx+24]
    mov ebx, DWORD PTR [rcx+28]
    mov esi, DWORD PTR [rcx+32]
    mov edi, r10d
    and edi, 0x03ffffff
    mov DWORD PTR [rsp+320], edi
    shr r10d, 26
    mov edi, r11d
    shl edi, 6
    and edi, 0x03ffffff
    or r10d, edi
    mov DWORD PTR [rsp+324], r10d
    shr r11d, 20
    mov edi, ebx
    shl edi, 12
    and edi, 0x03ffffff
    or r11d, edi
    mov DWORD PTR [rsp+328], r11d
    shr ebx, 14
    mov edi, esi
    shl edi, 18
    and edi, 0x03ffffff
    or ebx, edi
    mov DWORD PTR [rsp+332], ebx
    shr esi, 8
    mov DWORD PTR [rsp+336], esi

/*  Broadcast R1 into the power slots and compute R2 = R1^2. */
    vpbroadcastd ymm0, DWORD PTR [rsp+320]
    vmovdqu YMMWORD PTR [rsp+160], ymm0
    vpbroadcastd ymm1, DWORD PTR [rsp+324]
    vmovdqu YMMWORD PTR [rsp+192], ymm1
    vpbroadcastd ymm2, DWORD PTR [rsp+328]
    vmovdqu YMMWORD PTR [rsp+224], ymm2
    vpbroadcastd ymm3, DWORD PTR [rsp+332]
    vmovdqu YMMWORD PTR [rsp+256], ymm3
    vpbroadcastd ymm4, DWORD PTR [rsp+336]
    vmovdqu YMMWORD PTR [rsp+288], ymm4
    POLY_MUL

/**
 * Multiply [r^2, r, r^2, r] by [r^2, r, r, r] in parallel.
 * Restore r in the last lane for the final group's weights.
 */
    vmovdqu ymm10, YMMWORD PTR [rsp+160]
    vpblendd ymm0, ymm10, ymm5, 0x33
    vpblendd ymm10, ymm10, ymm5, 0x03
    vmovdqu YMMWORD PTR [rsp+160], ymm10
    vmovdqu ymm10, YMMWORD PTR [rsp+192]
    vpblendd ymm1, ymm10, ymm6, 0x33
    vpblendd ymm10, ymm10, ymm6, 0x03
    vmovdqu YMMWORD PTR [rsp+192], ymm10
    vmovdqu ymm10, YMMWORD PTR [rsp+224]
    vpblendd ymm2, ymm10, ymm7, 0x33
    vpblendd ymm10, ymm10, ymm7, 0x03
    vmovdqu YMMWORD PTR [rsp+224], ymm10
    vmovdqu ymm10, YMMWORD PTR [rsp+256]
    vpblendd ymm3, ymm10, ymm8, 0x33
    vpblendd ymm10, ymm10, ymm8, 0x03
    vmovdqu YMMWORD PTR [rsp+256], ymm10
    vmovdqu ymm10, YMMWORD PTR [rsp+288]
    vpblendd ymm4, ymm10, ymm9, 0x33
    vpblendd ymm10, ymm10, ymm9, 0x03
    vmovdqu YMMWORD PTR [rsp+288], ymm10
    POLY_MUL

    vpblendd ymm10, ymm5, YMMWORD PTR [rsp+160], 0xC0
    vmovdqu YMMWORD PTR [rsp+160], ymm10
    vpbroadcastd ymm0, xmm5
    vmovdqu YMMWORD PTR [rsp+320], ymm0
    vpblendd ymm10, ymm6, YMMWORD PTR [rsp+192], 0xC0
    vmovdqu YMMWORD PTR [rsp+192], ymm10
    vpbroadcastd ymm1, xmm6
    vmovdqu YMMWORD PTR [rsp+352], ymm1
    vpblendd ymm10, ymm7, YMMWORD PTR [rsp+224], 0xC0
    vmovdqu YMMWORD PTR [rsp+224], ymm10
    vpbroadcastd ymm2, xmm7
    vmovdqu YMMWORD PTR [rsp+384], ymm2
    vpblendd ymm10, ymm8, YMMWORD PTR [rsp+256], 0xC0
    vmovdqu YMMWORD PTR [rsp+256], ymm10
    vpbroadcastd ymm3, xmm8
    vmovdqu YMMWORD PTR [rsp+416], ymm3
    vpblendd ymm10, ymm9, YMMWORD PTR [rsp+288], 0xC0
    vmovdqu YMMWORD PTR [rsp+288], ymm10
    vpbroadcastd ymm4, xmm9
    vmovdqu YMMWORD PTR [rsp+448], ymm4

/*  Only paired interior groups need the eighth power. */
    cmp r8d, 192
    jb .Lpoly_short
    POLY_MUL rsp+320
    vmovdqu YMMWORD PTR [rsp+640], ymm5
    vmovdqu YMMWORD PTR [rsp+672], ymm6
    vmovdqu YMMWORD PTR [rsp+704], ymm7
    vmovdqu YMMWORD PTR [rsp+736], ymm8
    vmovdqu YMMWORD PTR [rsp+768], ymm9
    .irp i,1,2,3,4
        vmovdqu ymm5, YMMWORD PTR [rsp+640+32*\i]
        vpslld ymm6, ymm5, 2
        vpaddd ymm6, ymm6, ymm5
        vmovdqu YMMWORD PTR [rsp+480+32*\i], ymm6
    .endr
.Lpoly_short:

/*  hibit = flag << 24 broadcast. */
    movzx ebx, BYTE PTR [rcx+68]
    shl ebx, 24
    vmovd xmm14, ebx
    vpbroadcastd ymm14, xmm14
    vmovdqu YMMWORD PTR [rsp+480], ymm14

/*  Fold multiples of 2^130 into h0. VEX vmovd clears all but lane 0. */
    mov r10d, DWORD PTR [rcx]
    mov r11d, DWORD PTR [rcx+4]
    mov ebx, DWORD PTR [rcx+8]
    mov esi, DWORD PTR [rcx+12]
    mov edi, DWORD PTR [rcx+16]
    mov eax, r10d
    and eax, 0x03ffffff
    mov r9d, edi
    shr r9d, 2
    lea r9d, [r9d+r9d*4]
    add eax, r9d
    vmovd xmm5, eax
    shr r10d, 26
    mov eax, r11d
    shl eax, 6
    and eax, 0x03ffffff
    or r10d, eax
    vmovd xmm6, r10d
    shr r11d, 20
    mov eax, ebx
    shl eax, 12
    and eax, 0x03ffffff
    or r11d, eax
    vmovd xmm7, r11d
    shr ebx, 14
    mov eax, esi
    shl eax, 18
    and eax, 0x03ffffff
    or ebx, eax
    vmovd xmm8, ebx
    shr esi, 8
    and edi, 3
    shl edi, 24
    or esi, edi
    vmovd xmm9, esi

    /* Precompute high coefficients once for the interior groups. */
    .irp i,1,2,3,4
        vmovdqu ymm10, YMMWORD PTR [rsp+320+32*\i]
        vpslld ymm11, ymm10, 2
        vpaddd ymm11, ymm11, ymm10
        vmovdqu YMMWORD PTR [rsp-32+32*\i], ymm11
    .endr

.p2align 5
    poly_group_loop:
/*  Load four blocks and build the per-lane (d0,d1) pairs in ymm12 (G) */
/*  and (d2,d3) pairs in ymm13 (H). Lane j holds block bj with */
/*  b0..b3 = blocks 0, 2, 1, 3. */
    vmovdqu ymm10, YMMWORD PTR [rip+poly_mask26]
    vmovdqu ymm14, YMMWORD PTR [rdx]
    vmovdqu ymm15, YMMWORD PTR [rdx+32]
    vpunpcklqdq ymm12, ymm14, ymm15
    vpunpckhqdq ymm13, ymm14, ymm15

/*  Extract the 26-bit message limbs, add the hibit, and fold into h. */
    vpand ymm11, ymm12, ymm10
    vpaddq ymm0, ymm5, ymm11
    vpsrlq ymm11, ymm12, 26
    vpand ymm11, ymm11, ymm10
    vpaddq ymm1, ymm6, ymm11
    vpsrlq ymm11, ymm12, 52
    vpsllq ymm14, ymm13, 12
    vpand ymm14, ymm14, ymm10
    vpor ymm11, ymm11, ymm14
    vpaddq ymm2, ymm7, ymm11
    vpsrlq ymm11, ymm13, 14
    vpand ymm11, ymm11, ymm10
    vpaddq ymm3, ymm8, ymm11
    vpsrlq ymm11, ymm13, 40
    vpor ymm11, ymm11, YMMWORD PTR [rsp+480]
    vpaddq ymm4, ymm9, ymm11

/*  Always leave one complete group for the final weights. */
    cmp r8d, 128
    ja .Lpoly_two
    jb poly_final_group
    vpxor xmm5, xmm5, xmm5
    vpxor xmm6, xmm6, xmm6
    vpxor xmm7, xmm7, xmm7
    vpxor xmm8, xmm8, xmm8
    vpxor xmm9, xmm9, xmm9
    jmp .Lpoly_one
.Lpoly_two:
    POLY_PRODUCT 640, 512, 0

    vmovdqu ymm10, YMMWORD PTR [rip+poly_mask26]
    vmovdqu ymm14, YMMWORD PTR [rdx+64]
    vmovdqu ymm15, YMMWORD PTR [rdx+96]
    vpunpcklqdq ymm12, ymm14, ymm15
    vpunpckhqdq ymm13, ymm14, ymm15

/*  Extract the 26-bit message limbs, add the hibit, and fold into h. */
    vpand ymm0, ymm12, ymm10
    vpsrlq ymm11, ymm12, 26
    vpand ymm1, ymm11, ymm10
    vpsrlq ymm11, ymm12, 52
    vpsllq ymm14, ymm13, 12
    vpand ymm14, ymm14, ymm10
    vpor ymm2, ymm11, ymm14
    vpsrlq ymm11, ymm13, 14
    vpand ymm3, ymm11, ymm10
    vpsrlq ymm11, ymm13, 40
    vpor ymm4, ymm11, YMMWORD PTR [rsp+480]

    add rdx, 64
    sub r8d, 64
.Lpoly_one:
    POLY_PRODUCT 320, 0, 1

/**
 * Interior blocks only need bounded limbs. Carry from 0 and 3 in
 * parallel, fold the high carry into 0, then propagate through 3.
 * Limbs 1 and 4 retain a small carry until the next multiply.
 * Let B = 2^26. The first input is below 3B per limb, the second
 * below B. The largest sum has weight 21, hence it is below 84B^2.
 * Limb 4 has weight 5, so its carry is at most 20B + 85. After
 * folding by five the carry into limb 1 is below 102. The second
 * carry into limb 4 is smaller still. This restores the input bound
 * for the next pair. The final group uses the full carry chain.
 */
    vmovdqu ymm14, YMMWORD PTR [rip+poly_mask26]
    vpsrlq ymm10, ymm5, 26
    vpsrlq ymm11, ymm8, 26
    vpand ymm5, ymm5, ymm14
    vpand ymm8, ymm8, ymm14
    vpaddq ymm6, ymm6, ymm10
    vpaddq ymm9, ymm9, ymm11
    vpsrlq ymm10, ymm6, 26
    vpsrlq ymm11, ymm9, 26
    vpand ymm6, ymm6, ymm14
    vpand ymm9, ymm9, ymm14
    vpaddq ymm7, ymm7, ymm10
    vpsllq ymm12, ymm11, 2
    vpaddq ymm5, ymm5, ymm11
    vpaddq ymm5, ymm5, ymm12
    vpsrlq ymm10, ymm7, 26
    vpand ymm7, ymm7, ymm14
    vpaddq ymm8, ymm8, ymm10
    vpsrlq ymm11, ymm5, 26
    vpand ymm5, ymm5, ymm14
    vpaddq ymm6, ymm6, ymm11
    vpsrlq ymm10, ymm8, 26
    vpand ymm8, ymm8, ymm14
    vpaddq ymm9, ymm9, ymm10
    add rdx, 64
    sub r8d, 64
    jmp poly_group_loop

    poly_final_group:
    POLY_MUL

/*  Sum the four lanes horizontally into lane 0 of xmm5..xmm9. */
    vextracti128 xmm14, ymm5, 1
    vpaddq xmm5, xmm5, xmm14
    vpshufd xmm14, xmm5, 0x0EE
    vpaddq xmm5, xmm5, xmm14
    vextracti128 xmm14, ymm6, 1
    vpaddq xmm6, xmm6, xmm14
    vpshufd xmm14, xmm6, 0x0EE
    vpaddq xmm6, xmm6, xmm14
    vextracti128 xmm14, ymm7, 1
    vpaddq xmm7, xmm7, xmm14
    vpshufd xmm14, xmm7, 0x0EE
    vpaddq xmm7, xmm7, xmm14
    vextracti128 xmm14, ymm8, 1
    vpaddq xmm8, xmm8, xmm14
    vpshufd xmm14, xmm8, 0x0EE
    vpaddq xmm8, xmm8, xmm14
    vextracti128 xmm14, ymm9, 1
    vpaddq xmm9, xmm9, xmm14
    vpshufd xmm14, xmm9, 0x0EE
    vpaddq xmm9, xmm9, xmm14

/*  Normalize the summed limbs. */
    vpsrlq xmm14, xmm5, 26
    vpand xmm5, xmm5, XMMWORD PTR [rip+poly_mask26]
    vpaddq xmm6, xmm6, xmm14
    vpsrlq xmm14, xmm6, 26
    vpand xmm6, xmm6, XMMWORD PTR [rip+poly_mask26]
    vpaddq xmm7, xmm7, xmm14
    vpsrlq xmm14, xmm7, 26
    vpand xmm7, xmm7, XMMWORD PTR [rip+poly_mask26]
    vpaddq xmm8, xmm8, xmm14
    vpsrlq xmm14, xmm8, 26
    vpand xmm8, xmm8, XMMWORD PTR [rip+poly_mask26]
    vpaddq xmm9, xmm9, xmm14
    vpsrlq xmm14, xmm9, 26
    vpand xmm9, xmm9, XMMWORD PTR [rip+poly_mask26]
    vpsllq xmm15, xmm14, 2
    vpaddq xmm15, xmm15, xmm14
    vpaddq xmm5, xmm5, xmm15
    vpsrlq xmm14, xmm5, 26
    vpand xmm5, xmm5, XMMWORD PTR [rip+poly_mask26]
    vpaddq xmm6, xmm6, xmm14
    vpsrlq xmm14, xmm6, 26
    vpand xmm6, xmm6, XMMWORD PTR [rip+poly_mask26]
    vpaddq xmm7, xmm7, xmm14
    vpsrlq xmm14, xmm7, 26
    vpand xmm7, xmm7, XMMWORD PTR [rip+poly_mask26]
    vpaddq xmm8, xmm8, xmm14
    vpsrlq xmm14, xmm8, 26
    vpand xmm8, xmm8, XMMWORD PTR [rip+poly_mask26]
    vpaddq xmm9, xmm9, xmm14

    poly_groups_done:
/*  Convert the 26-bit limbs back to the portable five-word format and */
/*  store into ctx->r. */
    vpsllq xmm14, xmm6, 26
    vpaddq xmm5, xmm5, xmm14
    vpsrlq xmm14, xmm5, 32
    vpsllq xmm10, xmm7, 20
    vpaddq xmm6, xmm10, xmm14
    vpsrlq xmm14, xmm6, 32
    vpsllq xmm10, xmm8, 14
    vpaddq xmm7, xmm10, xmm14
    vpsrlq xmm14, xmm7, 32
    vpsllq xmm10, xmm9, 8
    vpaddq xmm8, xmm10, xmm14
    vpsrlq xmm9, xmm8, 32
    vmovd DWORD PTR [rcx], xmm5
    vmovd DWORD PTR [rcx+4], xmm6
    vmovd DWORD PTR [rcx+8], xmm7
    vmovd DWORD PTR [rcx+12], xmm8
    vmovd DWORD PTR [rcx+16], xmm9

    mov eax, DWORD PTR [rsp+128]

/*  Wipe all key powers and temporary values. */
    vpxor xmm0, xmm0, xmm0
.irp off, 0,32,64,96,128,160,192,224,256,288,320,352,384,416,448,480,512,544,576,608,640,672,704,736,768
    vmovdqu YMMWORD PTR [rsp+\off], ymm0
.endr
    xor esi, esi
    xor edi, edi
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d

/*  SysV keeps no vector register, so clear all of them. */
    vzeroall
    mov rsp, rbp
    pop rbp
.cfi_def_cfa rsp,16
.cfi_restore rbp
    pop rbx
.cfi_adjust_cfa_offset -8
.cfi_restore rbx
    ret
.cfi_endproc
.size sharkssl_poly1305_process_avx2, .-sharkssl_poly1305_process_avx2


/* Scalar blocks for short inputs and the tail after AVX2. SysV x86-64
 * baseline instructions only. Keep the low 128 bits in r8:r9 and the
 * short top limb in r10. The clamped key has two limbs below 2^60.
 * The upper limb is divisible by four, so its product with 2^128
 * reduces to five times its quarter modulo 2^130 - 5. The top limb
 * is at most four after folding and six after adding the next block.
 * Therefore the two products with this limb fit in 64 bits. */
.text
.p2align 4
.globl sharkssl_poly1305_process_x64
.type sharkssl_poly1305_process_x64, @function
sharkssl_poly1305_process_x64:
.cfi_startproc
    push r12
.cfi_adjust_cfa_offset 8
.cfi_offset r12, -16
    push r13
.cfi_adjust_cfa_offset 8
.cfi_offset r13, -24
    push r14
.cfi_adjust_cfa_offset 8
.cfi_offset r14, -32
    push r15
.cfi_adjust_cfa_offset 8
.cfi_offset r15, -40
    mov ecx, edx
    shr ecx, 4
    jz .Lscalar_end
    mov r8, [rdi]
    mov r9, [rdi+8]
    mov r10d, [rdi+16]
    mov r11, [rdi+20]
    mov r12, [rdi+28]
    shr r12, 2
    lea r12, [r12+r12*4]
.p2align 4
.Lscalar_block:
    movzx edx, BYTE PTR [rdi+68]
    add r8, [rsi]
    adc r9, [rsi+8]
    adc r10, rdx
    mov rax, r9
    mul r12
    mov r13, rax
    mov r14, rdx
    mov rax, r8
    mul r11
    add r13, rax
    adc r14, rdx
    mov r15, r10
    imul r15, r11
    imul r10, r12
    add r14, r10
    adc r15, 0
    mov rax, r8
    mul QWORD PTR [rdi+28]
    add r14, rax
    adc r15, rdx
    mov rax, r9
    mul r11
    add r14, rax
    adc r15, rdx
    mov r10d, r15d
    and r10d, 3
    shr r15, 2
    lea r8, [r15+r15*4]
    mov r9, r14
    add r8, r13
    adc r9, 0
    adc r10, 0
    add rsi, 16
    dec ecx
    jnz .Lscalar_block
    mov [rdi], r8
    mov [rdi+8], r9
    mov [rdi+16], r10d
    xor eax, eax
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d
.Lscalar_end:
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
    ret
.cfi_endproc
.size sharkssl_poly1305_process_x64, .-sharkssl_poly1305_process_x64

.section .note.GNU-stack,"",@progbits
