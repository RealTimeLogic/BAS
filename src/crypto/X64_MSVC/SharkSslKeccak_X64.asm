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
;   $Id: SharkSslKeccak_X64.asm 7280 2026-12-30 21:45:56Z wini $
;
;   COPYRIGHT:  Real Time Logic LLC, 2026
;
;   For the license terms applicable to this software, see the
;   accompanying licensing information or your license agreement
;   with Real Time Logic LLC.
;
;               http://www.realtimelogic.com
;               http://www.sharkssl.com
;***************************************************************************
;
;

; Windows x64. Integer rounds with a BMI1/BMI2 path and SSE2 for erasure.
OPTION CASEMAP:NONE
.data
ALIGN 4
KCPU DWORD 0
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
    IF K_BMI
    xor v, QWORD PTR [rdi+disp]
    ELSE
    mov v, QWORD PTR [rdi+disp]
    ENDIF
    xor v, QWORD PTR [rdi+disp+40]
    xor v, QWORD PTR [rdi+disp+80]
    xor v, QWORD PTR [rdi+disp+120]
    IF K_BMI EQ 0
    xor v, QWORD PTR [rdi+disp+160]
    ENDIF
ENDM

KDELTA MACRO v,nxt,prev
    IF K_BMI
    rorx v, nxt, 63
    ELSE
    mov v, nxt
    rol v, 1
    ENDIF
    xor v, prev
ENDM

KLANE MACRO v,disp,delta,bits
    mov v, QWORD PTR [rdi+disp]
    xor v, delta
    IF bits
    IF K_BMI
    rorx v, v, 64-bits
    ELSE
    rol v, bits
    ENDIF
    ENDIF
ENDM

KCHI MACRO disp,baseLane,lhs,op,rhs
    IF K_BMI
    andn r14, lhs, rhs
    ELSE
    mov r14, lhs
    op r14, rhs
    ENDIF
    xor r14, baseLane
    IF disp EQ 0
    xor r14, QWORD PTR [rdx]
    ENDIF
    mov QWORD PTR [rsi+disp], r14
ENDM

KBMIROW MACRO off
    KCHI off+0, rax, rbx, andn, rcx
    KCHI off+8, rbx, rcx, andn, rbp
    KCHI off+16, rcx, rbp, andn, r13
    KCHI off+24, rbp, r13, andn, rax
    KCHI off+32, r13, rax, andn, rbx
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

K_BMI = 1
INCLUDE SharkSslKeccak_X64.inc
K_BMI = 0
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
