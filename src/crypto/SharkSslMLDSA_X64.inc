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
;#   $Id: SharkSslMLDSA_X64.inc 7225 2026-12-19 22:36:09Z gianluca $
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
;# RCX points to 256 canonical coefficients. R8 and R9 point to the
;# roots and their floor(root * 2^32 / q) quotients. Walk the tables
;# from 1 to 255 for NTT and from 255 to 1 for the inverse.
    lea rax, [rcx+1024]
    mov r11d, 8380417
    vmovd xmm5, r11d
    vpbroadcastd ymm5, xmm5
    test edx, edx
    jnz mldInverse
    add r8, 4
    add r9, 4
    mov r10d, 512

;# The high words of y*floor(root*2^32/q) underestimate the quotient
;# by at most one for y < 2^32. Each product is below 2q, so each
;# forward stage adds less than 2q to the upper bound.
mldFwdStage:
mldFwdGroup:
    lea r11, [rcx+r10]
    vpbroadcastd ymm2, DWORD PTR [r8]
    vpbroadcastd ymm3, DWORD PTR [r9]
    add r8, 4
    add r9, 4
    vmovdqa ymm4, ymm3
mldFwdWide:
    vmovdqu ymm6, YMMWORD PTR [rcx]
    vmovdqu ymm7, YMMWORD PTR [rcx+r10]
    vpsrlq ymm1, ymm7, 32
    vpmuludq ymm0, ymm7, ymm3
    vpmuludq ymm1, ymm1, ymm4
    vpmulld ymm7, ymm7, ymm2
    vpsrlq ymm0, ymm0, 32
    vpblendd ymm0, ymm0, ymm1, 170
    vpmulld ymm0, ymm0, ymm5
    vpsubd ymm7, ymm7, ymm0
    vpslld ymm1, ymm5, 1
    vpsubd ymm0, ymm6, ymm7
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm0, ymm1
    vmovdqu YMMWORD PTR [rcx], ymm6
    vmovdqu YMMWORD PTR [rcx+r10], ymm7
    add rcx, 32
    cmp rcx, r11
    jb mldFwdWide
    add rcx, r10
    cmp rcx, rax
    jb mldFwdGroup
    sub rcx, 1024
    shr r10d, 1
    cmp r10d, 32
    jae mldFwdStage

;# At distances 4, 2 and 1, combine adjacent groups in one vector.
;# For 2 and 1 the lane shuffles visit root pairs in order 0,2,1,3.
mldFwdFour:
    vpmovzxdq xmm2, QWORD PTR [r8]
    vpmovzxdq ymm2, xmm2
    vpshufd ymm2, ymm2, 0
    vpmovzxdq xmm3, QWORD PTR [r9]
    vpmovzxdq ymm3, xmm3
    vpshufd ymm3, ymm3, 0
    add r8, 8
    add r9, 8
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+32]
    vperm2i128 ymm6, ymm0, ymm1, 32
    vperm2i128 ymm7, ymm0, ymm1, 49
    vpsrlq ymm4, ymm3, 32
    vpsrlq ymm1, ymm7, 32
    vpmuludq ymm0, ymm7, ymm3
    vpmuludq ymm1, ymm1, ymm4
    vpmulld ymm7, ymm7, ymm2
    vpsrlq ymm0, ymm0, 32
    vpblendd ymm0, ymm0, ymm1, 170
    vpmulld ymm0, ymm0, ymm5
    vpsubd ymm7, ymm7, ymm0
    vpslld ymm1, ymm5, 1
    vpsubd ymm0, ymm6, ymm7
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm0, ymm1
    vperm2i128 ymm0, ymm6, ymm7, 32
    vperm2i128 ymm1, ymm6, ymm7, 49
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+32], ymm1
    add rcx, 64
    cmp rcx, rax
    jb mldFwdFour
    sub rcx, 1024

mldFwdTwo:
    vpmovzxdq ymm2, XMMWORD PTR [r8]
    vpermq ymm2, ymm2, 216
    vpshufd ymm2, ymm2, 160
    vpmovzxdq ymm3, XMMWORD PTR [r9]
    vpermq ymm3, ymm3, 216
    vpshufd ymm3, ymm3, 160
    add r8, 16
    add r9, 16
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+32]
    vshufps ymm6, ymm0, ymm1, 68
    vshufps ymm7, ymm0, ymm1, 238
    vpsrlq ymm4, ymm3, 32
    vpsrlq ymm1, ymm7, 32
    vpmuludq ymm0, ymm7, ymm3
    vpmuludq ymm1, ymm1, ymm4
    vpmulld ymm7, ymm7, ymm2
    vpsrlq ymm0, ymm0, 32
    vpblendd ymm0, ymm0, ymm1, 170
    vpmulld ymm0, ymm0, ymm5
    vpsubd ymm7, ymm7, ymm0
    vpslld ymm1, ymm5, 1
    vpsubd ymm0, ymm6, ymm7
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm0, ymm1
    vpunpcklqdq ymm0, ymm6, ymm7
    vpunpckhqdq ymm1, ymm6, ymm7
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+32], ymm1
    add rcx, 64
    cmp rcx, rax
    jb mldFwdTwo
    sub rcx, 1024

mldFwdOne:
    vpermq ymm2, YMMWORD PTR [r8], 216
    vpermq ymm3, YMMWORD PTR [r9], 216
    add r8, 32
    add r9, 32
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+32]
    vshufps ymm6, ymm0, ymm1, 136
    vshufps ymm7, ymm0, ymm1, 221
    vpsrlq ymm4, ymm3, 32
    vpsrlq ymm1, ymm7, 32
    vpmuludq ymm0, ymm7, ymm3
    vpmuludq ymm1, ymm1, ymm4
    vpmulld ymm7, ymm7, ymm2
    vpsrlq ymm0, ymm0, 32
    vpblendd ymm0, ymm0, ymm1, 170
    vpmulld ymm0, ymm0, ymm5
    vpsubd ymm7, ymm7, ymm0
    vpslld ymm1, ymm5, 1
    vpsubd ymm0, ymm6, ymm7
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm0, ymm1
    vpunpckldq ymm0, ymm6, ymm7
    vpunpckhdq ymm1, ymm6, ymm7
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+32], ymm1
    add rcx, 64
    cmp rcx, rax
    jb mldFwdOne
    sub rcx, 1024

;# x < 17q. Since 2^23 - q = 8191, x - (x >> 23)*q < 2q.
mldNormalize:
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vpsrld ymm1, ymm0, 23
    vpmulld ymm1, ymm1, ymm5
    vpsubd ymm0, ymm0, ymm1
    vpsubd ymm1, ymm0, ymm5
    vpminud ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [rcx], ymm0
    add rcx, 32
    cmp rcx, rax
    jb mldNormalize
    jmp mldDone

;# Walk both tables backwards. At stage s (0 to 7), x,y < 2^s*q.
;# Adding 128q makes y-x nonnegative and keeps it below 256q.
mldInverse:
    add r8, 1024
    add r9, 1024
    mov r10d, 32
mldInvOne:
    vpermq ymm2, YMMWORD PTR [r8-32], 39
    vpshufd ymm2, ymm2, 177
    vpermq ymm3, YMMWORD PTR [r9-32], 39
    vpshufd ymm3, ymm3, 177
    sub r8, 32
    sub r9, 32
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+32]
    vshufps ymm6, ymm0, ymm1, 136
    vshufps ymm7, ymm0, ymm1, 221
    vpsrlq ymm4, ymm3, 32
    vpslld ymm1, ymm5, 7
    vpsubd ymm0, ymm7, ymm6
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm0, ymm1
    vpsrlq ymm1, ymm7, 32
    vpmuludq ymm0, ymm7, ymm3
    vpmuludq ymm1, ymm1, ymm4
    vpmulld ymm7, ymm7, ymm2
    vpsrlq ymm0, ymm0, 32
    vpblendd ymm0, ymm0, ymm1, 170
    vpmulld ymm0, ymm0, ymm5
    vpsubd ymm7, ymm7, ymm0
    vpunpckldq ymm0, ymm6, ymm7
    vpunpckhdq ymm1, ymm6, ymm7
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+32], ymm1
    add rcx, 64
    cmp rcx, rax
    jb mldInvOne
    sub rcx, 1024

mldInvTwo:
    vpmovzxdq ymm2, XMMWORD PTR [r8-16]
    vpermq ymm2, ymm2, 39
    vpshufd ymm2, ymm2, 160
    vpmovzxdq ymm3, XMMWORD PTR [r9-16]
    vpermq ymm3, ymm3, 39
    vpshufd ymm3, ymm3, 160
    sub r8, 16
    sub r9, 16
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+32]
    vshufps ymm6, ymm0, ymm1, 68
    vshufps ymm7, ymm0, ymm1, 238
    vpsrlq ymm4, ymm3, 32
    vpslld ymm1, ymm5, 7
    vpsubd ymm0, ymm7, ymm6
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm0, ymm1
    vpsrlq ymm1, ymm7, 32
    vpmuludq ymm0, ymm7, ymm3
    vpmuludq ymm1, ymm1, ymm4
    vpmulld ymm7, ymm7, ymm2
    vpsrlq ymm0, ymm0, 32
    vpblendd ymm0, ymm0, ymm1, 170
    vpmulld ymm0, ymm0, ymm5
    vpsubd ymm7, ymm7, ymm0
    vpunpcklqdq ymm0, ymm6, ymm7
    vpunpckhqdq ymm1, ymm6, ymm7
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+32], ymm1
    add rcx, 64
    cmp rcx, rax
    jb mldInvTwo
    sub rcx, 1024

mldInvFour:
    vpmovzxdq xmm2, QWORD PTR [r8-8]
    vpmovzxdq ymm2, xmm2
    vpshufd ymm2, ymm2, 0
    vpermq ymm2, ymm2, 78
    vpmovzxdq xmm3, QWORD PTR [r9-8]
    vpmovzxdq ymm3, xmm3
    vpshufd ymm3, ymm3, 0
    vpermq ymm3, ymm3, 78
    sub r8, 8
    sub r9, 8
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+32]
    vperm2i128 ymm6, ymm0, ymm1, 32
    vperm2i128 ymm7, ymm0, ymm1, 49
    vpsrlq ymm4, ymm3, 32
    vpslld ymm1, ymm5, 7
    vpsubd ymm0, ymm7, ymm6
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm0, ymm1
    vpsrlq ymm1, ymm7, 32
    vpmuludq ymm0, ymm7, ymm3
    vpmuludq ymm1, ymm1, ymm4
    vpmulld ymm7, ymm7, ymm2
    vpsrlq ymm0, ymm0, 32
    vpblendd ymm0, ymm0, ymm1, 170
    vpmulld ymm0, ymm0, ymm5
    vpsubd ymm7, ymm7, ymm0
    vperm2i128 ymm0, ymm6, ymm7, 32
    vperm2i128 ymm1, ymm6, ymm7, 49
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+32], ymm1
    add rcx, 64
    cmp rcx, rax
    jb mldInvFour
    sub rcx, 1024

mldInvStage:
mldInvGroup:
    lea r11, [rcx+r10]
    vpbroadcastd ymm2, DWORD PTR [r8-4]
    vpbroadcastd ymm3, DWORD PTR [r9-4]
    sub r8, 4
    sub r9, 4
    vmovdqa ymm4, ymm3
mldInvWide:
    vmovdqu ymm6, YMMWORD PTR [rcx]
    vmovdqu ymm7, YMMWORD PTR [rcx+r10]
    vpslld ymm1, ymm5, 7
    vpsubd ymm0, ymm7, ymm6
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm0, ymm1
    vpsrlq ymm1, ymm7, 32
    vpmuludq ymm0, ymm7, ymm3
    vpmuludq ymm1, ymm1, ymm4
    vpmulld ymm7, ymm7, ymm2
    vpsrlq ymm0, ymm0, 32
    vpblendd ymm0, ymm0, ymm1, 170
    vpmulld ymm0, ymm0, ymm5
    vpsubd ymm7, ymm7, ymm0
    vmovdqu YMMWORD PTR [rcx], ymm6
    vmovdqu YMMWORD PTR [rcx+r10], ymm7
    add rcx, 32
    cmp rcx, r11
    jb mldInvWide
    add rcx, r10
    cmp rcx, rax
    jb mldInvGroup
    sub rcx, 1024
    add r10d, r10d
    cmp r10d, 512
    jbe mldInvStage

;# q = 1 mod 256. For x < 256q, x + (-x mod 256)*q is a multiple
;# of 256 below 511q < 2^32. Divide and subtract q at most once.
    vpxor ymm2, ymm2, ymm2
mldScale:
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vpsubd ymm1, ymm2, ymm0
    vpslld ymm1, ymm1, 24
    vpsrld ymm1, ymm1, 24
    vpmulld ymm1, ymm1, ymm5
    vpaddd ymm0, ymm0, ymm1
    vpsrld ymm0, ymm0, 8
    vpsubd ymm1, ymm0, ymm5
    vpminud ymm0, ymm0, ymm1
    vmovdqu YMMWORD PTR [rcx], ymm0
    add rcx, 32
    cmp rcx, rax
    jb mldScale
mldDone:
    vzeroupper
