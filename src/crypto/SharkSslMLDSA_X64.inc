;#
;#     ____             _________                __                _
;#    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
;#   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
;#  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
;# /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
;#                                                       /____/
;#
;#                 SharkSSL Embedded SSL/TLS Stack
;#***************************************************************************
;#   PROGRAM MODULE
;#
;#   $Id: SharkSslMLDSA_X64.inc 6957 2026-11-27 09:45:50Z gianluca $
;#
;#   COPYRIGHT:  Real Time Logic LLC, 2026
;#
;#   This software is copyrighted by and is the sole property of Real
;#   Time Logic LLC.  All rights, title, ownership, or other interests in
;#   the software remain the property of Real Time Logic LLC.  This
;#   software may only be used in accordance with the terms and
;#   conditions stipulated in the corresponding license agreement under
;#   which the software has been supplied.  Any unauthorized use,
;#   duplication, transmission, distribution, or disclosure of this
;#   software is expressly forbidden.
;#
;#   This Copyright notice may not be removed or modified without prior
;#   written consent of Real Time Logic LLC.
;#
;#   Real Time Logic LLC. reserves the right to modify this software
;#   without notice.
;#
;#               http://www.realtimelogic.com
;#               http://www.sharkssl.com
;#***************************************************************************
;#
;#


;# RTL implementation from NIST FIPS 204 section 7.5, Algorithms 41/42.
;# One stage of 128 butterflies. RCX points to 256 canonical coefficients,
;# EDX is the signed byte stride (negative for inverse), and R8/R9 walk
;# the roots and their floor(root * 2^32 / q) quotients in stage order.
;# Only public indices and the transform direction control branches.
    lea rax, [rcx+1024]
    mov r10d, edx
    test edx, edx
    jns mldStrideReady
    neg r10d
mldStrideReady:
    mov r11d, 8380417
    vmovd xmm5, r11d
    vpbroadcastd ymm5, xmm5
mldGroup:
    cmp r10d, 16
    jbe mldShort
    lea r11, [rcx+r10]
    vpbroadcastd ymm2, DWORD PTR [r8]
    vpbroadcastd ymm3, DWORD PTR [r9]
    vmovdqa ymm4, ymm3
    test edx, edx
    js mldPrevRoot
    add r8, 4
    add r9, 4
    jmp mldWide
mldPrevRoot:
    sub r8, 4
    sub r9, 4
mldWide:
    vmovdqu ymm6, YMMWORD PTR [rcx]
    vmovdqu ymm7, YMMWORD PTR [rcx+r10]
    jmp mldButterfly

;# The short stages pack eight butterflies from adjacent groups. For strides
;# of one and two words, lane-local shuffles visit pairs in order 0,2,1,3.
;# Permute the roots into that same order, reversing them for inverse stages.
mldShort:
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+32]
    cmp r10d, 16
    je mldFour
    cmp r10d, 8
    je mldTwo
    vshufps ymm6, ymm0, ymm1, 136
    vshufps ymm7, ymm0, ymm1, 221
    test edx, edx
    js mldPrevEight
    vpermq ymm2, YMMWORD PTR [r8], 216
    vpermq ymm3, YMMWORD PTR [r9], 216
    add r8, 32
    add r9, 32
    jmp mldOddQuotients
mldPrevEight:
    vpermq ymm2, YMMWORD PTR [r8-28], 39
    vpermq ymm3, YMMWORD PTR [r9-28], 39
    vpshufd ymm2, ymm2, 177
    vpshufd ymm3, ymm3, 177
    sub r8, 32
    sub r9, 32
    jmp mldOddQuotients
mldTwo:
    vshufps ymm6, ymm0, ymm1, 68
    vshufps ymm7, ymm0, ymm1, 238
    test edx, edx
    js mldPrevFour
    vpmovzxdq ymm2, XMMWORD PTR [r8]
    vpmovzxdq ymm3, XMMWORD PTR [r9]
    vpermq ymm2, ymm2, 216
    vpermq ymm3, ymm3, 216
    add r8, 16
    add r9, 16
    jmp mldRepeatTwo
mldPrevFour:
    vpmovzxdq ymm2, XMMWORD PTR [r8-12]
    vpmovzxdq ymm3, XMMWORD PTR [r9-12]
    vpermq ymm2, ymm2, 39
    vpermq ymm3, ymm3, 39
    sub r8, 16
    sub r9, 16
mldRepeatTwo:
    vpshufd ymm2, ymm2, 160
    vpshufd ymm3, ymm3, 160
    jmp mldOddQuotients
mldFour:
    vperm2i128 ymm6, ymm0, ymm1, 32
    vperm2i128 ymm7, ymm0, ymm1, 49
    test edx, edx
    js mldPrevTwo
    vpmovzxdq xmm2, QWORD PTR [r8]
    vpmovzxdq xmm3, QWORD PTR [r9]
    add r8, 8
    add r9, 8
    jmp mldRepeatFour
mldPrevTwo:
    vpmovzxdq xmm2, QWORD PTR [r8-4]
    vpmovzxdq xmm3, QWORD PTR [r9-4]
    vpshufd xmm2, xmm2, 78
    vpshufd xmm3, xmm3, 78
    sub r8, 8
    sub r9, 8
mldRepeatFour:
    vpmovzxdq ymm2, xmm2
    vpmovzxdq ymm3, xmm3
    vpshufd ymm2, ymm2, 0
    vpshufd ymm3, ymm3, 0
mldOddQuotients:
    vpsrlq ymm4, ymm3, 32
mldButterfly:
    test edx, edx
    jns mldMultiply
;# Inverse uses the positive table root times (y-x).
    vpaddd ymm0, ymm6, ymm7
    vpsubd ymm7, ymm7, ymm6
    vpaddd ymm1, ymm7, ymm5
    vpminud ymm7, ymm7, ymm1
    vpsubd ymm1, ymm0, ymm5
    vpminud ymm6, ymm0, ymm1
mldMultiply:
;# Shoup's quotient underestimates floor(y*root/q) by at most one for
;# canonical y. Blend the high words of the even and odd products, then
;# reduce all eight low-word differences with one conditional subtraction.
    vpsrlq ymm1, ymm7, 32
    vpmuludq ymm0, ymm7, ymm3
    vpmuludq ymm1, ymm1, ymm4
    vpsrlq ymm0, ymm0, 32
    vpblendd ymm0, ymm0, ymm1, 170
    vpmulld ymm0, ymm0, ymm5
    vpmulld ymm7, ymm7, ymm2
    vpsubd ymm7, ymm7, ymm0
    vpsubd ymm0, ymm7, ymm5
    vpminud ymm7, ymm7, ymm0
    test edx, edx
    js mldStore
    vpsubd ymm0, ymm6, ymm7
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm1, ymm0, ymm5
    vpminud ymm7, ymm0, ymm1
    vpsubd ymm1, ymm6, ymm5
    vpminud ymm6, ymm6, ymm1
mldStore:
    cmp r10d, 16
    jbe mldStoreShort
    vmovdqu YMMWORD PTR [rcx], ymm6
    vmovdqu YMMWORD PTR [rcx+r10], ymm7
    add rcx, 32
    cmp rcx, r11
    jb mldWide
    add rcx, r10
    jmp mldNext
mldStoreShort:
    je mldStoreFour
    cmp r10d, 8
    je mldStoreTwo
    vpunpckldq ymm0, ymm6, ymm7
    vpunpckhdq ymm1, ymm6, ymm7
    jmp mldStorePair
mldStoreTwo:
    vpunpcklqdq ymm0, ymm6, ymm7
    vpunpckhqdq ymm1, ymm6, ymm7
    jmp mldStorePair
mldStoreFour:
    vperm2i128 ymm0, ymm6, ymm7, 32
    vperm2i128 ymm1, ymm6, ymm7, 49
mldStorePair:
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+32], ymm1
    add rcx, 64
mldNext:
    cmp rcx, rax
    jb mldGroup
    vzeroupper
