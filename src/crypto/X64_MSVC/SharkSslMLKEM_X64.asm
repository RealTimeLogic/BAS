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
;   $Id: SharkSslMLKEM_X64.asm 7174 2026-12-13 07:44:17Z gianluca $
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

OPTION CASEMAP:NONE
.code

MLK_ENTRY MACRO name, op
ALIGN 16
PUBLIC name
name PROC
   mov r10d, op
   jmp mlkStart
name ENDP
ENDM

MLK_ENTRY sharkssl_mlkem_ntt_avx2, 0
MLK_ENTRY sharkssl_mlkem_invntt_avx2, 1
MLK_ENTRY sharkssl_mlkem_mul_avx2, 2
MLK_ENTRY sharkssl_mlkem_mac_avx2, 3
MLK_ENTRY sharkssl_mlkem_cbd2_avx2, 4

ALIGN 16
mlkStart PROC FRAME
   sub rsp, 56
   .allocstack 56
   vmovdqa XMMWORD PTR [rsp], xmm6
   .savexmm128 xmm6, 0
   vmovdqa XMMWORD PTR [rsp+16], xmm7
   .savexmm128 xmm7, 16
   vmovdqa XMMWORD PTR [rsp+32], xmm8
   .savexmm128 xmm8, 32
   .endprolog
INCLUDE SharkSslMLKEM_X64.inc
   vpxor xmm0, xmm0, xmm0
   vpxor xmm1, xmm1, xmm1
   vpxor xmm2, xmm2, xmm2
   vpxor xmm3, xmm3, xmm3
   vpxor xmm4, xmm4, xmm4
   vpxor xmm5, xmm5, xmm5
   vmovdqa xmm6, XMMWORD PTR [rsp]
   vmovdqa xmm7, XMMWORD PTR [rsp+16]
   vmovdqa xmm8, XMMWORD PTR [rsp+32]
   vzeroupper
   add rsp, 56
   ret
mlkStart ENDP
END
