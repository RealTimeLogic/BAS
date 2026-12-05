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
;#   $Id: SharkSslKeccak_X64.inc 6902 2026-11-23 18:16:30Z gianluca $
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

;# Keccak-f[1600], FIPS 202 sections 3.2 and 3.3. One shared round
;# schedule for System V and Windows x64. RDI/RSI alternate between the
;# caller's 25 lanes and a 200-byte scratch bank. RDX walks the 24 iotas.
;# At every round boundary lanes (1,0), (2,0), (3,1), (2,2), (2,3),
;# (0,4) are complemented. Theta, rho and pi carry those fixed complements
;# to chi. The five row formulas below include both the incoming and the
;# desired outgoing complements. Each row needs only one inverted register.
;# All displacements, rotation counts and register choices are public.
    KCOMPLEMENT
    lea rax, [rdx+192]
    mov QWORD PTR [rsp+200], rax

keccakRound:
    KPAR rax, 0
    KPAR rbx, 8
    KPAR rcx, 16
    KPAR rbp, 24
    KPAR r13, 32

    KDELTA r8,  rbx, r13
    KDELTA r9,  rcx, rax
    KDELTA r10, rbp, rbx
    KDELTA r11, r13, rcx
    KDELTA r12, rax, rbp

;# For output (c,r), rho/pi read input (x,y)=((c+3*r) mod 5,c).
;# KLANE reads A[x,y], applies D[x], then rotates by the FIPS rho offset.
;# KCHI stores base XOR (left op right), including iota at offset zero.

;# Row 0.
    KLANE rax,   0, r8 ,  0
    KLANE rbx,  48, r9 , 44
    KLANE rcx,  96, r10, 43
    KLANE rbp, 144, r11, 21
    KLANE r13, 192, r12, 14
    mov r15, rcx
    not r15
    KCHI   0, rax, rbx, or, rcx
    KCHI   8, rbx, r15, or, rbp
    KCHI  16, rcx, rbp, and, r13
    KCHI  24, rbp, r13, or, rax
    KCHI  32, r13, rax, and, rbx

;# Row 1.
    KLANE rax,  24, r11, 28
    KLANE rbx,  72, r12, 20
    KLANE rcx,  80, r8 ,  3
    KLANE rbp, 128, r9 , 45
    KLANE r13, 176, r10, 61
    mov r15, r13
    not r15
    KCHI  40, rax, rbx, or, rcx
    KCHI  48, rbx, rcx, and, rbp
    KCHI  56, rcx, rbp, or, r15
    KCHI  64, rbp, r13, or, rax
    KCHI  72, r13, rax, and, rbx

;# Row 2.
    KLANE rax,   8, r9 ,  1
    KLANE rbx,  56, r10,  6
    KLANE rcx, 104, r11, 25
    KLANE rbp, 152, r12,  8
    KLANE r13, 160, r8 , 18
    mov r15, rbp
    not r15
    KCHI  80, rax, rbx, or, rcx
    KCHI  88, rbx, rcx, and, rbp
    KCHI  96, rcx, r15, and, r13
    KCHI 104, r15, r13, or, rax
    KCHI 112, r13, rax, and, rbx

;# Row 3.
    KLANE rax,  32, r12, 27
    KLANE rbx,  40, r8 , 36
    KLANE rcx,  88, r9 , 10
    KLANE rbp, 136, r10, 15
    KLANE r13, 184, r11, 56
    mov r15, rbp
    not r15
    KCHI 120, rax, rbx, and, rcx
    KCHI 128, rbx, rcx, or, rbp
    KCHI 136, rcx, r15, or, r13
    KCHI 144, r15, r13, and, rax
    KCHI 152, r13, rax, or, rbx

;# Row 4.
    KLANE rax,  16, r10, 62
    KLANE rbx,  64, r11, 55
    KLANE rcx, 112, r12, 39
    KLANE rbp, 120, r8 , 41
    KLANE r13, 168, r9 ,  2
    mov r15, rbx
    not r15
    KCHI 160, rax, r15, and, rcx
    KCHI 168, r15, rcx, or, rbp
    KCHI 176, rcx, rbp, and, r13
    KCHI 184, rbp, r13, or, rax
    KCHI 192, r13, rax, and, rbx

    mov r14, rsi
    mov rsi, rdi
    mov rdi, r14
    add rdx, 8
    cmp rdx, QWORD PTR [rsp+200]
    jne keccakRound
    KCOMPLEMENT

;# The even round count leaves the result in the caller's state. Erase
;# all 200 bytes of scratch before restoring the caller's registers.
    pxor xmm0, xmm0
    movdqu XMMWORD PTR [rsp+0], xmm0
    movdqu XMMWORD PTR [rsp+16], xmm0
    movdqu XMMWORD PTR [rsp+32], xmm0
    movdqu XMMWORD PTR [rsp+48], xmm0
    movdqu XMMWORD PTR [rsp+64], xmm0
    movdqu XMMWORD PTR [rsp+80], xmm0
    movdqu XMMWORD PTR [rsp+96], xmm0
    movdqu XMMWORD PTR [rsp+112], xmm0
    movdqu XMMWORD PTR [rsp+128], xmm0
    movdqu XMMWORD PTR [rsp+144], xmm0
    movdqu XMMWORD PTR [rsp+160], xmm0
    movdqu XMMWORD PTR [rsp+176], xmm0
    movq QWORD PTR [rsp+192], xmm0
    xor eax, eax
    xor ecx, ecx
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d
