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
;#   $Id: SharkSslMLDSAKeccak4_X64.inc 7247 2026-12-21 20:34:02Z gianluca $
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


;# Four Keccak-f[1600] permutations, FIPS 202 sections 3.2 and 3.3.
;# RCX and RDX point to 32-byte aligned banks of 25 lanes. Swap them
;# after each round, leaving the result in the first. R8 points to iota
;# and the operands after it. YMM10..14 hold column parities. Each round
;# accumulates the next parities during chi, avoiding a second read of
;# all 25 lanes.
;#
;# Many cores shift vectors in one unit. Use other units for some of the
;# rotations: byte shuffles for multiples of 8, with a doubling for 1, 25
;# and 41, and 16-bit products by 2^k for 3, 6, 10 and 14. The high half
;# of each product moves up by one word.
    mov r9, r8
    lea r10, [r8+192]
    vmovdqa ymm10, YMMWORD PTR [rcx]
    vmovdqa ymm11, YMMWORD PTR [rcx+32]
    vmovdqa ymm12, YMMWORD PTR [rcx+64]
    vmovdqa ymm13, YMMWORD PTR [rcx+96]
    vmovdqa ymm14, YMMWORD PTR [rcx+128]
    vpxor ymm10, ymm10, YMMWORD PTR [rcx+160]
    vpxor ymm11, ymm11, YMMWORD PTR [rcx+192]
    vpxor ymm12, ymm12, YMMWORD PTR [rcx+224]
    vpxor ymm13, ymm13, YMMWORD PTR [rcx+256]
    vpxor ymm14, ymm14, YMMWORD PTR [rcx+288]
    vpxor ymm10, ymm10, YMMWORD PTR [rcx+320]
    vpxor ymm11, ymm11, YMMWORD PTR [rcx+352]
    vpxor ymm12, ymm12, YMMWORD PTR [rcx+384]
    vpxor ymm13, ymm13, YMMWORD PTR [rcx+416]
    vpxor ymm14, ymm14, YMMWORD PTR [rcx+448]
    vpxor ymm10, ymm10, YMMWORD PTR [rcx+480]
    vpxor ymm11, ymm11, YMMWORD PTR [rcx+512]
    vpxor ymm12, ymm12, YMMWORD PTR [rcx+544]
    vpxor ymm13, ymm13, YMMWORD PTR [rcx+576]
    vpxor ymm14, ymm14, YMMWORD PTR [rcx+608]
    vpxor ymm10, ymm10, YMMWORD PTR [rcx+640]
    vpxor ymm11, ymm11, YMMWORD PTR [rcx+672]
    vpxor ymm12, ymm12, YMMWORD PTR [rcx+704]
    vpxor ymm13, ymm13, YMMWORD PTR [rcx+736]
    vpxor ymm14, ymm14, YMMWORD PTR [rcx+768]
mldX4Round:
;# Theta. Keep D in YMM0..4 across all five rows.
    vpxor ymm15, ymm15, ymm15
    vpcmpgtq ymm0, ymm15, ymm11
    vpaddq ymm5, ymm11, ymm11
    vpsubq ymm0, ymm5, ymm0
    vpxor ymm0, ymm0, ymm14
    vpcmpgtq ymm1, ymm15, ymm12
    vpaddq ymm5, ymm12, ymm12
    vpsubq ymm1, ymm5, ymm1
    vpxor ymm1, ymm1, ymm10
    vpcmpgtq ymm2, ymm15, ymm13
    vpaddq ymm5, ymm13, ymm13
    vpsubq ymm2, ymm5, ymm2
    vpxor ymm2, ymm2, ymm11
    vpcmpgtq ymm3, ymm15, ymm14
    vpaddq ymm5, ymm14, ymm14
    vpsubq ymm3, ymm5, ymm3
    vpxor ymm3, ymm3, ymm12
    vpcmpgtq ymm4, ymm15, ymm10
    vpaddq ymm5, ymm10, ymm10
    vpsubq ymm4, ymm5, ymm4
    vpxor ymm4, ymm4, ymm13

;# Rho, pi and chi for row 0.
    vpxor ymm5, ymm0, YMMWORD PTR [rcx]
    vpxor ymm6, ymm1, YMMWORD PTR [rcx+192]
    vpsllq ymm15, ymm6, 44
    vpsrlq ymm6, ymm6, 20
    vpor ymm6, ymm6, ymm15
    vpxor ymm7, ymm2, YMMWORD PTR [rcx+384]
    vpsllq ymm15, ymm7, 43
    vpsrlq ymm7, ymm7, 21
    vpor ymm7, ymm7, ymm15
    vpxor ymm8, ymm3, YMMWORD PTR [rcx+576]
    vpsllq ymm15, ymm8, 21
    vpsrlq ymm8, ymm8, 43
    vpor ymm8, ymm8, ymm15
    vpxor ymm9, ymm4, YMMWORD PTR [rcx+768]
    vpmulhuw ymm15, ymm9, YMMWORD PTR [r8+448]
    vpmullw ymm9, ymm9, YMMWORD PTR [r8+448]
    vpshufb ymm15, ymm15, YMMWORD PTR [r8+320]
    vpor ymm9, ymm9, ymm15
    vpandn ymm10, ymm6, ymm7
    vpxor ymm10, ymm10, ymm5
    vpbroadcastq ymm15, QWORD PTR [r9]
    vpxor ymm10, ymm10, ymm15
    vmovdqa YMMWORD PTR [rdx], ymm10
    vpandn ymm11, ymm7, ymm8
    vpxor ymm11, ymm11, ymm6
    vmovdqa YMMWORD PTR [rdx+32], ymm11
    vpandn ymm12, ymm8, ymm9
    vpxor ymm12, ymm12, ymm7
    vmovdqa YMMWORD PTR [rdx+64], ymm12
    vpandn ymm13, ymm9, ymm5
    vpxor ymm13, ymm13, ymm8
    vmovdqa YMMWORD PTR [rdx+96], ymm13
    vpandn ymm14, ymm5, ymm6
    vpxor ymm14, ymm14, ymm9
    vmovdqa YMMWORD PTR [rdx+128], ymm14

;# Rho, pi and chi for row 1.
    vpxor ymm5, ymm3, YMMWORD PTR [rcx+96]
    vpsllq ymm15, ymm5, 28
    vpsrlq ymm5, ymm5, 36
    vpor ymm5, ymm5, ymm15
    vpxor ymm6, ymm4, YMMWORD PTR [rcx+288]
    vpsllq ymm15, ymm6, 20
    vpsrlq ymm6, ymm6, 44
    vpor ymm6, ymm6, ymm15
    vpxor ymm7, ymm0, YMMWORD PTR [rcx+320]
    vpmulhuw ymm15, ymm7, YMMWORD PTR [r8+352]
    vpmullw ymm7, ymm7, YMMWORD PTR [r8+352]
    vpshufb ymm15, ymm15, YMMWORD PTR [r8+320]
    vpor ymm7, ymm7, ymm15
    vpxor ymm8, ymm1, YMMWORD PTR [rcx+512]
    vpsllq ymm15, ymm8, 45
    vpsrlq ymm8, ymm8, 19
    vpor ymm8, ymm8, ymm15
    vpxor ymm9, ymm2, YMMWORD PTR [rcx+704]
    vpsllq ymm15, ymm9, 61
    vpsrlq ymm9, ymm9, 3
    vpor ymm9, ymm9, ymm15
    vpandn ymm15, ymm6, ymm7
    vpxor ymm15, ymm15, ymm5
    vmovdqa YMMWORD PTR [rdx+160], ymm15
    vpxor ymm10, ymm10, ymm15
    vpandn ymm15, ymm7, ymm8
    vpxor ymm15, ymm15, ymm6
    vmovdqa YMMWORD PTR [rdx+192], ymm15
    vpxor ymm11, ymm11, ymm15
    vpandn ymm15, ymm8, ymm9
    vpxor ymm15, ymm15, ymm7
    vmovdqa YMMWORD PTR [rdx+224], ymm15
    vpxor ymm12, ymm12, ymm15
    vpandn ymm15, ymm9, ymm5
    vpxor ymm15, ymm15, ymm8
    vmovdqa YMMWORD PTR [rdx+256], ymm15
    vpxor ymm13, ymm13, ymm15
    vpandn ymm15, ymm5, ymm6
    vpxor ymm15, ymm15, ymm9
    vmovdqa YMMWORD PTR [rdx+288], ymm15
    vpxor ymm14, ymm14, ymm15

;# Rho, pi and chi for row 2.
    vpxor ymm5, ymm1, YMMWORD PTR [rcx+32]
    vpxor ymm15, ymm15, ymm15
    vpcmpgtq ymm15, ymm15, ymm5
    vpaddq ymm5, ymm5, ymm5
    vpsubq ymm5, ymm5, ymm15
    vpxor ymm6, ymm2, YMMWORD PTR [rcx+224]
    vpmulhuw ymm15, ymm6, YMMWORD PTR [r8+384]
    vpmullw ymm6, ymm6, YMMWORD PTR [r8+384]
    vpshufb ymm15, ymm15, YMMWORD PTR [r8+320]
    vpor ymm6, ymm6, ymm15
    vpxor ymm7, ymm3, YMMWORD PTR [rcx+416]
    vpshufb ymm7, ymm7, YMMWORD PTR [r8+256]
    vpxor ymm15, ymm15, ymm15
    vpcmpgtq ymm15, ymm15, ymm7
    vpaddq ymm7, ymm7, ymm7
    vpsubq ymm7, ymm7, ymm15
    vpxor ymm8, ymm4, YMMWORD PTR [rcx+608]
    vpshufb ymm8, ymm8, YMMWORD PTR [r8+192]
    vpxor ymm9, ymm0, YMMWORD PTR [rcx+640]
    vpsllq ymm15, ymm9, 18
    vpsrlq ymm9, ymm9, 46
    vpor ymm9, ymm9, ymm15
    vpandn ymm15, ymm6, ymm7
    vpxor ymm15, ymm15, ymm5
    vmovdqa YMMWORD PTR [rdx+320], ymm15
    vpxor ymm10, ymm10, ymm15
    vpandn ymm15, ymm7, ymm8
    vpxor ymm15, ymm15, ymm6
    vmovdqa YMMWORD PTR [rdx+352], ymm15
    vpxor ymm11, ymm11, ymm15
    vpandn ymm15, ymm8, ymm9
    vpxor ymm15, ymm15, ymm7
    vmovdqa YMMWORD PTR [rdx+384], ymm15
    vpxor ymm12, ymm12, ymm15
    vpandn ymm15, ymm9, ymm5
    vpxor ymm15, ymm15, ymm8
    vmovdqa YMMWORD PTR [rdx+416], ymm15
    vpxor ymm13, ymm13, ymm15
    vpandn ymm15, ymm5, ymm6
    vpxor ymm15, ymm15, ymm9
    vmovdqa YMMWORD PTR [rdx+448], ymm15
    vpxor ymm14, ymm14, ymm15

;# Rho, pi and chi for row 3.
    vpxor ymm5, ymm4, YMMWORD PTR [rcx+128]
    vpsllq ymm15, ymm5, 27
    vpsrlq ymm5, ymm5, 37
    vpor ymm5, ymm5, ymm15
    vpxor ymm6, ymm0, YMMWORD PTR [rcx+160]
    vpsllq ymm15, ymm6, 36
    vpsrlq ymm6, ymm6, 28
    vpor ymm6, ymm6, ymm15
    vpxor ymm7, ymm1, YMMWORD PTR [rcx+352]
    vpmulhuw ymm15, ymm7, YMMWORD PTR [r8+416]
    vpmullw ymm7, ymm7, YMMWORD PTR [r8+416]
    vpshufb ymm15, ymm15, YMMWORD PTR [r8+320]
    vpor ymm7, ymm7, ymm15
    vpxor ymm8, ymm2, YMMWORD PTR [rcx+544]
    vpsllq ymm15, ymm8, 15
    vpsrlq ymm8, ymm8, 49
    vpor ymm8, ymm8, ymm15
    vpxor ymm9, ymm3, YMMWORD PTR [rcx+736]
    vpshufb ymm9, ymm9, YMMWORD PTR [r8+224]
    vpandn ymm15, ymm6, ymm7
    vpxor ymm15, ymm15, ymm5
    vmovdqa YMMWORD PTR [rdx+480], ymm15
    vpxor ymm10, ymm10, ymm15
    vpandn ymm15, ymm7, ymm8
    vpxor ymm15, ymm15, ymm6
    vmovdqa YMMWORD PTR [rdx+512], ymm15
    vpxor ymm11, ymm11, ymm15
    vpandn ymm15, ymm8, ymm9
    vpxor ymm15, ymm15, ymm7
    vmovdqa YMMWORD PTR [rdx+544], ymm15
    vpxor ymm12, ymm12, ymm15
    vpandn ymm15, ymm9, ymm5
    vpxor ymm15, ymm15, ymm8
    vmovdqa YMMWORD PTR [rdx+576], ymm15
    vpxor ymm13, ymm13, ymm15
    vpandn ymm15, ymm5, ymm6
    vpxor ymm15, ymm15, ymm9
    vmovdqa YMMWORD PTR [rdx+608], ymm15
    vpxor ymm14, ymm14, ymm15

;# Rho, pi and chi for row 4.
    vpxor ymm5, ymm2, YMMWORD PTR [rcx+64]
    vpsllq ymm15, ymm5, 62
    vpsrlq ymm5, ymm5, 2
    vpor ymm5, ymm5, ymm15
    vpxor ymm6, ymm3, YMMWORD PTR [rcx+256]
    vpsllq ymm15, ymm6, 55
    vpsrlq ymm6, ymm6, 9
    vpor ymm6, ymm6, ymm15
    vpxor ymm7, ymm4, YMMWORD PTR [rcx+448]
    vpsllq ymm15, ymm7, 39
    vpsrlq ymm7, ymm7, 25
    vpor ymm7, ymm7, ymm15
    vpxor ymm8, ymm0, YMMWORD PTR [rcx+480]
    vpshufb ymm8, ymm8, YMMWORD PTR [r8+288]
    vpxor ymm15, ymm15, ymm15
    vpcmpgtq ymm15, ymm15, ymm8
    vpaddq ymm8, ymm8, ymm8
    vpsubq ymm8, ymm8, ymm15
    vpxor ymm9, ymm1, YMMWORD PTR [rcx+672]
    vpsllq ymm15, ymm9, 2
    vpsrlq ymm9, ymm9, 62
    vpor ymm9, ymm9, ymm15
    vpandn ymm15, ymm6, ymm7
    vpxor ymm15, ymm15, ymm5
    vmovdqa YMMWORD PTR [rdx+640], ymm15
    vpxor ymm10, ymm10, ymm15
    vpandn ymm15, ymm7, ymm8
    vpxor ymm15, ymm15, ymm6
    vmovdqa YMMWORD PTR [rdx+672], ymm15
    vpxor ymm11, ymm11, ymm15
    vpandn ymm15, ymm8, ymm9
    vpxor ymm15, ymm15, ymm7
    vmovdqa YMMWORD PTR [rdx+704], ymm15
    vpxor ymm12, ymm12, ymm15
    vpandn ymm15, ymm9, ymm5
    vpxor ymm15, ymm15, ymm8
    vmovdqa YMMWORD PTR [rdx+736], ymm15
    vpxor ymm13, ymm13, ymm15
    vpandn ymm15, ymm5, ymm6
    vpxor ymm15, ymm15, ymm9
    vmovdqa YMMWORD PTR [rdx+768], ymm15
    vpxor ymm14, ymm14, ymm15
    mov rax, rcx
    mov rcx, rdx
    mov rdx, rax
    add r9, 8
    cmp r9, r10
    jb mldX4Round
    vzeroall
