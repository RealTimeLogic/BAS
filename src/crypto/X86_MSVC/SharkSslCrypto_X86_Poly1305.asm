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
;*   $Id: SharkSslCrypto_X86_Poly1305.asm 6818 2026-11-08 21:18:02Z gianluca $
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

; SharkSSL Poly1305 AVX2 backend for Microsoft 32-bit x86 MASM.
; Called only after the shared CPUID/XGETBV dispatcher reports AVX2 support.
; U32 sharkssl_poly1305_process_avx2(ctx, msg, msg_len) consumes full 64-byte
; groups and returns bytes consumed. C finishes remaining bytes. ctx->flag
; supplies the hibit. Four independent lanes are combined only at the end.
.686P
.XMM
.model flat, C
OPTION CASEMAP:NONE
POLY_FRAME_BYTES EQU 380h
.const
ALIGN 16
poly_mask26 QWORD 03ffffffh, 03ffffffh, 03ffffffh, 03ffffffh
poly_lane0 QWORD 0FFFFFFFFFFFFFFFFh, 0, 0, 0
.code

; Stack layout for the Poly1305 kernel:
;   [esp+0x00..0x20)   unused
;   [esp+0x20..0x140)  product limbs t0..t8, 32 bytes each
;   [esp+0x140..0x1E0) per-lane key power slots, limb k at 0x140+32k
;   [esp+0x1E0..0x200) hibit broadcast
;   [esp+0x200..0x214) R1 limbs  [0x214..0x228) R2 limbs
;   [0x228..0x23C) R3 limbs  [0x23C..0x250) R4 limbs
;   [esp+0x250..0x2A0) power blocks: [R4_k R2_k R3_k R1_k], k at 0x250+16k
;   [esp+0x2A0..0x2B4) h limb dwords h0..h4
;   [esp+0x2B4..0x2B8) saved msg_len  [0x2B8..0x2BC) saved msg pointer
;   [esp+0x2C0..0x2E0) scratch
;   [esp+0x2E0..0x380) broadcast r^4 limbs

POLY_PRODUCTS MACRO powers:=<esp+140h>
    vpmuludq ymm5, ymm0, YMMWORD PTR [powers+0]
    vmovdqu YMMWORD PTR [esp+20h], ymm5
    vpmuludq ymm5, ymm0, YMMWORD PTR [powers+32]
    vpmuludq ymm6, ymm1, YMMWORD PTR [powers+0]
    vpaddq ymm5, ymm5, ymm6
    vmovdqu YMMWORD PTR [esp+40h], ymm5
    vpmuludq ymm5, ymm0, YMMWORD PTR [powers+64]
    vpmuludq ymm6, ymm1, YMMWORD PTR [powers+32]
    vpaddq ymm5, ymm5, ymm6
    vpmuludq ymm6, ymm2, YMMWORD PTR [powers+0]
    vpaddq ymm5, ymm5, ymm6
    vmovdqu YMMWORD PTR [esp+60h], ymm5
    vpmuludq ymm5, ymm0, YMMWORD PTR [powers+96]
    vpmuludq ymm6, ymm1, YMMWORD PTR [powers+64]
    vpaddq ymm5, ymm5, ymm6
    vpmuludq ymm6, ymm2, YMMWORD PTR [powers+32]
    vpaddq ymm5, ymm5, ymm6
    vpmuludq ymm6, ymm3, YMMWORD PTR [powers+0]
    vpaddq ymm5, ymm5, ymm6
    vmovdqu YMMWORD PTR [esp+80h], ymm5
    vpmuludq ymm5, ymm0, YMMWORD PTR [powers+128]
    vpmuludq ymm6, ymm1, YMMWORD PTR [powers+96]
    vpaddq ymm5, ymm5, ymm6
    vpmuludq ymm6, ymm2, YMMWORD PTR [powers+64]
    vpaddq ymm5, ymm5, ymm6
    vpmuludq ymm6, ymm3, YMMWORD PTR [powers+32]
    vpaddq ymm5, ymm5, ymm6
    vpmuludq ymm6, ymm4, YMMWORD PTR [powers+0]
    vpaddq ymm5, ymm5, ymm6
    vmovdqu YMMWORD PTR [esp+0A0h], ymm5
    vpmuludq ymm5, ymm1, YMMWORD PTR [powers+128]
    vpmuludq ymm6, ymm2, YMMWORD PTR [powers+96]
    vpaddq ymm5, ymm5, ymm6
    vpmuludq ymm6, ymm3, YMMWORD PTR [powers+64]
    vpaddq ymm5, ymm5, ymm6
    vpmuludq ymm6, ymm4, YMMWORD PTR [powers+32]
    vpaddq ymm5, ymm5, ymm6
    vmovdqu YMMWORD PTR [esp+0C0h], ymm5
    vpmuludq ymm5, ymm2, YMMWORD PTR [powers+128]
    vpmuludq ymm6, ymm3, YMMWORD PTR [powers+96]
    vpaddq ymm5, ymm5, ymm6
    vpmuludq ymm6, ymm4, YMMWORD PTR [powers+64]
    vpaddq ymm5, ymm5, ymm6
    vmovdqu YMMWORD PTR [esp+0E0h], ymm5
    vpmuludq ymm5, ymm3, YMMWORD PTR [powers+128]
    vpmuludq ymm6, ymm4, YMMWORD PTR [powers+96]
    vpaddq ymm5, ymm5, ymm6
    vmovdqu YMMWORD PTR [esp+100h], ymm5
    vpmuludq ymm5, ymm4, YMMWORD PTR [powers+128]
    vmovdqu YMMWORD PTR [esp+120h], ymm5
ENDM

; Fold the products in the t slots into normalized 26-bit limbs in
; ymm0..ymm4.
POLY_REDUCE MACRO
    vmovdqu ymm5, YMMWORD PTR [esp+0C0h]
    vpsllq ymm6, ymm5, 2
    vpaddq ymm6, ymm6, ymm5
    vpaddq ymm6, ymm6, YMMWORD PTR [esp+20h]
    vmovdqu YMMWORD PTR [esp+20h], ymm6
    vmovdqu ymm5, YMMWORD PTR [esp+0E0h]
    vpsllq ymm7, ymm5, 2
    vpaddq ymm7, ymm7, ymm5
    vpaddq ymm7, ymm7, YMMWORD PTR [esp+40h]
    vmovdqu YMMWORD PTR [esp+40h], ymm7
    vmovdqu ymm5, YMMWORD PTR [esp+100h]
    vpsllq ymm6, ymm5, 2
    vpaddq ymm6, ymm6, ymm5
    vpaddq ymm6, ymm6, YMMWORD PTR [esp+60h]
    vmovdqu YMMWORD PTR [esp+60h], ymm6
    vmovdqu ymm5, YMMWORD PTR [esp+120h]
    vpsllq ymm7, ymm5, 2
    vpaddq ymm7, ymm7, ymm5
    vpaddq ymm7, ymm7, YMMWORD PTR [esp+80h]
    vmovdqu YMMWORD PTR [esp+80h], ymm7

    vmovdqu ymm0, YMMWORD PTR [esp+20h]
    vmovdqu ymm1, YMMWORD PTR [esp+40h]
    vmovdqu ymm2, YMMWORD PTR [esp+60h]
    vmovdqu ymm3, YMMWORD PTR [esp+80h]
    vmovdqu ymm4, YMMWORD PTR [esp+0A0h]

    vpsrlq ymm5, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [poly_mask26]
    vpaddq ymm1, ymm1, ymm5
    vpsrlq ymm5, ymm1, 26
    vpand ymm1, ymm1, YMMWORD PTR [poly_mask26]
    vpaddq ymm2, ymm2, ymm5
    vpsrlq ymm5, ymm2, 26
    vpand ymm2, ymm2, YMMWORD PTR [poly_mask26]
    vpaddq ymm3, ymm3, ymm5
    vpsrlq ymm5, ymm3, 26
    vpand ymm3, ymm3, YMMWORD PTR [poly_mask26]
    vpaddq ymm4, ymm4, ymm5
    vpsrlq ymm5, ymm4, 26
    vpand ymm4, ymm4, YMMWORD PTR [poly_mask26]
    vpsllq ymm6, ymm5, 2
    vpaddq ymm6, ymm6, ymm5
    vpaddq ymm0, ymm0, ymm6

    vpsrlq ymm5, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [poly_mask26]
    vpaddq ymm1, ymm1, ymm5
    vpsrlq ymm5, ymm1, 26
    vpand ymm1, ymm1, YMMWORD PTR [poly_mask26]
    vpaddq ymm2, ymm2, ymm5
    vpsrlq ymm5, ymm2, 26
    vpand ymm2, ymm2, YMMWORD PTR [poly_mask26]
    vpaddq ymm3, ymm3, ymm5
    vpsrlq ymm5, ymm3, 26
    vpand ymm3, ymm3, YMMWORD PTR [poly_mask26]
    vpaddq ymm4, ymm4, ymm5
    vpsrlq ymm5, ymm4, 26
    vpand ymm4, ymm4, YMMWORD PTR [poly_mask26]
    vpsllq ymm6, ymm5, 2
    vpaddq ymm6, ymm6, ymm5
    vpaddq ymm0, ymm0, ymm6

    vpsrlq ymm5, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [poly_mask26]
    vpaddq ymm1, ymm1, ymm5
    vpsrlq ymm5, ymm1, 26
    vpand ymm1, ymm1, YMMWORD PTR [poly_mask26]
    vpaddq ymm2, ymm2, ymm5
    vpsrlq ymm5, ymm2, 26
    vpand ymm2, ymm2, YMMWORD PTR [poly_mask26]
    vpaddq ymm3, ymm3, ymm5
    vpsrlq ymm5, ymm3, 26
    vpand ymm3, ymm3, YMMWORD PTR [poly_mask26]
    vpaddq ymm4, ymm4, ymm5
ENDM

PUBLIC sharkssl_poly1305_process_avx2
sharkssl_poly1305_process_avx2 PROC C
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, POLY_FRAME_BYTES

    mov edx, DWORD PTR [ebp+8]    ; ctx
    mov edi, DWORD PTR [ebp+12]   ; msg
    mov esi, DWORD PTR [ebp+16]   ; msg_len
    mov DWORD PTR [esp+2B8h], edi
    mov eax, esi
    and eax, 0FFFFFFC0h
    mov DWORD PTR [esp+2B4h], eax
    test eax, eax
    jz poly_return

    ; Clamp the key into R1's five 26-bit limbs.
    mov eax, DWORD PTR [edx+20]
    and eax, 03ffffffh
    mov DWORD PTR [esp+200h], eax
    mov eax, DWORD PTR [edx+20]
    shr eax, 26
    mov ebx, DWORD PTR [edx+24]
    shl ebx, 6
    and ebx, 03ffffffh
    or eax, ebx
    mov DWORD PTR [esp+204h], eax
    mov eax, DWORD PTR [edx+24]
    shr eax, 20
    mov ebx, DWORD PTR [edx+28]
    shl ebx, 12
    and ebx, 03ffffffh
    or eax, ebx
    mov DWORD PTR [esp+208h], eax
    mov eax, DWORD PTR [edx+28]
    shr eax, 14
    mov ebx, DWORD PTR [edx+32]
    shl ebx, 18
    and ebx, 03ffffffh
    or eax, ebx
    mov DWORD PTR [esp+20Ch], eax
    mov eax, DWORD PTR [edx+32]
    shr eax, 8
    mov DWORD PTR [esp+210h], eax

    ; Broadcast R1 into the power slots and compute R2 = R1^2.
    vpbroadcastd ymm0, DWORD PTR [esp+200h]
    vmovdqu YMMWORD PTR [esp+140h], ymm0
    vpbroadcastd ymm1, DWORD PTR [esp+204h]
    vmovdqu YMMWORD PTR [esp+160h], ymm1
    vpbroadcastd ymm2, DWORD PTR [esp+208h]
    vmovdqu YMMWORD PTR [esp+180h], ymm2
    vpbroadcastd ymm3, DWORD PTR [esp+20Ch]
    vmovdqu YMMWORD PTR [esp+1A0h], ymm3
    vpbroadcastd ymm4, DWORD PTR [esp+210h]
    vmovdqu YMMWORD PTR [esp+1C0h], ymm4
    POLY_PRODUCTS
    POLY_REDUCE
    vmovd DWORD PTR [esp+214h], xmm0
    vmovd DWORD PTR [esp+218h], xmm1
    vmovd DWORD PTR [esp+21Ch], xmm2
    vmovd DWORD PTR [esp+220h], xmm3
    vmovd DWORD PTR [esp+224h], xmm4

    ; R3 = R2 * R1.
    vpbroadcastd ymm0, DWORD PTR [esp+214h]
    vpbroadcastd ymm1, DWORD PTR [esp+218h]
    vpbroadcastd ymm2, DWORD PTR [esp+21Ch]
    vpbroadcastd ymm3, DWORD PTR [esp+220h]
    vpbroadcastd ymm4, DWORD PTR [esp+224h]
    POLY_PRODUCTS
    POLY_REDUCE
    vmovd DWORD PTR [esp+228h], xmm0
    vmovd DWORD PTR [esp+22Ch], xmm1
    vmovd DWORD PTR [esp+230h], xmm2
    vmovd DWORD PTR [esp+234h], xmm3
    vmovd DWORD PTR [esp+238h], xmm4

    ; R4 = R3 * R1.
    vpbroadcastd ymm0, DWORD PTR [esp+228h]
    vpbroadcastd ymm1, DWORD PTR [esp+22Ch]
    vpbroadcastd ymm2, DWORD PTR [esp+230h]
    vpbroadcastd ymm3, DWORD PTR [esp+234h]
    vpbroadcastd ymm4, DWORD PTR [esp+238h]
    POLY_PRODUCTS
    POLY_REDUCE
    vmovd DWORD PTR [esp+23Ch], xmm0
    vmovd DWORD PTR [esp+240h], xmm1
    vmovd DWORD PTR [esp+244h], xmm2
    vmovd DWORD PTR [esp+248h], xmm3
    vmovd DWORD PTR [esp+24Ch], xmm4

    ; Build the per-lane power blocks: lane j carries [R4_k R2_k R3_k R1_k]
    ; for blocks 0, 2, 1, 3.
    vpinsrd xmm5, xmm5, DWORD PTR [esp+23Ch], 0
    vpinsrd xmm5, xmm5, DWORD PTR [esp+214h], 1
    vpinsrd xmm5, xmm5, DWORD PTR [esp+228h], 2
    vpinsrd xmm5, xmm5, DWORD PTR [esp+200h], 3
    vpmovzxdq ymm5, xmm5
    vmovdqu YMMWORD PTR [esp+140h], ymm5
    vpinsrd xmm5, xmm5, DWORD PTR [esp+240h], 0
    vpinsrd xmm5, xmm5, DWORD PTR [esp+218h], 1
    vpinsrd xmm5, xmm5, DWORD PTR [esp+22Ch], 2
    vpinsrd xmm5, xmm5, DWORD PTR [esp+204h], 3
    vpmovzxdq ymm5, xmm5
    vmovdqu YMMWORD PTR [esp+160h], ymm5
    vpinsrd xmm5, xmm5, DWORD PTR [esp+244h], 0
    vpinsrd xmm5, xmm5, DWORD PTR [esp+21Ch], 1
    vpinsrd xmm5, xmm5, DWORD PTR [esp+230h], 2
    vpinsrd xmm5, xmm5, DWORD PTR [esp+208h], 3
    vpmovzxdq ymm5, xmm5
    vmovdqu YMMWORD PTR [esp+180h], ymm5
    vpinsrd xmm5, xmm5, DWORD PTR [esp+248h], 0
    vpinsrd xmm5, xmm5, DWORD PTR [esp+220h], 1
    vpinsrd xmm5, xmm5, DWORD PTR [esp+234h], 2
    vpinsrd xmm5, xmm5, DWORD PTR [esp+20Ch], 3
    vpmovzxdq ymm5, xmm5
    vmovdqu YMMWORD PTR [esp+1A0h], ymm5
    vpinsrd xmm5, xmm5, DWORD PTR [esp+24Ch], 0
    vpinsrd xmm5, xmm5, DWORD PTR [esp+224h], 1
    vpinsrd xmm5, xmm5, DWORD PTR [esp+238h], 2
    vpinsrd xmm5, xmm5, DWORD PTR [esp+210h], 3
    vpmovzxdq ymm5, xmm5
    vmovdqu YMMWORD PTR [esp+1C0h], ymm5

    ; Broadcast r^4 for the independent-lane bulk recurrence.
    vpbroadcastd ymm0, DWORD PTR [esp+23Ch]
    vmovdqu YMMWORD PTR [esp+2E0h], ymm0
    vpbroadcastd ymm0, DWORD PTR [esp+240h]
    vmovdqu YMMWORD PTR [esp+300h], ymm0
    vpbroadcastd ymm0, DWORD PTR [esp+244h]
    vmovdqu YMMWORD PTR [esp+320h], ymm0
    vpbroadcastd ymm0, DWORD PTR [esp+248h]
    vmovdqu YMMWORD PTR [esp+340h], ymm0
    vpbroadcastd ymm0, DWORD PTR [esp+24Ch]
    vmovdqu YMMWORD PTR [esp+360h], ymm0
    ; hibit = flag << 24 broadcast.
    movzx eax, BYTE PTR [edx+68]
    shl eax, 24
    vmovd xmm5, eax
    vpbroadcastd ymm5, xmm5
    vmovdqu YMMWORD PTR [esp+1E0h], ymm5

    ; Convert the portable accumulator (five 32-bit limbs) into 26-bit
    ; limbs. r[4] may exceed two bits; fold its 2^130 multiples into h0.
    mov eax, DWORD PTR [edx]
    mov ebx, DWORD PTR [edx+4]
    mov ecx, DWORD PTR [edx+8]
    mov esi, DWORD PTR [edx+12]
    mov edi, DWORD PTR [edx+16]
    mov DWORD PTR [esp+2C0h], edi   ; r4
    mov edi, eax
    and edi, 03ffffffh
    mov DWORD PTR [esp+2A0h], edi
    shr eax, 26
    mov edi, ebx
    shl edi, 6
    and edi, 03ffffffh
    or eax, edi
    mov DWORD PTR [esp+2A4h], eax
    shr ebx, 20
    mov edi, ecx
    shl edi, 12
    and edi, 03ffffffh
    or ebx, edi
    mov DWORD PTR [esp+2A8h], ebx
    shr ecx, 14
    mov edi, esi
    shl edi, 18
    and edi, 03ffffffh
    or ecx, edi
    mov DWORD PTR [esp+2ACh], ecx
    shr esi, 8
    mov edi, DWORD PTR [esp+2C0h]
    and edi, 3
    shl edi, 24
    or esi, edi
    mov DWORD PTR [esp+2B0h], esi
    mov eax, DWORD PTR [esp+2C0h]
    shr eax, 2
    lea eax, [eax+eax*4]
    add DWORD PTR [esp+2A0h], eax

    vpbroadcastd ymm0, DWORD PTR [esp+2A0h]
    vpbroadcastd ymm1, DWORD PTR [esp+2A4h]
    vpbroadcastd ymm2, DWORD PTR [esp+2A8h]
    vpbroadcastd ymm3, DWORD PTR [esp+2ACh]
    vpbroadcastd ymm4, DWORD PTR [esp+2B0h]
    vpand ymm0, ymm0, YMMWORD PTR [poly_lane0]
    vpand ymm1, ymm1, YMMWORD PTR [poly_lane0]
    vpand ymm2, ymm2, YMMWORD PTR [poly_lane0]
    vpand ymm3, ymm3, YMMWORD PTR [poly_lane0]
    vpand ymm4, ymm4, YMMWORD PTR [poly_lane0]

    mov edi, DWORD PTR [esp+2B8h]
    mov esi, DWORD PTR [esp+2B4h]

poly_group_loop:
    ; Load four blocks and build the per-lane (d0,d1) pairs in ymm7 (G)
    ; and (d2,d3) pairs in ymm5 (H). Lane j holds block bj with
    ; b0..b3 = blocks 0, 2, 1, 3.
    vmovdqu ymm6, YMMWORD PTR [edi]
    vmovdqu ymm5, YMMWORD PTR [edi+32]
    vshufps ymm7, ymm6, ymm5, 44h
    vshufps ymm5, ymm6, ymm5, 0EEh

    ; Extract the 26-bit message limbs, add the hibit, and fold into h.
    vpand ymm6, ymm7, YMMWORD PTR [poly_mask26]
    vpaddq ymm0, ymm0, ymm6
    vpsrlq ymm6, ymm7, 26
    vpand ymm6, ymm6, YMMWORD PTR [poly_mask26]
    vpaddq ymm1, ymm1, ymm6
    vpsrlq ymm6, ymm7, 52
    vmovdqu YMMWORD PTR [esp+2C0h], ymm5
    vpsllq ymm5, ymm5, 12
    vpand ymm5, ymm5, YMMWORD PTR [poly_mask26]
    vpor ymm6, ymm6, ymm5
    vpaddq ymm2, ymm2, ymm6
    vmovdqu ymm5, YMMWORD PTR [esp+2C0h]
    vpsrlq ymm6, ymm5, 14
    vpand ymm6, ymm6, YMMWORD PTR [poly_mask26]
    vpaddq ymm3, ymm3, ymm6
    vpsrlq ymm6, ymm5, 40
    vpor ymm6, ymm6, YMMWORD PTR [esp+1E0h]
    vpaddq ymm4, ymm4, ymm6

    lea ebx, [esp+2E0h]
    cmp esi, 64
    jne poly_powers_ready
    lea ebx, [esp+140h]
poly_powers_ready:
    POLY_PRODUCTS ebx
    POLY_REDUCE
    add edi, 64
    sub esi, 64
    jnz poly_group_loop

    ; Sum the four lanes horizontally into lane 0 of xmm0..xmm4.
    vextractf128 xmm5, ymm0, 1
    vpaddq xmm0, xmm0, xmm5
    vpshufd xmm5, xmm0, 4Eh
    vpaddq xmm0, xmm0, xmm5
    vextractf128 xmm5, ymm1, 1
    vpaddq xmm1, xmm1, xmm5
    vpshufd xmm5, xmm1, 4Eh
    vpaddq xmm1, xmm1, xmm5
    vextractf128 xmm5, ymm2, 1
    vpaddq xmm2, xmm2, xmm5
    vpshufd xmm5, xmm2, 4Eh
    vpaddq xmm2, xmm2, xmm5
    vextractf128 xmm5, ymm3, 1
    vpaddq xmm3, xmm3, xmm5
    vpshufd xmm5, xmm3, 4Eh
    vpaddq xmm3, xmm3, xmm5
    vextractf128 xmm5, ymm4, 1
    vpaddq xmm4, xmm4, xmm5
    vpshufd xmm5, xmm4, 4Eh
    vpaddq xmm4, xmm4, xmm5

    ; Normalize the summed limbs.
    vpsrlq xmm5, xmm0, 26
    vpand xmm0, xmm0, XMMWORD PTR [poly_mask26]
    vpaddq xmm1, xmm1, xmm5
    vpsrlq xmm5, xmm1, 26
    vpand xmm1, xmm1, XMMWORD PTR [poly_mask26]
    vpaddq xmm2, xmm2, xmm5
    vpsrlq xmm5, xmm2, 26
    vpand xmm2, xmm2, XMMWORD PTR [poly_mask26]
    vpaddq xmm3, xmm3, xmm5
    vpsrlq xmm5, xmm3, 26
    vpand xmm3, xmm3, XMMWORD PTR [poly_mask26]
    vpaddq xmm4, xmm4, xmm5
    vpsrlq xmm5, xmm4, 26
    vpand xmm4, xmm4, XMMWORD PTR [poly_mask26]
    vpsllq xmm6, xmm5, 2
    vpaddq xmm6, xmm6, xmm5
    vpaddq xmm0, xmm0, xmm6
    vpsrlq xmm5, xmm0, 26
    vpand xmm0, xmm0, XMMWORD PTR [poly_mask26]
    vpaddq xmm1, xmm1, xmm5
    vpsrlq xmm5, xmm1, 26
    vpand xmm1, xmm1, XMMWORD PTR [poly_mask26]
    vpaddq xmm2, xmm2, xmm5
    vpsrlq xmm5, xmm2, 26
    vpand xmm2, xmm2, XMMWORD PTR [poly_mask26]
    vpaddq xmm3, xmm3, xmm5
    vpsrlq xmm5, xmm3, 26
    vpand xmm3, xmm3, XMMWORD PTR [poly_mask26]
    vpaddq xmm4, xmm4, xmm5

poly_groups_done:
    ; Convert the 26-bit limbs back to the portable five-word format and
    ; store into ctx->r.
    vpsllq xmm6, xmm1, 26
    vpaddq xmm0, xmm0, xmm6
    vpsrlq xmm6, xmm0, 32
    vpsllq xmm5, xmm2, 20
    vpaddq xmm1, xmm5, xmm6
    vpsrlq xmm6, xmm1, 32
    vpsllq xmm5, xmm3, 14
    vpaddq xmm2, xmm5, xmm6
    vpsrlq xmm6, xmm2, 32
    vpsllq xmm5, xmm4, 8
    vpaddq xmm3, xmm5, xmm6
    vpsrlq xmm4, xmm3, 32
    vmovd DWORD PTR [edx], xmm0
    vmovd DWORD PTR [edx+4], xmm1
    vmovd DWORD PTR [edx+8], xmm2
    vmovd DWORD PTR [edx+12], xmm3
    vmovd DWORD PTR [edx+16], xmm4

    mov eax, DWORD PTR [esp+2B4h]

poly_return:
    ; Wipe the products, key powers, hibit and h limbs, then the registers. All
    ; YMM registers are volatile in the 32-bit ABI; ebx and the pointers are
    ; restored below, and eax holds only the public byte count.
    vpxor xmm0, xmm0, xmm0
IRP off, <20h,40h,60h,80h,0A0h,0C0h,0E0h,100h,120h,140h,160h,180h,1A0h,1C0h,1E0h,200h,220h,240h,260h,280h,2A0h,2C0h,2E0h,300h,320h,340h,360h>
    vmovdqu YMMWORD PTR [esp+off], ymm0
ENDM
    vzeroall
    add esp, POLY_FRAME_BYTES
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
sharkssl_poly1305_process_avx2 ENDP

END
