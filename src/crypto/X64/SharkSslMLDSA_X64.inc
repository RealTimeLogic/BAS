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
;#   $Id: SharkSslMLDSA_X64.inc 7247 2026-12-21 20:34:02Z gianluca $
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
;# roots and their floor(root * 2^32 / q) quotients. RAX is the index of
;# the longest stage in a pass. The next ones start at 2, 4 and 8 times it.

;# The high words of y*floor(root*2^32/q) underestimate the quotient e
;# by at most one for y < 2^32. Since q = 2^23 - 2^13 + 1, e*q takes two
;# shifts. Each product is below 2q, so each forward stage adds less
;# than 2q to the upper bound.
    mov r10d, 256
    test edx, edx
    mov edx, 1024
    jnz mldInverse
    mov r11d, 16760834
    vmovd xmm15, r11d
    vpbroadcastd ymm15, xmm15

;# Two stages per pass, at distances 128/64 and then 32/16.
    mov eax, 1
mldFwdGroup:
    vpbroadcastd ymm4, DWORD PTR [r8+rax*4]
    vpbroadcastd ymm5, DWORD PTR [r9+rax*4]
    vpbroadcastd ymm6, DWORD PTR [r8+rax*8]
    vpbroadcastd ymm7, DWORD PTR [r9+rax*8]
    vpbroadcastd ymm8, DWORD PTR [r8+rax*8+4]
    vpbroadcastd ymm9, DWORD PTR [r9+rax*8+4]
    lea r11, [r10+2*r10]
    lea rdx, [rcx+r10]
mldFwdWide:
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+r10]
    vmovdqu ymm2, YMMWORD PTR [rcx+2*r10]
    vmovdqu ymm3, YMMWORD PTR [rcx+r11]
    vmovshdup ymm11, ymm2
    vmovshdup ymm13, ymm3
    vpmuludq ymm10, ymm2, ymm5
    vpmuludq ymm12, ymm3, ymm5
    vpmuludq ymm11, ymm11, ymm5
    vpmuludq ymm13, ymm13, ymm5
    vpmulld ymm2, ymm2, ymm4
    vpmulld ymm3, ymm3, ymm4
    vmovshdup ymm10, ymm10
    vmovshdup ymm12, ymm12
    vpblendd ymm10, ymm10, ymm11, 170
    vpblendd ymm12, ymm12, ymm13, 170
    vpsubd ymm2, ymm2, ymm10
    vpsubd ymm3, ymm3, ymm12
    vpslld ymm11, ymm10, 13
    vpslld ymm13, ymm12, 13
    vpslld ymm10, ymm10, 23
    vpslld ymm12, ymm12, 23
    vpaddd ymm2, ymm2, ymm11
    vpaddd ymm3, ymm3, ymm13
    vpsubd ymm2, ymm2, ymm10
    vpsubd ymm3, ymm3, ymm12
    vpaddd ymm10, ymm0, ymm15
    vpaddd ymm12, ymm1, ymm15
    vpaddd ymm0, ymm0, ymm2
    vpaddd ymm1, ymm1, ymm3
    vpsubd ymm2, ymm10, ymm2
    vpsubd ymm3, ymm12, ymm3
    vmovshdup ymm11, ymm1
    vmovshdup ymm13, ymm3
    vpmuludq ymm10, ymm1, ymm7
    vpmuludq ymm12, ymm3, ymm9
    vpmuludq ymm11, ymm11, ymm7
    vpmuludq ymm13, ymm13, ymm9
    vpmulld ymm1, ymm1, ymm6
    vpmulld ymm3, ymm3, ymm8
    vmovshdup ymm10, ymm10
    vmovshdup ymm12, ymm12
    vpblendd ymm10, ymm10, ymm11, 170
    vpblendd ymm12, ymm12, ymm13, 170
    vpsubd ymm1, ymm1, ymm10
    vpsubd ymm3, ymm3, ymm12
    vpslld ymm11, ymm10, 13
    vpslld ymm13, ymm12, 13
    vpslld ymm10, ymm10, 23
    vpslld ymm12, ymm12, 23
    vpaddd ymm1, ymm1, ymm11
    vpaddd ymm3, ymm3, ymm13
    vpsubd ymm1, ymm1, ymm10
    vpsubd ymm3, ymm3, ymm12
    vpaddd ymm10, ymm0, ymm15
    vpaddd ymm12, ymm2, ymm15
    vpaddd ymm0, ymm0, ymm1
    vpaddd ymm2, ymm2, ymm3
    vpsubd ymm1, ymm10, ymm1
    vpsubd ymm3, ymm12, ymm3
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+r10], ymm1
    vmovdqu YMMWORD PTR [rcx+2*r10], ymm2
    vmovdqu YMMWORD PTR [rcx+r11], ymm3
    add rcx, 32
    cmp rcx, rdx
    jb mldFwdWide
    add rcx, r11
    inc eax
    cmp eax, 8
    je mldFwdShort
    cmp eax, 2
    jne mldFwdGroup
    sub rcx, 1024
    mov r10d, 64
    mov eax, 4
    jmp mldFwdGroup

;# Finish two blocks of 16 coefficients per iteration, at distances
;# 8, 4, 2 and 1. The shuffles keep the roots in table order.
mldFwdShort:
    sub rcx, 1024
    mov eax, 16
    mov r11d, 8388607
    vmovd xmm14, r11d
    vpbroadcastd ymm14, xmm14
    mov r11d, 8191
    vmovd xmm13, r11d
    vpbroadcastd ymm13, xmm13
    mov r11d, 8380417
    vmovd xmm12, r11d
    vpbroadcastd ymm12, xmm12
mldFwdBlocks:
    mov r11d, eax
    shl r11d, 4
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+32]
    vpbroadcastd ymm10, DWORD PTR [r9+rax*4]
    vpbroadcastd ymm11, DWORD PTR [r8+rax*4]
    vmovshdup ymm9, ymm1
    vpmuludq ymm8, ymm1, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm1, ymm1, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm1, ymm1, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm1, ymm1, ymm9
    vpsubd ymm1, ymm1, ymm8
    vpaddd ymm8, ymm0, ymm15
    vpaddd ymm0, ymm0, ymm1
    vpsubd ymm1, ymm8, ymm1
    vmovdqu ymm2, YMMWORD PTR [rcx+64]
    vmovdqu ymm3, YMMWORD PTR [rcx+96]
    vpbroadcastd ymm10, DWORD PTR [r9+rax*4+4]
    vpbroadcastd ymm11, DWORD PTR [r8+rax*4+4]
    vmovshdup ymm9, ymm3
    vpmuludq ymm8, ymm3, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm3, ymm3, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm3, ymm3, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm3, ymm3, ymm9
    vpsubd ymm3, ymm3, ymm8
    vpaddd ymm8, ymm2, ymm15
    vpaddd ymm2, ymm2, ymm3
    vpsubd ymm3, ymm8, ymm3
    vmovdqu ymm4, YMMWORD PTR [rcx+128]
    vmovdqu ymm5, YMMWORD PTR [rcx+160]
    vpbroadcastd ymm10, DWORD PTR [r9+rax*4+8]
    vpbroadcastd ymm11, DWORD PTR [r8+rax*4+8]
    vmovshdup ymm9, ymm5
    vpmuludq ymm8, ymm5, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm5, ymm5, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm5, ymm5, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm5, ymm5, ymm9
    vpsubd ymm5, ymm5, ymm8
    vpaddd ymm8, ymm4, ymm15
    vpaddd ymm4, ymm4, ymm5
    vpsubd ymm5, ymm8, ymm5
    vmovdqu ymm6, YMMWORD PTR [rcx+192]
    vmovdqu ymm7, YMMWORD PTR [rcx+224]
    vpbroadcastd ymm10, DWORD PTR [r9+rax*4+12]
    vpbroadcastd ymm11, DWORD PTR [r8+rax*4+12]
    vmovshdup ymm9, ymm7
    vpmuludq ymm8, ymm7, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm7, ymm7, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm7, ymm7, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm7, ymm7, ymm9
    vpsubd ymm7, ymm7, ymm8
    vpaddd ymm8, ymm6, ymm15
    vpaddd ymm6, ymm6, ymm7
    vpsubd ymm7, ymm8, ymm7
    vpmovzxdq xmm10, QWORD PTR [r9+rax*8]
    vpmovzxdq xmm11, QWORD PTR [r8+rax*8]
    vpermq ymm10, ymm10, 80
    vpermq ymm11, ymm11, 80
    vmovsldup ymm11, ymm11
    vperm2i128 ymm8, ymm0, ymm1, 49
    vperm2i128 ymm0, ymm0, ymm1, 32
    vmovdqa ymm1, ymm8
    vmovshdup ymm9, ymm1
    vpmuludq ymm8, ymm1, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm1, ymm1, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm1, ymm1, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm1, ymm1, ymm9
    vpsubd ymm1, ymm1, ymm8
    vpaddd ymm8, ymm0, ymm15
    vpaddd ymm0, ymm0, ymm1
    vpsubd ymm1, ymm8, ymm1
    vpmovzxdq xmm10, QWORD PTR [r9+rax*8+8]
    vpmovzxdq xmm11, QWORD PTR [r8+rax*8+8]
    vpermq ymm10, ymm10, 80
    vpermq ymm11, ymm11, 80
    vmovsldup ymm11, ymm11
    vperm2i128 ymm8, ymm2, ymm3, 49
    vperm2i128 ymm2, ymm2, ymm3, 32
    vmovdqa ymm3, ymm8
    vmovshdup ymm9, ymm3
    vpmuludq ymm8, ymm3, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm3, ymm3, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm3, ymm3, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm3, ymm3, ymm9
    vpsubd ymm3, ymm3, ymm8
    vpaddd ymm8, ymm2, ymm15
    vpaddd ymm2, ymm2, ymm3
    vpsubd ymm3, ymm8, ymm3
    vpmovzxdq xmm10, QWORD PTR [r9+rax*8+16]
    vpmovzxdq xmm11, QWORD PTR [r8+rax*8+16]
    vpermq ymm10, ymm10, 80
    vpermq ymm11, ymm11, 80
    vmovsldup ymm11, ymm11
    vperm2i128 ymm8, ymm4, ymm5, 49
    vperm2i128 ymm4, ymm4, ymm5, 32
    vmovdqa ymm5, ymm8
    vmovshdup ymm9, ymm5
    vpmuludq ymm8, ymm5, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm5, ymm5, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm5, ymm5, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm5, ymm5, ymm9
    vpsubd ymm5, ymm5, ymm8
    vpaddd ymm8, ymm4, ymm15
    vpaddd ymm4, ymm4, ymm5
    vpsubd ymm5, ymm8, ymm5
    vpmovzxdq xmm10, QWORD PTR [r9+rax*8+24]
    vpmovzxdq xmm11, QWORD PTR [r8+rax*8+24]
    vpermq ymm10, ymm10, 80
    vpermq ymm11, ymm11, 80
    vmovsldup ymm11, ymm11
    vperm2i128 ymm8, ymm6, ymm7, 49
    vperm2i128 ymm6, ymm6, ymm7, 32
    vmovdqa ymm7, ymm8
    vmovshdup ymm9, ymm7
    vpmuludq ymm8, ymm7, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm7, ymm7, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm7, ymm7, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm7, ymm7, ymm9
    vpsubd ymm7, ymm7, ymm8
    vpaddd ymm8, ymm6, ymm15
    vpaddd ymm6, ymm6, ymm7
    vpsubd ymm7, ymm8, ymm7
    vpmovzxdq ymm10, XMMWORD PTR [r9+r11]
    vpmovzxdq ymm11, XMMWORD PTR [r8+r11]
    vmovsldup ymm11, ymm11
    vpunpckhqdq ymm8, ymm0, ymm1
    vpunpcklqdq ymm0, ymm0, ymm1
    vmovdqa ymm1, ymm8
    vmovshdup ymm9, ymm1
    vpmuludq ymm8, ymm1, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm1, ymm1, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm1, ymm1, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm1, ymm1, ymm9
    vpsubd ymm1, ymm1, ymm8
    vpaddd ymm8, ymm0, ymm15
    vpaddd ymm0, ymm0, ymm1
    vpsubd ymm1, ymm8, ymm1
    vpmovzxdq ymm10, XMMWORD PTR [r9+r11+16]
    vpmovzxdq ymm11, XMMWORD PTR [r8+r11+16]
    vmovsldup ymm11, ymm11
    vpunpckhqdq ymm8, ymm2, ymm3
    vpunpcklqdq ymm2, ymm2, ymm3
    vmovdqa ymm3, ymm8
    vmovshdup ymm9, ymm3
    vpmuludq ymm8, ymm3, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm3, ymm3, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm3, ymm3, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm3, ymm3, ymm9
    vpsubd ymm3, ymm3, ymm8
    vpaddd ymm8, ymm2, ymm15
    vpaddd ymm2, ymm2, ymm3
    vpsubd ymm3, ymm8, ymm3
    vpmovzxdq ymm10, XMMWORD PTR [r9+r11+32]
    vpmovzxdq ymm11, XMMWORD PTR [r8+r11+32]
    vmovsldup ymm11, ymm11
    vpunpckhqdq ymm8, ymm4, ymm5
    vpunpcklqdq ymm4, ymm4, ymm5
    vmovdqa ymm5, ymm8
    vmovshdup ymm9, ymm5
    vpmuludq ymm8, ymm5, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm5, ymm5, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm5, ymm5, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm5, ymm5, ymm9
    vpsubd ymm5, ymm5, ymm8
    vpaddd ymm8, ymm4, ymm15
    vpaddd ymm4, ymm4, ymm5
    vpsubd ymm5, ymm8, ymm5
    vpmovzxdq ymm10, XMMWORD PTR [r9+r11+48]
    vpmovzxdq ymm11, XMMWORD PTR [r8+r11+48]
    vmovsldup ymm11, ymm11
    vpunpckhqdq ymm8, ymm6, ymm7
    vpunpcklqdq ymm6, ymm6, ymm7
    vmovdqa ymm7, ymm8
    vmovshdup ymm9, ymm7
    vpmuludq ymm8, ymm7, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm7, ymm7, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm7, ymm7, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm7, ymm7, ymm9
    vpsubd ymm7, ymm7, ymm8
    vpaddd ymm8, ymm6, ymm15
    vpaddd ymm6, ymm6, ymm7
    vpsubd ymm7, ymm8, ymm7
    vmovshdup ymm8, ymm0
    vmovsldup ymm9, ymm1
    vpblendd ymm1, ymm8, ymm1, 170
    vpblendd ymm0, ymm0, ymm9, 170
    vmovshdup ymm10, YMMWORD PTR [r9+r11*2]
    vmovshdup ymm9, ymm1
    vpmuludq ymm8, ymm1, YMMWORD PTR [r9+r11*2]
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm1, ymm1, YMMWORD PTR [r8+r11*2]
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm1, ymm1, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm1, ymm1, ymm9
    vpsubd ymm1, ymm1, ymm8
    vpaddd ymm8, ymm0, ymm15
    vpaddd ymm0, ymm0, ymm1
    vpsubd ymm1, ymm8, ymm1
    vmovshdup ymm8, ymm2
    vmovsldup ymm9, ymm3
    vpblendd ymm3, ymm8, ymm3, 170
    vpblendd ymm2, ymm2, ymm9, 170
    vmovshdup ymm10, YMMWORD PTR [r9+r11*2+32]
    vmovshdup ymm9, ymm3
    vpmuludq ymm8, ymm3, YMMWORD PTR [r9+r11*2+32]
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm3, ymm3, YMMWORD PTR [r8+r11*2+32]
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm3, ymm3, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm3, ymm3, ymm9
    vpsubd ymm3, ymm3, ymm8
    vpaddd ymm8, ymm2, ymm15
    vpaddd ymm2, ymm2, ymm3
    vpsubd ymm3, ymm8, ymm3
    vmovshdup ymm8, ymm4
    vmovsldup ymm9, ymm5
    vpblendd ymm5, ymm8, ymm5, 170
    vpblendd ymm4, ymm4, ymm9, 170
    vmovshdup ymm10, YMMWORD PTR [r9+r11*2+64]
    vmovshdup ymm9, ymm5
    vpmuludq ymm8, ymm5, YMMWORD PTR [r9+r11*2+64]
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm5, ymm5, YMMWORD PTR [r8+r11*2+64]
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm5, ymm5, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm5, ymm5, ymm9
    vpsubd ymm5, ymm5, ymm8
    vpaddd ymm8, ymm4, ymm15
    vpaddd ymm4, ymm4, ymm5
    vpsubd ymm5, ymm8, ymm5
    vmovshdup ymm8, ymm6
    vmovsldup ymm9, ymm7
    vpblendd ymm7, ymm8, ymm7, 170
    vpblendd ymm6, ymm6, ymm9, 170
    vmovshdup ymm10, YMMWORD PTR [r9+r11*2+96]
    vmovshdup ymm9, ymm7
    vpmuludq ymm8, ymm7, YMMWORD PTR [r9+r11*2+96]
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm7, ymm7, YMMWORD PTR [r8+r11*2+96]
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm7, ymm7, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm7, ymm7, ymm9
    vpsubd ymm7, ymm7, ymm8
    vpaddd ymm8, ymm6, ymm15
    vpaddd ymm6, ymm6, ymm7
    vpsubd ymm7, ymm8, ymm7
    vpunpckldq ymm8, ymm0, ymm1
    vpunpckhdq ymm9, ymm0, ymm1
    vperm2i128 ymm0, ymm8, ymm9, 32
    vperm2i128 ymm1, ymm8, ymm9, 49
    vpsrld ymm8, ymm0, 23
    vpand ymm0, ymm0, ymm14
    vpmaddwd ymm8, ymm8, ymm13
    vpaddd ymm0, ymm0, ymm8
    vpsubd ymm8, ymm0, ymm12
    vpminud ymm0, ymm0, ymm8
    vpsrld ymm9, ymm1, 23
    vpand ymm1, ymm1, ymm14
    vpmaddwd ymm9, ymm9, ymm13
    vpaddd ymm1, ymm1, ymm9
    vpsubd ymm9, ymm1, ymm12
    vpminud ymm1, ymm1, ymm9
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+32], ymm1
    vpunpckldq ymm8, ymm2, ymm3
    vpunpckhdq ymm9, ymm2, ymm3
    vperm2i128 ymm2, ymm8, ymm9, 32
    vperm2i128 ymm3, ymm8, ymm9, 49
    vpsrld ymm8, ymm2, 23
    vpand ymm2, ymm2, ymm14
    vpmaddwd ymm8, ymm8, ymm13
    vpaddd ymm2, ymm2, ymm8
    vpsubd ymm8, ymm2, ymm12
    vpminud ymm2, ymm2, ymm8
    vpsrld ymm9, ymm3, 23
    vpand ymm3, ymm3, ymm14
    vpmaddwd ymm9, ymm9, ymm13
    vpaddd ymm3, ymm3, ymm9
    vpsubd ymm9, ymm3, ymm12
    vpminud ymm3, ymm3, ymm9
    vmovdqu YMMWORD PTR [rcx+64], ymm2
    vmovdqu YMMWORD PTR [rcx+96], ymm3
    vpunpckldq ymm8, ymm4, ymm5
    vpunpckhdq ymm9, ymm4, ymm5
    vperm2i128 ymm4, ymm8, ymm9, 32
    vperm2i128 ymm5, ymm8, ymm9, 49
    vpsrld ymm8, ymm4, 23
    vpand ymm4, ymm4, ymm14
    vpmaddwd ymm8, ymm8, ymm13
    vpaddd ymm4, ymm4, ymm8
    vpsubd ymm8, ymm4, ymm12
    vpminud ymm4, ymm4, ymm8
    vpsrld ymm9, ymm5, 23
    vpand ymm5, ymm5, ymm14
    vpmaddwd ymm9, ymm9, ymm13
    vpaddd ymm5, ymm5, ymm9
    vpsubd ymm9, ymm5, ymm12
    vpminud ymm5, ymm5, ymm9
    vmovdqu YMMWORD PTR [rcx+128], ymm4
    vmovdqu YMMWORD PTR [rcx+160], ymm5
    vpunpckldq ymm8, ymm6, ymm7
    vpunpckhdq ymm9, ymm6, ymm7
    vperm2i128 ymm6, ymm8, ymm9, 32
    vperm2i128 ymm7, ymm8, ymm9, 49
    vpsrld ymm8, ymm6, 23
    vpand ymm6, ymm6, ymm14
    vpmaddwd ymm8, ymm8, ymm13
    vpaddd ymm6, ymm6, ymm8
    vpsubd ymm8, ymm6, ymm12
    vpminud ymm6, ymm6, ymm8
    vpsrld ymm9, ymm7, 23
    vpand ymm7, ymm7, ymm14
    vpmaddwd ymm9, ymm9, ymm13
    vpaddd ymm7, ymm7, ymm9
    vpsubd ymm9, ymm7, ymm12
    vpminud ymm7, ymm7, ymm9
    vmovdqu YMMWORD PTR [rcx+192], ymm6
    vmovdqu YMMWORD PTR [rcx+224], ymm7
    add rcx, 256
    add eax, 4
    cmp eax, 32
    jb mldFwdBlocks
    jmp mldDone

;# Walk both tables backwards. At stage s (0 to 7), x,y < 2^s*q.
;# Adding 128q makes y-x nonnegative and keeps it below 256q.
mldInverse:
    mov r11d, 1072693376
    vmovd xmm15, r11d
    vpbroadcastd ymm15, xmm15
    mov eax, 31
mldInvBlocks:
    mov r11d, eax
    shl r11d, 4
    vmovdqu ymm8, YMMWORD PTR [rcx]
    vmovdqu ymm9, YMMWORD PTR [rcx+32]
    vperm2i128 ymm0, ymm8, ymm9, 32
    vperm2i128 ymm1, ymm8, ymm9, 49
    vshufps ymm8, ymm0, ymm1, 221
    vshufps ymm0, ymm0, ymm1, 136
    vmovdqa ymm1, ymm8
    vpermq ymm11, YMMWORD PTR [r8+r11*2], 78
    vpermq ymm10, YMMWORD PTR [r9+r11*2], 78
    vpshufd ymm11, ymm11, 27
    vpshufd ymm10, ymm10, 27
    vpsubd ymm8, ymm1, ymm0
    vpaddd ymm0, ymm0, ymm1
    vpaddd ymm1, ymm8, ymm15
    vmovshdup ymm9, ymm1
    vpmuludq ymm8, ymm1, ymm10
    vmovshdup ymm10, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm1, ymm1, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm1, ymm1, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm1, ymm1, ymm9
    vpsubd ymm1, ymm1, ymm8
    vmovdqu ymm8, YMMWORD PTR [rcx+64]
    vmovdqu ymm9, YMMWORD PTR [rcx+96]
    vperm2i128 ymm2, ymm8, ymm9, 32
    vperm2i128 ymm3, ymm8, ymm9, 49
    vshufps ymm8, ymm2, ymm3, 221
    vshufps ymm2, ymm2, ymm3, 136
    vmovdqa ymm3, ymm8
    vpermq ymm11, YMMWORD PTR [r8+r11*2-32], 78
    vpermq ymm10, YMMWORD PTR [r9+r11*2-32], 78
    vpshufd ymm11, ymm11, 27
    vpshufd ymm10, ymm10, 27
    vpsubd ymm8, ymm3, ymm2
    vpaddd ymm2, ymm2, ymm3
    vpaddd ymm3, ymm8, ymm15
    vmovshdup ymm9, ymm3
    vpmuludq ymm8, ymm3, ymm10
    vmovshdup ymm10, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm3, ymm3, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm3, ymm3, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm3, ymm3, ymm9
    vpsubd ymm3, ymm3, ymm8
    vmovdqu ymm8, YMMWORD PTR [rcx+128]
    vmovdqu ymm9, YMMWORD PTR [rcx+160]
    vperm2i128 ymm4, ymm8, ymm9, 32
    vperm2i128 ymm5, ymm8, ymm9, 49
    vshufps ymm8, ymm4, ymm5, 221
    vshufps ymm4, ymm4, ymm5, 136
    vmovdqa ymm5, ymm8
    vpermq ymm11, YMMWORD PTR [r8+r11*2-64], 78
    vpermq ymm10, YMMWORD PTR [r9+r11*2-64], 78
    vpshufd ymm11, ymm11, 27
    vpshufd ymm10, ymm10, 27
    vpsubd ymm8, ymm5, ymm4
    vpaddd ymm4, ymm4, ymm5
    vpaddd ymm5, ymm8, ymm15
    vmovshdup ymm9, ymm5
    vpmuludq ymm8, ymm5, ymm10
    vmovshdup ymm10, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm5, ymm5, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm5, ymm5, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm5, ymm5, ymm9
    vpsubd ymm5, ymm5, ymm8
    vmovdqu ymm8, YMMWORD PTR [rcx+192]
    vmovdqu ymm9, YMMWORD PTR [rcx+224]
    vperm2i128 ymm6, ymm8, ymm9, 32
    vperm2i128 ymm7, ymm8, ymm9, 49
    vshufps ymm8, ymm6, ymm7, 221
    vshufps ymm6, ymm6, ymm7, 136
    vmovdqa ymm7, ymm8
    vpermq ymm11, YMMWORD PTR [r8+r11*2-96], 78
    vpermq ymm10, YMMWORD PTR [r9+r11*2-96], 78
    vpshufd ymm11, ymm11, 27
    vpshufd ymm10, ymm10, 27
    vpsubd ymm8, ymm7, ymm6
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm8, ymm15
    vmovshdup ymm9, ymm7
    vpmuludq ymm8, ymm7, ymm10
    vmovshdup ymm10, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm7, ymm7, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm7, ymm7, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm7, ymm7, ymm9
    vpsubd ymm7, ymm7, ymm8
    vmovshdup ymm8, ymm0
    vmovsldup ymm9, ymm1
    vpblendd ymm1, ymm8, ymm1, 170
    vpblendd ymm0, ymm0, ymm9, 170
    vpmovzxdq ymm10, XMMWORD PTR [r9+r11]
    vpmovzxdq ymm11, XMMWORD PTR [r8+r11]
    vpermq ymm10, ymm10, 27
    vpermq ymm11, ymm11, 27
    vmovsldup ymm11, ymm11
    vpsubd ymm8, ymm1, ymm0
    vpaddd ymm0, ymm0, ymm1
    vpaddd ymm1, ymm8, ymm15
    vmovshdup ymm9, ymm1
    vpmuludq ymm8, ymm1, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm1, ymm1, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm1, ymm1, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm1, ymm1, ymm9
    vpsubd ymm1, ymm1, ymm8
    vmovshdup ymm8, ymm2
    vmovsldup ymm9, ymm3
    vpblendd ymm3, ymm8, ymm3, 170
    vpblendd ymm2, ymm2, ymm9, 170
    vpmovzxdq ymm10, XMMWORD PTR [r9+r11-16]
    vpmovzxdq ymm11, XMMWORD PTR [r8+r11-16]
    vpermq ymm10, ymm10, 27
    vpermq ymm11, ymm11, 27
    vmovsldup ymm11, ymm11
    vpsubd ymm8, ymm3, ymm2
    vpaddd ymm2, ymm2, ymm3
    vpaddd ymm3, ymm8, ymm15
    vmovshdup ymm9, ymm3
    vpmuludq ymm8, ymm3, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm3, ymm3, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm3, ymm3, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm3, ymm3, ymm9
    vpsubd ymm3, ymm3, ymm8
    vmovshdup ymm8, ymm4
    vmovsldup ymm9, ymm5
    vpblendd ymm5, ymm8, ymm5, 170
    vpblendd ymm4, ymm4, ymm9, 170
    vpmovzxdq ymm10, XMMWORD PTR [r9+r11-32]
    vpmovzxdq ymm11, XMMWORD PTR [r8+r11-32]
    vpermq ymm10, ymm10, 27
    vpermq ymm11, ymm11, 27
    vmovsldup ymm11, ymm11
    vpsubd ymm8, ymm5, ymm4
    vpaddd ymm4, ymm4, ymm5
    vpaddd ymm5, ymm8, ymm15
    vmovshdup ymm9, ymm5
    vpmuludq ymm8, ymm5, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm5, ymm5, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm5, ymm5, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm5, ymm5, ymm9
    vpsubd ymm5, ymm5, ymm8
    vmovshdup ymm8, ymm6
    vmovsldup ymm9, ymm7
    vpblendd ymm7, ymm8, ymm7, 170
    vpblendd ymm6, ymm6, ymm9, 170
    vpmovzxdq ymm10, XMMWORD PTR [r9+r11-48]
    vpmovzxdq ymm11, XMMWORD PTR [r8+r11-48]
    vpermq ymm10, ymm10, 27
    vpermq ymm11, ymm11, 27
    vmovsldup ymm11, ymm11
    vpsubd ymm8, ymm7, ymm6
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm8, ymm15
    vmovshdup ymm9, ymm7
    vpmuludq ymm8, ymm7, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm7, ymm7, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm7, ymm7, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm7, ymm7, ymm9
    vpsubd ymm7, ymm7, ymm8
    vpmovzxdq xmm10, QWORD PTR [r9+rax*8]
    vpmovzxdq xmm11, QWORD PTR [r8+rax*8]
    vpermq ymm10, ymm10, 5
    vpermq ymm11, ymm11, 5
    vmovsldup ymm11, ymm11
    vpunpckhqdq ymm8, ymm0, ymm1
    vpunpcklqdq ymm0, ymm0, ymm1
    vmovdqa ymm1, ymm8
    vpsubd ymm8, ymm1, ymm0
    vpaddd ymm0, ymm0, ymm1
    vpaddd ymm1, ymm8, ymm15
    vmovshdup ymm9, ymm1
    vpmuludq ymm8, ymm1, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm1, ymm1, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm1, ymm1, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm1, ymm1, ymm9
    vpsubd ymm1, ymm1, ymm8
    vpmovzxdq xmm10, QWORD PTR [r9+rax*8-8]
    vpmovzxdq xmm11, QWORD PTR [r8+rax*8-8]
    vpermq ymm10, ymm10, 5
    vpermq ymm11, ymm11, 5
    vmovsldup ymm11, ymm11
    vpunpckhqdq ymm8, ymm2, ymm3
    vpunpcklqdq ymm2, ymm2, ymm3
    vmovdqa ymm3, ymm8
    vpsubd ymm8, ymm3, ymm2
    vpaddd ymm2, ymm2, ymm3
    vpaddd ymm3, ymm8, ymm15
    vmovshdup ymm9, ymm3
    vpmuludq ymm8, ymm3, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm3, ymm3, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm3, ymm3, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm3, ymm3, ymm9
    vpsubd ymm3, ymm3, ymm8
    vpmovzxdq xmm10, QWORD PTR [r9+rax*8-16]
    vpmovzxdq xmm11, QWORD PTR [r8+rax*8-16]
    vpermq ymm10, ymm10, 5
    vpermq ymm11, ymm11, 5
    vmovsldup ymm11, ymm11
    vpunpckhqdq ymm8, ymm4, ymm5
    vpunpcklqdq ymm4, ymm4, ymm5
    vmovdqa ymm5, ymm8
    vpsubd ymm8, ymm5, ymm4
    vpaddd ymm4, ymm4, ymm5
    vpaddd ymm5, ymm8, ymm15
    vmovshdup ymm9, ymm5
    vpmuludq ymm8, ymm5, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm5, ymm5, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm5, ymm5, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm5, ymm5, ymm9
    vpsubd ymm5, ymm5, ymm8
    vpmovzxdq xmm10, QWORD PTR [r9+rax*8-24]
    vpmovzxdq xmm11, QWORD PTR [r8+rax*8-24]
    vpermq ymm10, ymm10, 5
    vpermq ymm11, ymm11, 5
    vmovsldup ymm11, ymm11
    vpunpckhqdq ymm8, ymm6, ymm7
    vpunpcklqdq ymm6, ymm6, ymm7
    vmovdqa ymm7, ymm8
    vpsubd ymm8, ymm7, ymm6
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm8, ymm15
    vmovshdup ymm9, ymm7
    vpmuludq ymm8, ymm7, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm7, ymm7, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm7, ymm7, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm7, ymm7, ymm9
    vpsubd ymm7, ymm7, ymm8
    vpbroadcastd ymm10, DWORD PTR [r9+rax*4]
    vpbroadcastd ymm11, DWORD PTR [r8+rax*4]
    vperm2i128 ymm8, ymm0, ymm1, 49
    vperm2i128 ymm0, ymm0, ymm1, 32
    vmovdqa ymm1, ymm8
    vpsubd ymm8, ymm1, ymm0
    vpaddd ymm0, ymm0, ymm1
    vpaddd ymm1, ymm8, ymm15
    vmovshdup ymm9, ymm1
    vpmuludq ymm8, ymm1, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm1, ymm1, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm1, ymm1, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm1, ymm1, ymm9
    vpsubd ymm1, ymm1, ymm8
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+32], ymm1
    vpbroadcastd ymm10, DWORD PTR [r9+rax*4-4]
    vpbroadcastd ymm11, DWORD PTR [r8+rax*4-4]
    vperm2i128 ymm8, ymm2, ymm3, 49
    vperm2i128 ymm2, ymm2, ymm3, 32
    vmovdqa ymm3, ymm8
    vpsubd ymm8, ymm3, ymm2
    vpaddd ymm2, ymm2, ymm3
    vpaddd ymm3, ymm8, ymm15
    vmovshdup ymm9, ymm3
    vpmuludq ymm8, ymm3, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm3, ymm3, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm3, ymm3, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm3, ymm3, ymm9
    vpsubd ymm3, ymm3, ymm8
    vmovdqu YMMWORD PTR [rcx+64], ymm2
    vmovdqu YMMWORD PTR [rcx+96], ymm3
    vpbroadcastd ymm10, DWORD PTR [r9+rax*4-8]
    vpbroadcastd ymm11, DWORD PTR [r8+rax*4-8]
    vperm2i128 ymm8, ymm4, ymm5, 49
    vperm2i128 ymm4, ymm4, ymm5, 32
    vmovdqa ymm5, ymm8
    vpsubd ymm8, ymm5, ymm4
    vpaddd ymm4, ymm4, ymm5
    vpaddd ymm5, ymm8, ymm15
    vmovshdup ymm9, ymm5
    vpmuludq ymm8, ymm5, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm5, ymm5, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm5, ymm5, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm5, ymm5, ymm9
    vpsubd ymm5, ymm5, ymm8
    vmovdqu YMMWORD PTR [rcx+128], ymm4
    vmovdqu YMMWORD PTR [rcx+160], ymm5
    vpbroadcastd ymm10, DWORD PTR [r9+rax*4-12]
    vpbroadcastd ymm11, DWORD PTR [r8+rax*4-12]
    vperm2i128 ymm8, ymm6, ymm7, 49
    vperm2i128 ymm6, ymm6, ymm7, 32
    vmovdqa ymm7, ymm8
    vpsubd ymm8, ymm7, ymm6
    vpaddd ymm6, ymm6, ymm7
    vpaddd ymm7, ymm8, ymm15
    vmovshdup ymm9, ymm7
    vpmuludq ymm8, ymm7, ymm10
    vpmuludq ymm9, ymm9, ymm10
    vpmulld ymm7, ymm7, ymm11
    vmovshdup ymm8, ymm8
    vpblendd ymm8, ymm8, ymm9, 170
    vpsubd ymm7, ymm7, ymm8
    vpslld ymm9, ymm8, 13
    vpslld ymm8, ymm8, 23
    vpaddd ymm7, ymm7, ymm9
    vpsubd ymm7, ymm7, ymm8
    vmovdqu YMMWORD PTR [rcx+192], ymm6
    vmovdqu YMMWORD PTR [rcx+224], ymm7
    add rcx, 256
    sub eax, 4
    cmp eax, 16
    jae mldInvBlocks

;# Distances 16 and 32. RAX goes from 7 to 4 for the longer stage.
    sub rcx, 1024
    mov r10d, 64
    mov eax, 7
    mov r11d, 192
mldInvGroup:
    vpbroadcastd ymm4, DWORD PTR [r8+rax*4]
    vpbroadcastd ymm5, DWORD PTR [r9+rax*4]
    vpbroadcastd ymm6, DWORD PTR [r8+rax*8+4]
    vpbroadcastd ymm7, DWORD PTR [r9+rax*8+4]
    vpbroadcastd ymm8, DWORD PTR [r8+rax*8]
    vpbroadcastd ymm9, DWORD PTR [r9+rax*8]
    lea rdx, [rcx+r10]
mldInvWide:
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+r10]
    vmovdqu ymm2, YMMWORD PTR [rcx+2*r10]
    vmovdqu ymm3, YMMWORD PTR [rcx+r11]
    vpsubd ymm10, ymm1, ymm0
    vpaddd ymm0, ymm0, ymm1
    vpaddd ymm1, ymm10, ymm15
    vmovshdup ymm11, ymm1
    vpmuludq ymm10, ymm1, ymm7
    vpmuludq ymm11, ymm11, ymm7
    vpmulld ymm1, ymm1, ymm6
    vmovshdup ymm10, ymm10
    vpblendd ymm10, ymm10, ymm11, 170
    vpsubd ymm1, ymm1, ymm10
    vpslld ymm11, ymm10, 13
    vpslld ymm10, ymm10, 23
    vpaddd ymm1, ymm1, ymm11
    vpsubd ymm1, ymm1, ymm10
    vpsubd ymm12, ymm3, ymm2
    vpaddd ymm2, ymm2, ymm3
    vpaddd ymm3, ymm12, ymm15
    vmovshdup ymm13, ymm3
    vpmuludq ymm12, ymm3, ymm9
    vpmuludq ymm13, ymm13, ymm9
    vpmulld ymm3, ymm3, ymm8
    vmovshdup ymm12, ymm12
    vpblendd ymm12, ymm12, ymm13, 170
    vpsubd ymm3, ymm3, ymm12
    vpslld ymm13, ymm12, 13
    vpslld ymm12, ymm12, 23
    vpaddd ymm3, ymm3, ymm13
    vpsubd ymm3, ymm3, ymm12
    vpsubd ymm10, ymm2, ymm0
    vpaddd ymm0, ymm0, ymm2
    vpaddd ymm2, ymm10, ymm15
    vmovshdup ymm11, ymm2
    vpmuludq ymm10, ymm2, ymm5
    vpmuludq ymm11, ymm11, ymm5
    vpmulld ymm2, ymm2, ymm4
    vmovshdup ymm10, ymm10
    vpblendd ymm10, ymm10, ymm11, 170
    vpsubd ymm2, ymm2, ymm10
    vpslld ymm11, ymm10, 13
    vpslld ymm10, ymm10, 23
    vpaddd ymm2, ymm2, ymm11
    vpsubd ymm2, ymm2, ymm10
    vpsubd ymm12, ymm3, ymm1
    vpaddd ymm1, ymm1, ymm3
    vpaddd ymm3, ymm12, ymm15
    vmovshdup ymm13, ymm3
    vpmuludq ymm12, ymm3, ymm5
    vpmuludq ymm13, ymm13, ymm5
    vpmulld ymm3, ymm3, ymm4
    vmovshdup ymm12, ymm12
    vpblendd ymm12, ymm12, ymm13, 170
    vpsubd ymm3, ymm3, ymm12
    vpslld ymm13, ymm12, 13
    vpslld ymm12, ymm12, 23
    vpaddd ymm3, ymm3, ymm13
    vpsubd ymm3, ymm3, ymm12
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+r10], ymm1
    vmovdqu YMMWORD PTR [rcx+2*r10], ymm2
    vmovdqu YMMWORD PTR [rcx+r11], ymm3
    add rcx, 32
    cmp rcx, rdx
    jb mldInvWide
    add rcx, r11
    dec eax
    cmp eax, 3
    jne mldInvGroup

;# Distances 64 and 128, with the factor 1/256 in the last stage. The
;# root of the differences includes it. For the sums, let m = -x mod 256.
;# Since q = 1 mod 256, (x + m*q)/256 = ceil(x/256) + m*(2^15 - 2^5),
;# below 2q for x < 256q. Subtract q at most once.
    sub rcx, 1024
    mov r10d, 256
    vpbroadcastd ymm6, DWORD PTR [r8+12]
    vpbroadcastd ymm7, DWORD PTR [r9+12]
    vpbroadcastd ymm8, DWORD PTR [r8+8]
    vpbroadcastd ymm9, DWORD PTR [r9+8]
    mov r11d, 8333727
    vmovd xmm4, r11d
    vpbroadcastd ymm4, xmm4
    mov r11d, 4271038651
    vmovd xmm5, r11d
    vpbroadcastd ymm5, xmm5
    mov r11d, 255
    vmovd xmm14, r11d
    vpbroadcastd ymm14, xmm14
    mov r11d, 32736
    vmovd xmm13, r11d
    vpbroadcastd ymm13, xmm13
    mov r11d, 8380417
    vmovd xmm12, r11d
    vpbroadcastd ymm12, xmm12
    mov r11d, 768
    lea rdx, [rcx+r10]
mldInvLast:
    vmovdqu ymm0, YMMWORD PTR [rcx]
    vmovdqu ymm1, YMMWORD PTR [rcx+r10]
    vmovdqu ymm2, YMMWORD PTR [rcx+2*r10]
    vmovdqu ymm3, YMMWORD PTR [rcx+r11]
    vpsubd ymm10, ymm1, ymm0
    vpaddd ymm0, ymm0, ymm1
    vpaddd ymm1, ymm10, ymm15
    vmovshdup ymm11, ymm1
    vpmuludq ymm10, ymm1, ymm7
    vpmuludq ymm11, ymm11, ymm7
    vpmulld ymm1, ymm1, ymm6
    vmovshdup ymm10, ymm10
    vpblendd ymm10, ymm10, ymm11, 170
    vpsubd ymm1, ymm1, ymm10
    vpslld ymm11, ymm10, 13
    vpslld ymm10, ymm10, 23
    vpaddd ymm1, ymm1, ymm11
    vpsubd ymm1, ymm1, ymm10
    vpsubd ymm10, ymm3, ymm2
    vpaddd ymm2, ymm2, ymm3
    vpaddd ymm3, ymm10, ymm15
    vmovshdup ymm11, ymm3
    vpmuludq ymm10, ymm3, ymm9
    vpmuludq ymm11, ymm11, ymm9
    vpmulld ymm3, ymm3, ymm8
    vmovshdup ymm10, ymm10
    vpblendd ymm10, ymm10, ymm11, 170
    vpsubd ymm3, ymm3, ymm10
    vpslld ymm11, ymm10, 13
    vpslld ymm10, ymm10, 23
    vpaddd ymm3, ymm3, ymm11
    vpsubd ymm3, ymm3, ymm10
    vpsubd ymm10, ymm2, ymm0
    vpaddd ymm0, ymm0, ymm2
    vpaddd ymm2, ymm10, ymm15
    vmovshdup ymm11, ymm2
    vpmuludq ymm10, ymm2, ymm5
    vpmuludq ymm11, ymm11, ymm5
    vpmulld ymm2, ymm2, ymm4
    vmovshdup ymm10, ymm10
    vpblendd ymm10, ymm10, ymm11, 170
    vpsubd ymm2, ymm2, ymm10
    vpslld ymm11, ymm10, 13
    vpslld ymm10, ymm10, 23
    vpaddd ymm2, ymm2, ymm11
    vpsubd ymm2, ymm2, ymm10
    vpsubd ymm10, ymm3, ymm1
    vpaddd ymm1, ymm1, ymm3
    vpaddd ymm3, ymm10, ymm15
    vmovshdup ymm11, ymm3
    vpmuludq ymm10, ymm3, ymm5
    vpmuludq ymm11, ymm11, ymm5
    vpmulld ymm3, ymm3, ymm4
    vmovshdup ymm10, ymm10
    vpblendd ymm10, ymm10, ymm11, 170
    vpsubd ymm3, ymm3, ymm10
    vpslld ymm11, ymm10, 13
    vpslld ymm10, ymm10, 23
    vpaddd ymm3, ymm3, ymm11
    vpsubd ymm3, ymm3, ymm10
    vpaddd ymm10, ymm0, ymm14
    vpxor ymm11, ymm11, ymm11
    vpsubd ymm11, ymm11, ymm0
    vpand ymm11, ymm11, ymm14
    vpsrld ymm10, ymm10, 8
    vpmaddwd ymm11, ymm11, ymm13
    vpaddd ymm0, ymm10, ymm11
    vpaddd ymm10, ymm1, ymm14
    vpxor ymm11, ymm11, ymm11
    vpsubd ymm11, ymm11, ymm1
    vpand ymm11, ymm11, ymm14
    vpsrld ymm10, ymm10, 8
    vpmaddwd ymm11, ymm11, ymm13
    vpaddd ymm1, ymm10, ymm11
    vpsubd ymm10, ymm0, ymm12
    vpminud ymm0, ymm0, ymm10
    vpsubd ymm10, ymm1, ymm12
    vpminud ymm1, ymm1, ymm10
    vpsubd ymm10, ymm2, ymm12
    vpminud ymm2, ymm2, ymm10
    vpsubd ymm10, ymm3, ymm12
    vpminud ymm3, ymm3, ymm10
    vmovdqu YMMWORD PTR [rcx], ymm0
    vmovdqu YMMWORD PTR [rcx+r10], ymm1
    vmovdqu YMMWORD PTR [rcx+2*r10], ymm2
    vmovdqu YMMWORD PTR [rcx+r11], ymm3
    add rcx, 32
    cmp rcx, rdx
    jb mldInvLast
mldDone:
    vzeroall
;#
