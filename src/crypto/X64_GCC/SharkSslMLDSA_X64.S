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
 *   $Id: SharkSslMLDSA_X64.S 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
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
