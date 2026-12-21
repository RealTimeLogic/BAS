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
;#   $Id: SharkSslKeccak_X64.inc 7247 2026-12-21 20:34:02Z gianluca $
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

;# Keccak-f[1600], FIPS 202 sections 3.2 and 3.3. Assemble twice.
;# The BMI1/BMI2 path uses ANDN for chi and RORX for the rotations.
;# The baseline path complements lanes 1, 2, 8, 12, 17 and 20.
;# RDI/RSI alternate between the state and a 200-byte scratch bank.
IF K_BMI
    lea rax, [rdx+192]
    mov QWORD PTR [rsp+200], rax

;# KCPU is 0 before the probe, 1 for BMI1/BMI2 and -1 for baseline.
;# CPUID leaf 7, subleaf 0, EBX bits 3 and 8 select BMI1 and BMI2.
    mov eax, DWORD PTR [KCPU]
    test eax, eax
    jg keccakBmi
    js keccakBase
    mov r8, rdx
    xor eax, eax
    cpuid
    cmp eax, 7
    jb keccakNoBmi
    mov eax, 7
    xor ecx, ecx
    cpuid
    and ebx, 264
    cmp ebx, 264
    jne keccakNoBmi
    mov eax, 1
    jmp keccakSave
keccakNoBmi:
    mov eax, -1
keccakSave:
    mov rdx, r8
    mov DWORD PTR [KCPU], eax
    test eax, eax
    js keccakBase
keccakBmi:

;# The last output row stays in registers for the next theta.
    mov rax, QWORD PTR [rdi+160]
    mov rbx, QWORD PTR [rdi+168]
    mov rcx, QWORD PTR [rdi+176]
    mov rbp, QWORD PTR [rdi+184]
    mov r13, QWORD PTR [rdi+192]
keccakBmiRound:
ELSE
keccakBase:
    KCOMPLEMENT
keccakRound:
ENDIF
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
IF K_BMI
    KBMIROW 0
ELSE
    mov r15, rcx
    not r15
    KCHI   0, rax, rbx, or, rcx
    KCHI   8, rbx, r15, or, rbp
    KCHI  16, rcx, rbp, and, r13
    KCHI  24, rbp, r13, or, rax
    KCHI  32, r13, rax, and, rbx
ENDIF

;# Row 1.
    KLANE rax,  24, r11, 28
    KLANE rbx,  72, r12, 20
    KLANE rcx,  80, r8 ,  3
    KLANE rbp, 128, r9 , 45
    KLANE r13, 176, r10, 61
IF K_BMI
    KBMIROW 40
ELSE
    mov r15, r13
    not r15
    KCHI  40, rax, rbx, or, rcx
    KCHI  48, rbx, rcx, and, rbp
    KCHI  56, rcx, rbp, or, r15
    KCHI  64, rbp, r13, or, rax
    KCHI  72, r13, rax, and, rbx
ENDIF

;# Row 2.
    KLANE rax,   8, r9 ,  1
    KLANE rbx,  56, r10,  6
    KLANE rcx, 104, r11, 25
    KLANE rbp, 152, r12,  8
    KLANE r13, 160, r8 , 18
IF K_BMI
    KBMIROW 80
ELSE
    mov r15, rbp
    not r15
    KCHI  80, rax, rbx, or, rcx
    KCHI  88, rbx, rcx, and, rbp
    KCHI  96, rcx, r15, and, r13
    KCHI 104, r15, r13, or, rax
    KCHI 112, r13, rax, and, rbx
ENDIF

;# Row 3.
    KLANE rax,  32, r12, 27
    KLANE rbx,  40, r8 , 36
    KLANE rcx,  88, r9 , 10
    KLANE rbp, 136, r10, 15
    KLANE r13, 184, r11, 56
IF K_BMI
    KBMIROW 120
ELSE
    mov r15, rbp
    not r15
    KCHI 120, rax, rbx, and, rcx
    KCHI 128, rbx, rcx, or, rbp
    KCHI 136, rcx, r15, or, r13
    KCHI 144, r15, r13, and, rax
    KCHI 152, r13, rax, or, rbx
ENDIF

;# Row 4.
    KLANE rax,  16, r10, 62
    KLANE rbx,  64, r11, 55
    KLANE rcx, 112, r12, 39
    KLANE rbp, 120, r8 , 41
    KLANE r13, 168, r9 ,  2
IF K_BMI
    andn r8, rbx, rcx
    andn r9, rcx, rbp
    andn r10, rbp, r13
    andn r11, r13, rax
    andn r12, rax, rbx
    xor rax, r8
    mov QWORD PTR [rsi+160], rax
    xor rbx, r9
    mov QWORD PTR [rsi+168], rbx
    xor rcx, r10
    mov QWORD PTR [rsi+176], rcx
    xor rbp, r11
    mov QWORD PTR [rsi+184], rbp
    xor r13, r12
    mov QWORD PTR [rsi+192], r13
ELSE
    mov r15, rbx
    not r15
    KCHI 160, rax, r15, and, rcx
    KCHI 168, r15, rcx, or, rbp
    KCHI 176, rcx, rbp, and, r13
    KCHI 184, rbp, r13, or, rax
    KCHI 192, r13, rax, and, rbx
ENDIF

    mov r14, rsi
    mov rsi, rdi
    mov rdi, r14
    add rdx, 8
    cmp rdx, QWORD PTR [rsp+200]
IF K_BMI
    jne keccakBmiRound
    jmp keccakDone
ELSE
    jne keccakRound
    KCOMPLEMENT
keccakDone:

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
ENDIF
