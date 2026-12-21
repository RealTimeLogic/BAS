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
;#   $Id: SharkSslMLKEM_X64.inc 7247 2026-12-21 20:34:02Z gianluca $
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

;# FIPS 203, Algorithms 8 to 12. RCX points to 256 coefficients.
;# Except for CBD, RDX points to the same roots as the C code.
;# For the transforms R8 selects the shuffle masks. For a product R8
;# and R9 point to the two factors. Only public values control jumps.
   mov eax, 3329
   vmovd xmm6, eax
   vpbroadcastw ymm6, xmm6
   cmp r10d, 4
   je mlkCbd2
   vpaddw ymm8, ymm6, ymm6
   cmp r10d, 2
   jae mlkProduct
   mov eax, 20159
   vmovd xmm7, eax
   vpbroadcastw ymm7, xmm7
   lea r9, [rcx+512]
   test r10d, r10d
   jnz mlkInverse

;# Widths 128, 64, 32 and 16. The high word of x*floor(z*65536/q)
;# gives a multiple of q leaving x*z in [0,2q). After seven stages
;# both outputs are below 15q and fit in unsigned words.
   add rdx, 4
   mov r10d, 256
mlkForwardStage:
   mov rax, rcx
mlkForwardGroup:
   lea r11, [rax+r10]
   vpbroadcastw ymm4, WORD PTR [rdx]
   vpbroadcastw ymm5, WORD PTR [rdx+2]
   add rdx, 4
mlkForwardWide:
   vmovdqu ymm0, YMMWORD PTR [rax]
   vmovdqu ymm1, YMMWORD PTR [rax+r10]
   vpmulhuw ymm2, ymm1, ymm5
   vpmullw ymm1, ymm1, ymm4
   vpmullw ymm2, ymm2, ymm6
   vpsubw ymm1, ymm1, ymm2
   vpaddw ymm2, ymm0, ymm1
   vpaddw ymm0, ymm0, ymm8
   vpsubw ymm3, ymm0, ymm1
   vmovdqu YMMWORD PTR [rax], ymm2
   vmovdqu YMMWORD PTR [rax+r10], ymm3
   add rax, 32
   cmp rax, r11
   jb mlkForwardWide
   add rax, r10
   cmp rax, r9
   jb mlkForwardGroup
   shr r10d, 1
   cmp r10d, 32
   jae mlkForwardStage

;# Keep each group of 32 coefficients in registers for widths 8, 4
;# and 2. RDX points to root 16. RAX is the byte offset in the poly.
   xor eax, eax
mlkForwardShort:
   vmovdqu ymm0, YMMWORD PTR [rcx+rax]
   vmovdqu ymm1, YMMWORD PTR [rcx+rax+32]
   vperm2i128 ymm2, ymm0, ymm1, 32
   vperm2i128 ymm3, ymm0, ymm1, 49
   mov r11d, eax
   shr r11d, 3
   vpbroadcastq ymm4, QWORD PTR [rdx+r11]
   vpshufb ymm5, ymm4, YMMWORD PTR [r8+32]
   vpshufb ymm4, ymm4, YMMWORD PTR [r8]
   vpmulhuw ymm5, ymm3, ymm5
   vpmullw ymm4, ymm3, ymm4
   vpmullw ymm5, ymm5, ymm6
   vpsubw ymm4, ymm4, ymm5
   vpaddw ymm0, ymm2, ymm4
   vpaddw ymm2, ymm2, ymm8
   vpsubw ymm1, ymm2, ymm4

   vpunpcklqdq ymm2, ymm0, ymm1
   vpunpckhqdq ymm3, ymm0, ymm1
   vbroadcasti128 ymm4, XMMWORD PTR [rdx+r11*2+64]
   vpshufb ymm5, ymm4, YMMWORD PTR [r8+96]
   vpshufb ymm4, ymm4, YMMWORD PTR [r8+64]
   vpmulhuw ymm5, ymm3, ymm5
   vpmullw ymm4, ymm3, ymm4
   vpmullw ymm5, ymm5, ymm6
   vpsubw ymm4, ymm4, ymm5
   vpaddw ymm0, ymm2, ymm4
   vpaddw ymm2, ymm2, ymm8
   vpsubw ymm1, ymm2, ymm4

   vshufps ymm2, ymm0, ymm1, 136
   vshufps ymm3, ymm0, ymm1, 221
   vmovdqu ymm4, YMMWORD PTR [rdx+r11*4+192]
   vpshufb ymm5, ymm4, YMMWORD PTR [r8+160]
   vpshufb ymm4, ymm4, YMMWORD PTR [r8+128]
   vpmulhuw ymm5, ymm3, ymm5
   vpmullw ymm4, ymm3, ymm4
   vpmullw ymm5, ymm5, ymm6
   vpsubw ymm4, ymm4, ymm5
   vpaddw ymm0, ymm2, ymm4
   vpaddw ymm2, ymm2, ymm8
   vpsubw ymm1, ymm2, ymm4

;# Reduce both halves as in sharkssl_mlkem768_reduce16 and undo
;# the three shuffles before storing the polynomial in natural order.
   vpmulhuw ymm2, ymm0, ymm7
   vpmulhuw ymm3, ymm1, ymm7
   vpsrlw ymm2, ymm2, 10
   vpsrlw ymm3, ymm3, 10
   vpmullw ymm2, ymm2, ymm6
   vpmullw ymm3, ymm3, ymm6
   vpsubw ymm0, ymm0, ymm2
   vpsubw ymm1, ymm1, ymm3
   vpunpckldq ymm2, ymm0, ymm1
   vpunpckhdq ymm3, ymm0, ymm1
   vpunpcklqdq ymm0, ymm2, ymm3
   vpunpckhqdq ymm1, ymm2, ymm3
   vperm2i128 ymm2, ymm0, ymm1, 32
   vperm2i128 ymm3, ymm0, ymm1, 49
   vmovdqu YMMWORD PTR [rcx+rax], ymm2
   vmovdqu YMMWORD PTR [rcx+rax+32], ymm3
   add eax, 64
   cmp eax, 512
   jb mlkForwardShort
   jmp mlkDone

mlkInverse:
;# Walk the roots backwards. VPSHUFB operates on each half separately,
;# so swap the halves of the eight roots for width 2 first.
   vpsllw ymm8, ymm8, 2
   mov r11d, 56
   xor eax, eax
mlkInverseShort:
   vmovdqu ymm0, YMMWORD PTR [rcx+rax]
   vmovdqu ymm1, YMMWORD PTR [rcx+rax+32]
   vperm2i128 ymm2, ymm0, ymm1, 32
   vperm2i128 ymm3, ymm0, ymm1, 49
   vpunpcklqdq ymm0, ymm2, ymm3
   vpunpckhqdq ymm1, ymm2, ymm3
   vshufps ymm2, ymm0, ymm1, 136
   vshufps ymm3, ymm0, ymm1, 221
   vpermq ymm4, YMMWORD PTR [rdx+r11*4+256], 78
   vpshufb ymm5, ymm4, YMMWORD PTR [r8+160]
   vpshufb ymm4, ymm4, YMMWORD PTR [r8+128]
   vpaddw ymm0, ymm2, ymm3
   vpaddw ymm3, ymm3, ymm8
   vpsubw ymm3, ymm3, ymm2
   vpmulhuw ymm5, ymm3, ymm5
   vpmullw ymm4, ymm3, ymm4
   vpmullw ymm5, ymm5, ymm6
   vpsubw ymm1, ymm4, ymm5

   vpunpckldq ymm2, ymm0, ymm1
   vpunpckhdq ymm3, ymm0, ymm1
   vbroadcasti128 ymm4, XMMWORD PTR [rdx+r11*2+128]
   vpshufb ymm5, ymm4, YMMWORD PTR [r8+96]
   vpshufb ymm4, ymm4, YMMWORD PTR [r8+64]
   vpaddw ymm0, ymm2, ymm3
   vpaddw ymm3, ymm3, ymm8
   vpsubw ymm3, ymm3, ymm2
   vpmulhuw ymm5, ymm3, ymm5
   vpmullw ymm4, ymm3, ymm4
   vpmullw ymm5, ymm5, ymm6
   vpsubw ymm1, ymm4, ymm5

   vpunpcklqdq ymm2, ymm0, ymm1
   vpunpckhqdq ymm3, ymm0, ymm1
   vpbroadcastq ymm4, QWORD PTR [rdx+r11+64]
   vpshufb ymm5, ymm4, YMMWORD PTR [r8+32]
   vpshufb ymm4, ymm4, YMMWORD PTR [r8]
   vpaddw ymm0, ymm2, ymm3
   vpaddw ymm3, ymm3, ymm8
   vpsubw ymm3, ymm3, ymm2
   vpmulhuw ymm5, ymm3, ymm5
   vpmullw ymm4, ymm3, ymm4
   vpmullw ymm5, ymm5, ymm6
   vpsubw ymm1, ymm4, ymm5

;# The sums are below 8q and the differences below 2q. Restart
;# from [0,q) for the four remaining stages.
   vpmulhuw ymm2, ymm0, ymm7
   vpmulhuw ymm3, ymm1, ymm7
   vpsrlw ymm2, ymm2, 10
   vpsrlw ymm3, ymm3, 10
   vpmullw ymm2, ymm2, ymm6
   vpmullw ymm3, ymm3, ymm6
   vpsubw ymm0, ymm0, ymm2
   vpsubw ymm1, ymm1, ymm3
   vperm2i128 ymm2, ymm0, ymm1, 32
   vperm2i128 ymm3, ymm0, ymm1, 49
   vmovdqu YMMWORD PTR [rcx+rax], ymm2
   vmovdqu YMMWORD PTR [rcx+rax+32], ymm3
   sub r11d, 8
   add eax, 64
   cmp eax, 512
   jb mlkInverseShort

   add rdx, 64
   mov r10d, 32
mlkInverseStage:
   mov rax, rcx
mlkInverseGroup:
   lea r11, [rax+r10]
   sub rdx, 4
   vpbroadcastw ymm4, WORD PTR [rdx]
   vpbroadcastw ymm5, WORD PTR [rdx+2]
mlkInverseWide:
   vmovdqu ymm0, YMMWORD PTR [rax]
   vmovdqu ymm1, YMMWORD PTR [rax+r10]
   vpaddw ymm2, ymm0, ymm1
   vpaddw ymm1, ymm1, ymm8
   vpsubw ymm1, ymm1, ymm0
   vpmulhuw ymm3, ymm1, ymm5
   vpmullw ymm1, ymm1, ymm4
   vpmullw ymm3, ymm3, ymm6
   vpsubw ymm1, ymm1, ymm3
   vmovdqu YMMWORD PTR [rax], ymm2
   vmovdqu YMMWORD PTR [rax+r10], ymm1
   add rax, 32
   cmp rax, r11
   jb mlkInverseWide
   add rax, r10
   cmp rax, r9
   jb mlkInverseGroup
   add r10d, r10d
   cmp r10d, 256
   jb mlkInverseStage

;# Fold 1/128 into the last butterfly. 3303*1729 mod q = 1652.
;# The corresponding quotients are 65024 and 32521.
   mov eax, 3303
   vmovd xmm2, eax
   vpbroadcastw ymm2, xmm2
   mov eax, 65024
   vmovd xmm3, eax
   vpbroadcastw ymm3, xmm3
   mov eax, 1652
   vmovd xmm4, eax
   vpbroadcastw ymm4, xmm4
   mov eax, 32521
   vmovd xmm5, eax
   vpbroadcastw ymm5, xmm5
   xor eax, eax
mlkInverseLast:
   vmovdqu ymm0, YMMWORD PTR [rcx+rax]
   vmovdqu ymm1, YMMWORD PTR [rcx+rax+256]
   vpaddw ymm7, ymm0, ymm1
   vpaddw ymm1, ymm1, ymm8
   vpsubw ymm1, ymm1, ymm0
   vpmulhuw ymm0, ymm7, ymm3
   vpmullw ymm7, ymm7, ymm2
   vpmulhuw ymm8, ymm1, ymm5
   vpmullw ymm1, ymm1, ymm4
   vpmullw ymm0, ymm0, ymm6
   vpmullw ymm8, ymm8, ymm6
   vpsubw ymm7, ymm7, ymm0
   vpsubw ymm1, ymm1, ymm8
   vpsubw ymm0, ymm7, ymm6
   vpsubw ymm8, ymm1, ymm6
   vpminuw ymm7, ymm7, ymm0
   vpminuw ymm1, ymm1, ymm8
   vpsllw ymm8, ymm6, 3
   vmovdqu YMMWORD PTR [rcx+rax], ymm7
   vmovdqu YMMWORD PTR [rcx+rax+256], ymm1
   add eax, 32
   cmp eax, 256
   jb mlkInverseLast
   jmp mlkDone

mlkProduct:
;# Eight quadratic factors at a time. VPMADDWD forms the odd terms
;# from swapped pairs and the even terms from (b0, +/-z*b1).
   mov eax, 20158
   vmovd xmm7, eax
   vpbroadcastw ymm7, xmm7
   add rdx, 256
   xor eax, eax
mlkProductLoop:
   vmovdqu ymm0, YMMWORD PTR [r8+rax]
   vmovdqu ymm1, YMMWORD PTR [r9+rax]
   vpmovzxdq ymm3, XMMWORD PTR [rdx]
   vpshufd ymm3, ymm3, 160
   vpslld ymm4, ymm3, 16
   vpmulhuw ymm3, ymm3, ymm1
   vpmullw ymm4, ymm4, ymm1
   vpshuflw ymm2, ymm1, 177
   vpshufhw ymm2, ymm2, 177
   vpmaddwd ymm2, ymm0, ymm2
   vpmullw ymm3, ymm3, ymm6
   vpsubw ymm4, ymm4, ymm3
   vpsubw ymm5, ymm8, ymm4
   vpblendw ymm4, ymm4, ymm5, 136
   vpblendw ymm1, ymm1, ymm4, 170
   vpmaddwd ymm0, ymm0, ymm1

;# For x < 3q^2, floor((x >> 10)*20158/65536) underestimates x/q
;# by less than one before rounding. Pack the two estimates and the
;# low words separately. One subtraction suffices for the product.
   vpsrld ymm3, ymm0, 10
   vpslld ymm4, ymm2, 6
   vpblendw ymm3, ymm3, ymm4, 170
   vpmulhuw ymm3, ymm3, ymm7
   vpslld ymm2, ymm2, 16
   vpblendw ymm0, ymm0, ymm2, 170
   vpmullw ymm3, ymm3, ymm6
   vpsubw ymm0, ymm0, ymm3
   test r10d, 1
   jz mlkStore
   vpaddw ymm0, ymm0, YMMWORD PTR [rcx+rax]
   vpsubw ymm1, ymm0, ymm6
   vpminuw ymm0, ymm0, ymm1
mlkStore:
   vpsubw ymm1, ymm0, ymm6
   vpminuw ymm0, ymm0, ymm1
   vmovdqu YMMWORD PTR [rcx+rax], ymm0
   add rdx, 16
   add eax, 32
   cmp eax, 512
   jb mlkProductLoop
   jmp mlkDone

;# Eta = 2. RDX supplies 128 SHAKE256 bytes, low nibble first.
;# Read all 16 differences from R8 once. VPSHUFB selects signed
;# differences in registers. Add q to the negative coefficients.
mlkCbd2:
   mov eax, 3855                    ;# 0x0f0f, one mask per nibble
   vmovd xmm4, eax
   vpbroadcastw ymm4, xmm4
   vbroadcasti128 ymm5, XMMWORD PTR [r8]
   xor eax, eax
mlkCbd2Loop:
   vpmovzxbw ymm0, XMMWORD PTR [rdx+rax]
   vpsllw ymm1, ymm0, 4
   vpor ymm0, ymm0, ymm1
   vpand ymm0, ymm0, ymm4
   vpshufb ymm0, ymm5, ymm0
   vextracti128 xmm1, ymm0, 1
   vpmovsxbw ymm0, xmm0
   vpmovsxbw ymm1, xmm1
   vpsraw ymm2, ymm0, 15
   vpsraw ymm3, ymm1, 15
   vpand ymm2, ymm2, ymm6
   vpand ymm3, ymm3, ymm6
   vpaddw ymm0, ymm0, ymm2
   vpaddw ymm1, ymm1, ymm3
   vmovdqu YMMWORD PTR [rcx+rax*4], ymm0
   vmovdqu YMMWORD PTR [rcx+rax*4+32], ymm1
   add eax, 16
   cmp eax, 128
   jb mlkCbd2Loop
mlkDone:
