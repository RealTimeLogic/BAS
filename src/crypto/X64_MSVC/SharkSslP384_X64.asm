; 
;     ____             _________                __                _
;    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
;   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
;  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
; /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
;                                                       /____/
; 
;                 SharkSSL Embedded SSL/TLS Stack
; ***************************************************************************
;   PROGRAM MODULE
; 
;   $Id: SharkSslP384_X64.asm 6846 2026-11-16 21:08:07Z wini $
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
; ***************************************************************************
; 
; 

; 


; Original P-384 field arithmetic from NIST SP 800-186 parameters,
; p = 2^384 - 2^128 - 2^96 + 2^32 - 1.
; https://doi.org/10.6028/NIST.SP.800-186
; No third-party implementation is used.
; 
; Raw operands/results: twelve native U32 words, most significant first,
; canonical in [0,p). Full inputs are loaded before stores: exact aliases
; r == a, r == b and a == b work. All schedules/addresses are fixed.
; Multiply requires BMI2 MULX; callers must probe before entering.
; Add/sub use baseline x64 instructions; no vector state is used.
; 
; Six U64 limbs form the product. With R=2^384 and
; Q=R-p=1-2^32+2^96+2^128, split T=L+H*R and fold L+H*Q.
; Since T<R^2, its new high part H' is at most Q<2^129.
; The second fold is L'+H'*Q, below R+Q^2. Its carry c is
; 0 or 1. If c=1, the low part is below Q^2; Q^2+Q<R,
; so the final c*Q fold cannot wrap. One subtraction of p
; canonicalizes the result below R<2p. The second fold uses
; H'*Q=(H'<<128)+(H'<<96)-H'*(2^32-1); H' has three
; U64 limbs, with its top limb at most one. No signed overflow,
; variable iteration count, secret address or new ISA is used.
;
; Written scratch and working registers are erased before saved registers
; are restored. This does not constitute a power/EM countermeasure.

OPTION CASEMAP:NONE
.code

ALIGN 16
PUBLIC sharkssl_p384_mulmod64
sharkssl_p384_mulmod64 PROC FRAME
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
   sub rsp, 200
   .allocstack 200
   .endprolog
   mov rdi, rcx
   mov rsi, rdx
   mov rdx, r8
   mov rcx, rdx
   mov rbx, QWORD PTR [rsi + 40]
   ror rbx, 32
   mov rdx, QWORD PTR [rcx + 40]
   ror rdx, 32
   mov QWORD PTR [rsp + 144], rdx
   mov rbp, QWORD PTR [rsi + 32]
   ror rbp, 32
   mov rdx, QWORD PTR [rcx + 32]
   ror rdx, 32
   mov QWORD PTR [rsp + 152], rdx
   mov r13, QWORD PTR [rsi + 24]
   ror r13, 32
   mov rdx, QWORD PTR [rcx + 24]
   ror rdx, 32
   mov QWORD PTR [rsp + 160], rdx
   mov r14, QWORD PTR [rsi + 16]
   ror r14, 32
   mov rdx, QWORD PTR [rcx + 16]
   ror rdx, 32
   mov QWORD PTR [rsp + 168], rdx
   mov r15, QWORD PTR [rsi + 8]
   ror r15, 32
   mov rdx, QWORD PTR [rcx + 8]
   ror rdx, 32
   mov QWORD PTR [rsp + 176], rdx
   mov rax, QWORD PTR [rsi + 0]
   ror rax, 32
   mov rdx, QWORD PTR [rcx + 0]
   ror rdx, 32
   mov QWORD PTR [rsp + 184], rdx
; Operand A stays in registers; compare the public pointers after all rotates.
   cmp rsi, rcx
   je field_p384_square_product
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 144]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 0], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 152]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 144]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 8], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 160]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 152]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 144]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 16], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 168]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 160]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 152]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 144]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 24], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 168]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 160]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 152]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r15
   mulx r12, r11, QWORD PTR [rsp + 144]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 32], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 168]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 160]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r15
   mulx r12, r11, QWORD PTR [rsp + 152]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rax
   mulx r12, r11, QWORD PTR [rsp + 144]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 40], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 168]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r15
   mulx r12, r11, QWORD PTR [rsp + 160]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rax
   mulx r12, r11, QWORD PTR [rsp + 152]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 48], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r15
   mulx r12, r11, QWORD PTR [rsp + 168]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rax
   mulx r12, r11, QWORD PTR [rsp + 160]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 56], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r15
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rax
   mulx r12, r11, QWORD PTR [rsp + 168]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 64], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, r15
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rax
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 72], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rax
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 80], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov QWORD PTR [rsp + 88], r8
   jmp field_p384_reduce
field_p384_square_product:
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 144]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 0], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 152]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 8], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 160]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 152]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 16], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 168]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 160]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 24], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 168]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 160]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 32], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbx
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 168]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 40], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rbp
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 168]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 48], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, r13
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 56], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, r14
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov rdx, r15
   mulx r12, r11, QWORD PTR [rsp + 176]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 64], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, r15
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 72], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov rdx, rax
   mulx r12, r11, QWORD PTR [rsp + 184]
   add r8, r11
   adc r9, r12
   adc r10, 0
   mov QWORD PTR [rsp + 80], r8
   mov r8, r9
   mov r9, r10
   xor r10d, r10d
   mov QWORD PTR [rsp + 88], r8
field_p384_reduce:
; Fold full-width product by Q=1-2^32+2^96+2^128. After two folds the carry is 0/1.
   mov r8, QWORD PTR [rsp + 0]
   mov r10, QWORD PTR [rsp + 8]
   mov r12, QWORD PTR [rsp + 16]
   mov r14, QWORD PTR [rsp + 24]
   mov rbx, QWORD PTR [rsp + 32]
   mov rcx, QWORD PTR [rsp + 40]
   xor r9d, r9d
   xor r11d, r11d
   xor r13d, r13d
   add r8, QWORD PTR [rsp + 48]
   adc r10, QWORD PTR [rsp + 56]
   adc r12, QWORD PTR [rsp + 64]
   adc r14, QWORD PTR [rsp + 72]
   adc rbx, QWORD PTR [rsp + 80]
   adc rcx, QWORD PTR [rsp + 88]
   adc r9, 0
   add r12, QWORD PTR [rsp + 48]
   adc r14, QWORD PTR [rsp + 56]
   adc rbx, QWORD PTR [rsp + 64]
   adc rcx, QWORD PTR [rsp + 72]
   adc r9, QWORD PTR [rsp + 80]
   adc r11, QWORD PTR [rsp + 88]
   adc r13, 0
   mov rdx, QWORD PTR [rsp + 48]
   shl rdx, 32
   add r10, rdx
   adc r12, QWORD PTR [rsp + 52]
   adc r14, QWORD PTR [rsp + 60]
   adc rbx, QWORD PTR [rsp + 68]
   adc rcx, QWORD PTR [rsp + 76]
   adc r9, QWORD PTR [rsp + 84]
   mov edx, DWORD PTR [rsp + 92]
   adc r11, rdx
   adc r13, 0
   mov rdx, QWORD PTR [rsp + 48]
   shl rdx, 32
   sub r8, rdx
   sbb r10, QWORD PTR [rsp + 52]
   sbb r12, QWORD PTR [rsp + 60]
   sbb r14, QWORD PTR [rsp + 68]
   sbb rbx, QWORD PTR [rsp + 76]
   sbb rcx, QWORD PTR [rsp + 84]
   mov edx, DWORD PTR [rsp + 92]
   sbb r9, rdx
   sbb r11, 0
   sbb r13, 0
   mov QWORD PTR [rsp + 48], r9
   mov QWORD PTR [rsp + 56], r11
   mov QWORD PTR [rsp + 64], r13
   xor r9d, r9d
   mov r11, QWORD PTR [rsp + 48]
   shl r11, 32
   sub r11, QWORD PTR [rsp + 48]
   mov r13, QWORD PTR [rsp + 52]
   sbb r13, QWORD PTR [rsp + 56]
   mov rsi, QWORD PTR [rsp + 60]
   sbb rsi, QWORD PTR [rsp + 64]
   add r12, QWORD PTR [rsp + 48]
   adc r14, QWORD PTR [rsp + 56]
   adc rbx, QWORD PTR [rsp + 64]
   adc rcx, 0
   adc r9, 0
   mov rdx, QWORD PTR [rsp + 48]
   shl rdx, 32
   add r10, rdx
   adc r12, QWORD PTR [rsp + 52]
   adc r14, QWORD PTR [rsp + 60]
   adc rbx, 0
   adc rcx, 0
   adc r9, 0
   sub r8, r11
   sbb r10, r13
   sbb r12, rsi
   sbb r14, 0
   sbb rbx, 0
   sbb rcx, 0
   sbb r9, 0
   mov rdx, r9
   shl rdx, 32
   mov rsi, r9
   sub rsi, rdx
   sub rdx, r9
   add r8, rsi
   adc r10, rdx
   adc r12, r9
   adc r14, 0
   adc rbx, 0
   adc rcx, 0
   mov r9, r8
   mov r11, r10
   mov r13, r12
   mov r15, r14
   mov rbp, rbx
   mov rdx, rcx
   mov rsi, 0ffffffffh
   sub r9, rsi
   mov rsi, 0ffffffff00000000h
   sbb r11, rsi
   mov rsi, -2
   sbb r13, rsi
   mov rsi, -1
   sbb r15, rsi
   mov rsi, -1
   sbb rbp, rsi
   mov rsi, -1
   sbb rdx, rsi
   cmovnc r8, r9
   cmovnc r10, r11
   cmovnc r12, r13
   cmovnc r14, r15
   cmovnc rbx, rbp
   cmovnc rcx, rdx
   ror r8, 32
   mov QWORD PTR [rdi + 40], r8
   ror r10, 32
   mov QWORD PTR [rdi + 32], r10
   ror r12, 32
   mov QWORD PTR [rdi + 24], r12
   ror r14, 32
   mov QWORD PTR [rdi + 16], r14
   ror rbx, 32
   mov QWORD PTR [rdi + 8], rbx
   ror rcx, 32
   mov QWORD PTR [rdi + 0], rcx
   xor eax, eax
   mov QWORD PTR [rsp + 0], rax
   mov QWORD PTR [rsp + 8], rax
   mov QWORD PTR [rsp + 16], rax
   mov QWORD PTR [rsp + 24], rax
   mov QWORD PTR [rsp + 32], rax
   mov QWORD PTR [rsp + 40], rax
   mov QWORD PTR [rsp + 48], rax
   mov QWORD PTR [rsp + 56], rax
   mov QWORD PTR [rsp + 64], rax
   mov QWORD PTR [rsp + 72], rax
   mov QWORD PTR [rsp + 80], rax
   mov QWORD PTR [rsp + 88], rax
   mov QWORD PTR [rsp + 96], rax
   mov QWORD PTR [rsp + 104], rax
   mov QWORD PTR [rsp + 112], rax
   mov QWORD PTR [rsp + 120], rax
   mov QWORD PTR [rsp + 128], rax
   mov QWORD PTR [rsp + 136], rax
   mov QWORD PTR [rsp + 144], rax
   mov QWORD PTR [rsp + 152], rax
   mov QWORD PTR [rsp + 160], rax
   mov QWORD PTR [rsp + 168], rax
   mov QWORD PTR [rsp + 176], rax
   mov QWORD PTR [rsp + 184], rax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor ebx, ebx
   xor ebp, ebp
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor r12d, r12d
   xor r13d, r13d
   xor r14d, r14d
   xor r15d, r15d
   add rsp, 200
   pop r15
   pop r14
   pop r13
   pop r12
   pop rbp
   pop rbx
   pop rsi
   pop rdi
   ret
sharkssl_p384_mulmod64 ENDP

ALIGN 16
PUBLIC sharkssl_p384_sqrmod64
sharkssl_p384_sqrmod64 PROC
   mov r8, rdx
   jmp sharkssl_p384_mulmod64
sharkssl_p384_sqrmod64 ENDP

ALIGN 16
PUBLIC sharkssl_p384_addmod64
sharkssl_p384_addmod64 PROC FRAME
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
   sub rsp, 8
   .allocstack 8
   .endprolog
   mov rdi, rcx
   mov rsi, rdx
   mov rdx, r8
   mov r8, QWORD PTR [rsi + 40]
   ror r8, 32
   mov r9, QWORD PTR [rsi + 32]
   ror r9, 32
   mov r10, QWORD PTR [rsi + 24]
   ror r10, 32
   mov r11, QWORD PTR [rsi + 16]
   ror r11, 32
   mov r12, QWORD PTR [rsi + 8]
   ror r12, 32
   mov r13, QWORD PTR [rsi + 0]
   ror r13, 32
   mov r14, QWORD PTR [rdx + 40]
   ror r14, 32
   mov r15, QWORD PTR [rdx + 32]
   ror r15, 32
   mov rbx, QWORD PTR [rdx + 24]
   ror rbx, 32
   mov rbp, QWORD PTR [rdx + 16]
   ror rbp, 32
   mov rcx, QWORD PTR [rdx + 8]
   ror rcx, 32
   mov rax, QWORD PTR [rdx + 0]
   ror rax, 32
   add r8, r14
   adc r9, r15
   adc r10, rbx
   adc r11, rbp
   adc r12, rcx
   adc r13, rax
   mov edx, 0
   adc rdx, 0
   mov r14, r8
   mov r15, r9
   mov rbx, r10
   mov rbp, r11
   mov rcx, r12
   mov rax, r13
   mov rsi, 0ffffffffh
   sub r14, rsi
   mov rsi, 0ffffffff00000000h
   sbb r15, rsi
   mov rsi, -2
   sbb rbx, rsi
   mov rsi, -1
   sbb rbp, rsi
   mov rsi, -1
   sbb rcx, rsi
   mov rsi, -1
   sbb rax, rsi
   sbb rdx, 0
   cmovnc r8, r14
   cmovnc r9, r15
   cmovnc r10, rbx
   cmovnc r11, rbp
   cmovnc r12, rcx
   cmovnc r13, rax
   ror r8, 32
   mov QWORD PTR [rdi + 40], r8
   ror r9, 32
   mov QWORD PTR [rdi + 32], r9
   ror r10, 32
   mov QWORD PTR [rdi + 24], r10
   ror r11, 32
   mov QWORD PTR [rdi + 16], r11
   ror r12, 32
   mov QWORD PTR [rdi + 8], r12
   ror r13, 32
   mov QWORD PTR [rdi + 0], r13
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor ebx, ebx
   xor ebp, ebp
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor r12d, r12d
   xor r13d, r13d
   xor r14d, r14d
   xor r15d, r15d
   add rsp, 8
   pop r15
   pop r14
   pop r13
   pop r12
   pop rbp
   pop rbx
   pop rsi
   pop rdi
   ret
sharkssl_p384_addmod64 ENDP

ALIGN 16
PUBLIC sharkssl_p384_submod64
sharkssl_p384_submod64 PROC FRAME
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
   sub rsp, 8
   .allocstack 8
   .endprolog
   mov rdi, rcx
   mov rsi, rdx
   mov rdx, r8
   mov r8, QWORD PTR [rsi + 40]
   ror r8, 32
   mov r9, QWORD PTR [rsi + 32]
   ror r9, 32
   mov r10, QWORD PTR [rsi + 24]
   ror r10, 32
   mov r11, QWORD PTR [rsi + 16]
   ror r11, 32
   mov r12, QWORD PTR [rsi + 8]
   ror r12, 32
   mov r13, QWORD PTR [rsi + 0]
   ror r13, 32
   mov r14, QWORD PTR [rdx + 40]
   ror r14, 32
   mov r15, QWORD PTR [rdx + 32]
   ror r15, 32
   mov rbx, QWORD PTR [rdx + 24]
   ror rbx, 32
   mov rbp, QWORD PTR [rdx + 16]
   ror rbp, 32
   mov rcx, QWORD PTR [rdx + 8]
   ror rcx, 32
   mov rax, QWORD PTR [rdx + 0]
   ror rax, 32
   sub r8, r14
   sbb r9, r15
   sbb r10, rbx
   sbb r11, rbp
   sbb r12, rcx
   sbb r13, rax
   sbb rdx, rdx
   mov r14d, 0ffffffffh
   and r14, rdx
   mov r15, 0ffffffff00000000h
   and r15, rdx
   mov rbx, -2
   and rbx, rdx
   add r8, r14
   adc r9, r15
   adc r10, rbx
   adc r11, rdx
   adc r12, rdx
   adc r13, rdx
   ror r8, 32
   mov QWORD PTR [rdi + 40], r8
   ror r9, 32
   mov QWORD PTR [rdi + 32], r9
   ror r10, 32
   mov QWORD PTR [rdi + 24], r10
   ror r11, 32
   mov QWORD PTR [rdi + 16], r11
   ror r12, 32
   mov QWORD PTR [rdi + 8], r12
   ror r13, 32
   mov QWORD PTR [rdi + 0], r13
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor ebx, ebx
   xor ebp, ebp
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor r12d, r12d
   xor r13d, r13d
   xor r14d, r14d
   xor r15d, r15d
   add rsp, 8
   pop r15
   pop r14
   pop r13
   pop r12
   pop rbp
   pop rbx
   pop rsi
   pop rdi
   ret
sharkssl_p384_submod64 ENDP

ALIGN 16
PUBLIC sharkssl_p384_hw_probe
sharkssl_p384_hw_probe PROC FRAME
   push rbx
   .pushreg rbx
   .endprolog
   xor eax, eax
   cpuid
   cmp eax, 7
   jb no_p384_bmi2
   mov eax, 7
   xor ecx, ecx
   cpuid
   mov eax, ebx
   shr eax, 8
   and eax, 1
   pop rbx
   ret
no_p384_bmi2:
   xor eax, eax
   pop rbx
   ret
sharkssl_p384_hw_probe ENDP
; In-place (a + (a & 1)*p)/2 with a fixed carry and shift schedule.
; The final ADC carry supplies the extra bit to the first RCR.
ALIGN 16
PUBLIC sharkssl_p384_halfmod64
sharkssl_p384_halfmod64 PROC FRAME
   push rdi
   .pushreg rdi
   push rsi
   .pushreg rsi
   push r12
   .pushreg r12
   push r13
   .pushreg r13
   .endprolog
   mov rdi, rcx
   mov r8, QWORD PTR [rdi + 40]
   ror r8, 32
   mov r9, QWORD PTR [rdi + 32]
   ror r9, 32
   mov r10, QWORD PTR [rdi + 24]
   ror r10, 32
   mov r11, QWORD PTR [rdi + 16]
   ror r11, 32
   mov r12, QWORD PTR [rdi + 8]
   ror r12, 32
   mov r13, QWORD PTR [rdi + 0]
   ror r13, 32
   mov rax, r8
   and eax, 1
   neg rax
   mov edx, 0ffffffffh
   and rdx, rax
   mov rcx, 0ffffffff00000000h
   and rcx, rax
   mov rsi, -2
   and rsi, rax
   add r8, rdx
   adc r9, rcx
   adc r10, rsi
   adc r11, rax
   adc r12, rax
   adc r13, rax
   rcr r13, 1
   rcr r12, 1
   rcr r11, 1
   rcr r10, 1
   rcr r9, 1
   rcr r8, 1
   ror r8, 32
   mov QWORD PTR [rdi + 40], r8
   ror r9, 32
   mov QWORD PTR [rdi + 32], r9
   ror r10, 32
   mov QWORD PTR [rdi + 24], r10
   ror r11, 32
   mov QWORD PTR [rdi + 16], r11
   ror r12, 32
   mov QWORD PTR [rdi + 8], r12
   ror r13, 32
   mov QWORD PTR [rdi + 0], r13
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor r12d, r12d
   xor r13d, r13d
   pop r13
   pop r12
   pop rsi
   pop rdi
   ret
sharkssl_p384_halfmod64 ENDP
END
