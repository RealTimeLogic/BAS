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
;   $Id: SharkSslMLDSA_X64.asm 7247 2026-12-21 20:34:02Z gianluca $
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


.code
ALIGN 16
PUBLIC sharkssl_mldsa_ntt_avx2
sharkssl_mldsa_ntt_avx2 PROC FRAME
    sub rsp, 168
    .allocstack 168
    vmovdqa XMMWORD PTR [rsp], xmm6
    .savexmm128 xmm6, 0
    vmovdqa XMMWORD PTR [rsp+16], xmm7
    .savexmm128 xmm7, 16
    vmovdqa XMMWORD PTR [rsp+32], xmm8
    .savexmm128 xmm8, 32
    vmovdqa XMMWORD PTR [rsp+48], xmm9
    .savexmm128 xmm9, 48
    vmovdqa XMMWORD PTR [rsp+64], xmm10
    .savexmm128 xmm10, 64
    vmovdqa XMMWORD PTR [rsp+80], xmm11
    .savexmm128 xmm11, 80
    vmovdqa XMMWORD PTR [rsp+96], xmm12
    .savexmm128 xmm12, 96
    vmovdqa XMMWORD PTR [rsp+112], xmm13
    .savexmm128 xmm13, 112
    vmovdqa XMMWORD PTR [rsp+128], xmm14
    .savexmm128 xmm14, 128
    vmovdqa XMMWORD PTR [rsp+144], xmm15
    .savexmm128 xmm15, 144
    .endprolog
INCLUDE SharkSslMLDSA_X64.inc
    vmovdqa xmm6, XMMWORD PTR [rsp]
    vmovdqa xmm7, XMMWORD PTR [rsp+16]
    vmovdqa xmm8, XMMWORD PTR [rsp+32]
    vmovdqa xmm9, XMMWORD PTR [rsp+48]
    vmovdqa xmm10, XMMWORD PTR [rsp+64]
    vmovdqa xmm11, XMMWORD PTR [rsp+80]
    vmovdqa xmm12, XMMWORD PTR [rsp+96]
    vmovdqa xmm13, XMMWORD PTR [rsp+112]
    vmovdqa xmm14, XMMWORD PTR [rsp+128]
    vmovdqa xmm15, XMMWORD PTR [rsp+144]
    add rsp, 168
    ret
sharkssl_mldsa_ntt_avx2 ENDP

ALIGN 16
PUBLIC sharkssl_mldsa_permute4_avx2
sharkssl_mldsa_permute4_avx2 PROC FRAME
    sub rsp, 168
    .allocstack 168
    vmovdqa XMMWORD PTR [rsp], xmm6
    .savexmm128 xmm6, 0
    vmovdqa XMMWORD PTR [rsp+16], xmm7
    .savexmm128 xmm7, 16
    vmovdqa XMMWORD PTR [rsp+32], xmm8
    .savexmm128 xmm8, 32
    vmovdqa XMMWORD PTR [rsp+48], xmm9
    .savexmm128 xmm9, 48
    vmovdqa XMMWORD PTR [rsp+64], xmm10
    .savexmm128 xmm10, 64
    vmovdqa XMMWORD PTR [rsp+80], xmm11
    .savexmm128 xmm11, 80
    vmovdqa XMMWORD PTR [rsp+96], xmm12
    .savexmm128 xmm12, 96
    vmovdqa XMMWORD PTR [rsp+112], xmm13
    .savexmm128 xmm13, 112
    vmovdqa XMMWORD PTR [rsp+128], xmm14
    .savexmm128 xmm14, 128
    vmovdqa XMMWORD PTR [rsp+144], xmm15
    .savexmm128 xmm15, 144
    .endprolog
INCLUDE SharkSslMLDSAKeccak4_X64.inc
    vmovdqa xmm6, XMMWORD PTR [rsp]
    vmovdqa xmm7, XMMWORD PTR [rsp+16]
    vmovdqa xmm8, XMMWORD PTR [rsp+32]
    vmovdqa xmm9, XMMWORD PTR [rsp+48]
    vmovdqa xmm10, XMMWORD PTR [rsp+64]
    vmovdqa xmm11, XMMWORD PTR [rsp+80]
    vmovdqa xmm12, XMMWORD PTR [rsp+96]
    vmovdqa xmm13, XMMWORD PTR [rsp+112]
    vmovdqa xmm14, XMMWORD PTR [rsp+128]
    vmovdqa xmm15, XMMWORD PTR [rsp+144]
    add rsp, 168
    ret
sharkssl_mldsa_permute4_avx2 ENDP
END
