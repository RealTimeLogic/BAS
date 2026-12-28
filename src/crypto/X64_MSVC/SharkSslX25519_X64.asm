;****************************************************************************
;*     ____             _________                __                _
;*    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
;*   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
;*  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ /_/ / / /__/
;* /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
;*                                                       /____/
;*
;*                 SharkSSL Embedded SSL/TLS Stack
;****************************************************************************
;*   PROGRAM MODULE
;*
;*   $Id: SharkSslX25519_X64.asm 7269 2026-12-28 15:10:51Z gianluca $
;*
;*   COPYRIGHT:  Real Time Logic LLC, 2010 - 2026
;*
;*   This software is copyrighted by and is the sole property of Real
;*   Time Logic LLC.  All rights, title, ownership, or other interests in
;*   the software remain the property of Real Time Logic LLC.  This
;*   software may only be used in accordance with the terms and
;*   conditions stipulated in the corresponding license agreement under
;*   which the software has been supplied.  Any unauthorized use,
;*   duplication, transmission, distribution, or disclosure of this
;*   software is expressly forbidden.
;*
;*   This Copyright notice may not be removed or modified without prior
;*   written consent of Real Time Logic LLC.
;*
;*   Real Time Logic LLC. reserves the right to modify this software
;*   without notice.
;*
;*               http://www.realtimelogic.com
;*               http://www.sharkssl.com
;****************************************************************************

; X25519 for the Microsoft x64 ABI, using BMI2/ADX integer instructions.
; Independently implemented from field arithmetic and SharkSSL ladder equations.
; No third-party source is incorporated.
;
; Field representation: four little-endian 64-bit limbs, redundant modulo
; 2p = 2^256 - 38. Each operation accepts and returns any 256-bit residue.
; Products use separate CF/OF chains, with full 512-bit intermediates.
; Fold the upper half by 38; fold the final overflow by 38 once more.
; Canonical reduction modulo p occurs only at byte input/output boundaries.
; Squaring accumulates six cross-products, doubles them, then adds four squares.
;
; The ladder processes all 256 bits without clamping, matching SharkSSL's
; internal API. Key-generation clamping and zero-secret rejection stay in C.
; Branches and memory addresses depend on public fixed counters, not secrets.
; The raw entry point requires BMI2+ADX; callers must test availability first.
; Existing C and Cortex-M4 implementations remain separate.

OPTION CASEMAP:NONE
.code

; Integer instructions only: BMI2 and ADX do not require AVX OS state.
PUBLIC sharkssl_x25519_adx_available
sharkssl_x25519_adx_available PROC FRAME
    push rbx
    .pushreg rbx
    .endprolog
    xor eax, eax
    cpuid
    cmp eax, 7
    jb x25519_no_adx
    mov eax, 7
    xor ecx, ecx
    cpuid
    and ebx, 080100h
    cmp ebx, 080100h
    sete al
    movzx eax, al
    pop rbx
    ret
x25519_no_adx:
    xor eax, eax
    pop rbx
    ret
sharkssl_x25519_adx_available ENDP


; The high word is at most 121666, including the scale operation.
; If adding 38*hi overflows, the residue is below 38*121666.
; Adding the last 38 cannot carry out of the low word.
FIELD_FOLD MACRO hi
    imul rbx, hi, 38
    add r8, rbx
    adc r9, 0
    adc r10, 0
    adc r11, 0
    sbb rax, rax
    and eax, 38
    add r8, rax
    mov QWORD PTR [rdi+0], r8
    mov QWORD PTR [rdi+8], r9
    mov QWORD PTR [rdi+16], r10
    mov QWORD PTR [rdi+24], r11
ENDM

; Reduce the 512-bit product in R8..R15 modulo 2p.
FIELD_REDUCE MACRO
    mov edx, 38
    xor ebp, ebp
    mulx rax, rcx, r12
    xor r12d, r12d
    adcx r8, rcx
    adox r9, rax
    mulx rax, rcx, r13
    adcx r9, rcx
    adox r10, rax
    mulx rax, rcx, r14
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, r15
    adcx r11, rcx
    adox r12, rax
    adcx r12, rbp
    FIELD_FOLD r12
ENDM

; Regular row-wise multiply: low halves carry through CF, high halves through OF.
FIELD_MUL MACRO
    mov rdi, rcx
    mov rsi, rdx
    mov rbx, r8
    FIELD_PRODUCT
ENDM

FIELD_PRODUCT MACRO
    ; Seed the first product row directly. Only CF is needed for this row.
    mov rdx, QWORD PTR [rsi]
    xor ebp, ebp
    mulx r9, r8, QWORD PTR [rbx]
    mulx r10, rax, QWORD PTR [rbx+8]
    adcx r9, rax
    mulx r11, rax, QWORD PTR [rbx+16]
    adcx r10, rax
    mulx r12, rax, QWORD PTR [rbx+24]
    adcx r11, rax
    adcx r12, rbp
    xor r13d, r13d
    mov rdx, QWORD PTR [rsi+8]
    mulx rax, rcx, QWORD PTR [rbx+0]
    adcx r9, rcx
    adox r10, rax
    mulx rax, rcx, QWORD PTR [rbx+8]
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, QWORD PTR [rbx+16]
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, QWORD PTR [rbx+24]
    adcx r12, rcx
    adox r13, rax
    adcx r13, rbp
    xor r14d, r14d
    mov rdx, QWORD PTR [rsi+16]
    mulx rax, rcx, QWORD PTR [rbx+0]
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, QWORD PTR [rbx+8]
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, QWORD PTR [rbx+16]
    adcx r12, rcx
    adox r13, rax
    mulx rax, rcx, QWORD PTR [rbx+24]
    adcx r13, rcx
    adox r14, rax
    adcx r14, rbp
    xor r15d, r15d
    mov rdx, QWORD PTR [rsi+24]
    mulx rax, rcx, QWORD PTR [rbx+0]
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, QWORD PTR [rbx+8]
    adcx r12, rcx
    adox r13, rax
    mulx rax, rcx, QWORD PTR [rbx+16]
    adcx r13, rcx
    adox r14, rax
    mulx rax, rcx, QWORD PTR [rbx+24]
    adcx r14, rcx
    adox r15, rax
    adcx r15, rbp
    FIELD_REDUCE
ENDM
; Six off-diagonal terms, doubled, plus the four diagonal squares.
; R8, RBX, RSI and R15 hold the limbs from low to high.
FIELD_SQ_REG MACRO
    ; Cross-products start in word 1; seed their first row without zeros.
    mov rdx, r8
    xor ebp, ebp
    mulx r10, r9, rbx
    mulx r11, rax, rsi
    adcx r10, rax
    mulx r12, rax, r15
    adcx r11, rax
    adcx r12, rbp
    xor r13d, r13d
    mov rdx, rbx
    mulx rax, rcx, rsi
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, r15
    adcx r12, rcx
    adox r13, rax
    adcx r13, rbp
    mov rdx, rsi
    mulx r14, rax, r15
    add r13, rax
    adc r14, 0
    ; CF doubles cross-products while OF adds the four diagonal squares.
    xor ebp, ebp
    mov rdx, r8
    mulx rax, r8, rdx
    adcx r9, r9
    adox r9, rax
    mov rdx, rbx
    mulx rax, rcx, rdx
    adcx r10, r10
    adox r10, rcx
    adcx r11, r11
    adox r11, rax
    mov rdx, rsi
    mulx rax, rcx, rdx
    adcx r12, r12
    adox r12, rcx
    adcx r13, r13
    adox r13, rax
    mov rdx, r15
    mov r15, rbp
    mulx rax, rcx, rdx
    adcx r14, r14
    adox r14, rcx
    adcx r15, r15
    adox r15, rax
    FIELD_REDUCE
ENDM
FIELD_SQ MACRO
    mov rdi, rcx
    mov r8, QWORD PTR [rdx+0]
    mov rbx, QWORD PTR [rdx+8]
    mov rsi, QWORD PTR [rdx+16]
    mov r15, QWORD PTR [rdx+24]
    FIELD_SQ_REG
ENDM

; Read both operands at fixed offsets. Select b if ZF is clear.
FIELD_SELECT MACRO a,b
    mov r8, QWORD PTR [rsp+a+0]
    cmovne r8, QWORD PTR [rsp+b+0]
    mov rbx, QWORD PTR [rsp+a+8]
    cmovne rbx, QWORD PTR [rsp+b+8]
    mov rsi, QWORD PTR [rsp+a+16]
    cmovne rsi, QWORD PTR [rsp+b+16]
    mov r15, QWORD PTR [rsp+a+24]
    cmovne r15, QWORD PTR [rsp+b+24]
ENDM

FIELD_SELECT_SQ MACRO dst,a,b
    cmp DWORD PTR [rsp+284], 0
    FIELD_SELECT a, b
    lea rdi, [rsp+dst]
    FIELD_SQ_REG
ENDM
FIELD_SCALE MACRO
    mov rdi, rcx
    mov rsi, rdx
    mov edx, 121666
    mulx r9, r8, QWORD PTR [rsi]
    mulx r10, rax, QWORD PTR [rsi+8]
    add r9, rax
    mulx r11, rax, QWORD PTR [rsi+16]
    adc r10, rax
    mulx rbx, rax, QWORD PTR [rsi+24]
    adc r11, rax
    adc rbx, 0
    FIELD_FOLD rbx
ENDM
; Modulo 2p: replace a carry out of bit 255 by +38, twice for the boundary.
FIELD_ADD MACRO
    mov rax, r8
    mov r9, QWORD PTR [rdx+0]
    mov r10, QWORD PTR [rdx+8]
    mov r11, QWORD PTR [rdx+16]
    mov r8, QWORD PTR [rdx+24]
    add r9, QWORD PTR [rax+0]
    adc r10, QWORD PTR [rax+8]
    adc r11, QWORD PTR [rax+16]
    adc r8, QWORD PTR [rax+24]
    sbb rax, rax
    and eax, 38
    add r9, rax
    adc r10, 0
    adc r11, 0
    adc r8, 0
    sbb rax, rax
    and eax, 38
    add r9, rax
    mov QWORD PTR [rcx+0], r9
    mov QWORD PTR [rcx+8], r10
    mov QWORD PTR [rcx+16], r11
    mov QWORD PTR [rcx+24], r8
ENDM
; Modulo 2p: correct a 256-bit subtraction borrow by -38, twice if needed.
FIELD_SUB MACRO
    mov rax, r8
    mov r9, QWORD PTR [rdx+0]
    mov r10, QWORD PTR [rdx+8]
    mov r11, QWORD PTR [rdx+16]
    mov r8, QWORD PTR [rdx+24]
    sub r9, QWORD PTR [rax+0]
    sbb r10, QWORD PTR [rax+8]
    sbb r11, QWORD PTR [rax+16]
    sbb r8, QWORD PTR [rax+24]
    sbb rax, rax
    and eax, 38
    sub r9, rax
    sbb r10, 0
    sbb r11, 0
    sbb r8, 0
    ; A second borrow leaves at least 2^64-38 in the low word.
    sbb rax, rax
    and eax, 38
    sub r9, rax
    mov QWORD PTR [rcx+0], r9
    mov QWORD PTR [rcx+8], r10
    mov QWORD PTR [rcx+16], r11
    mov QWORD PTR [rcx+24], r8
ENDM
    ; Four-word field operations shared with Ed25519.
PUBLIC sharkssl_x25519_mul4_adx
sharkssl_x25519_mul4_adx PROC FRAME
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
    FIELD_MUL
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
sharkssl_x25519_mul4_adx ENDP
PUBLIC sharkssl_x25519_sq4_adx
sharkssl_x25519_sq4_adx PROC FRAME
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
    FIELD_SQ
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
sharkssl_x25519_sq4_adx ENDP
IFDEF SHARKSSL_X25519_TEST
PUBLIC sharkssl_x25519_scale4_adx
sharkssl_x25519_scale4_adx PROC FRAME
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    push rbx
    .pushreg rbx
    sub rsp, 64
    .allocstack 64
    .endprolog
    FIELD_SCALE
    add rsp, 64
    pop rbx
    pop rsi
    pop rdi
    ret
sharkssl_x25519_scale4_adx ENDP
ENDIF
PUBLIC sharkssl_x25519_add4_adx
sharkssl_x25519_add4_adx PROC FRAME
    .endprolog
    FIELD_ADD
    ret
sharkssl_x25519_add4_adx ENDP
PUBLIC sharkssl_x25519_sub4_adx
sharkssl_x25519_sub4_adx PROC FRAME
    .endprolog
    FIELD_SUB
    ret
sharkssl_x25519_sub4_adx ENDP

; Fixed inversion chain from SharkSSL C: 254 squarings and 11 multiplies.
PUBLIC sharkssl_x25519_inv4_adx
sharkssl_x25519_inv4_adx PROC FRAME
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
    sub rsp, 168
    .allocstack 168
    .endprolog
    mov QWORD PTR [rsp], rcx
    mov QWORD PTR [rsp+8], rdx
    lea rcx, [rsp+32]
    mov rdx, QWORD PTR [rsp+8]
    FIELD_SQ
    lea rcx, [rsp+64]
    lea rdx, [rsp+32]
    FIELD_SQ
    lea rcx, [rsp+64]
    lea rdx, [rsp+64]
    FIELD_SQ
    lea rcx, [rsp+64]
    mov rdx, QWORD PTR [rsp+8]
    lea r8, [rsp+64]
    FIELD_MUL
    lea rcx, [rsp+32]
    lea rdx, [rsp+32]
    lea r8, [rsp+64]
    FIELD_MUL
    lea rcx, [rsp+96]
    lea rdx, [rsp+32]
    FIELD_SQ
    lea rcx, [rsp+64]
    lea rdx, [rsp+64]
    lea r8, [rsp+96]
    FIELD_MUL
    movdqu xmm0, XMMWORD PTR [rsp+64]
    movdqu xmm1, XMMWORD PTR [rsp+80]
    movdqu XMMWORD PTR [rsp+96], xmm0
    movdqu XMMWORD PTR [rsp+112], xmm1
    mov DWORD PTR [rsp+16], 5
inv_loop_0:
    lea rcx, [rsp+96]
    lea rdx, [rsp+96]
    FIELD_SQ
    dec DWORD PTR [rsp+16]
    jnz inv_loop_0
    lea rcx, [rsp+64]
    lea rdx, [rsp+96]
    lea r8, [rsp+64]
    FIELD_MUL
    movdqu xmm0, XMMWORD PTR [rsp+64]
    movdqu xmm1, XMMWORD PTR [rsp+80]
    movdqu XMMWORD PTR [rsp+96], xmm0
    movdqu XMMWORD PTR [rsp+112], xmm1
    mov DWORD PTR [rsp+16], 10
inv_loop_1:
    lea rcx, [rsp+96]
    lea rdx, [rsp+96]
    FIELD_SQ
    dec DWORD PTR [rsp+16]
    jnz inv_loop_1
    lea rcx, [rsp+96]
    lea rdx, [rsp+96]
    lea r8, [rsp+64]
    FIELD_MUL
    movdqu xmm0, XMMWORD PTR [rsp+96]
    movdqu xmm1, XMMWORD PTR [rsp+112]
    movdqu XMMWORD PTR [rsp+128], xmm0
    movdqu XMMWORD PTR [rsp+144], xmm1
    mov DWORD PTR [rsp+16], 20
inv_loop_2:
    lea rcx, [rsp+128]
    lea rdx, [rsp+128]
    FIELD_SQ
    dec DWORD PTR [rsp+16]
    jnz inv_loop_2
    lea rcx, [rsp+96]
    lea rdx, [rsp+128]
    lea r8, [rsp+96]
    FIELD_MUL
    mov DWORD PTR [rsp+16], 10
inv_loop_3:
    lea rcx, [rsp+96]
    lea rdx, [rsp+96]
    FIELD_SQ
    dec DWORD PTR [rsp+16]
    jnz inv_loop_3
    lea rcx, [rsp+64]
    lea rdx, [rsp+96]
    lea r8, [rsp+64]
    FIELD_MUL
    movdqu xmm0, XMMWORD PTR [rsp+64]
    movdqu xmm1, XMMWORD PTR [rsp+80]
    movdqu XMMWORD PTR [rsp+96], xmm0
    movdqu XMMWORD PTR [rsp+112], xmm1
    mov DWORD PTR [rsp+16], 50
inv_loop_4:
    lea rcx, [rsp+96]
    lea rdx, [rsp+96]
    FIELD_SQ
    dec DWORD PTR [rsp+16]
    jnz inv_loop_4
    lea rcx, [rsp+96]
    lea rdx, [rsp+96]
    lea r8, [rsp+64]
    FIELD_MUL
    movdqu xmm0, XMMWORD PTR [rsp+96]
    movdqu xmm1, XMMWORD PTR [rsp+112]
    movdqu XMMWORD PTR [rsp+128], xmm0
    movdqu XMMWORD PTR [rsp+144], xmm1
    mov DWORD PTR [rsp+16], 100
inv_loop_5:
    lea rcx, [rsp+128]
    lea rdx, [rsp+128]
    FIELD_SQ
    dec DWORD PTR [rsp+16]
    jnz inv_loop_5
    lea rcx, [rsp+96]
    lea rdx, [rsp+128]
    lea r8, [rsp+96]
    FIELD_MUL
    mov DWORD PTR [rsp+16], 50
inv_loop_6:
    lea rcx, [rsp+96]
    lea rdx, [rsp+96]
    FIELD_SQ
    dec DWORD PTR [rsp+16]
    jnz inv_loop_6
    lea rcx, [rsp+64]
    lea rdx, [rsp+96]
    lea r8, [rsp+64]
    FIELD_MUL
    mov DWORD PTR [rsp+16], 5
inv_loop_7:
    lea rcx, [rsp+64]
    lea rdx, [rsp+64]
    FIELD_SQ
    dec DWORD PTR [rsp+16]
    jnz inv_loop_7
    mov rcx, QWORD PTR [rsp]
    lea rdx, [rsp+64]
    lea r8, [rsp+32]
    FIELD_MUL
    ; Erase the fixed scratch frame, including field intermediates.
    xor eax, eax
    mov ecx, 21
    mov rdi, rsp
    rep stosq
    pxor xmm0, xmm0
    pxor xmm1, xmm1
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d
    add rsp, 168
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop rsi
    pop rdi
    ret
sharkssl_x25519_inv4_adx ENDP
FIELD_CANONICAL MACRO
    mov r9, QWORD PTR [rcx+0]
    mov r10, QWORD PTR [rcx+8]
    mov r11, QWORD PTR [rcx+16]
    mov r8, QWORD PTR [rcx+24]
    mov rax, r8
    shr rax, 63
    btr r8, 63
    imul rax, rax, 19
    add r9, rax
    adc r10, 0
    adc r11, 0
    adc r8, 0
    mov rax, r8
    shr rax, 63
    btr r8, 63
    imul rax, rax, 19
    add r9, rax
    adc r10, 0
    adc r11, 0
    adc r8, 0
    mov QWORD PTR [rcx+0], r9
    mov QWORD PTR [rcx+8], r10
    mov QWORD PTR [rcx+16], r11
    mov QWORD PTR [rcx+24], r8
    add r9, 19
    adc r10, 0
    adc r11, 0
    adc r8, 0
    btr r8, 63
    cmovnc r9, QWORD PTR [rcx+0]
    cmovnc r10, QWORD PTR [rcx+8]
    cmovnc r11, QWORD PTR [rcx+16]
    cmovnc r8, QWORD PTR [rcx+24]
    mov QWORD PTR [rcx+0], r9
    mov QWORD PTR [rcx+8], r10
    mov QWORD PTR [rcx+16], r11
    mov QWORD PTR [rcx+24], r8
ENDM

PUBLIC sharkssl_ed25519_reduce_adx
sharkssl_ed25519_reduce_adx PROC FRAME
    .endprolog
    FIELD_CANONICAL
    ret
sharkssl_ed25519_reduce_adx ENDP
IFNDEF SHARKSSL_ECC_ED25519_ASM
SHARKSSL_ECC_ED25519_ASM EQU 1
ENDIF
IF SHARKSSL_ECC_ED25519_ASM

; Fold the overflow word by 38 and store the residue at dst.
FIELD_FOLD_D MACRO hi, dst
    imul rbx, hi, 38
    add r8, rbx
    adc r9, 0
    adc r10, 0
    adc r11, 0
    sbb rax, rax
    and eax, 38
    add r8, rax
    mov QWORD PTR [dst+0], r8
    mov QWORD PTR [dst+8], r9
    mov QWORD PTR [dst+16], r10
    mov QWORD PTR [dst+24], r11
ENDM
; The same, with the residue doubled before the store.
FIELD_FOLD_DOUBLE MACRO hi, dst
    imul rbx, hi, 38
    add r8, rbx
    adc r9, 0
    adc r10, 0
    adc r11, 0
    sbb rax, rax
    and eax, 38
    add r8, rax
    add r8, r8
    adc r9, r9
    adc r10, r10
    adc r11, r11
    sbb rax, rax
    and eax, 38
    add r8, rax
    adc r9, 0
    adc r10, 0
    adc r11, 0
    sbb rax, rax
    and eax, 38
    add r8, rax
    mov QWORD PTR [dst+0], r8
    mov QWORD PTR [dst+8], r9
    mov QWORD PTR [dst+16], r10
    mov QWORD PTR [dst+24], r11
ENDM
; The same, subtracted from the four words at mem.
FIELD_FOLD_SUB MACRO hi, dst, mem
    imul rbx, hi, 38
    add r8, rbx
    adc r9, 0
    adc r10, 0
    adc r11, 0
    sbb rax, rax
    and eax, 38
    add r8, rax
    mov r12, QWORD PTR [mem+0]
    mov r13, QWORD PTR [mem+8]
    mov r14, QWORD PTR [mem+16]
    mov r15, QWORD PTR [mem+24]
    sub r12, r8
    sbb r13, r9
    sbb r14, r10
    sbb r15, r11
    sbb rax, rax
    and eax, 38
    sub r12, rax
    sbb r13, 0
    sbb r14, 0
    sbb r15, 0
    sbb rax, rax
    and eax, 38
    sub r12, rax
    mov QWORD PTR [dst+0], r12
    mov QWORD PTR [dst+8], r13
    mov QWORD PTR [dst+16], r14
    mov QWORD PTR [dst+24], r15
ENDM
; The same, added to and subtracted from the words at mem.
FIELD_FOLD_SUMDIFF MACRO hi, sum, diff, mem
    imul rbx, hi, 38
    add r8, rbx
    adc r9, 0
    adc r10, 0
    adc r11, 0
    sbb rax, rax
    and eax, 38
    add r8, rax
    mov r12, QWORD PTR [mem+0]
    mov r13, QWORD PTR [mem+8]
    mov r14, QWORD PTR [mem+16]
    mov r15, QWORD PTR [mem+24]
    mov rcx, r12
    mov rdx, r13
    mov rbp, r14
    mov rbx, r15
    add rcx, r8
    adc rdx, r9
    adc rbp, r10
    adc rbx, r11
    sbb rax, rax
    and eax, 38
    add rcx, rax
    adc rdx, 0
    adc rbp, 0
    adc rbx, 0
    sbb rax, rax
    and eax, 38
    add rcx, rax
    mov QWORD PTR [sum+0], rcx
    mov QWORD PTR [sum+8], rdx
    mov QWORD PTR [sum+16], rbp
    mov QWORD PTR [sum+24], rbx
    sub r12, r8
    sbb r13, r9
    sbb r14, r10
    sbb r15, r11
    sbb rax, rax
    and eax, 38
    sub r12, rax
    sbb r13, 0
    sbb r14, 0
    sbb r15, 0
    sbb rax, rax
    and eax, 38
    sub r12, rax
    mov QWORD PTR [diff+0], r12
    mov QWORD PTR [diff+8], r13
    mov QWORD PTR [diff+16], r14
    mov QWORD PTR [diff+24], r15
ENDM
FIELD_REDUCE_D MACRO dst
    mov edx, 38
    xor ebp, ebp
    mulx rax, rcx, r12
    xor r12d, r12d
    adcx r8, rcx
    adox r9, rax
    mulx rax, rcx, r13
    adcx r9, rcx
    adox r10, rax
    mulx rax, rcx, r14
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, r15
    adcx r11, rcx
    adox r12, rax
    adcx r12, rbp
    FIELD_FOLD_D r12, dst
ENDM
FIELD_REDUCE_DOUBLE MACRO dst
    mov edx, 38
    xor ebp, ebp
    mulx rax, rcx, r12
    xor r12d, r12d
    adcx r8, rcx
    adox r9, rax
    mulx rax, rcx, r13
    adcx r9, rcx
    adox r10, rax
    mulx rax, rcx, r14
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, r15
    adcx r11, rcx
    adox r12, rax
    adcx r12, rbp
    FIELD_FOLD_DOUBLE r12, dst
ENDM
FIELD_REDUCE_SUB MACRO dst, mem
    mov edx, 38
    xor ebp, ebp
    mulx rax, rcx, r12
    xor r12d, r12d
    adcx r8, rcx
    adox r9, rax
    mulx rax, rcx, r13
    adcx r9, rcx
    adox r10, rax
    mulx rax, rcx, r14
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, r15
    adcx r11, rcx
    adox r12, rax
    adcx r12, rbp
    FIELD_FOLD_SUB r12, dst, mem
ENDM
FIELD_REDUCE_SUMDIFF MACRO sum, diff, mem
    mov edx, 38
    xor ebp, ebp
    mulx rax, rcx, r12
    xor r12d, r12d
    adcx r8, rcx
    adox r9, rax
    mulx rax, rcx, r13
    adcx r9, rcx
    adox r10, rax
    mulx rax, rcx, r14
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, r15
    adcx r11, rcx
    adox r12, rax
    adcx r12, rbp
    FIELD_FOLD_SUMDIFF r12, sum, diff, mem
ENDM
; Multiply the operands at opa and opb into dst.
FIELD_PRODUCT_D MACRO dst, opa, opb
    mov rdx, QWORD PTR [opa+0]
    xor ebp, ebp
    mulx r9, r8, QWORD PTR [opb+0]
    mulx r10, rax, QWORD PTR [opb+8]
    adcx r9, rax
    mulx r11, rax, QWORD PTR [opb+16]
    adcx r10, rax
    mulx r12, rax, QWORD PTR [opb+24]
    adcx r11, rax
    adcx r12, rbp
    xor r13d, r13d
    mov rdx, QWORD PTR [opa+8]
    mulx rax, rcx, QWORD PTR [opb+0]
    adcx r9, rcx
    adox r10, rax
    mulx rax, rcx, QWORD PTR [opb+8]
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, QWORD PTR [opb+16]
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, QWORD PTR [opb+24]
    adcx r12, rcx
    adox r13, rax
    adcx r13, rbp
    xor r14d, r14d
    mov rdx, QWORD PTR [opa+16]
    mulx rax, rcx, QWORD PTR [opb+0]
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, QWORD PTR [opb+8]
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, QWORD PTR [opb+16]
    adcx r12, rcx
    adox r13, rax
    mulx rax, rcx, QWORD PTR [opb+24]
    adcx r13, rcx
    adox r14, rax
    adcx r14, rbp
    xor r15d, r15d
    mov rdx, QWORD PTR [opa+24]
    mulx rax, rcx, QWORD PTR [opb+0]
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, QWORD PTR [opb+8]
    adcx r12, rcx
    adox r13, rax
    mulx rax, rcx, QWORD PTR [opb+16]
    adcx r13, rcx
    adox r14, rax
    mulx rax, rcx, QWORD PTR [opb+24]
    adcx r14, rcx
    adox r15, rax
    adcx r15, rbp
    FIELD_REDUCE_D dst
ENDM
; The same, with the product doubled.
FIELD_PRODUCT_DOUBLE MACRO dst, opa, opb
    mov rdx, QWORD PTR [opa+0]
    xor ebp, ebp
    mulx r9, r8, QWORD PTR [opb+0]
    mulx r10, rax, QWORD PTR [opb+8]
    adcx r9, rax
    mulx r11, rax, QWORD PTR [opb+16]
    adcx r10, rax
    mulx r12, rax, QWORD PTR [opb+24]
    adcx r11, rax
    adcx r12, rbp
    xor r13d, r13d
    mov rdx, QWORD PTR [opa+8]
    mulx rax, rcx, QWORD PTR [opb+0]
    adcx r9, rcx
    adox r10, rax
    mulx rax, rcx, QWORD PTR [opb+8]
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, QWORD PTR [opb+16]
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, QWORD PTR [opb+24]
    adcx r12, rcx
    adox r13, rax
    adcx r13, rbp
    xor r14d, r14d
    mov rdx, QWORD PTR [opa+16]
    mulx rax, rcx, QWORD PTR [opb+0]
    adcx r10, rcx
    adox r11, rax
    mulx rax, rcx, QWORD PTR [opb+8]
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, QWORD PTR [opb+16]
    adcx r12, rcx
    adox r13, rax
    mulx rax, rcx, QWORD PTR [opb+24]
    adcx r13, rcx
    adox r14, rax
    adcx r14, rbp
    xor r15d, r15d
    mov rdx, QWORD PTR [opa+24]
    mulx rax, rcx, QWORD PTR [opb+0]
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, QWORD PTR [opb+8]
    adcx r12, rcx
    adox r13, rax
    mulx rax, rcx, QWORD PTR [opb+16]
    adcx r13, rcx
    adox r14, rax
    mulx rax, rcx, QWORD PTR [opb+24]
    adcx r14, rcx
    adox r15, rax
    adcx r15, rbp
    FIELD_REDUCE_DOUBLE dst
ENDM
; Square the four words at opa into dst.
FIELD_SQUARE_D MACRO dst, opa
    mov r8, QWORD PTR [opa+0]
    mov rbx, QWORD PTR [opa+8]
    mov rsi, QWORD PTR [opa+16]
    mov r15, QWORD PTR [opa+24]
    mov rdx, r8
    xor ebp, ebp
    mulx r10, r9, rbx
    mulx r11, rax, rsi
    adcx r10, rax
    mulx r12, rax, r15
    adcx r11, rax
    adcx r12, rbp
    xor r13d, r13d
    mov rdx, rbx
    mulx rax, rcx, rsi
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, r15
    adcx r12, rcx
    adox r13, rax
    adcx r13, rbp
    mov rdx, rsi
    mulx r14, rax, r15
    add r13, rax
    adc r14, 0
    xor ebp, ebp
    mov rdx, r8
    mulx rax, r8, rdx
    adcx r9, r9
    adox r9, rax
    mov rdx, rbx
    mulx rax, rcx, rdx
    adcx r10, r10
    adox r10, rcx
    adcx r11, r11
    adox r11, rax
    mov rdx, rsi
    mulx rax, rcx, rdx
    adcx r12, r12
    adox r12, rcx
    adcx r13, r13
    adox r13, rax
    mov rdx, r15
    mov r15, rbp
    mulx rax, rcx, rdx
    adcx r14, r14
    adox r14, rcx
    adcx r15, r15
    adox r15, rax
    FIELD_REDUCE_D dst
ENDM
; The same, with the square doubled.
FIELD_SQUARE_DOUBLE MACRO dst, opa
    mov r8, QWORD PTR [opa+0]
    mov rbx, QWORD PTR [opa+8]
    mov rsi, QWORD PTR [opa+16]
    mov r15, QWORD PTR [opa+24]
    mov rdx, r8
    xor ebp, ebp
    mulx r10, r9, rbx
    mulx r11, rax, rsi
    adcx r10, rax
    mulx r12, rax, r15
    adcx r11, rax
    adcx r12, rbp
    xor r13d, r13d
    mov rdx, rbx
    mulx rax, rcx, rsi
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, r15
    adcx r12, rcx
    adox r13, rax
    adcx r13, rbp
    mov rdx, rsi
    mulx r14, rax, r15
    add r13, rax
    adc r14, 0
    xor ebp, ebp
    mov rdx, r8
    mulx rax, r8, rdx
    adcx r9, r9
    adox r9, rax
    mov rdx, rbx
    mulx rax, rcx, rdx
    adcx r10, r10
    adox r10, rcx
    adcx r11, r11
    adox r11, rax
    mov rdx, rsi
    mulx rax, rcx, rdx
    adcx r12, r12
    adox r12, rcx
    adcx r13, r13
    adox r13, rax
    mov rdx, r15
    mov r15, rbp
    mulx rax, rcx, rdx
    adcx r14, r14
    adox r14, rcx
    adcx r15, r15
    adox r15, rax
    FIELD_REDUCE_DOUBLE dst
ENDM
; Square opa, then add it to and subtract it from mem.
FIELD_SQUARE_SUMDIFF MACRO sum, diff, mem, opa
    mov r8, QWORD PTR [opa+0]
    mov rbx, QWORD PTR [opa+8]
    mov rsi, QWORD PTR [opa+16]
    mov r15, QWORD PTR [opa+24]
    mov rdx, r8
    xor ebp, ebp
    mulx r10, r9, rbx
    mulx r11, rax, rsi
    adcx r10, rax
    mulx r12, rax, r15
    adcx r11, rax
    adcx r12, rbp
    xor r13d, r13d
    mov rdx, rbx
    mulx rax, rcx, rsi
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, r15
    adcx r12, rcx
    adox r13, rax
    adcx r13, rbp
    mov rdx, rsi
    mulx r14, rax, r15
    add r13, rax
    adc r14, 0
    xor ebp, ebp
    mov rdx, r8
    mulx rax, r8, rdx
    adcx r9, r9
    adox r9, rax
    mov rdx, rbx
    mulx rax, rcx, rdx
    adcx r10, r10
    adox r10, rcx
    adcx r11, r11
    adox r11, rax
    mov rdx, rsi
    mulx rax, rcx, rdx
    adcx r12, r12
    adox r12, rcx
    adcx r13, r13
    adox r13, rax
    mov rdx, r15
    mov r15, rbp
    mulx rax, rcx, rdx
    adcx r14, r14
    adox r14, rcx
    adcx r15, r15
    adox r15, rax
    FIELD_REDUCE_SUMDIFF sum, diff, mem
ENDM
; Square the sum of opa and opb, then subtract it from mem.
FIELD_SUMSQUARE_SUB MACRO dst, mem, opa, opb
    mov r8, QWORD PTR [opa+0]
    mov rbx, QWORD PTR [opa+8]
    mov rsi, QWORD PTR [opa+16]
    mov r15, QWORD PTR [opa+24]
    add r8, QWORD PTR [opb+0]
    adc rbx, QWORD PTR [opb+8]
    adc rsi, QWORD PTR [opb+16]
    adc r15, QWORD PTR [opb+24]
    sbb rax, rax
    and eax, 38
    add r8, rax
    adc rbx, 0
    adc rsi, 0
    adc r15, 0
    sbb rax, rax
    and eax, 38
    add r8, rax
    mov rdx, r8
    xor ebp, ebp
    mulx r10, r9, rbx
    mulx r11, rax, rsi
    adcx r10, rax
    mulx r12, rax, r15
    adcx r11, rax
    adcx r12, rbp
    xor r13d, r13d
    mov rdx, rbx
    mulx rax, rcx, rsi
    adcx r11, rcx
    adox r12, rax
    mulx rax, rcx, r15
    adcx r12, rcx
    adox r13, rax
    adcx r13, rbp
    mov rdx, rsi
    mulx r14, rax, r15
    add r13, rax
    adc r14, 0
    xor ebp, ebp
    mov rdx, r8
    mulx rax, r8, rdx
    adcx r9, r9
    adox r9, rax
    mov rdx, rbx
    mulx rax, rcx, rdx
    adcx r10, r10
    adox r10, rcx
    adcx r11, r11
    adox r11, rax
    mov rdx, rsi
    mulx rax, rcx, rdx
    adcx r12, r12
    adox r12, rcx
    adcx r13, r13
    adox r13, rax
    mov rdx, r15
    mov r15, rbp
    mulx rax, rcx, rdx
    adcx r14, r14
    adox r14, rcx
    adcx r15, r15
    adox r15, rax
    FIELD_REDUCE_SUB dst, mem
ENDM
; sum = opa + opb and diff = opa - opb, modulo 2p.
FIELD_SUMDIFF_D MACRO sum, diff, opa, opb
    mov r8, QWORD PTR [opa+0]
    mov r9, QWORD PTR [opa+8]
    mov r10, QWORD PTR [opa+16]
    mov r11, QWORD PTR [opa+24]
    mov r12, r8
    mov r13, r9
    mov r14, r10
    mov r15, r11
    add r8, QWORD PTR [opb+0]
    adc r9, QWORD PTR [opb+8]
    adc r10, QWORD PTR [opb+16]
    adc r11, QWORD PTR [opb+24]
    sbb rax, rax
    and eax, 38
    add r8, rax
    adc r9, 0
    adc r10, 0
    adc r11, 0
    sbb rax, rax
    and eax, 38
    add r8, rax
    mov QWORD PTR [sum+0], r8
    mov QWORD PTR [sum+8], r9
    mov QWORD PTR [sum+16], r10
    mov QWORD PTR [sum+24], r11
    sub r12, QWORD PTR [opb+0]
    sbb r13, QWORD PTR [opb+8]
    sbb r14, QWORD PTR [opb+16]
    sbb r15, QWORD PTR [opb+24]
    sbb rax, rax
    and eax, 38
    sub r12, rax
    sbb r13, 0
    sbb r14, 0
    sbb r15, 0
    sbb rax, rax
    and eax, 38
    sub r12, rax
    mov QWORD PTR [diff+0], r12
    mov QWORD PTR [diff+8], r13
    mov QWORD PTR [diff+16], r14
    mov QWORD PTR [diff+24], r15
ENDM
; dst = opa + opb, modulo 2p.
FIELD_ADD_D MACRO dst, opa, opb
    mov r8, QWORD PTR [opa+0]
    mov r9, QWORD PTR [opa+8]
    mov r10, QWORD PTR [opa+16]
    mov r11, QWORD PTR [opa+24]
    add r8, QWORD PTR [opb+0]
    adc r9, QWORD PTR [opb+8]
    adc r10, QWORD PTR [opb+16]
    adc r11, QWORD PTR [opb+24]
    sbb rax, rax
    and eax, 38
    add r8, rax
    adc r9, 0
    adc r10, 0
    adc r11, 0
    sbb rax, rax
    and eax, 38
    add r8, rax
    mov QWORD PTR [dst+0], r8
    mov QWORD PTR [dst+8], r9
    mov QWORD PTR [dst+16], r10
    mov QWORD PTR [dst+24], r11
ENDM

    ; p = 2p, with T when the flag asks
ed_body_double PROC
    FIELD_SQUARE_D rsp+8, rdi+0
    FIELD_SQUARE_SUMDIFF rsp+40, rsp+72, rsp+8, rdi+32
    FIELD_SQUARE_DOUBLE rsp+104, rdi+64
    FIELD_ADD_D rsp+136, rsp+72, rsp+104
    FIELD_SUMSQUARE_SUB rsp+168, rsp+40, rdi+0, rdi+32
    FIELD_PRODUCT_D rdi+0, rsp+168, rsp+136
    FIELD_PRODUCT_D rdi+32, rsp+72, rsp+40
    FIELD_PRODUCT_D rdi+64, rsp+136, rsp+72
    cmp DWORD PTR [rsp+200], 0
    je ed_double_done8
    FIELD_PRODUCT_D rdi+96, rsp+168, rsp+40
ed_double_done8:
    ret
ed_body_double ENDP

    ; p = p +- q, the sign from the flag
ed_body_add PROC
    cmp DWORD PTR [rsp+336], 0
    jne ed_add_negative8
    FIELD_SUMDIFF_D rsp+296, rsp+264, rsi+32, rsi+0
    jmp ed_add_signed8
ed_add_negative8:
    FIELD_SUMDIFF_D rsp+264, rsp+296, rsi+32, rsi+0
ed_add_signed8:
    FIELD_SUMDIFF_D rsp+40, rsp+8, rdi+32, rdi+0
    FIELD_PRODUCT_D rsp+8, rsp+8, rsp+264
    FIELD_PRODUCT_D rsp+40, rsp+40, rsp+296
    FIELD_PRODUCT_D rsp+72, rdi+96, rsi+96
    mov rbx, QWORD PTR [rsp+328]
    FIELD_PRODUCT_D rsp+72, rsp+72, rbx+0
    FIELD_PRODUCT_DOUBLE rsp+104, rdi+64, rsi+64
    FIELD_SUMDIFF_D rsp+168, rsp+136, rsp+40, rsp+8
    cmp DWORD PTR [rsp+336], 0
    jne ed_add_exchange8
    FIELD_SUMDIFF_D rsp+232, rsp+200, rsp+104, rsp+72
    jmp ed_add_tail8
ed_add_exchange8:
    FIELD_SUMDIFF_D rsp+200, rsp+232, rsp+104, rsp+72
ed_add_tail8:
    FIELD_PRODUCT_D rdi+0, rsp+136, rsp+200
    FIELD_PRODUCT_D rdi+32, rsp+232, rsp+168
    FIELD_PRODUCT_D rdi+64, rsp+200, rsp+232
    FIELD_PRODUCT_D rdi+96, rsp+136, rsp+168
    ret
ed_body_add ENDP

    ; void sharkssl_ed25519_double_adx(U64 *p, U32 needT)
PUBLIC sharkssl_ed25519_double_adx
sharkssl_ed25519_double_adx PROC FRAME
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
    sub rsp, 336
    .allocstack 336
    .endprolog
    mov rdi, rcx
    mov DWORD PTR [rsp+192], edx
    call ed_body_double
    add rsp, 336
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop rsi
    pop rdi
    ret
sharkssl_ed25519_double_adx ENDP

    ; void sharkssl_ed25519_add_adx(U64 *p, const U64 *q, const U64 *d2, U32 negative)
PUBLIC sharkssl_ed25519_add_adx
sharkssl_ed25519_add_adx PROC FRAME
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
    sub rsp, 336
    .allocstack 336
    .endprolog
    mov rdi, rcx
    mov rsi, rdx
    mov QWORD PTR [rsp+320], r8
    mov DWORD PTR [rsp+328], r9d
    call ed_body_add
    add rsp, 336
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop rsi
    pop rdi
    ret
sharkssl_ed25519_add_adx ENDP

    ; void sharkssl_ed25519_chain_adx(U64 *a, const U32 *plan, U32 steps, U64 *bucket, const U64 *d2)
PUBLIC sharkssl_ed25519_chain_adx
sharkssl_ed25519_chain_adx PROC FRAME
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
    sub rsp, 384
    .allocstack 384
    .endprolog
    mov rdi, rcx
    mov QWORD PTR [rsp+344], rdx
    mov DWORD PTR [rsp+352], r8d
    mov QWORD PTR [rsp+360], r9
    mov rax, QWORD PTR [rsp+488]
    mov QWORD PTR [rsp+320], rax
    mov QWORD PTR [rsp+336], rdi
ed_chain_step:
    mov rbx, QWORD PTR [rsp+344]
    mov eax, DWORD PTR [rbx]
    add QWORD PTR [rsp+344], 4
    mov rdi, QWORD PTR [rsp+336]
    mov DWORD PTR [rsp+368], eax
    movzx ecx, ax
    mov DWORD PTR [rsp+356], ecx
    mov DWORD PTR [rsp+192], 0
    test ecx, ecx
    jz ed_chain_digit
ed_chain_plain:
    call ed_body_double
    dec DWORD PTR [rsp+356]
    jnz ed_chain_plain
ed_chain_digit:
    mov DWORD PTR [rsp+192], 1
    call ed_body_double
    mov rsi, rdi
    mov eax, DWORD PTR [rsp+368]
    shr eax, 16
    test al, 16
    jz ed_chain_first_done
    mov edx, eax
    and edx, 15
    shl edx, 7
    mov rdi, QWORD PTR [rsp+360]
    add rdi, rdx
    test al, 32
    jnz ed_chain_first_copy
    shr eax, 6
    and eax, 1
    mov DWORD PTR [rsp+328], eax
    call ed_body_add
    mov rdi, rsi
    jmp ed_chain_first_done
ed_chain_first_copy:
    movups xmm0, XMMWORD PTR [rsi+0]
    movups XMMWORD PTR [rdi+0], xmm0
    movups xmm0, XMMWORD PTR [rsi+16]
    movups XMMWORD PTR [rdi+16], xmm0
    movups xmm0, XMMWORD PTR [rsi+32]
    movups XMMWORD PTR [rdi+32], xmm0
    movups xmm0, XMMWORD PTR [rsi+48]
    movups XMMWORD PTR [rdi+48], xmm0
    movups xmm0, XMMWORD PTR [rsi+64]
    movups XMMWORD PTR [rdi+64], xmm0
    movups xmm0, XMMWORD PTR [rsi+80]
    movups XMMWORD PTR [rdi+80], xmm0
    movups xmm0, XMMWORD PTR [rsi+96]
    movups XMMWORD PTR [rdi+96], xmm0
    movups xmm0, XMMWORD PTR [rsi+112]
    movups XMMWORD PTR [rdi+112], xmm0
    mov rdi, rsi
ed_chain_first_done:
    mov eax, DWORD PTR [rsp+368]
    shr eax, 24
    test al, 16
    jz ed_chain_second_done
    mov edx, eax
    and edx, 15
    shl edx, 7
    mov rdi, QWORD PTR [rsp+360]
    add rdi, rdx
    test al, 32
    jnz ed_chain_second_copy
    shr eax, 6
    and eax, 1
    mov DWORD PTR [rsp+328], eax
    call ed_body_add
    mov rdi, rsi
    jmp ed_chain_second_done
ed_chain_second_copy:
    movups xmm0, XMMWORD PTR [rsi+0]
    movups XMMWORD PTR [rdi+0], xmm0
    movups xmm0, XMMWORD PTR [rsi+16]
    movups XMMWORD PTR [rdi+16], xmm0
    movups xmm0, XMMWORD PTR [rsi+32]
    movups XMMWORD PTR [rdi+32], xmm0
    movups xmm0, XMMWORD PTR [rsi+48]
    movups XMMWORD PTR [rdi+48], xmm0
    movups xmm0, XMMWORD PTR [rsi+64]
    movups XMMWORD PTR [rdi+64], xmm0
    movups xmm0, XMMWORD PTR [rsi+80]
    movups XMMWORD PTR [rdi+80], xmm0
    movups xmm0, XMMWORD PTR [rsi+96]
    movups XMMWORD PTR [rdi+96], xmm0
    movups xmm0, XMMWORD PTR [rsi+112]
    movups XMMWORD PTR [rdi+112], xmm0
    mov rdi, rsi
ed_chain_second_done:
    dec DWORD PTR [rsp+352]
    jnz ed_chain_step
    add rsp, 384
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop rsi
    pop rdi
    ret
sharkssl_ed25519_chain_adx ENDP

    ; void sharkssl_ed25519_sqrMul_adx(U64 *r, const U64 *a, U32 n, const U64 *b)
PUBLIC sharkssl_ed25519_sqrMul_adx
sharkssl_ed25519_sqrMul_adx PROC FRAME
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
    sub rsp, 64
    .allocstack 64
    .endprolog
    mov QWORD PTR [rsp+32], rcx
    mov rdi, rdx
    mov DWORD PTR [rsp+48], r8d
    mov QWORD PTR [rsp+40], r9
    FIELD_SQUARE_D rsp+0, rdi+0
    dec DWORD PTR [rsp+48]
    jz ed_sqrmul_last
ed_sqrmul_loop:
    FIELD_SQUARE_D rsp+0, rsp+0
    dec DWORD PTR [rsp+48]
    jnz ed_sqrmul_loop
ed_sqrmul_last:
    mov rsi, QWORD PTR [rsp+32]
    mov rdi, QWORD PTR [rsp+40]
    FIELD_PRODUCT_D rsi+0, rsp+0, rdi+0
    add rsp, 64
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop rsi
    pop rdi
    ret
sharkssl_ed25519_sqrMul_adx ENDP

    ; void sharkssl_ed25519_sqrMul2_adx(U64 *r, const U64 *a, U32 n, const U64 *b)
PUBLIC sharkssl_ed25519_sqrMul2_adx
sharkssl_ed25519_sqrMul2_adx PROC FRAME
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
    sub rsp, 96
    .allocstack 96
    .endprolog
    mov QWORD PTR [rsp+64], rcx
    mov rdi, rdx
    mov DWORD PTR [rsp+80], r8d
    mov QWORD PTR [rsp+72], r9
    FIELD_SQUARE_D rsp+0, rdi+0
    FIELD_SQUARE_D rsp+32, rdi+32
    dec DWORD PTR [rsp+80]
    jz ed_sqrmul2_last
ed_sqrmul2_loop:
    FIELD_SQUARE_D rsp+0, rsp+0
    FIELD_SQUARE_D rsp+32, rsp+32
    dec DWORD PTR [rsp+80]
    jnz ed_sqrmul2_loop
ed_sqrmul2_last:
    mov rsi, QWORD PTR [rsp+64]
    mov rdi, QWORD PTR [rsp+72]
    FIELD_PRODUCT_D rsi+0, rsp+0, rdi+0
    FIELD_PRODUCT_D rsi+32, rsp+32, rdi+32
    add rsp, 96
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop rsi
    pop rdi
    ret
sharkssl_ed25519_sqrMul2_adx ENDP
ENDIF

FIELD_RESULT MACRO outptr
    lea rcx, [rsp+96]
    lea rdx, [rsp+96]
    call sharkssl_x25519_inv4_adx
    mov rcx, QWORD PTR [rsp+outptr]
    lea rdx, [rsp+64]
    lea r8, [rsp+96]
    FIELD_MUL
    mov rcx, QWORD PTR [rsp+outptr]
    FIELD_CANONICAL
ENDM

; void raw(out32, scalar32, u32): scalar bytes are little-endian and unclamped.
PUBLIC sharkssl_x25519_adx
sharkssl_x25519_adx PROC FRAME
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
    sub rsp, 296
    .allocstack 296
    .endprolog
    mov QWORD PTR [rsp+256], rcx
    mov QWORD PTR [rsp+264], rdx
    mov rdx, r8
    pxor xmm0, xmm0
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
    movdqu XMMWORD PTR [rsp+192], xmm0
    movdqu XMMWORD PTR [rsp+208], xmm0
    movdqu XMMWORD PTR [rsp+224], xmm0
    movdqu XMMWORD PTR [rsp+240], xmm0
    mov QWORD PTR [rsp+64], 1
    mov QWORD PTR [rsp+160], 1
    mov r9, QWORD PTR [rdx+0]
    mov r10, QWORD PTR [rdx+8]
    mov r11, QWORD PTR [rdx+16]
    mov r8, QWORD PTR [rdx+24]
    btr r8, 63
    lea rcx, [rsp+32]
    mov rax, r8
    shr rax, 63
    btr r8, 63
    imul rax, rax, 19
    add r9, rax
    adc r10, 0
    adc r11, 0
    adc r8, 0
    mov rax, r8
    shr rax, 63
    btr r8, 63
    imul rax, rax, 19
    add r9, rax
    adc r10, 0
    adc r11, 0
    adc r8, 0
    mov QWORD PTR [rcx+0], r9
    mov QWORD PTR [rcx+8], r10
    mov QWORD PTR [rcx+16], r11
    mov QWORD PTR [rcx+24], r8
    add r9, 19
    adc r10, 0
    adc r11, 0
    adc r8, 0
    btr r8, 63
    cmovnc r9, QWORD PTR [rcx+0]
    cmovnc r10, QWORD PTR [rcx+8]
    cmovnc r11, QWORD PTR [rcx+16]
    cmovnc r8, QWORD PTR [rcx+24]
    mov QWORD PTR [rcx+0], r9
    mov QWORD PTR [rcx+8], r10
    mov QWORD PTR [rcx+16], r11
    mov QWORD PTR [rcx+24], r8
    mov rax, QWORD PTR [rsp+32]
    mov QWORD PTR [rsp+128], rax
    mov rax, QWORD PTR [rsp+40]
    mov QWORD PTR [rsp+136], rax
    mov rax, QWORD PTR [rsp+48]
    mov QWORD PTR [rsp+144], rax
    mov rax, QWORD PTR [rsp+56]
    mov QWORD PTR [rsp+152], rax
    mov DWORD PTR [rsp+272], 255
    mov DWORD PTR [rsp+280], 0
ladder_loop:
    ; The public index selects a word. SHRX uses the low six index bits.
    mov ecx, DWORD PTR [rsp+272]
    mov eax, ecx
    shr eax, 6
    mov rdx, QWORD PTR [rsp+264]
    shrx rax, QWORD PTR [rdx+rax*8], rcx
    and eax, 1
    mov edx, eax
    xor eax, DWORD PTR [rsp+280]
    mov DWORD PTR [rsp+280], edx
    mov DWORD PTR [rsp+284], eax
    lea rcx, [rsp+192]
    lea rdx, [rsp+128]
    lea r8, [rsp+160]
    FIELD_SUB
    lea rcx, [rsp+224]
    lea rdx, [rsp+64]
    lea r8, [rsp+96]
    FIELD_SUB
    lea rcx, [rsp+64]
    lea rdx, [rsp+64]
    lea r8, [rsp+96]
    FIELD_ADD
    lea rcx, [rsp+96]
    lea rdx, [rsp+128]
    lea r8, [rsp+160]
    FIELD_ADD
    lea rcx, [rsp+160]
    lea rdx, [rsp+192]
    lea r8, [rsp+64]
    FIELD_MUL
    lea rcx, [rsp+128]
    lea rdx, [rsp+96]
    lea r8, [rsp+224]
    FIELD_MUL
    ; Exchanging the points swaps DA and CB. The sum and the square
    ; of the difference are unchanged. Only doubling needs the selected
    ; X-Z and X+Z. The swap bit is the XOR of consecutive scalar bits.
    FIELD_SELECT_SQ 192, 224, 192
    FIELD_SELECT_SQ 224, 64, 96
    lea rcx, [rsp+96]
    lea rdx, [rsp+160]
    lea r8, [rsp+128]
    FIELD_SUB
    lea rcx, [rsp+128]
    lea rdx, [rsp+160]
    lea r8, [rsp+128]
    FIELD_ADD
    lea rcx, [rsp+64]
    lea rdx, [rsp+224]
    lea r8, [rsp+192]
    FIELD_MUL
    lea rcx, [rsp+224]
    lea rdx, [rsp+224]
    lea r8, [rsp+192]
    FIELD_SUB
    lea rcx, [rsp+96]
    lea rdx, [rsp+96]
    FIELD_SQ
    lea rcx, [rsp+160]
    lea rdx, [rsp+224]
    FIELD_SCALE
    lea rcx, [rsp+128]
    lea rdx, [rsp+128]
    FIELD_SQ
    lea rcx, [rsp+192]
    lea rdx, [rsp+192]
    lea r8, [rsp+160]
    FIELD_ADD
    lea rcx, [rsp+160]
    lea rdx, [rsp+32]
    lea r8, [rsp+96]
    FIELD_MUL
    lea rcx, [rsp+96]
    lea rdx, [rsp+224]
    lea r8, [rsp+192]
    FIELD_MUL
    dec DWORD PTR [rsp+272]
    jns ladder_loop
    ; Only the selected point is needed after the last bit.
    cmp DWORD PTR [rsp+280], 0
    FIELD_SELECT 64, 128
    mov QWORD PTR [rsp+64], r8
    mov QWORD PTR [rsp+72], rbx
    mov QWORD PTR [rsp+80], rsi
    mov QWORD PTR [rsp+88], r15
    FIELD_SELECT 96, 160
    mov QWORD PTR [rsp+96], r8
    mov QWORD PTR [rsp+104], rbx
    mov QWORD PTR [rsp+112], rsi
    mov QWORD PTR [rsp+120], r15
    FIELD_RESULT 256
    ; Erase the fixed scratch frame, including field intermediates.
    xor eax, eax
    mov ecx, 37
    mov rdi, rsp
    rep stosq
    pxor xmm0, xmm0
    pxor xmm1, xmm1
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d
    add rsp, 296
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop rsi
    pop rdi
    ret
sharkssl_x25519_adx ENDP

IFNDEF SHARKSSL_X25519_FIXED_BASE
SHARKSSL_X25519_FIXED_BASE EQU 2
ENDIF
IF SHARKSSL_X25519_FIXED_BASE

FIELD_SUMDIFF MACRO dsum, ddiff, srca, srcb
    mov r8, QWORD PTR [rsp+srca+0]
    mov r12, r8
    mov rax, QWORD PTR [rsp+srcb+0]
    mov r9, QWORD PTR [rsp+srca+8]
    mov r13, r9
    mov rbx, QWORD PTR [rsp+srcb+8]
    mov r10, QWORD PTR [rsp+srca+16]
    mov r14, r10
    mov rcx, QWORD PTR [rsp+srcb+16]
    mov r11, QWORD PTR [rsp+srca+24]
    mov r15, r11
    mov rdx, QWORD PTR [rsp+srcb+24]
    add r8, rax
    adc r9, rbx
    adc r10, rcx
    adc r11, rdx
    sbb ebp, ebp
    and ebp, 38
    add r8, rbp
    adc r9, 0
    adc r10, 0
    adc r11, 0
    sbb ebp, ebp
    and ebp, 38
    add r8, rbp
    mov QWORD PTR [rsp+dsum+0], r8
    mov QWORD PTR [rsp+dsum+8], r9
    mov QWORD PTR [rsp+dsum+16], r10
    mov QWORD PTR [rsp+dsum+24], r11
    sub r12, rax
    sbb r13, rbx
    sbb r14, rcx
    sbb r15, rdx
    sbb ebp, ebp
    and ebp, 38
    sub r12, rbp
    sbb r13, 0
    sbb r14, 0
    sbb r15, 0
    sbb ebp, ebp
    and ebp, 38
    sub r12, rbp
    mov QWORD PTR [rsp+ddiff+0], r12
    mov QWORD PTR [rsp+ddiff+8], r13
    mov QWORD PTR [rsp+ddiff+16], r14
    mov QWORD PTR [rsp+ddiff+24], r15
ENDM

XBASE_READ MACRO disp
    vpcmpeqd ymm5, ymm5, ymm5
    vpcmpeqd ymm4, ymm3, ymm5
    vpaddd ymm3, ymm3, ymm5
    vpand ymm5, ymm4, YMMWORD PTR [rdi+disp]
    vpor ymm0, ymm0, ymm5
    vpand ymm5, ymm4, YMMWORD PTR [rdi+disp+32]
    vpor ymm1, ymm1, ymm5
    vpand ymm5, ymm4, YMMWORD PTR [rdi+disp+64]
    vpor ymm2, ymm2, ymm5
ENDM

    ; Called after the BMI2 and ADX check. AVX2 requires XMM and YMM state.
PUBLIC sharkssl_x25519_base_available
sharkssl_x25519_base_available PROC FRAME
    push rbx
    .pushreg rbx
    .endprolog
    mov eax, 7
    xor ecx, ecx
    cpuid
    test ebx, 32
    jz xb_fallback
    mov eax, 1
    cpuid
    and ecx, 018000000h
    cmp ecx, 018000000h
    jne xb_fallback
    xor ecx, ecx
    xgetbv
    and eax, 6
    cmp eax, 6
    jne xb_fallback
    mov eax, 1
    jmp xb_done
xb_fallback:
    xor eax, eax
xb_done:
    pop rbx
    ret
sharkssl_x25519_base_available ENDP

    ; Bit 8 requests the Edwards coordinates before the conversion to u.
PUBLIC sharkssl_ed25519_base_adx
sharkssl_ed25519_base_adx PROC FRAME
    .endprolog
    or r9d, 256
    jmp sharkssl_x25519_base_adx
sharkssl_ed25519_base_adx ENDP

    ; void sharkssl_x25519_base_adx(out, scalar, table, level)
    ; Stack offsets 32, 64, 96 and 128 hold X, Y, Z and T.
    ; 160..287 hold H, E, G and F, 288..383 the selected point.
PUBLIC sharkssl_x25519_base_adx
sharkssl_x25519_base_adx PROC FRAME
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
    sub rsp, 472
    .allocstack 472
    .endprolog
    mov QWORD PTR [rsp+424], rcx
    mov QWORD PTR [rsp+432], r8
    mov DWORD PTR [rsp+468], r9d
    and r9d, 255
    mov DWORD PTR [rsp+464], r9d
    mov rdi, rdx

    ; Keep all 256 bits of k. Add the order L of the Ed25519 base point
    ; if k is even. For this odd multiple m, bit i of (m >> 1) + 2^(n-1)
    ; selects +2^i or -2^i, whose sum is m. n is 260 or 258.
    mov r9, QWORD PTR [rdi]
    mov r10, QWORD PTR [rdi+8]
    mov r11, QWORD PTR [rdi+16]
    mov r12, QWORD PTR [rdi+24]
    mov rax, r9
    and eax, 1
    dec rax
    shrd r9, r10, 1
    shrd r10, r11, 1
    shrd r11, r12, 1
    shr r12, 1
    mov rbx, 02c09318d2e7ae9f6h
    mov rsi, 00a6f7cef517bce6bh
    mov rdi, 00800000000000000h
    and rbx, rax
    and rsi, rax
    and rdi, rax
    add r9, rbx
    adc r10, rsi
    adc r11, 0
    adc r12, rdi
    mov QWORD PTR [rsp+384], r9
    mov QWORD PTR [rsp+392], r10
    mov QWORD PTR [rsp+400], r11
    mov QWORD PTR [rsp+408], r12
    mov eax, 8
    mov ecx, 12
    cmp DWORD PTR [rsp+464], 1
    je xb_init
    mov eax, 2
    mov ecx, 7
xb_init:
    mov QWORD PTR [rsp+416], rax
    mov DWORD PTR [rsp+448], ecx
    mov DWORD PTR [rsp+452], 1
    vpxor ymm0, ymm0, ymm0
    vmovdqu YMMWORD PTR [rsp+96], ymm0
    mov QWORD PTR [rsp+96], 1
    jmp xb_row

xb_double:
    ; One doubling between rows. Change the signs of E, F, G, H together.
    lea rcx, [rsp+160]
    lea rdx, [rsp+32]
    lea r8, [rsp+64]
    FIELD_ADD
    lea rcx, [rsp+288]
    lea rdx, [rsp+32]
    FIELD_SQ
    lea rcx, [rsp+320]
    lea rdx, [rsp+64]
    FIELD_SQ
    lea rcx, [rsp+352]
    lea rdx, [rsp+96]
    FIELD_SQ
    lea rcx, [rsp+192]
    lea rdx, [rsp+160]
    FIELD_SQ
    FIELD_SUMDIFF 160, 224, 288, 320
    lea rcx, [rsp+256]
    lea rdx, [rsp+352]
    lea r8, [rsp+352]
    FIELD_ADD
    lea rcx, [rsp+192]
    lea rdx, [rsp+160]
    lea r8, [rsp+192]
    FIELD_SUB
    lea rcx, [rsp+256]
    lea rdx, [rsp+256]
    lea r8, [rsp+224]
    FIELD_ADD
    mov DWORD PTR [rsp+460], 0
    jmp xb_extend
xb_row:
    mov rdi, QWORD PTR [rsp+432]
    mov QWORD PTR [rsp+440], rdi
    mov eax, DWORD PTR [rsp+448]
    mov DWORD PTR [rsp+456], eax
    ; Four columns of 13 rows, or six columns of 8, 7, 7, 7, 7, 7 rows.
    ; Only the first column contributes to row 7 of the larger comb.
    mov ecx, 4
    cmp DWORD PTR [rsp+464], 1
    je xb_cols
    mov ecx, 1
    cmp eax, 7
    je xb_cols
    mov ecx, 6
xb_cols:
    mov DWORD PTR [rsp+460], ecx
xb_col:
    mov rdi, QWORD PTR [rsp+440]
    mov ecx, DWORD PTR [rsp+456]
    mov edx, ecx
    shr edx, 3
    and ecx, 7
    shrx rbx, QWORD PTR [rsp+rdx+384], rcx
    cmp DWORD PTR [rsp+464], 1
    jne xb_wide
    mov edx, 13
    mov ecx, 52
    mov r8d, 16
    jmp xb_step
xb_wide:
    mov edx, 7
    mov eax, 8
    cmp rdi, QWORD PTR [rsp+432]
    cmove edx, eax
    lea ecx, [rdx+rdx*4]
    mov r8d, 32
xb_step:
    add DWORD PTR [rsp+456], ecx
    add DWORD PTR [rsp+456], edx
    xor eax, eax
xb_digit:
    bt rbx, rcx
    adc eax, eax
    sub ecx, edx
    jns xb_digit
    ; Complement the low bits for a negative digit. Read every entry
    ; in the column, irrespective of the sign and magnitude.
    cmp eax, r8d
    sbb esi, esi
    xor eax, esi
    lea ecx, [r8-1]
    and eax, ecx
    ; Bit 9 of the level marks a public scalar: read its entry directly.
    test DWORD PTR [rsp+468], 512
    jnz xb_direct
    dec eax
    mov ecx, r8d
    vmovd xmm3, eax
    vpbroadcastd ymm3, xmm3
    vpxor ymm0, ymm0, ymm0
    vpxor ymm1, ymm1, ymm1
    vpxor ymm2, ymm2, ymm2
xb_read:
    XBASE_READ 0
    XBASE_READ 96
    XBASE_READ 192
    XBASE_READ 288
    add rdi, 384
    sub ecx, 4
    jnz xb_read
    jmp xb_selected
xb_direct:
    lea eax, [rax+rax*2]
    shl eax, 5
    vmovdqu ymm0, YMMWORD PTR [rdi+rax]
    vmovdqu ymm1, YMMWORD PTR [rdi+rax+32]
    vmovdqu ymm2, YMMWORD PTR [rdi+rax+64]
    lea eax, [r8+r8*2]
    shl eax, 5
    add rdi, rax
xb_selected:
    mov QWORD PTR [rsp+440], rdi
    ; To negate the point, exchange (y+x)/2 and (y-x)/2 and negate dxy.
    ; For 0 <= t < p, 2p - t is the complement of t less 37.
    vmovd xmm3, esi
    vpbroadcastd ymm3, xmm3
    vpxor ymm4, ymm0, ymm1
    vpand ymm4, ymm4, ymm3
    vpxor ymm0, ymm0, ymm4
    vpxor ymm1, ymm1, ymm4
    vpxor ymm2, ymm2, ymm3
    vmovdqu YMMWORD PTR [rsp+288], ymm0
    vmovdqu YMMWORD PTR [rsp+320], ymm1
    vmovq r9, xmm2
    vpextrq r10, xmm2, 1
    vextracti128 xmm2, ymm2, 1
    vmovq r11, xmm2
    vpextrq r12, xmm2, 1
    and esi, 37
    sub r9, rsi
    sbb r10, 0
    sbb r11, 0
    sbb r12, 0
    mov QWORD PTR [rsp+352], r9
    mov QWORD PTR [rsp+360], r10
    mov QWORD PTR [rsp+368], r11
    mov QWORD PTR [rsp+376], r12
    cmp DWORD PTR [rsp+452], 0
    je xb_mixed
    mov DWORD PTR [rsp+452], 0
    FIELD_SUMDIFF 64, 32, 288, 320
    lea rdi, [rsp+128]
    lea rsi, [rsp+64]
    lea rbx, [rsp+32]
    FIELD_PRODUCT
    jmp xb_next
xb_mixed:
    ; Mixed addition. The table entries are halved so D = Z.
    FIELD_SUMDIFF 160, 192, 64, 32
    lea rdi, [rsp+224]
    lea rsi, [rsp+128]
    lea rbx, [rsp+352]
    FIELD_PRODUCT
    lea rdi, [rsp+160]
    lea rsi, [rsp+160]
    lea rbx, [rsp+288]
    FIELD_PRODUCT
    lea rdi, [rsp+192]
    lea rsi, [rsp+192]
    lea rbx, [rsp+320]
    FIELD_PRODUCT
    FIELD_SUMDIFF 224, 256, 96, 224
    FIELD_SUMDIFF 160, 192, 160, 192
xb_extend:
    ; X = EF, Y = GH, Z = FG, T = EH.
    lea rdi, [rsp+32]
    lea rsi, [rsp+192]
    lea rbx, [rsp+256]
    FIELD_PRODUCT
    lea rdi, [rsp+64]
    lea rsi, [rsp+224]
    lea rbx, [rsp+160]
    FIELD_PRODUCT
    lea rdi, [rsp+96]
    lea rsi, [rsp+256]
    lea rbx, [rsp+224]
    FIELD_PRODUCT
    lea rdi, [rsp+128]
    lea rsi, [rsp+192]
    lea rbx, [rsp+160]
    FIELD_PRODUCT
    cmp DWORD PTR [rsp+460], 0
    je xb_row
xb_next:
    dec DWORD PTR [rsp+460]
    jnz xb_col
    dec DWORD PTR [rsp+448]
    jns xb_double
    test DWORD PTR [rsp+468], 256
    jz xb_montgomery
    mov rax, QWORD PTR [rsp+424]
    vmovdqu ymm0, YMMWORD PTR [rsp+32]
    vmovdqu ymm1, YMMWORD PTR [rsp+64]
    vmovdqu ymm2, YMMWORD PTR [rsp+96]
    vmovdqu ymm3, YMMWORD PTR [rsp+128]
    vmovdqu YMMWORD PTR [rax], ymm0
    vmovdqu YMMWORD PTR [rax+32], ymm1
    vmovdqu YMMWORD PTR [rax+64], ymm2
    vmovdqu YMMWORD PTR [rax+96], ymm3
    vzeroupper
    jmp xb_clear
xb_montgomery:
    vzeroupper
    ; Return u = (Z+Y)/(Z-Y).
    FIELD_SUMDIFF 64, 96, 96, 64
    FIELD_RESULT 424
xb_clear:
    ; Erase the fixed scratch frame, including field intermediates.
    xor eax, eax
    mov ecx, 59
    mov rdi, rsp
    rep stosq
    vpxor xmm0, xmm0, xmm0
    vpxor xmm1, xmm1, xmm1
    vpxor xmm2, xmm2, xmm2
    vpxor xmm3, xmm3, xmm3
    vpxor xmm4, xmm4, xmm4
    vpxor xmm5, xmm5, xmm5
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d
    add rsp, 472
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop rsi
    pop rdi
    ret
sharkssl_x25519_base_adx ENDP
ENDIF

END
