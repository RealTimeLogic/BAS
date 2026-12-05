;****************************************************************************
;*     ____             _________                __                _
;*    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
;*   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
;*  / _, _/  __/ /_/ / / / / / / / / / / / /  __/ /___/ /_/ /_/ / / /__/
;* /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
;*                                                       /____/
;*
;*                 SharkSSL Embedded SSL/TLS Stack
;****************************************************************************
;*   PROGRAM MODULE
;*
;*   $Id: SharkSslX25519_X86.asm 6818 2026-11-08 21:18:02Z gianluca $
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


 ; Independent 32-bit X25519 backend. Eight little-endian 32-bit limbs.
; Field helpers accept all 256-bit inputs and return residues modulo 2p,
; p=2^255-19. Full Comba products use a 96-bit accumulator (at most eight
; 64-bit products per column). Reduce using 2^256 = 38, then fold carries.
; Only the public output is canonicalized modulo p. No scalar clamping here.
; All scalar bits are processed; branches and addresses depend on public loop
; counters only. Integer MUL/ADC/SBB work without AVX, BMI2 or ADX.
; Win32 cdecl. Exact output/input aliasing and unaligned buffers are supported.
; Build with ml /c /coff /safeseh. Test helpers are exported only when requested.
.686P
.model flat, C
OPTION CASEMAP:NONE
.code

IFDEF SHARKSSL_X25519_TEST
sharkssl_x25519_mul8_x86 PROC C PUBLIC
ELSE
sharkssl_x25519_mul8_x86 PROC C PRIVATE
ENDIF
    push ebp
    push ebx
    push esi
    push edi
    sub esp, 64
    mov esi, DWORD PTR [esp+88]
    mov ebp, DWORD PTR [esp+92]
    xor ebx, ebx
    xor ecx, ecx
    xor edi, edi
    ; Product column 0.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+0]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+0], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 1.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+4]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+0]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+4], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 2.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+4]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+0]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+8], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 3.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+4]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+0]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+12], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 4.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+4]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+0]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+16], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 5.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+4]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+0]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+20], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 6.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+4]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+24]
    mul DWORD PTR [ebp+0]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+24], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 7.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+24]
    mul DWORD PTR [ebp+4]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+28]
    mul DWORD PTR [ebp+0]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+28], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 8.
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+24]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+28]
    mul DWORD PTR [ebp+4]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+32], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 9.
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+24]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+28]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+36], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 10.
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+24]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+28]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+40], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 11.
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+24]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+28]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+44], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 12.
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+24]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+28]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+48], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 13.
    mov eax, DWORD PTR [esi+24]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+28]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+52], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 14.
    mov eax, DWORD PTR [esi+28]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+56], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 15.
    mov DWORD PTR [esp+60], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    mov edi, DWORD PTR [esp+84]
    mov esi, 38
    xor ebx, ebx
    mov eax, DWORD PTR [esp+32]
    mul esi
    add eax, DWORD PTR [esp+0]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+0], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+36]
    mul esi
    add eax, DWORD PTR [esp+4]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+4], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+40]
    mul esi
    add eax, DWORD PTR [esp+8]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+8], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+44]
    mul esi
    add eax, DWORD PTR [esp+12]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+12], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+48]
    mul esi
    add eax, DWORD PTR [esp+16]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+16], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+52]
    mul esi
    add eax, DWORD PTR [esp+20]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+20], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+56]
    mul esi
    add eax, DWORD PTR [esp+24]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+24], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+60]
    mul esi
    add eax, DWORD PTR [esp+28]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+28], eax
    mov ebx, edx
    imul eax, ebx, 38
    add DWORD PTR [edi], eax
    adc DWORD PTR [edi+4], 0
    adc DWORD PTR [edi+8], 0
    adc DWORD PTR [edi+12], 0
    adc DWORD PTR [edi+16], 0
    adc DWORD PTR [edi+20], 0
    adc DWORD PTR [edi+24], 0
    adc DWORD PTR [edi+28], 0
    sbb eax, eax
    and eax, 38
    add DWORD PTR [edi], eax
    adc DWORD PTR [edi+4], 0
    adc DWORD PTR [edi+8], 0
    adc DWORD PTR [edi+12], 0
    adc DWORD PTR [edi+16], 0
    adc DWORD PTR [edi+20], 0
    adc DWORD PTR [edi+24], 0
    adc DWORD PTR [edi+28], 0
    add esp, 64
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
sharkssl_x25519_mul8_x86 ENDP

IFDEF SHARKSSL_X25519_TEST
sharkssl_x25519_sq8_x86 PROC C PUBLIC
ELSE
sharkssl_x25519_sq8_x86 PROC C PRIVATE
ENDIF
    push ebp
    push ebx
    push esi
    push edi
    sub esp, 64
    mov esi, DWORD PTR [esp+88]
    mov ebp, esi
    xor ebx, ebx
    xor ecx, ecx
    xor edi, edi
    ; Product column 0.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+0]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+0], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 1.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+4]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+4], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 2.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+4]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+8], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 3.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+12], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 4.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+8]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+16], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 5.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+20], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 6.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+12]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+24], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 7.
    mov eax, DWORD PTR [esi+0]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+28], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 8.
    mov eax, DWORD PTR [esi+4]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+16]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+32], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 9.
    mov eax, DWORD PTR [esi+8]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+36], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 10.
    mov eax, DWORD PTR [esi+12]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+20]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+40], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 11.
    mov eax, DWORD PTR [esi+16]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+44], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 12.
    mov eax, DWORD PTR [esi+20]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov eax, DWORD PTR [esi+24]
    mul DWORD PTR [ebp+24]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+48], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 13.
    mov eax, DWORD PTR [esi+24]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+52], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 14.
    mov eax, DWORD PTR [esi+28]
    mul DWORD PTR [ebp+28]
    add ebx, eax
    adc ecx, edx
    adc edi, 0
    mov DWORD PTR [esp+56], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    ; Product column 15.
    mov DWORD PTR [esp+60], ebx
    mov ebx, ecx
    mov ecx, edi
    xor edi, edi
    mov edi, DWORD PTR [esp+84]
    mov esi, 38
    xor ebx, ebx
    mov eax, DWORD PTR [esp+32]
    mul esi
    add eax, DWORD PTR [esp+0]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+0], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+36]
    mul esi
    add eax, DWORD PTR [esp+4]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+4], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+40]
    mul esi
    add eax, DWORD PTR [esp+8]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+8], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+44]
    mul esi
    add eax, DWORD PTR [esp+12]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+12], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+48]
    mul esi
    add eax, DWORD PTR [esp+16]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+16], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+52]
    mul esi
    add eax, DWORD PTR [esp+20]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+20], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+56]
    mul esi
    add eax, DWORD PTR [esp+24]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+24], eax
    mov ebx, edx
    mov eax, DWORD PTR [esp+60]
    mul esi
    add eax, DWORD PTR [esp+28]
    adc edx, 0
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+28], eax
    mov ebx, edx
    imul eax, ebx, 38
    add DWORD PTR [edi], eax
    adc DWORD PTR [edi+4], 0
    adc DWORD PTR [edi+8], 0
    adc DWORD PTR [edi+12], 0
    adc DWORD PTR [edi+16], 0
    adc DWORD PTR [edi+20], 0
    adc DWORD PTR [edi+24], 0
    adc DWORD PTR [edi+28], 0
    sbb eax, eax
    and eax, 38
    add DWORD PTR [edi], eax
    adc DWORD PTR [edi+4], 0
    adc DWORD PTR [edi+8], 0
    adc DWORD PTR [edi+12], 0
    adc DWORD PTR [edi+16], 0
    adc DWORD PTR [edi+20], 0
    adc DWORD PTR [edi+24], 0
    adc DWORD PTR [edi+28], 0
    add esp, 64
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
sharkssl_x25519_sq8_x86 ENDP

IFDEF SHARKSSL_X25519_TEST
sharkssl_x25519_add8_x86 PROC C PUBLIC
ELSE
sharkssl_x25519_add8_x86 PROC C PRIVATE
ENDIF
    push esi
    push edi
    mov edi, DWORD PTR [esp+12]
    mov esi, DWORD PTR [esp+16]
    mov edx, DWORD PTR [esp+20]
    mov eax, DWORD PTR [esi+0]
    add eax, DWORD PTR [edx+0]
    mov DWORD PTR [edi+0], eax
    mov eax, DWORD PTR [esi+4]
    adc eax, DWORD PTR [edx+4]
    mov DWORD PTR [edi+4], eax
    mov eax, DWORD PTR [esi+8]
    adc eax, DWORD PTR [edx+8]
    mov DWORD PTR [edi+8], eax
    mov eax, DWORD PTR [esi+12]
    adc eax, DWORD PTR [edx+12]
    mov DWORD PTR [edi+12], eax
    mov eax, DWORD PTR [esi+16]
    adc eax, DWORD PTR [edx+16]
    mov DWORD PTR [edi+16], eax
    mov eax, DWORD PTR [esi+20]
    adc eax, DWORD PTR [edx+20]
    mov DWORD PTR [edi+20], eax
    mov eax, DWORD PTR [esi+24]
    adc eax, DWORD PTR [edx+24]
    mov DWORD PTR [edi+24], eax
    mov eax, DWORD PTR [esi+28]
    adc eax, DWORD PTR [edx+28]
    mov DWORD PTR [edi+28], eax
    sbb eax, eax
    and eax, 38
    add DWORD PTR [edi], eax
    adc DWORD PTR [edi+4], 0
    adc DWORD PTR [edi+8], 0
    adc DWORD PTR [edi+12], 0
    adc DWORD PTR [edi+16], 0
    adc DWORD PTR [edi+20], 0
    adc DWORD PTR [edi+24], 0
    adc DWORD PTR [edi+28], 0
    sbb eax, eax
    and eax, 38
    add DWORD PTR [edi], eax
    adc DWORD PTR [edi+4], 0
    adc DWORD PTR [edi+8], 0
    adc DWORD PTR [edi+12], 0
    adc DWORD PTR [edi+16], 0
    adc DWORD PTR [edi+20], 0
    adc DWORD PTR [edi+24], 0
    adc DWORD PTR [edi+28], 0
    xor eax, eax
    xor edx, edx
    pop edi
    pop esi
    ret
sharkssl_x25519_add8_x86 ENDP

IFDEF SHARKSSL_X25519_TEST
sharkssl_x25519_sub8_x86 PROC C PUBLIC
ELSE
sharkssl_x25519_sub8_x86 PROC C PRIVATE
ENDIF
    push esi
    push edi
    mov edi, DWORD PTR [esp+12]
    mov esi, DWORD PTR [esp+16]
    mov edx, DWORD PTR [esp+20]
    mov eax, DWORD PTR [esi+0]
    sub eax, DWORD PTR [edx+0]
    mov DWORD PTR [edi+0], eax
    mov eax, DWORD PTR [esi+4]
    sbb eax, DWORD PTR [edx+4]
    mov DWORD PTR [edi+4], eax
    mov eax, DWORD PTR [esi+8]
    sbb eax, DWORD PTR [edx+8]
    mov DWORD PTR [edi+8], eax
    mov eax, DWORD PTR [esi+12]
    sbb eax, DWORD PTR [edx+12]
    mov DWORD PTR [edi+12], eax
    mov eax, DWORD PTR [esi+16]
    sbb eax, DWORD PTR [edx+16]
    mov DWORD PTR [edi+16], eax
    mov eax, DWORD PTR [esi+20]
    sbb eax, DWORD PTR [edx+20]
    mov DWORD PTR [edi+20], eax
    mov eax, DWORD PTR [esi+24]
    sbb eax, DWORD PTR [edx+24]
    mov DWORD PTR [edi+24], eax
    mov eax, DWORD PTR [esi+28]
    sbb eax, DWORD PTR [edx+28]
    mov DWORD PTR [edi+28], eax
    sbb eax, eax
    and eax, 38
    sub DWORD PTR [edi], eax
    sbb DWORD PTR [edi+4], 0
    sbb DWORD PTR [edi+8], 0
    sbb DWORD PTR [edi+12], 0
    sbb DWORD PTR [edi+16], 0
    sbb DWORD PTR [edi+20], 0
    sbb DWORD PTR [edi+24], 0
    sbb DWORD PTR [edi+28], 0
    sbb eax, eax
    and eax, 38
    sub DWORD PTR [edi], eax
    sbb DWORD PTR [edi+4], 0
    sbb DWORD PTR [edi+8], 0
    sbb DWORD PTR [edi+12], 0
    sbb DWORD PTR [edi+16], 0
    sbb DWORD PTR [edi+20], 0
    sbb DWORD PTR [edi+24], 0
    sbb DWORD PTR [edi+28], 0
    xor eax, eax
    xor edx, edx
    pop edi
    pop esi
    ret
sharkssl_x25519_sub8_x86 ENDP

IFDEF SHARKSSL_X25519_TEST
sharkssl_x25519_scale8_x86 PROC C PUBLIC
ELSE
sharkssl_x25519_scale8_x86 PROC C PRIVATE
ENDIF
    push ebx
    push esi
    push edi
    mov edi, DWORD PTR [esp+16]
    mov esi, DWORD PTR [esp+20]
    mov ecx, 121666
    xor ebx, ebx
    mov eax, DWORD PTR [esi+0]
    mul ecx
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+0], eax
    mov ebx, edx
    mov eax, DWORD PTR [esi+4]
    mul ecx
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+4], eax
    mov ebx, edx
    mov eax, DWORD PTR [esi+8]
    mul ecx
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+8], eax
    mov ebx, edx
    mov eax, DWORD PTR [esi+12]
    mul ecx
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+12], eax
    mov ebx, edx
    mov eax, DWORD PTR [esi+16]
    mul ecx
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+16], eax
    mov ebx, edx
    mov eax, DWORD PTR [esi+20]
    mul ecx
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+20], eax
    mov ebx, edx
    mov eax, DWORD PTR [esi+24]
    mul ecx
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+24], eax
    mov ebx, edx
    mov eax, DWORD PTR [esi+28]
    mul ecx
    add eax, ebx
    adc edx, 0
    mov DWORD PTR [edi+28], eax
    mov ebx, edx
    imul eax, ebx, 38
    add DWORD PTR [edi], eax
    adc DWORD PTR [edi+4], 0
    adc DWORD PTR [edi+8], 0
    adc DWORD PTR [edi+12], 0
    adc DWORD PTR [edi+16], 0
    adc DWORD PTR [edi+20], 0
    adc DWORD PTR [edi+24], 0
    adc DWORD PTR [edi+28], 0
    sbb eax, eax
    and eax, 38
    add DWORD PTR [edi], eax
    adc DWORD PTR [edi+4], 0
    adc DWORD PTR [edi+8], 0
    adc DWORD PTR [edi+12], 0
    adc DWORD PTR [edi+16], 0
    adc DWORD PTR [edi+20], 0
    adc DWORD PTR [edi+24], 0
    adc DWORD PTR [edi+28], 0
    sbb eax, eax
    and eax, 38
    add DWORD PTR [edi], eax
    adc DWORD PTR [edi+4], 0
    adc DWORD PTR [edi+8], 0
    adc DWORD PTR [edi+12], 0
    adc DWORD PTR [edi+16], 0
    adc DWORD PTR [edi+20], 0
    adc DWORD PTR [edi+24], 0
    adc DWORD PTR [edi+28], 0
    xor eax, eax
    xor ecx, ecx
    xor edx, edx
    pop edi
    pop esi
    pop ebx
    ret
sharkssl_x25519_scale8_x86 ENDP

IFDEF SHARKSSL_X25519_TEST
sharkssl_x25519_inv8_x86 PROC C PUBLIC
ELSE
sharkssl_x25519_inv8_x86 PROC C PRIVATE
ENDIF
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, 144
    mov esi, esp
    lea eax, [esi+0]
    mov edx, DWORD PTR [ebp+12]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    lea eax, [esi+32]
    lea edx, [esi+0]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    lea eax, [esi+32]
    lea edx, [esi+32]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    lea eax, [esi+32]
    mov edx, DWORD PTR [ebp+12]
    lea ecx, [esi+32]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    lea eax, [esi+0]
    lea edx, [esi+0]
    lea ecx, [esi+32]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    lea eax, [esi+64]
    lea edx, [esi+0]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    lea eax, [esi+32]
    lea edx, [esi+32]
    lea ecx, [esi+64]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    mov eax, DWORD PTR [esi+32]
    mov DWORD PTR [esi+64], eax
    mov eax, DWORD PTR [esi+36]
    mov DWORD PTR [esi+68], eax
    mov eax, DWORD PTR [esi+40]
    mov DWORD PTR [esi+72], eax
    mov eax, DWORD PTR [esi+44]
    mov DWORD PTR [esi+76], eax
    mov eax, DWORD PTR [esi+48]
    mov DWORD PTR [esi+80], eax
    mov eax, DWORD PTR [esi+52]
    mov DWORD PTR [esi+84], eax
    mov eax, DWORD PTR [esi+56]
    mov DWORD PTR [esi+88], eax
    mov eax, DWORD PTR [esi+60]
    mov DWORD PTR [esi+92], eax
    mov DWORD PTR [esi+128], 5
inv5:
    lea eax, [esi+64]
    lea edx, [esi+64]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    dec DWORD PTR [esi+128]
    jnz inv5
    lea eax, [esi+32]
    lea edx, [esi+64]
    lea ecx, [esi+32]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    mov eax, DWORD PTR [esi+32]
    mov DWORD PTR [esi+64], eax
    mov eax, DWORD PTR [esi+36]
    mov DWORD PTR [esi+68], eax
    mov eax, DWORD PTR [esi+40]
    mov DWORD PTR [esi+72], eax
    mov eax, DWORD PTR [esi+44]
    mov DWORD PTR [esi+76], eax
    mov eax, DWORD PTR [esi+48]
    mov DWORD PTR [esi+80], eax
    mov eax, DWORD PTR [esi+52]
    mov DWORD PTR [esi+84], eax
    mov eax, DWORD PTR [esi+56]
    mov DWORD PTR [esi+88], eax
    mov eax, DWORD PTR [esi+60]
    mov DWORD PTR [esi+92], eax
    mov DWORD PTR [esi+128], 10
inv10:
    lea eax, [esi+64]
    lea edx, [esi+64]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    dec DWORD PTR [esi+128]
    jnz inv10
    lea eax, [esi+64]
    lea edx, [esi+64]
    lea ecx, [esi+32]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    mov eax, DWORD PTR [esi+64]
    mov DWORD PTR [esi+96], eax
    mov eax, DWORD PTR [esi+68]
    mov DWORD PTR [esi+100], eax
    mov eax, DWORD PTR [esi+72]
    mov DWORD PTR [esi+104], eax
    mov eax, DWORD PTR [esi+76]
    mov DWORD PTR [esi+108], eax
    mov eax, DWORD PTR [esi+80]
    mov DWORD PTR [esi+112], eax
    mov eax, DWORD PTR [esi+84]
    mov DWORD PTR [esi+116], eax
    mov eax, DWORD PTR [esi+88]
    mov DWORD PTR [esi+120], eax
    mov eax, DWORD PTR [esi+92]
    mov DWORD PTR [esi+124], eax
    mov DWORD PTR [esi+128], 20
inv20:
    lea eax, [esi+96]
    lea edx, [esi+96]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    dec DWORD PTR [esi+128]
    jnz inv20
    lea eax, [esi+64]
    lea edx, [esi+96]
    lea ecx, [esi+64]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    mov DWORD PTR [esi+128], 10
inv40:
    lea eax, [esi+64]
    lea edx, [esi+64]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    dec DWORD PTR [esi+128]
    jnz inv40
    lea eax, [esi+32]
    lea edx, [esi+64]
    lea ecx, [esi+32]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    mov eax, DWORD PTR [esi+32]
    mov DWORD PTR [esi+64], eax
    mov eax, DWORD PTR [esi+36]
    mov DWORD PTR [esi+68], eax
    mov eax, DWORD PTR [esi+40]
    mov DWORD PTR [esi+72], eax
    mov eax, DWORD PTR [esi+44]
    mov DWORD PTR [esi+76], eax
    mov eax, DWORD PTR [esi+48]
    mov DWORD PTR [esi+80], eax
    mov eax, DWORD PTR [esi+52]
    mov DWORD PTR [esi+84], eax
    mov eax, DWORD PTR [esi+56]
    mov DWORD PTR [esi+88], eax
    mov eax, DWORD PTR [esi+60]
    mov DWORD PTR [esi+92], eax
    mov DWORD PTR [esi+128], 50
inv50:
    lea eax, [esi+64]
    lea edx, [esi+64]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    dec DWORD PTR [esi+128]
    jnz inv50
    lea eax, [esi+64]
    lea edx, [esi+64]
    lea ecx, [esi+32]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    mov eax, DWORD PTR [esi+64]
    mov DWORD PTR [esi+96], eax
    mov eax, DWORD PTR [esi+68]
    mov DWORD PTR [esi+100], eax
    mov eax, DWORD PTR [esi+72]
    mov DWORD PTR [esi+104], eax
    mov eax, DWORD PTR [esi+76]
    mov DWORD PTR [esi+108], eax
    mov eax, DWORD PTR [esi+80]
    mov DWORD PTR [esi+112], eax
    mov eax, DWORD PTR [esi+84]
    mov DWORD PTR [esi+116], eax
    mov eax, DWORD PTR [esi+88]
    mov DWORD PTR [esi+120], eax
    mov eax, DWORD PTR [esi+92]
    mov DWORD PTR [esi+124], eax
    mov DWORD PTR [esi+128], 100
inv100:
    lea eax, [esi+96]
    lea edx, [esi+96]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    dec DWORD PTR [esi+128]
    jnz inv100
    lea eax, [esi+64]
    lea edx, [esi+96]
    lea ecx, [esi+64]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    mov DWORD PTR [esi+128], 50
inv200:
    lea eax, [esi+64]
    lea edx, [esi+64]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    dec DWORD PTR [esi+128]
    jnz inv200
    lea eax, [esi+32]
    lea edx, [esi+64]
    lea ecx, [esi+32]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    mov DWORD PTR [esi+128], 5
inv250:
    lea eax, [esi+32]
    lea edx, [esi+32]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    dec DWORD PTR [esi+128]
    jnz inv250
    mov eax, DWORD PTR [ebp+8]
    lea edx, [esi+32]
    lea ecx, [esi+0]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    add esp, 144
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
sharkssl_x25519_inv8_x86 ENDP

PUBLIC sharkssl_x25519_x86
sharkssl_x25519_x86 PROC C
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    sub esp, 256
    mov esi, esp
    xor eax, eax
    mov ecx, 64
    mov edi, esi
    rep stosd
    mov DWORD PTR [esi+32], 1
    mov DWORD PTR [esi+128], 1
    mov edx, DWORD PTR [ebp+16]
    mov eax, DWORD PTR [edx+0]
    mov DWORD PTR [esi+0], eax
    mov DWORD PTR [esi+96], eax
    mov eax, DWORD PTR [edx+4]
    mov DWORD PTR [esi+4], eax
    mov DWORD PTR [esi+100], eax
    mov eax, DWORD PTR [edx+8]
    mov DWORD PTR [esi+8], eax
    mov DWORD PTR [esi+104], eax
    mov eax, DWORD PTR [edx+12]
    mov DWORD PTR [esi+12], eax
    mov DWORD PTR [esi+108], eax
    mov eax, DWORD PTR [edx+16]
    mov DWORD PTR [esi+16], eax
    mov DWORD PTR [esi+112], eax
    mov eax, DWORD PTR [edx+20]
    mov DWORD PTR [esi+20], eax
    mov DWORD PTR [esi+116], eax
    mov eax, DWORD PTR [edx+24]
    mov DWORD PTR [esi+24], eax
    mov DWORD PTR [esi+120], eax
    mov eax, DWORD PTR [edx+28]
    and eax, 7fffffffh
    mov DWORD PTR [esi+28], eax
    mov DWORD PTR [esi+124], eax
    mov DWORD PTR [esi+224], 255
x25519_ladder:
    mov ecx, DWORD PTR [esi+224]
    mov eax, ecx
    shr eax, 3
    mov edx, DWORD PTR [ebp+12]
    movzx eax, BYTE PTR [edx+eax]
    and ecx, 7
    shr eax, cl
    and eax, 1
    mov edx, eax
    xor eax, DWORD PTR [esi+228]
    mov DWORD PTR [esi+228], edx
    neg eax
    mov edx, DWORD PTR [esi+32]
    xor edx, DWORD PTR [esi+96]
    and edx, eax
    xor DWORD PTR [esi+32], edx
    xor DWORD PTR [esi+96], edx
    mov edx, DWORD PTR [esi+36]
    xor edx, DWORD PTR [esi+100]
    and edx, eax
    xor DWORD PTR [esi+36], edx
    xor DWORD PTR [esi+100], edx
    mov edx, DWORD PTR [esi+40]
    xor edx, DWORD PTR [esi+104]
    and edx, eax
    xor DWORD PTR [esi+40], edx
    xor DWORD PTR [esi+104], edx
    mov edx, DWORD PTR [esi+44]
    xor edx, DWORD PTR [esi+108]
    and edx, eax
    xor DWORD PTR [esi+44], edx
    xor DWORD PTR [esi+108], edx
    mov edx, DWORD PTR [esi+48]
    xor edx, DWORD PTR [esi+112]
    and edx, eax
    xor DWORD PTR [esi+48], edx
    xor DWORD PTR [esi+112], edx
    mov edx, DWORD PTR [esi+52]
    xor edx, DWORD PTR [esi+116]
    and edx, eax
    xor DWORD PTR [esi+52], edx
    xor DWORD PTR [esi+116], edx
    mov edx, DWORD PTR [esi+56]
    xor edx, DWORD PTR [esi+120]
    and edx, eax
    xor DWORD PTR [esi+56], edx
    xor DWORD PTR [esi+120], edx
    mov edx, DWORD PTR [esi+60]
    xor edx, DWORD PTR [esi+124]
    and edx, eax
    xor DWORD PTR [esi+60], edx
    xor DWORD PTR [esi+124], edx
    mov edx, DWORD PTR [esi+64]
    xor edx, DWORD PTR [esi+128]
    and edx, eax
    xor DWORD PTR [esi+64], edx
    xor DWORD PTR [esi+128], edx
    mov edx, DWORD PTR [esi+68]
    xor edx, DWORD PTR [esi+132]
    and edx, eax
    xor DWORD PTR [esi+68], edx
    xor DWORD PTR [esi+132], edx
    mov edx, DWORD PTR [esi+72]
    xor edx, DWORD PTR [esi+136]
    and edx, eax
    xor DWORD PTR [esi+72], edx
    xor DWORD PTR [esi+136], edx
    mov edx, DWORD PTR [esi+76]
    xor edx, DWORD PTR [esi+140]
    and edx, eax
    xor DWORD PTR [esi+76], edx
    xor DWORD PTR [esi+140], edx
    mov edx, DWORD PTR [esi+80]
    xor edx, DWORD PTR [esi+144]
    and edx, eax
    xor DWORD PTR [esi+80], edx
    xor DWORD PTR [esi+144], edx
    mov edx, DWORD PTR [esi+84]
    xor edx, DWORD PTR [esi+148]
    and edx, eax
    xor DWORD PTR [esi+84], edx
    xor DWORD PTR [esi+148], edx
    mov edx, DWORD PTR [esi+88]
    xor edx, DWORD PTR [esi+152]
    and edx, eax
    xor DWORD PTR [esi+88], edx
    xor DWORD PTR [esi+152], edx
    mov edx, DWORD PTR [esi+92]
    xor edx, DWORD PTR [esi+156]
    and edx, eax
    xor DWORD PTR [esi+92], edx
    xor DWORD PTR [esi+156], edx
    lea eax, [esi+160]
    lea edx, [esi+96]
    lea ecx, [esi+128]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_sub8_x86
    add esp, 12
    lea eax, [esi+192]
    lea edx, [esi+32]
    lea ecx, [esi+64]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_sub8_x86
    add esp, 12
    lea eax, [esi+32]
    lea edx, [esi+32]
    lea ecx, [esi+64]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_add8_x86
    add esp, 12
    lea eax, [esi+64]
    lea edx, [esi+96]
    lea ecx, [esi+128]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_add8_x86
    add esp, 12
    lea eax, [esi+128]
    lea edx, [esi+160]
    lea ecx, [esi+32]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    lea eax, [esi+64]
    lea edx, [esi+64]
    lea ecx, [esi+192]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    lea eax, [esi+160]
    lea edx, [esi+192]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    lea eax, [esi+192]
    lea edx, [esi+32]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    lea eax, [esi+96]
    lea edx, [esi+128]
    lea ecx, [esi+64]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_add8_x86
    add esp, 12
    lea eax, [esi+64]
    lea edx, [esi+128]
    lea ecx, [esi+64]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_sub8_x86
    add esp, 12
    lea eax, [esi+96]
    lea edx, [esi+96]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    lea eax, [esi+64]
    lea edx, [esi+64]
    push edx
    push eax
    call sharkssl_x25519_sq8_x86
    add esp, 8
    lea eax, [esi+128]
    lea edx, [esi+64]
    lea ecx, [esi+0]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    lea eax, [esi+64]
    lea edx, [esi+192]
    lea ecx, [esi+160]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_sub8_x86
    add esp, 12
    lea eax, [esi+32]
    lea edx, [esi+192]
    lea ecx, [esi+160]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    lea eax, [esi+192]
    lea edx, [esi+64]
    push edx
    push eax
    call sharkssl_x25519_scale8_x86
    add esp, 8
    lea eax, [esi+192]
    lea edx, [esi+192]
    lea ecx, [esi+160]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_add8_x86
    add esp, 12
    lea eax, [esi+64]
    lea edx, [esi+64]
    lea ecx, [esi+192]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    dec DWORD PTR [esi+224]
    jns x25519_ladder
    mov eax, DWORD PTR [esi+228]
    neg eax
    mov edx, DWORD PTR [esi+32]
    xor edx, DWORD PTR [esi+96]
    and edx, eax
    xor DWORD PTR [esi+32], edx
    xor DWORD PTR [esi+96], edx
    mov edx, DWORD PTR [esi+36]
    xor edx, DWORD PTR [esi+100]
    and edx, eax
    xor DWORD PTR [esi+36], edx
    xor DWORD PTR [esi+100], edx
    mov edx, DWORD PTR [esi+40]
    xor edx, DWORD PTR [esi+104]
    and edx, eax
    xor DWORD PTR [esi+40], edx
    xor DWORD PTR [esi+104], edx
    mov edx, DWORD PTR [esi+44]
    xor edx, DWORD PTR [esi+108]
    and edx, eax
    xor DWORD PTR [esi+44], edx
    xor DWORD PTR [esi+108], edx
    mov edx, DWORD PTR [esi+48]
    xor edx, DWORD PTR [esi+112]
    and edx, eax
    xor DWORD PTR [esi+48], edx
    xor DWORD PTR [esi+112], edx
    mov edx, DWORD PTR [esi+52]
    xor edx, DWORD PTR [esi+116]
    and edx, eax
    xor DWORD PTR [esi+52], edx
    xor DWORD PTR [esi+116], edx
    mov edx, DWORD PTR [esi+56]
    xor edx, DWORD PTR [esi+120]
    and edx, eax
    xor DWORD PTR [esi+56], edx
    xor DWORD PTR [esi+120], edx
    mov edx, DWORD PTR [esi+60]
    xor edx, DWORD PTR [esi+124]
    and edx, eax
    xor DWORD PTR [esi+60], edx
    xor DWORD PTR [esi+124], edx
    mov edx, DWORD PTR [esi+64]
    xor edx, DWORD PTR [esi+128]
    and edx, eax
    xor DWORD PTR [esi+64], edx
    xor DWORD PTR [esi+128], edx
    mov edx, DWORD PTR [esi+68]
    xor edx, DWORD PTR [esi+132]
    and edx, eax
    xor DWORD PTR [esi+68], edx
    xor DWORD PTR [esi+132], edx
    mov edx, DWORD PTR [esi+72]
    xor edx, DWORD PTR [esi+136]
    and edx, eax
    xor DWORD PTR [esi+72], edx
    xor DWORD PTR [esi+136], edx
    mov edx, DWORD PTR [esi+76]
    xor edx, DWORD PTR [esi+140]
    and edx, eax
    xor DWORD PTR [esi+76], edx
    xor DWORD PTR [esi+140], edx
    mov edx, DWORD PTR [esi+80]
    xor edx, DWORD PTR [esi+144]
    and edx, eax
    xor DWORD PTR [esi+80], edx
    xor DWORD PTR [esi+144], edx
    mov edx, DWORD PTR [esi+84]
    xor edx, DWORD PTR [esi+148]
    and edx, eax
    xor DWORD PTR [esi+84], edx
    xor DWORD PTR [esi+148], edx
    mov edx, DWORD PTR [esi+88]
    xor edx, DWORD PTR [esi+152]
    and edx, eax
    xor DWORD PTR [esi+88], edx
    xor DWORD PTR [esi+152], edx
    mov edx, DWORD PTR [esi+92]
    xor edx, DWORD PTR [esi+156]
    and edx, eax
    xor DWORD PTR [esi+92], edx
    xor DWORD PTR [esi+156], edx
    lea eax, [esi+64]
    lea edx, [esi+64]
    push edx
    push eax
    call sharkssl_x25519_inv8_x86
    add esp, 8
    lea eax, [esi+32]
    lea edx, [esi+32]
    lea ecx, [esi+64]
    push ecx
    push edx
    push eax
    call sharkssl_x25519_mul8_x86
    add esp, 12
    mov eax, DWORD PTR [esi+60]
    shr eax, 31
    and DWORD PTR [esi+60], 7fffffffh
    imul eax, eax, 19
    add DWORD PTR [esi+32], eax
    adc DWORD PTR [esi+36], 0
    adc DWORD PTR [esi+40], 0
    adc DWORD PTR [esi+44], 0
    adc DWORD PTR [esi+48], 0
    adc DWORD PTR [esi+52], 0
    adc DWORD PTR [esi+56], 0
    adc DWORD PTR [esi+60], 0
    mov eax, DWORD PTR [esi+60]
    shr eax, 31
    and DWORD PTR [esi+60], 7fffffffh
    imul eax, eax, 19
    add DWORD PTR [esi+32], eax
    adc DWORD PTR [esi+36], 0
    adc DWORD PTR [esi+40], 0
    adc DWORD PTR [esi+44], 0
    adc DWORD PTR [esi+48], 0
    adc DWORD PTR [esi+52], 0
    adc DWORD PTR [esi+56], 0
    adc DWORD PTR [esi+60], 0
    mov eax, DWORD PTR [esi+32]
    add eax, 19
    mov DWORD PTR [esi+96], eax
    mov eax, DWORD PTR [esi+36]
    adc eax, 0
    mov DWORD PTR [esi+100], eax
    mov eax, DWORD PTR [esi+40]
    adc eax, 0
    mov DWORD PTR [esi+104], eax
    mov eax, DWORD PTR [esi+44]
    adc eax, 0
    mov DWORD PTR [esi+108], eax
    mov eax, DWORD PTR [esi+48]
    adc eax, 0
    mov DWORD PTR [esi+112], eax
    mov eax, DWORD PTR [esi+52]
    adc eax, 0
    mov DWORD PTR [esi+116], eax
    mov eax, DWORD PTR [esi+56]
    adc eax, 0
    mov DWORD PTR [esi+120], eax
    mov eax, DWORD PTR [esi+60]
    adc eax, 0
    mov DWORD PTR [esi+124], eax
    mov edx, eax
    sar edx, 31
    and DWORD PTR [esi+124], 7fffffffh
    mov edi, DWORD PTR [ebp+8]
    mov eax, DWORD PTR [esi+32]
    mov ecx, DWORD PTR [esi+96]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+0], eax
    mov eax, DWORD PTR [esi+36]
    mov ecx, DWORD PTR [esi+100]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+4], eax
    mov eax, DWORD PTR [esi+40]
    mov ecx, DWORD PTR [esi+104]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+8], eax
    mov eax, DWORD PTR [esi+44]
    mov ecx, DWORD PTR [esi+108]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+12], eax
    mov eax, DWORD PTR [esi+48]
    mov ecx, DWORD PTR [esi+112]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+16], eax
    mov eax, DWORD PTR [esi+52]
    mov ecx, DWORD PTR [esi+116]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+20], eax
    mov eax, DWORD PTR [esi+56]
    mov ecx, DWORD PTR [esi+120]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+24], eax
    mov eax, DWORD PTR [esi+60]
    mov ecx, DWORD PTR [esi+124]
    xor ecx, eax
    and ecx, edx
    xor eax, ecx
    mov DWORD PTR [edi+28], eax
    ; Erase this frame and all nested field/inversion scratch.
    sub esp, 320
    xor eax, eax
    mov ecx, 144
    mov edi, esp
    rep stosd
    add esp, 320
    xor ecx, ecx
    xor edx, edx
    add esp, 256
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
sharkssl_x25519_x86 ENDP

END
