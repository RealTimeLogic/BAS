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
;   $Id: SharkSslMLDSA_X64.asm 6956 2026-11-27 07:30:35Z gianluca $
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
PUBLIC sharkssl_mldsa_stage_avx2
sharkssl_mldsa_stage_avx2 PROC FRAME
    sub rsp, 40
    .allocstack 40
    vmovdqa XMMWORD PTR [rsp], xmm6
    .savexmm128 xmm6, 0
    vmovdqa XMMWORD PTR [rsp+16], xmm7
    .savexmm128 xmm7, 16
    .endprolog
INCLUDE SharkSslMLDSA_X64.inc
    vmovdqa xmm6, XMMWORD PTR [rsp]
    vmovdqa xmm7, XMMWORD PTR [rsp+16]
    add rsp, 40
    ret
sharkssl_mldsa_stage_avx2 ENDP
END
