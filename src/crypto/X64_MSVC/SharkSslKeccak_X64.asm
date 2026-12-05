;
;     ____             _________                __                _
;    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
;   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
;  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
; /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
;                                                       /____/
;
;                 SharkSSL Embedded SSL/TLS Stack
;***************************************************************************
;   PROGRAM MODULE
;
;   $Id: SharkSslKeccak_X64.asm 6902 2026-11-23 18:16:30Z gianluca $
;
;   COPYRIGHT:  Real Time Logic LLC, 2026
;
;   This software is copyrighted by and is the sole property of Real
;   Time Logic LLC.  All rights, title, ownership, or other interests in
;   the software remain the property of Real Time Logic LLC.  This
;   software may only be used in accordance with the terms and
;   conditions stipulated in the corresponding license agreement under
;   which the software has been supplied.  Any unauthorized use,
;   duplication, transmission, distribution, or disclosure of this
;   software is expressly forbidden.
;
;   This Copyright notice may not be removed or modified without prior
;   written consent of Real Time Logic LLC.
;
;   Real Time Logic LLC. reserves the right to modify this software
;   without notice.
;
;               http://www.realtimelogic.com
;               http://www.sharkssl.com
;***************************************************************************
;
;

; Windows x64. Integer rounds, with baseline SSE2 for erasure.
OPTION CASEMAP:NONE
.code

KCOMPLEMENT MACRO
    not QWORD PTR [rdi+8]
    not QWORD PTR [rdi+16]
    not QWORD PTR [rdi+64]
    not QWORD PTR [rdi+96]
    not QWORD PTR [rdi+136]
    not QWORD PTR [rdi+160]
ENDM

KPAR MACRO v,disp
    mov v, QWORD PTR [rdi+disp]
    xor v, QWORD PTR [rdi+disp+40]
    xor v, QWORD PTR [rdi+disp+80]
    xor v, QWORD PTR [rdi+disp+120]
    xor v, QWORD PTR [rdi+disp+160]
ENDM

KDELTA MACRO v,nxt,prev
    mov v, nxt
    rol v, 1
    xor v, prev
ENDM

KLANE MACRO v,disp,delta,bits
    mov v, QWORD PTR [rdi+disp]
    xor v, delta
    IF bits
    rol v, bits
    ENDIF
ENDM

KCHI MACRO disp,baseLane,lhs,op,rhs
    mov r14, lhs
    op r14, rhs
    xor r14, baseLane
    IF disp EQ 0
    xor r14, QWORD PTR [rdx]
    ENDIF
    mov QWORD PTR [rsi+disp], r14
ENDM

ALIGN 16
PUBLIC sharkssl_keccak_f1600
sharkssl_keccak_f1600 PROC FRAME
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    push rbx
    .pushreg rbx
    push rbp
    .pushreg rbp
    push r12
    .pushreg r12
    push r13
    .pushreg r13
    push r14
    .pushreg r14
    push r15
    .pushreg r15
    sub rsp, 216
    .allocstack 216
    .endprolog
    mov rdi, rcx
    mov rsi, rsp

INCLUDE SharkSslKeccak_X64.inc
    add rsp, 216
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop rsi
    pop rdi
    ret
sharkssl_keccak_f1600 ENDP
END
