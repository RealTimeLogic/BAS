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
;   $Id: SharkSslSha512_X64.asm 7263 2026-12-27 21:27:23Z gianluca $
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

; Original SHA-384/SHA-512 compression derived from FIPS 180-4 section 6.4.2.
; https://doi.org/10.6028/NIST.FIPS.180-4
; No third-party implementation is used. The state starts at offset 16.
; The caller supplies 80 constants and a positive number of 128-byte blocks.
; For a single block the schedule can replace the input. Each pair is
; read before its bytes are reused, also for the HMAC outer pad.
; Only the public block count and the processor probe control branches.
OPTION CASEMAP:NONE

.const
ALIGN 16
sha512_swap BYTE 7,6,5,4,3,2,1,0,15,14,13,12,11,10,9,8
sha512_rr8  BYTE 1,2,3,4,5,6,7,0,9,10,11,12,13,14,15,8

.code

; Two rounds consume W[t..t+1] + K[t..t+1] from a 16-word ring.
; XMM0..XMM7 hold pairs of consecutive words. VPALIGNR selects the
; two odd offsets in W[t+16] = W[t] + sigma0(W[t+1]) + W[t+9] + sigma1(W[t+14]).
; RCX holds b ^ c for Maj(a,b,c) = b ^ ((a ^ b) & (b ^ c)).
; Keep a ^ b in RBP for the second round. The last 16 rounds need no expansion.
SHA512_PAIR MACRO posn, sa, sb, sc, sd, se, sf, sg, sh, w, w1, w4, w5, w7, generate
   add sh, QWORD PTR [rdx + posn]
   mov rdi, sf
   xor rdi, sg
   IF generate
      vpalignr xmm8, w1, w, 8
   ENDIF
   rorx rax, se, 14
   rorx rbx, se, 18
   IF generate
      vpalignr xmm9, w5, w4, 8
   ENDIF
   and rdi, se
   xor rax, rbx
   IF generate
      vpaddq w, w, xmm9
   ENDIF
   rorx rbx, se, 41
   xor rdi, sg
   IF generate
      vpsrlq xmm10, xmm8, 1
   ENDIF
   xor rax, rbx
   add sh, rdi
   IF generate
      vpsllq xmm11, xmm8, 63
   ENDIF
   mov rbp, sa
   xor rbp, sb
   IF generate
      vpxor xmm10, xmm10, xmm11
   ENDIF
   add sh, rax
   rorx rbx, sa, 28
   IF generate
      vpshufb xmm11, xmm8, xmm15
   ENDIF
   rorx rdi, sa, 34
   and rcx, rbp
   IF generate
      vpsrlq xmm8, xmm8, 7
   ENDIF
   xor rbx, rdi
   rorx rax, sa, 39
   IF generate
      vpxor xmm10, xmm10, xmm11
   ENDIF
   xor rcx, sb
   xor rbx, rax
   IF generate
      vpxor xmm8, xmm8, xmm10
   ENDIF
   add sd, sh
   add sh, rcx
   IF generate
      vpaddq w, w, xmm8
   ENDIF
   add sh, rbx
   add sg, QWORD PTR [rdx + posn + 8]
   IF generate
      vpsrlq xmm10, w7, 19
   ENDIF
   mov rdi, se
   xor rdi, sf
   IF generate
      vpsllq xmm11, w7, 45
   ENDIF
   rorx rax, sd, 14
   rorx rbx, sd, 18
   IF generate
      vpxor xmm10, xmm10, xmm11
   ENDIF
   and rdi, sd
   xor rax, rbx
   IF generate
      vpsrlq xmm11, w7, 61
   ENDIF
   rorx rbx, sd, 41
   xor rdi, sf
   IF generate
      vpsllq xmm12, w7, 3
   ENDIF
   xor rax, rbx
   add sg, rdi
   IF generate
      vpxor xmm11, xmm11, xmm12
   ENDIF
   mov rcx, sh
   xor rcx, sa
   IF generate
      vpsrlq xmm8, w7, 6
   ENDIF
   add sg, rax
   rorx rbx, sh, 28
   IF generate
      vpxor xmm10, xmm10, xmm11
   ENDIF
   rorx rdi, sh, 34
   and rbp, rcx
   IF generate
      vpxor xmm8, xmm8, xmm10
   ENDIF
   xor rbx, rdi
   rorx rax, sh, 39
   IF generate
      vpaddq w, w, xmm8
   ENDIF
   xor rbp, sa
   xor rbx, rax
   IF generate
      vpaddq xmm8, w, XMMWORD PTR [rsi + posn]
   ENDIF
   add sc, sg
   add sg, rbp
   add sg, rbx
   IF generate
      vmovdqu XMMWORD PTR [rdx + posn], xmm8
   ENDIF
ENDM

SHA512_GROUP MACRO generate
   SHA512_PAIR 0, r8, r9, r10, r11, r12, r13, r14, r15, xmm0, xmm1, xmm4, xmm5, xmm7, generate
   SHA512_PAIR 16, r14, r15, r8, r9, r10, r11, r12, r13, xmm1, xmm2, xmm5, xmm6, xmm0, generate
   SHA512_PAIR 32, r12, r13, r14, r15, r8, r9, r10, r11, xmm2, xmm3, xmm6, xmm7, xmm1, generate
   SHA512_PAIR 48, r10, r11, r12, r13, r14, r15, r8, r9, xmm3, xmm4, xmm7, xmm0, xmm2, generate
   SHA512_PAIR 64, r8, r9, r10, r11, r12, r13, r14, r15, xmm4, xmm5, xmm0, xmm1, xmm3, generate
   SHA512_PAIR 80, r14, r15, r8, r9, r10, r11, r12, r13, xmm5, xmm6, xmm1, xmm2, xmm4, generate
   SHA512_PAIR 96, r12, r13, r14, r15, r8, r9, r10, r11, xmm6, xmm7, xmm2, xmm3, xmm5, generate
   SHA512_PAIR 112, r10, r11, r12, r13, r14, r15, r8, r9, xmm7, xmm0, xmm3, xmm4, xmm6, generate
ENDM

ALIGN 16
PUBLIC SharkSslSha384Ctx_processBMI2
SharkSslSha384Ctx_processBMI2 PROC
   mov r9d, 1
   lea r10, [rcx + 80]
   jmp sha512_compress
SharkSslSha384Ctx_processBMI2 ENDP

PUBLIC SharkSslSha384Ctx_scheduleBMI2
SharkSslSha384Ctx_scheduleBMI2 PROC
   mov r10, QWORD PTR [rsp + 40]
   jmp sha512_compress
SharkSslSha384Ctx_scheduleBMI2 ENDP

; RCX = context, RDX = input, R8 = constants, R9D = blocks, R10 = schedule.
; Save the nonvolatile registers once per call. The four home slots above
; the return address hold the context, input, block count and schedule.
ALIGN 16
sha512_compress PROC FRAME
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
   sub rsp, 136
   .allocstack 136
   vmovdqa XMMWORD PTR [rsp + 0], xmm6
   .savexmm128 xmm6, 0
   vmovdqa XMMWORD PTR [rsp + 16], xmm7
   .savexmm128 xmm7, 16
   vmovdqa XMMWORD PTR [rsp + 32], xmm8
   .savexmm128 xmm8, 32
   vmovdqa XMMWORD PTR [rsp + 48], xmm9
   .savexmm128 xmm9, 48
   vmovdqa XMMWORD PTR [rsp + 64], xmm10
   .savexmm128 xmm10, 64
   vmovdqa XMMWORD PTR [rsp + 80], xmm11
   .savexmm128 xmm11, 80
   vmovdqa XMMWORD PTR [rsp + 96], xmm12
   .savexmm128 xmm12, 96
   vmovdqa XMMWORD PTR [rsp + 112], xmm15
   .savexmm128 xmm15, 112
   .endprolog

   mov QWORD PTR [rsp + 208], rcx
   mov QWORD PTR [rsp + 216], rdx
   mov DWORD PTR [rsp + 224], r9d
   mov QWORD PTR [rsp + 232], r10
   mov rdi, rcx
   mov rsi, rdx
   mov rdx, r8
   lea rax, [rdx + 640]
   mov QWORD PTR [rsp + 128], rax

sha512_next:
   mov rax, QWORD PTR [rsp + 232]
   vmovdqa xmm15, XMMWORD PTR sha512_swap
   IRP i, <0,1,2,3,4,5,6,7>
      vmovdqu xmm&i, XMMWORD PTR [rsi + 16*i]
      vpshufb xmm&i, xmm&i, xmm15
      vpaddq xmm8, xmm&i, XMMWORD PTR [rdx + 16*i]
      vmovdqu XMMWORD PTR [rax + 16*i], xmm8
   ENDM
   lea rsi, [rdx + 128]
   mov rdx, rax
   IRP i, <8,9,10,11,12,13,14,15>
      mov r&i, QWORD PTR [rdi + 16 + 8*(i-8)]
   ENDM
   vmovdqa xmm15, XMMWORD PTR sha512_rr8
   mov rcx, r9
   xor rcx, r10

ALIGN 16
sha512_loop:
   SHA512_GROUP 1
   add rsi, 128
   cmp rsi, QWORD PTR [rsp + 128]
   jne sha512_loop
   SHA512_GROUP 0

   mov rdi, QWORD PTR [rsp + 208]
   IRP i, <8,9,10,11,12,13,14,15>
      add QWORD PTR [rdi + 16 + 8*(i-8)], r&i
   ENDM
   sub DWORD PTR [rsp + 224], 1
   jz sha512_done
   lea rdx, [rsi - 640]
   mov rsi, QWORD PTR [rsp + 216]
   add rsi, 128
   mov QWORD PTR [rsp + 216], rsi
   jmp sha512_next

sha512_done:
   ; Erase the schedule and volatile working registers.
   IRP i, <0,1,2,3,4,5>
      vpxor xmm&i, xmm&i, xmm&i
   ENDM
   IRP i, <0,32,64,96>
      vmovdqu YMMWORD PTR [rdx + i], ymm0
   ENDM
   vzeroupper
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   vmovdqa xmm6, XMMWORD PTR [rsp + 0]
   vmovdqa xmm7, XMMWORD PTR [rsp + 16]
   vmovdqa xmm8, XMMWORD PTR [rsp + 32]
   vmovdqa xmm9, XMMWORD PTR [rsp + 48]
   vmovdqa xmm10, XMMWORD PTR [rsp + 64]
   vmovdqa xmm11, XMMWORD PTR [rsp + 80]
   vmovdqa xmm12, XMMWORD PTR [rsp + 96]
   vmovdqa xmm15, XMMWORD PTR [rsp + 112]
   add rsp, 136
   pop r15
   pop r14
   pop r13
   pop r12
   pop rbp
   pop rbx
   pop rsi
   pop rdi
   ret
sha512_compress ENDP

ALIGN 16
PUBLIC sharkssl_sha512_bmi2_probe
sharkssl_sha512_bmi2_probe PROC FRAME
   push rbx
   .pushreg rbx
   .endprolog
   xor eax, eax
   cpuid
   cmp eax, 7
   jb no_bmi2
   mov eax, 1
   cpuid
   ; Check SSSE3, OSXSAVE and AVX before reading XCR0.
   and ecx, 18000200h
   cmp ecx, 18000200h
   jne no_bmi2
   xor ecx, ecx
   xgetbv
   and eax, 6
   cmp eax, 6
   jne no_bmi2
   mov eax, 7
   xor ecx, ecx
   cpuid
   mov eax, ebx
   shr eax, 8
   and eax, 1
   pop rbx
   ret
no_bmi2:
   xor eax, eax
   pop rbx
   ret
sharkssl_sha512_bmi2_probe ENDP
END
