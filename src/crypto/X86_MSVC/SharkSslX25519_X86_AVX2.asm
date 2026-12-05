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
;*   $Id: SharkSslX25519_X86_AVX2.asm 6818 2026-11-08 21:18:02Z gianluca $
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



 ; Independent Win32 AVX2 X25519. Requires CPU AVX2 and OS XMM/YMM support.
; Ten alternating 26/25-bit unsigned limbs per field, four fields per vector.
; Each 320-byte matrix holds limb i at byte offset 32*i, in four qword lanes.
; Multiplication accepts limbs < 3*2^width. Wrapped coefficients are 19;
; odd*odd terms have an extra factor 2. Scaled odd limbs remain below 2^32,
; and each unsigned product sum remains below 2^63. One full carry pass and
; two low-limb carries leave limb 2 at most 2^26; all other limbs are below
; their radix. This bounded redundant representation avoids a second full
; carry pass between ladder operations. Final serialization normalizes fully.
; Secret-dependent selection uses masks; all loops have public fixed bounds.
; Raw input/output uses 32-byte little-endian values, no scalar clamping.
; All 256 scalar bits are processed. Coordinate bit 255 is ignored.
; Win32 cdecl; exact aliases and unaligned byte inputs/outputs are supported.
.686P
.XMM
.model flat, C
OPTION CASEMAP:NONE
.const
ALIGN 16
avx_mask26 QWORD 4 DUP (03ffffffh)
avx_mask25 QWORD 4 DUP (01ffffffh)
avx_scale QWORD 4 DUP (121666)

avx_bias0 QWORD 4 DUP (134217690)
avx_bias1 QWORD 4 DUP (67108862)
avx_bias2 QWORD 4 DUP (134217726)
avx_bias3 QWORD 4 DUP (67108862)
avx_bias4 QWORD 4 DUP (134217726)
avx_bias5 QWORD 4 DUP (67108862)
avx_bias6 QWORD 4 DUP (134217726)
avx_bias7 QWORD 4 DUP (67108862)
avx_bias8 QWORD 4 DUP (134217726)
avx_bias9 QWORD 4 DUP (67108862)
.code
IFDEF SHARKSSL_X25519_TEST
sharkssl_x25519_mul4_avx2 PROC C PUBLIC
ELSE
sharkssl_x25519_mul4_avx2 PROC C PRIVATE
ENDIF
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, 960
    mov esi, esp
    mov esi, DWORD PTR [ebp+12]
    mov edx, DWORD PTR [ebp+16]
    mov edi, DWORD PTR [ebp+8]
    vmovdqu ymm0, YMMWORD PTR [edx+0]
    vpsllq ymm1, ymm0, 4
    vpaddq ymm1, ymm1, ymm0
    vpsllq ymm2, ymm0, 1
    vpaddq ymm1, ymm1, ymm2
    vmovdqu YMMWORD PTR [esp+0], ymm1
    vmovdqu ymm0, YMMWORD PTR [edx+32]
    vpsllq ymm1, ymm0, 4
    vpaddq ymm1, ymm1, ymm0
    vpsllq ymm2, ymm0, 1
    vpaddq ymm1, ymm1, ymm2
    vmovdqu YMMWORD PTR [esp+32], ymm1
    vmovdqu YMMWORD PTR [esp+352], ymm2
    vpsllq ymm1, ymm1, 1
    vmovdqu YMMWORD PTR [esp+672], ymm1
    vmovdqu ymm0, YMMWORD PTR [edx+64]
    vpsllq ymm1, ymm0, 4
    vpaddq ymm1, ymm1, ymm0
    vpsllq ymm2, ymm0, 1
    vpaddq ymm1, ymm1, ymm2
    vmovdqu YMMWORD PTR [esp+64], ymm1
    vmovdqu ymm0, YMMWORD PTR [edx+96]
    vpsllq ymm1, ymm0, 4
    vpaddq ymm1, ymm1, ymm0
    vpsllq ymm2, ymm0, 1
    vpaddq ymm1, ymm1, ymm2
    vmovdqu YMMWORD PTR [esp+96], ymm1
    vmovdqu YMMWORD PTR [esp+416], ymm2
    vpsllq ymm1, ymm1, 1
    vmovdqu YMMWORD PTR [esp+736], ymm1
    vmovdqu ymm0, YMMWORD PTR [edx+128]
    vpsllq ymm1, ymm0, 4
    vpaddq ymm1, ymm1, ymm0
    vpsllq ymm2, ymm0, 1
    vpaddq ymm1, ymm1, ymm2
    vmovdqu YMMWORD PTR [esp+128], ymm1
    vmovdqu ymm0, YMMWORD PTR [edx+160]
    vpsllq ymm1, ymm0, 4
    vpaddq ymm1, ymm1, ymm0
    vpsllq ymm2, ymm0, 1
    vpaddq ymm1, ymm1, ymm2
    vmovdqu YMMWORD PTR [esp+160], ymm1
    vmovdqu YMMWORD PTR [esp+480], ymm2
    vpsllq ymm1, ymm1, 1
    vmovdqu YMMWORD PTR [esp+800], ymm1
    vmovdqu ymm0, YMMWORD PTR [edx+192]
    vpsllq ymm1, ymm0, 4
    vpaddq ymm1, ymm1, ymm0
    vpsllq ymm2, ymm0, 1
    vpaddq ymm1, ymm1, ymm2
    vmovdqu YMMWORD PTR [esp+192], ymm1
    vmovdqu ymm0, YMMWORD PTR [edx+224]
    vpsllq ymm1, ymm0, 4
    vpaddq ymm1, ymm1, ymm0
    vpsllq ymm2, ymm0, 1
    vpaddq ymm1, ymm1, ymm2
    vmovdqu YMMWORD PTR [esp+224], ymm1
    vmovdqu YMMWORD PTR [esp+544], ymm2
    vpsllq ymm1, ymm1, 1
    vmovdqu YMMWORD PTR [esp+864], ymm1
    vmovdqu ymm0, YMMWORD PTR [edx+256]
    vpsllq ymm1, ymm0, 4
    vpaddq ymm1, ymm1, ymm0
    vpsllq ymm2, ymm0, 1
    vpaddq ymm1, ymm1, ymm2
    vmovdqu YMMWORD PTR [esp+256], ymm1
    vmovdqu ymm0, YMMWORD PTR [edx+288]
    vpsllq ymm1, ymm0, 4
    vpaddq ymm1, ymm1, ymm0
    vpsllq ymm2, ymm0, 1
    vpaddq ymm1, ymm1, ymm2
    vmovdqu YMMWORD PTR [esp+288], ymm1
    vmovdqu YMMWORD PTR [esp+608], ymm2
    vpsllq ymm1, ymm1, 1
    vmovdqu YMMWORD PTR [esp+928], ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+0]
    vpmuludq ymm3, ymm0, YMMWORD PTR [edx+0]
    vpmuludq ymm4, ymm0, YMMWORD PTR [edx+32]
    vpmuludq ymm5, ymm0, YMMWORD PTR [edx+64]
    vpmuludq ymm6, ymm0, YMMWORD PTR [edx+96]
    vmovdqu ymm0, YMMWORD PTR [esi+32]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+928]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+0]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+352]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+64]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+64]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+256]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+288]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+0]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+32]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+96]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+864]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+256]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+928]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+0]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+128]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+192]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+224]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+256]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+288]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+160]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+800]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+192]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+864]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+256]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+192]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+128]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+160]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+192]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+224]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+224]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+736]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+128]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+800]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+192]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+256]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+64]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+96]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+128]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+160]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+288]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+672]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+64]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+736]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+128]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu YMMWORD PTR [edi+0], ymm3
    vmovdqu YMMWORD PTR [edi+32], ymm4
    vmovdqu YMMWORD PTR [edi+64], ymm5
    vmovdqu YMMWORD PTR [edi+96], ymm6
    vmovdqu ymm0, YMMWORD PTR [esi+0]
    vpmuludq ymm3, ymm0, YMMWORD PTR [edx+128]
    vpmuludq ymm4, ymm0, YMMWORD PTR [edx+160]
    vpmuludq ymm5, ymm0, YMMWORD PTR [edx+192]
    vpmuludq ymm6, ymm0, YMMWORD PTR [edx+224]
    vmovdqu ymm0, YMMWORD PTR [esi+32]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+416]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+128]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+480]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+192]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+64]
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+64]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+96]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+128]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+160]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+96]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+352]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+64]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+416]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+128]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+128]
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+0]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+32]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+64]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+96]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+160]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+928]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+0]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+352]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+64]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+192]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+256]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+288]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+0]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+32]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+224]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+864]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+256]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+928]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+0]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+256]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+192]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+224]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+256]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+288]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+288]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+800]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+192]
    vpaddq ymm4, ymm4, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+864]
    vpaddq ymm5, ymm5, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+256]
    vpaddq ymm6, ymm6, ymm1
    vmovdqu YMMWORD PTR [edi+128], ymm3
    vmovdqu YMMWORD PTR [edi+160], ymm4
    vmovdqu YMMWORD PTR [edi+192], ymm5
    vmovdqu YMMWORD PTR [edi+224], ymm6
    vmovdqu ymm0, YMMWORD PTR [esi+0]
    vpmuludq ymm3, ymm0, YMMWORD PTR [edx+256]
    vpmuludq ymm4, ymm0, YMMWORD PTR [edx+288]
    vmovdqu ymm0, YMMWORD PTR [esi+32]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+544]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+256]
    vpaddq ymm4, ymm4, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+64]
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+192]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+224]
    vpaddq ymm4, ymm4, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+96]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+480]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+192]
    vpaddq ymm4, ymm4, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+128]
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+128]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+160]
    vpaddq ymm4, ymm4, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+160]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+416]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+128]
    vpaddq ymm4, ymm4, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+192]
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+64]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+96]
    vpaddq ymm4, ymm4, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+224]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+352]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+64]
    vpaddq ymm4, ymm4, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+256]
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+0]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+32]
    vpaddq ymm4, ymm4, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+288]
    vpmuludq ymm1, ymm0, YMMWORD PTR [esp+928]
    vpaddq ymm3, ymm3, ymm1
    vpmuludq ymm1, ymm0, YMMWORD PTR [edx+0]
    vpaddq ymm4, ymm4, ymm1
    vmovdqu YMMWORD PTR [edi+256], ymm3
    vmovdqu YMMWORD PTR [edi+288], ymm4
    vpxor ymm1, ymm1, ymm1
    vmovdqu ymm0, YMMWORD PTR [edi+0]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [edi+0], ymm0
    vmovdqu ymm0, YMMWORD PTR [edi+32]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [edi+32], ymm0
    vmovdqu ymm0, YMMWORD PTR [edi+64]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [edi+64], ymm0
    vmovdqu ymm0, YMMWORD PTR [edi+96]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [edi+96], ymm0
    vmovdqu ymm0, YMMWORD PTR [edi+128]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [edi+128], ymm0
    vmovdqu ymm0, YMMWORD PTR [edi+160]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [edi+160], ymm0
    vmovdqu ymm0, YMMWORD PTR [edi+192]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [edi+192], ymm0
    vmovdqu ymm0, YMMWORD PTR [edi+224]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [edi+224], ymm0
    vmovdqu ymm0, YMMWORD PTR [edi+256]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [edi+256], ymm0
    vmovdqu ymm0, YMMWORD PTR [edi+288]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [edi+288], ymm0
    vpsllq ymm2, ymm1, 4
    vpaddq ymm2, ymm2, ymm1
    vpsllq ymm1, ymm1, 1
    vpaddq ymm2, ymm2, ymm1
    vpaddq ymm2, ymm2, YMMWORD PTR [edi]
    vmovdqu YMMWORD PTR [edi], ymm2
    vpsrlq ymm1, ymm2, 26
    vpand ymm2, ymm2, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [edi], ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [edi+32]
    vmovdqu YMMWORD PTR [edi+32], ymm1
    vpsrlq ymm2, ymm1, 25
    vpand ymm1, ymm1, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [edi+32], ymm1
    vpaddq ymm2, ymm2, YMMWORD PTR [edi+64]
    vmovdqu YMMWORD PTR [edi+64], ymm2
    add esp, 960
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
sharkssl_x25519_mul4_avx2 ENDP

IFDEF SHARKSSL_X25519_TEST
sharkssl_x25519_inv4_avx2 PROC C PUBLIC
ELSE
sharkssl_x25519_inv4_avx2 PROC C PRIVATE
ENDIF
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, 1632
    mov esi, esp
    lea eax, [esi+1280]
    mov edx, DWORD PTR [ebp+12]
    mov ecx, DWORD PTR [ebp+12]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+0], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+32], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+64], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+96], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+128], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+160], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+192], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+224], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+256], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+288], ymm0
    lea eax, [esi+1280]
    lea edx, [esi+0]
    lea ecx, [esi+0]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+320], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+352], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+384], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+416], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+448], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+480], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+512], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+544], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+576], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+608], ymm0
    lea eax, [esi+1280]
    lea edx, [esi+320]
    lea ecx, [esi+320]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+320], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+352], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+384], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+416], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+448], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+480], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+512], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+544], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+576], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+608], ymm0
    lea eax, [esi+1280]
    mov edx, DWORD PTR [ebp+12]
    lea ecx, [esi+320]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+320], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+352], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+384], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+416], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+448], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+480], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+512], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+544], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+576], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+608], ymm0
    lea eax, [esi+1280]
    lea edx, [esi+0]
    lea ecx, [esi+320]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+0], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+32], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+64], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+96], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+128], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+160], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+192], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+224], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+256], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+288], ymm0
    lea eax, [esi+1280]
    lea edx, [esi+0]
    lea ecx, [esi+0]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    lea eax, [esi+1280]
    lea edx, [esi+320]
    lea ecx, [esi+640]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+320], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+352], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+384], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+416], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+448], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+480], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+512], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+544], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+576], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+608], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+320]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+352]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+384]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+416]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+448]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+480]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+512]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+544]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+576]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+608]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    mov DWORD PTR [esi+1600], 5
avx_inv5:
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+640]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    dec DWORD PTR [esi+1600]
    jnz avx_inv5
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+320]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+320], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+352], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+384], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+416], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+448], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+480], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+512], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+544], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+576], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+608], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+320]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+352]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+384]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+416]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+448]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+480]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+512]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+544]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+576]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+608]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    mov DWORD PTR [esi+1600], 10
avx_inv10:
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+640]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    dec DWORD PTR [esi+1600]
    jnz avx_inv10
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+320]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+640]
    vmovdqu YMMWORD PTR [esi+960], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+672]
    vmovdqu YMMWORD PTR [esi+992], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+704]
    vmovdqu YMMWORD PTR [esi+1024], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+736]
    vmovdqu YMMWORD PTR [esi+1056], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+768]
    vmovdqu YMMWORD PTR [esi+1088], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+800]
    vmovdqu YMMWORD PTR [esi+1120], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+832]
    vmovdqu YMMWORD PTR [esi+1152], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+864]
    vmovdqu YMMWORD PTR [esi+1184], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+896]
    vmovdqu YMMWORD PTR [esi+1216], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+928]
    vmovdqu YMMWORD PTR [esi+1248], ymm0
    mov DWORD PTR [esi+1600], 20
avx_inv20:
    lea eax, [esi+1280]
    lea edx, [esi+960]
    lea ecx, [esi+960]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+960], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+992], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+1024], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+1056], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+1088], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+1120], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+1152], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+1184], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+1216], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+1248], ymm0
    dec DWORD PTR [esi+1600]
    jnz avx_inv20
    lea eax, [esi+1280]
    lea edx, [esi+960]
    lea ecx, [esi+640]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    mov DWORD PTR [esi+1600], 10
avx_inv40:
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+640]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    dec DWORD PTR [esi+1600]
    jnz avx_inv40
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+320]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+320], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+352], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+384], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+416], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+448], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+480], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+512], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+544], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+576], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+608], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+320]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+352]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+384]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+416]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+448]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+480]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+512]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+544]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+576]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+608]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    mov DWORD PTR [esi+1600], 50
avx_inv50:
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+640]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    dec DWORD PTR [esi+1600]
    jnz avx_inv50
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+320]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+640]
    vmovdqu YMMWORD PTR [esi+960], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+672]
    vmovdqu YMMWORD PTR [esi+992], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+704]
    vmovdqu YMMWORD PTR [esi+1024], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+736]
    vmovdqu YMMWORD PTR [esi+1056], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+768]
    vmovdqu YMMWORD PTR [esi+1088], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+800]
    vmovdqu YMMWORD PTR [esi+1120], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+832]
    vmovdqu YMMWORD PTR [esi+1152], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+864]
    vmovdqu YMMWORD PTR [esi+1184], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+896]
    vmovdqu YMMWORD PTR [esi+1216], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+928]
    vmovdqu YMMWORD PTR [esi+1248], ymm0
    mov DWORD PTR [esi+1600], 100
avx_inv100:
    lea eax, [esi+1280]
    lea edx, [esi+960]
    lea ecx, [esi+960]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+960], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+992], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+1024], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+1056], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+1088], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+1120], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+1152], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+1184], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+1216], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+1248], ymm0
    dec DWORD PTR [esi+1600]
    jnz avx_inv100
    lea eax, [esi+1280]
    lea edx, [esi+960]
    lea ecx, [esi+640]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    mov DWORD PTR [esi+1600], 50
avx_inv200:
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+640]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+928], ymm0
    dec DWORD PTR [esi+1600]
    jnz avx_inv200
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+320]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+320], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+352], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+384], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+416], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+448], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+480], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+512], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+544], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+576], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+608], ymm0
    mov DWORD PTR [esi+1600], 5
avx_inv250:
    lea eax, [esi+1280]
    lea edx, [esi+320]
    lea ecx, [esi+320]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+320], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [esi+352], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [esi+384], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [esi+416], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [esi+448], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [esi+480], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [esi+512], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [esi+544], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [esi+576], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [esi+608], ymm0
    dec DWORD PTR [esi+1600]
    jnz avx_inv250
    lea eax, [esi+1280]
    lea edx, [esi+320]
    lea ecx, [esi+0]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    mov edi, DWORD PTR [ebp+8]
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [edi+0], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vmovdqu YMMWORD PTR [edi+32], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vmovdqu YMMWORD PTR [edi+64], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vmovdqu YMMWORD PTR [edi+96], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vmovdqu YMMWORD PTR [edi+128], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vmovdqu YMMWORD PTR [edi+160], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vmovdqu YMMWORD PTR [edi+192], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vmovdqu YMMWORD PTR [edi+224], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vmovdqu YMMWORD PTR [edi+256], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vmovdqu YMMWORD PTR [edi+288], ymm0
    add esp, 1632
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
sharkssl_x25519_inv4_avx2 ENDP

PUBLIC sharkssl_x25519_avx2
sharkssl_x25519_avx2 PROC C
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, 1648
    mov esi, esp
    vpxor ymm0, ymm0, ymm0
    mov edx, DWORD PTR [ebp+16]
    mov eax, DWORD PTR [edx+0]
    and eax, 67108863
    vmovd xmm1, eax
    vpbroadcastq ymm1, xmm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    mov eax, 1
    vmovd xmm4, eax
    vpbroadcastq ymm4, xmm4
    vpblendd ymm2, ymm2, ymm4, 0c3h
    vpblendd ymm3, ymm3, ymm4, 03fh
    vpblendd ymm2, ymm2, ymm1, 030h
    vpblendd ymm3, ymm3, ymm1, 0c0h
    vmovdqu YMMWORD PTR [esi+0], ymm2
    vmovdqu YMMWORD PTR [esi+320], ymm3
    mov eax, DWORD PTR [edx+0]
    mov ecx, DWORD PTR [edx+4]
    shrd eax, ecx, 26
    and eax, 33554431
    vmovd xmm1, eax
    vpbroadcastq ymm1, xmm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    vpblendd ymm2, ymm2, ymm1, 030h
    vpblendd ymm3, ymm3, ymm1, 0c0h
    vmovdqu YMMWORD PTR [esi+32], ymm2
    vmovdqu YMMWORD PTR [esi+352], ymm3
    mov eax, DWORD PTR [edx+4]
    mov ecx, DWORD PTR [edx+8]
    shrd eax, ecx, 19
    and eax, 67108863
    vmovd xmm1, eax
    vpbroadcastq ymm1, xmm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    vpblendd ymm2, ymm2, ymm1, 030h
    vpblendd ymm3, ymm3, ymm1, 0c0h
    vmovdqu YMMWORD PTR [esi+64], ymm2
    vmovdqu YMMWORD PTR [esi+384], ymm3
    mov eax, DWORD PTR [edx+8]
    mov ecx, DWORD PTR [edx+12]
    shrd eax, ecx, 13
    and eax, 33554431
    vmovd xmm1, eax
    vpbroadcastq ymm1, xmm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    vpblendd ymm2, ymm2, ymm1, 030h
    vpblendd ymm3, ymm3, ymm1, 0c0h
    vmovdqu YMMWORD PTR [esi+96], ymm2
    vmovdqu YMMWORD PTR [esi+416], ymm3
    mov eax, DWORD PTR [edx+12]
    mov ecx, DWORD PTR [edx+16]
    shrd eax, ecx, 6
    and eax, 67108863
    vmovd xmm1, eax
    vpbroadcastq ymm1, xmm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    vpblendd ymm2, ymm2, ymm1, 030h
    vpblendd ymm3, ymm3, ymm1, 0c0h
    vmovdqu YMMWORD PTR [esi+128], ymm2
    vmovdqu YMMWORD PTR [esi+448], ymm3
    mov eax, DWORD PTR [edx+16]
    and eax, 33554431
    vmovd xmm1, eax
    vpbroadcastq ymm1, xmm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    vpblendd ymm2, ymm2, ymm1, 030h
    vpblendd ymm3, ymm3, ymm1, 0c0h
    vmovdqu YMMWORD PTR [esi+160], ymm2
    vmovdqu YMMWORD PTR [esi+480], ymm3
    mov eax, DWORD PTR [edx+16]
    mov ecx, DWORD PTR [edx+20]
    shrd eax, ecx, 25
    and eax, 67108863
    vmovd xmm1, eax
    vpbroadcastq ymm1, xmm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    vpblendd ymm2, ymm2, ymm1, 030h
    vpblendd ymm3, ymm3, ymm1, 0c0h
    vmovdqu YMMWORD PTR [esi+192], ymm2
    vmovdqu YMMWORD PTR [esi+512], ymm3
    mov eax, DWORD PTR [edx+20]
    mov ecx, DWORD PTR [edx+24]
    shrd eax, ecx, 19
    and eax, 33554431
    vmovd xmm1, eax
    vpbroadcastq ymm1, xmm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    vpblendd ymm2, ymm2, ymm1, 030h
    vpblendd ymm3, ymm3, ymm1, 0c0h
    vmovdqu YMMWORD PTR [esi+224], ymm2
    vmovdqu YMMWORD PTR [esi+544], ymm3
    mov eax, DWORD PTR [edx+24]
    mov ecx, DWORD PTR [edx+28]
    shrd eax, ecx, 12
    and eax, 67108863
    vmovd xmm1, eax
    vpbroadcastq ymm1, xmm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    vpblendd ymm2, ymm2, ymm1, 030h
    vpblendd ymm3, ymm3, ymm1, 0c0h
    vmovdqu YMMWORD PTR [esi+256], ymm2
    vmovdqu YMMWORD PTR [esi+576], ymm3
    mov eax, DWORD PTR [edx+28]
    shr eax, 6
    and eax, 33554431
    vmovd xmm1, eax
    vpbroadcastq ymm1, xmm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    vpblendd ymm2, ymm2, ymm1, 030h
    vpblendd ymm3, ymm3, ymm1, 0c0h
    vmovdqu YMMWORD PTR [esi+288], ymm2
    vmovdqu YMMWORD PTR [esi+608], ymm3
    mov DWORD PTR [esi+1600], 255
    mov DWORD PTR [esi+1604], 0
avx_ladder:
    mov ecx, DWORD PTR [esi+1600]
    mov eax, ecx
    shr eax, 3
    mov edx, DWORD PTR [ebp+12]
    movzx eax, BYTE PTR [edx+eax]
    and ecx, 7
    shr eax, cl
    and eax, 1
    mov edx, eax
    xor eax, DWORD PTR [esi+1604]
    mov DWORD PTR [esi+1604], edx
    neg eax
    vmovd xmm7, eax
    vpbroadcastd ymm7, xmm7
    vmovdqu ymm0, YMMWORD PTR [esi+0]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+0], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+32]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+32], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+64]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+64], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+96]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+96], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+128]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+128], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+160]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+160], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+192]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+192], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+224]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+224], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+256]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+256], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+288]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+288], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+0]
    vpermq ymm1, ymm0, 0a0h
    vpermq ymm2, ymm0, 0f5h
    vpaddq ymm3, ymm1, ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [avx_bias0]
    vpsubq ymm1, ymm1, ymm2
    vpblendd ymm3, ymm3, ymm1, 0cch
    vpermq ymm4, ymm3, 014h
    vmovdqu YMMWORD PTR [esi+640], ymm3
    vmovdqu YMMWORD PTR [esi+960], ymm4
    vmovdqu ymm0, YMMWORD PTR [esi+32]
    vpermq ymm1, ymm0, 0a0h
    vpermq ymm2, ymm0, 0f5h
    vpaddq ymm3, ymm1, ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [avx_bias1]
    vpsubq ymm1, ymm1, ymm2
    vpblendd ymm3, ymm3, ymm1, 0cch
    vpermq ymm4, ymm3, 014h
    vmovdqu YMMWORD PTR [esi+672], ymm3
    vmovdqu YMMWORD PTR [esi+992], ymm4
    vmovdqu ymm0, YMMWORD PTR [esi+64]
    vpermq ymm1, ymm0, 0a0h
    vpermq ymm2, ymm0, 0f5h
    vpaddq ymm3, ymm1, ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [avx_bias2]
    vpsubq ymm1, ymm1, ymm2
    vpblendd ymm3, ymm3, ymm1, 0cch
    vpermq ymm4, ymm3, 014h
    vmovdqu YMMWORD PTR [esi+704], ymm3
    vmovdqu YMMWORD PTR [esi+1024], ymm4
    vmovdqu ymm0, YMMWORD PTR [esi+96]
    vpermq ymm1, ymm0, 0a0h
    vpermq ymm2, ymm0, 0f5h
    vpaddq ymm3, ymm1, ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [avx_bias3]
    vpsubq ymm1, ymm1, ymm2
    vpblendd ymm3, ymm3, ymm1, 0cch
    vpermq ymm4, ymm3, 014h
    vmovdqu YMMWORD PTR [esi+736], ymm3
    vmovdqu YMMWORD PTR [esi+1056], ymm4
    vmovdqu ymm0, YMMWORD PTR [esi+128]
    vpermq ymm1, ymm0, 0a0h
    vpermq ymm2, ymm0, 0f5h
    vpaddq ymm3, ymm1, ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [avx_bias4]
    vpsubq ymm1, ymm1, ymm2
    vpblendd ymm3, ymm3, ymm1, 0cch
    vpermq ymm4, ymm3, 014h
    vmovdqu YMMWORD PTR [esi+768], ymm3
    vmovdqu YMMWORD PTR [esi+1088], ymm4
    vmovdqu ymm0, YMMWORD PTR [esi+160]
    vpermq ymm1, ymm0, 0a0h
    vpermq ymm2, ymm0, 0f5h
    vpaddq ymm3, ymm1, ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [avx_bias5]
    vpsubq ymm1, ymm1, ymm2
    vpblendd ymm3, ymm3, ymm1, 0cch
    vpermq ymm4, ymm3, 014h
    vmovdqu YMMWORD PTR [esi+800], ymm3
    vmovdqu YMMWORD PTR [esi+1120], ymm4
    vmovdqu ymm0, YMMWORD PTR [esi+192]
    vpermq ymm1, ymm0, 0a0h
    vpermq ymm2, ymm0, 0f5h
    vpaddq ymm3, ymm1, ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [avx_bias6]
    vpsubq ymm1, ymm1, ymm2
    vpblendd ymm3, ymm3, ymm1, 0cch
    vpermq ymm4, ymm3, 014h
    vmovdqu YMMWORD PTR [esi+832], ymm3
    vmovdqu YMMWORD PTR [esi+1152], ymm4
    vmovdqu ymm0, YMMWORD PTR [esi+224]
    vpermq ymm1, ymm0, 0a0h
    vpermq ymm2, ymm0, 0f5h
    vpaddq ymm3, ymm1, ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [avx_bias7]
    vpsubq ymm1, ymm1, ymm2
    vpblendd ymm3, ymm3, ymm1, 0cch
    vpermq ymm4, ymm3, 014h
    vmovdqu YMMWORD PTR [esi+864], ymm3
    vmovdqu YMMWORD PTR [esi+1184], ymm4
    vmovdqu ymm0, YMMWORD PTR [esi+256]
    vpermq ymm1, ymm0, 0a0h
    vpermq ymm2, ymm0, 0f5h
    vpaddq ymm3, ymm1, ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [avx_bias8]
    vpsubq ymm1, ymm1, ymm2
    vpblendd ymm3, ymm3, ymm1, 0cch
    vpermq ymm4, ymm3, 014h
    vmovdqu YMMWORD PTR [esi+896], ymm3
    vmovdqu YMMWORD PTR [esi+1216], ymm4
    vmovdqu ymm0, YMMWORD PTR [esi+288]
    vpermq ymm1, ymm0, 0a0h
    vpermq ymm2, ymm0, 0f5h
    vpaddq ymm3, ymm1, ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [avx_bias9]
    vpsubq ymm1, ymm1, ymm2
    vpblendd ymm3, ymm3, ymm1, 0cch
    vpermq ymm4, ymm3, 014h
    vmovdqu YMMWORD PTR [esi+928], ymm3
    vmovdqu YMMWORD PTR [esi+1248], ymm4
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+960]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vmovdqu ymm0, YMMWORD PTR [esi+1280]
    vpermq ymm1, ymm0, 000h
    vpermq ymm2, ymm0, 055h
    vpermq ymm3, ymm0, 0aah
    vpermq ymm4, ymm0, 0ffh
    vpaddq ymm5, ymm1, YMMWORD PTR [avx_bias0]
    vpsubq ymm5, ymm5, ymm2
    vpaddq ymm6, ymm3, ymm4
    vpaddq ymm7, ymm4, YMMWORD PTR [avx_bias0]
    vpsubq ymm7, ymm7, ymm3
    vpblendd ymm1, ymm1, ymm5, 00ch
    vpblendd ymm1, ymm1, ymm6, 030h
    vpblendd ymm1, ymm1, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+640], ymm1
    vpmuludq ymm5, ymm5, YMMWORD PTR [avx_scale]
    vpaddq ymm5, ymm5, ymm2
    vpblendd ymm2, ymm2, ymm5, 00ch
    vpblendd ymm2, ymm2, ymm6, 030h
    vpblendd ymm2, ymm2, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+960], ymm2
    vmovdqu ymm0, YMMWORD PTR [esi+1312]
    vpermq ymm1, ymm0, 000h
    vpermq ymm2, ymm0, 055h
    vpermq ymm3, ymm0, 0aah
    vpermq ymm4, ymm0, 0ffh
    vpaddq ymm5, ymm1, YMMWORD PTR [avx_bias1]
    vpsubq ymm5, ymm5, ymm2
    vpaddq ymm6, ymm3, ymm4
    vpaddq ymm7, ymm4, YMMWORD PTR [avx_bias1]
    vpsubq ymm7, ymm7, ymm3
    vpblendd ymm1, ymm1, ymm5, 00ch
    vpblendd ymm1, ymm1, ymm6, 030h
    vpblendd ymm1, ymm1, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+672], ymm1
    vpmuludq ymm5, ymm5, YMMWORD PTR [avx_scale]
    vpaddq ymm5, ymm5, ymm2
    vpblendd ymm2, ymm2, ymm5, 00ch
    vpblendd ymm2, ymm2, ymm6, 030h
    vpblendd ymm2, ymm2, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+992], ymm2
    vmovdqu ymm0, YMMWORD PTR [esi+1344]
    vpermq ymm1, ymm0, 000h
    vpermq ymm2, ymm0, 055h
    vpermq ymm3, ymm0, 0aah
    vpermq ymm4, ymm0, 0ffh
    vpaddq ymm5, ymm1, YMMWORD PTR [avx_bias2]
    vpsubq ymm5, ymm5, ymm2
    vpaddq ymm6, ymm3, ymm4
    vpaddq ymm7, ymm4, YMMWORD PTR [avx_bias2]
    vpsubq ymm7, ymm7, ymm3
    vpblendd ymm1, ymm1, ymm5, 00ch
    vpblendd ymm1, ymm1, ymm6, 030h
    vpblendd ymm1, ymm1, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+704], ymm1
    vpmuludq ymm5, ymm5, YMMWORD PTR [avx_scale]
    vpaddq ymm5, ymm5, ymm2
    vpblendd ymm2, ymm2, ymm5, 00ch
    vpblendd ymm2, ymm2, ymm6, 030h
    vpblendd ymm2, ymm2, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+1024], ymm2
    vmovdqu ymm0, YMMWORD PTR [esi+1376]
    vpermq ymm1, ymm0, 000h
    vpermq ymm2, ymm0, 055h
    vpermq ymm3, ymm0, 0aah
    vpermq ymm4, ymm0, 0ffh
    vpaddq ymm5, ymm1, YMMWORD PTR [avx_bias3]
    vpsubq ymm5, ymm5, ymm2
    vpaddq ymm6, ymm3, ymm4
    vpaddq ymm7, ymm4, YMMWORD PTR [avx_bias3]
    vpsubq ymm7, ymm7, ymm3
    vpblendd ymm1, ymm1, ymm5, 00ch
    vpblendd ymm1, ymm1, ymm6, 030h
    vpblendd ymm1, ymm1, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+736], ymm1
    vpmuludq ymm5, ymm5, YMMWORD PTR [avx_scale]
    vpaddq ymm5, ymm5, ymm2
    vpblendd ymm2, ymm2, ymm5, 00ch
    vpblendd ymm2, ymm2, ymm6, 030h
    vpblendd ymm2, ymm2, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+1056], ymm2
    vmovdqu ymm0, YMMWORD PTR [esi+1408]
    vpermq ymm1, ymm0, 000h
    vpermq ymm2, ymm0, 055h
    vpermq ymm3, ymm0, 0aah
    vpermq ymm4, ymm0, 0ffh
    vpaddq ymm5, ymm1, YMMWORD PTR [avx_bias4]
    vpsubq ymm5, ymm5, ymm2
    vpaddq ymm6, ymm3, ymm4
    vpaddq ymm7, ymm4, YMMWORD PTR [avx_bias4]
    vpsubq ymm7, ymm7, ymm3
    vpblendd ymm1, ymm1, ymm5, 00ch
    vpblendd ymm1, ymm1, ymm6, 030h
    vpblendd ymm1, ymm1, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+768], ymm1
    vpmuludq ymm5, ymm5, YMMWORD PTR [avx_scale]
    vpaddq ymm5, ymm5, ymm2
    vpblendd ymm2, ymm2, ymm5, 00ch
    vpblendd ymm2, ymm2, ymm6, 030h
    vpblendd ymm2, ymm2, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+1088], ymm2
    vmovdqu ymm0, YMMWORD PTR [esi+1440]
    vpermq ymm1, ymm0, 000h
    vpermq ymm2, ymm0, 055h
    vpermq ymm3, ymm0, 0aah
    vpermq ymm4, ymm0, 0ffh
    vpaddq ymm5, ymm1, YMMWORD PTR [avx_bias5]
    vpsubq ymm5, ymm5, ymm2
    vpaddq ymm6, ymm3, ymm4
    vpaddq ymm7, ymm4, YMMWORD PTR [avx_bias5]
    vpsubq ymm7, ymm7, ymm3
    vpblendd ymm1, ymm1, ymm5, 00ch
    vpblendd ymm1, ymm1, ymm6, 030h
    vpblendd ymm1, ymm1, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+800], ymm1
    vpmuludq ymm5, ymm5, YMMWORD PTR [avx_scale]
    vpaddq ymm5, ymm5, ymm2
    vpblendd ymm2, ymm2, ymm5, 00ch
    vpblendd ymm2, ymm2, ymm6, 030h
    vpblendd ymm2, ymm2, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+1120], ymm2
    vmovdqu ymm0, YMMWORD PTR [esi+1472]
    vpermq ymm1, ymm0, 000h
    vpermq ymm2, ymm0, 055h
    vpermq ymm3, ymm0, 0aah
    vpermq ymm4, ymm0, 0ffh
    vpaddq ymm5, ymm1, YMMWORD PTR [avx_bias6]
    vpsubq ymm5, ymm5, ymm2
    vpaddq ymm6, ymm3, ymm4
    vpaddq ymm7, ymm4, YMMWORD PTR [avx_bias6]
    vpsubq ymm7, ymm7, ymm3
    vpblendd ymm1, ymm1, ymm5, 00ch
    vpblendd ymm1, ymm1, ymm6, 030h
    vpblendd ymm1, ymm1, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+832], ymm1
    vpmuludq ymm5, ymm5, YMMWORD PTR [avx_scale]
    vpaddq ymm5, ymm5, ymm2
    vpblendd ymm2, ymm2, ymm5, 00ch
    vpblendd ymm2, ymm2, ymm6, 030h
    vpblendd ymm2, ymm2, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+1152], ymm2
    vmovdqu ymm0, YMMWORD PTR [esi+1504]
    vpermq ymm1, ymm0, 000h
    vpermq ymm2, ymm0, 055h
    vpermq ymm3, ymm0, 0aah
    vpermq ymm4, ymm0, 0ffh
    vpaddq ymm5, ymm1, YMMWORD PTR [avx_bias7]
    vpsubq ymm5, ymm5, ymm2
    vpaddq ymm6, ymm3, ymm4
    vpaddq ymm7, ymm4, YMMWORD PTR [avx_bias7]
    vpsubq ymm7, ymm7, ymm3
    vpblendd ymm1, ymm1, ymm5, 00ch
    vpblendd ymm1, ymm1, ymm6, 030h
    vpblendd ymm1, ymm1, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+864], ymm1
    vpmuludq ymm5, ymm5, YMMWORD PTR [avx_scale]
    vpaddq ymm5, ymm5, ymm2
    vpblendd ymm2, ymm2, ymm5, 00ch
    vpblendd ymm2, ymm2, ymm6, 030h
    vpblendd ymm2, ymm2, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+1184], ymm2
    vmovdqu ymm0, YMMWORD PTR [esi+1536]
    vpermq ymm1, ymm0, 000h
    vpermq ymm2, ymm0, 055h
    vpermq ymm3, ymm0, 0aah
    vpermq ymm4, ymm0, 0ffh
    vpaddq ymm5, ymm1, YMMWORD PTR [avx_bias8]
    vpsubq ymm5, ymm5, ymm2
    vpaddq ymm6, ymm3, ymm4
    vpaddq ymm7, ymm4, YMMWORD PTR [avx_bias8]
    vpsubq ymm7, ymm7, ymm3
    vpblendd ymm1, ymm1, ymm5, 00ch
    vpblendd ymm1, ymm1, ymm6, 030h
    vpblendd ymm1, ymm1, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+896], ymm1
    vpmuludq ymm5, ymm5, YMMWORD PTR [avx_scale]
    vpaddq ymm5, ymm5, ymm2
    vpblendd ymm2, ymm2, ymm5, 00ch
    vpblendd ymm2, ymm2, ymm6, 030h
    vpblendd ymm2, ymm2, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+1216], ymm2
    vmovdqu ymm0, YMMWORD PTR [esi+1568]
    vpermq ymm1, ymm0, 000h
    vpermq ymm2, ymm0, 055h
    vpermq ymm3, ymm0, 0aah
    vpermq ymm4, ymm0, 0ffh
    vpaddq ymm5, ymm1, YMMWORD PTR [avx_bias9]
    vpsubq ymm5, ymm5, ymm2
    vpaddq ymm6, ymm3, ymm4
    vpaddq ymm7, ymm4, YMMWORD PTR [avx_bias9]
    vpsubq ymm7, ymm7, ymm3
    vpblendd ymm1, ymm1, ymm5, 00ch
    vpblendd ymm1, ymm1, ymm6, 030h
    vpblendd ymm1, ymm1, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+928], ymm1
    vpmuludq ymm5, ymm5, YMMWORD PTR [avx_scale]
    vpaddq ymm5, ymm5, ymm2
    vpblendd ymm2, ymm2, ymm5, 00ch
    vpblendd ymm2, ymm2, ymm6, 030h
    vpblendd ymm2, ymm2, ymm7, 0c0h
    vmovdqu YMMWORD PTR [esi+1248], ymm2
    vpxor ymm1, ymm1, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+960+0]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+960+0], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+960+32]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+960+32], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+960+64]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+960+64], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+960+96]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+960+96], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+960+128]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+960+128], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+960+160]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+960+160], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+960+192]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+960+192], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+960+224]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+960+224], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+960+256]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+960+256], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+960+288]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+960+288], ymm0
    vpsllq ymm2, ymm1, 4
    vpaddq ymm2, ymm2, ymm1
    vpsllq ymm1, ymm1, 1
    vpaddq ymm2, ymm2, ymm1
    vpaddq ymm2, ymm2, YMMWORD PTR [esi+960]
    vmovdqu YMMWORD PTR [esi+960], ymm2
    vpsrlq ymm1, ymm2, 26
    vpand ymm2, ymm2, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+960], ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [esi+960+32]
    vmovdqu YMMWORD PTR [esi+960+32], ymm1
    vpsrlq ymm2, ymm1, 25
    vpand ymm1, ymm1, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+960+32], ymm1
    vpaddq ymm2, ymm2, YMMWORD PTR [esi+960+64]
    vmovdqu YMMWORD PTR [esi+960+64], ymm2
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+960]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    lea eax, [esi+0]
    lea edx, [esi+1280]
    lea ecx, [esi+320]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    dec DWORD PTR [esi+1600]
    jns avx_ladder
    mov eax, DWORD PTR [esi+1604]
    neg eax
    vmovd xmm7, eax
    vpbroadcastd ymm7, xmm7
    vmovdqu ymm0, YMMWORD PTR [esi+0]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+0], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+32]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+32], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+64]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+64], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+96]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+96], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+128]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+128], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+160]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+160], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+192]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+192], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+224]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+224], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+256]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+256], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+288]
    vpermq ymm1, ymm0, 04eh
    vpxor ymm1, ymm1, ymm0
    vpand ymm1, ymm1, ymm7
    vpxor ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [esi+288], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+0]
    vpermq ymm1, ymm0, 055h
    vpermq ymm0, ymm0, 000h
    vmovdqu YMMWORD PTR [esi+640], ymm0
    vmovdqu YMMWORD PTR [esi+960], ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+32]
    vpermq ymm1, ymm0, 055h
    vpermq ymm0, ymm0, 000h
    vmovdqu YMMWORD PTR [esi+672], ymm0
    vmovdqu YMMWORD PTR [esi+992], ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+64]
    vpermq ymm1, ymm0, 055h
    vpermq ymm0, ymm0, 000h
    vmovdqu YMMWORD PTR [esi+704], ymm0
    vmovdqu YMMWORD PTR [esi+1024], ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+96]
    vpermq ymm1, ymm0, 055h
    vpermq ymm0, ymm0, 000h
    vmovdqu YMMWORD PTR [esi+736], ymm0
    vmovdqu YMMWORD PTR [esi+1056], ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+128]
    vpermq ymm1, ymm0, 055h
    vpermq ymm0, ymm0, 000h
    vmovdqu YMMWORD PTR [esi+768], ymm0
    vmovdqu YMMWORD PTR [esi+1088], ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+160]
    vpermq ymm1, ymm0, 055h
    vpermq ymm0, ymm0, 000h
    vmovdqu YMMWORD PTR [esi+800], ymm0
    vmovdqu YMMWORD PTR [esi+1120], ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+192]
    vpermq ymm1, ymm0, 055h
    vpermq ymm0, ymm0, 000h
    vmovdqu YMMWORD PTR [esi+832], ymm0
    vmovdqu YMMWORD PTR [esi+1152], ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+224]
    vpermq ymm1, ymm0, 055h
    vpermq ymm0, ymm0, 000h
    vmovdqu YMMWORD PTR [esi+864], ymm0
    vmovdqu YMMWORD PTR [esi+1184], ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+256]
    vpermq ymm1, ymm0, 055h
    vpermq ymm0, ymm0, 000h
    vmovdqu YMMWORD PTR [esi+896], ymm0
    vmovdqu YMMWORD PTR [esi+1216], ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+288]
    vpermq ymm1, ymm0, 055h
    vpermq ymm0, ymm0, 000h
    vmovdqu YMMWORD PTR [esi+928], ymm0
    vmovdqu YMMWORD PTR [esi+1248], ymm1
    lea eax, [esi+960]
    push eax
    push eax
    call sharkssl_x25519_inv4_avx2
    add esp, 8
    lea eax, [esi+1280]
    lea edx, [esi+640]
    lea ecx, [esi+960]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul4_avx2
    add esp, 12
    vpxor ymm1, ymm1, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+1280+0]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280+0], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+32]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+1280+32], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+64]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280+64], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+96]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+1280+96], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+128]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280+128], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+160]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+1280+160], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+192]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280+192], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+224]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+1280+224], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+256]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280+256], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+288]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+1280+288], ymm0
    vpsllq ymm2, ymm1, 4
    vpaddq ymm2, ymm2, ymm1
    vpsllq ymm1, ymm1, 1
    vpaddq ymm2, ymm2, ymm1
    vpaddq ymm2, ymm2, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+1280], ymm2
    vpxor ymm1, ymm1, ymm1
    vmovdqu ymm0, YMMWORD PTR [esi+1280+0]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280+0], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+32]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+1280+32], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+64]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280+64], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+96]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+1280+96], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+128]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280+128], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+160]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+1280+160], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+192]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280+192], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+224]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+1280+224], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+256]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 26
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280+256], ymm0
    vmovdqu ymm0, YMMWORD PTR [esi+1280+288]
    vpaddq ymm0, ymm0, ymm1
    vpsrlq ymm1, ymm0, 25
    vpand ymm0, ymm0, YMMWORD PTR [avx_mask25]
    vmovdqu YMMWORD PTR [esi+1280+288], ymm0
    vpsllq ymm2, ymm1, 4
    vpaddq ymm2, ymm2, ymm1
    vpsllq ymm1, ymm1, 1
    vpaddq ymm2, ymm2, ymm1
    vpaddq ymm2, ymm2, YMMWORD PTR [esi+1280]
    vmovdqu YMMWORD PTR [esi+1280], ymm2
    vpsrlq ymm1, ymm2, 26
    vpand ymm2, ymm2, YMMWORD PTR [avx_mask26]
    vmovdqu YMMWORD PTR [esi+1280], ymm2
    vpaddq ymm1, ymm1, YMMWORD PTR [esi+1280+32]
    vmovdqu YMMWORD PTR [esi+1280+32], ymm1
    mov DWORD PTR [esi+0], 0
    mov DWORD PTR [esi+4], 0
    mov DWORD PTR [esi+8], 0
    mov DWORD PTR [esi+12], 0
    mov DWORD PTR [esi+16], 0
    mov DWORD PTR [esi+20], 0
    mov DWORD PTR [esi+24], 0
    mov DWORD PTR [esi+28], 0
    mov eax, DWORD PTR [esi+1280]
    mov edx, eax
    shl eax, 0
    or DWORD PTR [esi+0], eax
    mov eax, DWORD PTR [esi+1312]
    mov edx, eax
    shl eax, 26
    or DWORD PTR [esi+0], eax
    shr edx, 6
    or DWORD PTR [esi+4], edx
    mov eax, DWORD PTR [esi+1344]
    mov edx, eax
    shl eax, 19
    or DWORD PTR [esi+4], eax
    shr edx, 13
    or DWORD PTR [esi+8], edx
    mov eax, DWORD PTR [esi+1376]
    mov edx, eax
    shl eax, 13
    or DWORD PTR [esi+8], eax
    shr edx, 19
    or DWORD PTR [esi+12], edx
    mov eax, DWORD PTR [esi+1408]
    mov edx, eax
    shl eax, 6
    or DWORD PTR [esi+12], eax
    mov eax, DWORD PTR [esi+1440]
    mov edx, eax
    shl eax, 0
    or DWORD PTR [esi+16], eax
    mov eax, DWORD PTR [esi+1472]
    mov edx, eax
    shl eax, 25
    or DWORD PTR [esi+16], eax
    shr edx, 7
    or DWORD PTR [esi+20], edx
    mov eax, DWORD PTR [esi+1504]
    mov edx, eax
    shl eax, 19
    or DWORD PTR [esi+20], eax
    shr edx, 13
    or DWORD PTR [esi+24], edx
    mov eax, DWORD PTR [esi+1536]
    mov edx, eax
    shl eax, 12
    or DWORD PTR [esi+24], eax
    shr edx, 20
    or DWORD PTR [esi+28], edx
    mov eax, DWORD PTR [esi+1568]
    mov edx, eax
    shl eax, 6
    or DWORD PTR [esi+28], eax
    mov eax, DWORD PTR [esi+0]
    add eax, 19
    mov DWORD PTR [esi+32], eax
    mov eax, DWORD PTR [esi+4]
    adc eax, 0
    mov DWORD PTR [esi+36], eax
    mov eax, DWORD PTR [esi+8]
    adc eax, 0
    mov DWORD PTR [esi+40], eax
    mov eax, DWORD PTR [esi+12]
    adc eax, 0
    mov DWORD PTR [esi+44], eax
    mov eax, DWORD PTR [esi+16]
    adc eax, 0
    mov DWORD PTR [esi+48], eax
    mov eax, DWORD PTR [esi+20]
    adc eax, 0
    mov DWORD PTR [esi+52], eax
    mov eax, DWORD PTR [esi+24]
    adc eax, 0
    mov DWORD PTR [esi+56], eax
    mov eax, DWORD PTR [esi+28]
    adc eax, 0
    mov DWORD PTR [esi+60], eax
    mov edx, eax
    sar edx, 31
    and DWORD PTR [esi+60], 7fffffffh
    mov edi, DWORD PTR [ebp+8]
    mov eax, DWORD PTR [esi+0]
    mov ecx, DWORD PTR [esi+32]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+0], eax
    mov eax, DWORD PTR [esi+4]
    mov ecx, DWORD PTR [esi+36]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+4], eax
    mov eax, DWORD PTR [esi+8]
    mov ecx, DWORD PTR [esi+40]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+8], eax
    mov eax, DWORD PTR [esi+12]
    mov ecx, DWORD PTR [esi+44]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+12], eax
    mov eax, DWORD PTR [esi+16]
    mov ecx, DWORD PTR [esi+48]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+16], eax
    mov eax, DWORD PTR [esi+20]
    mov ecx, DWORD PTR [esi+52]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+20], eax
    mov eax, DWORD PTR [esi+24]
    mov ecx, DWORD PTR [esi+56]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+24], eax
    mov eax, DWORD PTR [esi+28]
    mov ecx, DWORD PTR [esi+60]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+28], eax
    ; Deepest nested frame is inversion + multiply, including arguments.
    sub esp, 2816
    xor eax, eax
    mov ecx, 1116
    mov edi, esp
    rep stosd
    add esp, 2816
    vzeroall
    xor ecx, ecx
    xor edx, edx
    add esp, 1648
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
sharkssl_x25519_avx2 ENDP

END
