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
 *   $Id: SharkSslMLKEM_X64.S 7280 2026-12-30 21:45:56Z wini $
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

/* System V AMD64. Use the same registers as the Win64 entry points. */
.intel_syntax noprefix
.text

.macro MLK_ENTRY name, op
.p2align 4
.globl \name
.hidden \name
.type \name, @function
\name:
   .cfi_startproc
   mov r10d, \op
   jmp .LmlkStart
   .cfi_endproc
.size \name, .-\name
.endm

MLK_ENTRY sharkssl_mlkem_ntt_avx2, 0
MLK_ENTRY sharkssl_mlkem_invntt_avx2, 1
MLK_ENTRY sharkssl_mlkem_mul_avx2, 2
MLK_ENTRY sharkssl_mlkem_mac_avx2, 3
MLK_ENTRY sharkssl_mlkem_cbd2_avx2, 4

.p2align 4
.type .LmlkStart, @function
.LmlkStart:
   .cfi_startproc
   mov r9, rcx
   mov r8, rdx
   mov rdx, rsi
   mov rcx, rdi
#include "../X64/SharkSslMLKEM_X64.inc"
   vzeroall
   ret
   .cfi_endproc
.size .LmlkStart, .-.LmlkStart
.section .note.GNU-stack,"",@progbits
