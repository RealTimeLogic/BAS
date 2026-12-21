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
 *   $Id: SharkSslMLDSA_X64.S 7247 2026-12-21 20:34:02Z gianluca $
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

.intel_syntax noprefix
.text
.p2align 4
.globl sharkssl_mldsa_ntt_avx2
.type sharkssl_mldsa_ntt_avx2, @function
sharkssl_mldsa_ntt_avx2:
    .cfi_startproc
    mov r9, rcx
    mov r8, rdx
    mov edx, esi
    mov rcx, rdi
#include "../X64/SharkSslMLDSA_X64.inc"
    ret
    .cfi_endproc
.size sharkssl_mldsa_ntt_avx2, .-sharkssl_mldsa_ntt_avx2

.section .text.sharkssl_mldsa_permute4_avx2,"ax",@progbits
.p2align 4
.globl sharkssl_mldsa_permute4_avx2
.type sharkssl_mldsa_permute4_avx2, @function
sharkssl_mldsa_permute4_avx2:
    .cfi_startproc
    mov r8, rdx
    mov rcx, rdi
    mov rdx, rsi
#include "../X64/SharkSslMLDSAKeccak4_X64.inc"
    ret
    .cfi_endproc
.size sharkssl_mldsa_permute4_avx2, .-sharkssl_mldsa_permute4_avx2
.section .note.GNU-stack,"",@progbits
