/**
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 SharkSSL Embedded SSL/TLS Stack
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: SharkSslKeccak_X64.S 6902 2026-11-23 18:16:30Z gianluca $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
 *
 *   This software is copyrighted by and is the sole property of Real
 *   Time Logic LLC.  All rights, title, ownership, or other interests in
 *   the software remain the property of Real Time Logic LLC.  This
 *   software may only be used in accordance with the terms and
 *   conditions stipulated in the corresponding license agreement under
 *   which the software has been supplied.  Any unauthorized use,
 *   duplication, transmission, distribution, or disclosure of this
 *   software is expressly forbidden.
 *
 *   This Copyright notice may not be removed or modified without prior
 *   written consent of Real Time Logic LLC.
 *
 *   Real Time Logic LLC. reserves the right to modify this software
 *   without notice.
 *
 *               http://www.realtimelogic.com
 *               http://www.sharkssl.com
 ****************************************************************************
 *
 */

/* System V AMD64. Integer rounds, with baseline SSE2 for erasure. */
.intel_syntax noprefix
.text
.p2align 4
.globl sharkssl_keccak_f1600
.hidden sharkssl_keccak_f1600
.type sharkssl_keccak_f1600, @function
sharkssl_keccak_f1600:
    .cfi_startproc
    push rbx
    .cfi_adjust_cfa_offset 8
    .cfi_offset rbx, -16
    push rbp
    .cfi_adjust_cfa_offset 8
    .cfi_offset rbp, -24
    push r12
    .cfi_adjust_cfa_offset 8
    .cfi_offset r12, -32
    push r13
    .cfi_adjust_cfa_offset 8
    .cfi_offset r13, -40
    push r14
    .cfi_adjust_cfa_offset 8
    .cfi_offset r14, -48
    push r15
    .cfi_adjust_cfa_offset 8
    .cfi_offset r15, -56
    sub rsp, 216
    .cfi_adjust_cfa_offset 216
    mov rdx, rsi
    mov rsi, rsp

.macro KCOMPLEMENT
    not QWORD PTR [rdi+8]
    not QWORD PTR [rdi+16]
    not QWORD PTR [rdi+64]
    not QWORD PTR [rdi+96]
    not QWORD PTR [rdi+136]
    not QWORD PTR [rdi+160]
.endm

.macro KPAR v,disp
    mov \v, QWORD PTR [rdi+\disp]
    xor \v, QWORD PTR [rdi+\disp+40]
    xor \v, QWORD PTR [rdi+\disp+80]
    xor \v, QWORD PTR [rdi+\disp+120]
    xor \v, QWORD PTR [rdi+\disp+160]
.endm

.macro KDELTA v,nxt,prev
    mov \v, \nxt
    rol \v, 1
    xor \v, \prev
.endm

.macro KLANE v,disp,delta,bits
    mov \v, QWORD PTR [rdi+\disp]
    xor \v, \delta
    .if \bits
    rol \v, \bits
    .endif
.endm

.macro KCHI disp,baseLane,lhs,op,rhs
    mov r14, \lhs
    \op r14, \rhs
    xor r14, \baseLane
    .if \disp == 0
    xor r14, QWORD PTR [rdx]
    .endif
    mov QWORD PTR [rsi+\disp], r14
.endm

#include "../SharkSslKeccak_X64.inc"
    add rsp, 216
    .cfi_adjust_cfa_offset -216
    pop r15
    .cfi_restore r15
    .cfi_adjust_cfa_offset -8
    pop r14
    .cfi_restore r14
    .cfi_adjust_cfa_offset -8
    pop r13
    .cfi_restore r13
    .cfi_adjust_cfa_offset -8
    pop r12
    .cfi_restore r12
    .cfi_adjust_cfa_offset -8
    pop rbp
    .cfi_restore rbp
    .cfi_adjust_cfa_offset -8
    pop rbx
    .cfi_restore rbx
    .cfi_adjust_cfa_offset -8
    ret
    .cfi_endproc
.size sharkssl_keccak_f1600, .-sharkssl_keccak_f1600
.section .note.GNU-stack,"",@progbits
