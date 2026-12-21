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
;   $Id: SharkSslSha256_X64.asm 7219 2026-12-18 09:17:09Z gianluca $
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
; Original SHA-256 compressor derived from FIPS 180-4 section 6.2.2 and
; Intel SHA256RNDS2/SHA256MSG1/SHA256MSG2 instruction semantics.
; https://doi.org/10.6028/NIST.FIPS.180-4
; https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sha-extensions.html
; 
; XMM4 and XMM5 carry the state across consecutive 64-byte blocks.
; XMM1, XMM2, XMM3 and XMM6 hold the last 16 schedule words. Each
; SHA_NEXT replaces the oldest four words after their last use.
; The caller checks SHA, SSSE3 and SSE2. Only the block count controls
; the loop. The context, input and round constants may be unaligned.
;
OPTION CASEMAP:NONE
.const
ALIGN 16
sha256_swap DWORD 000010203h, 004050607h, 008090a0bh, 00c0d0e0fh

.code
SHA_ROUNDS MACRO words, off
   movdqu xmm0, XMMWORD PTR [r8 + off]
   paddd xmm0, words
   sha256rnds2 xmm5, xmm4, xmm0
   pshufd xmm0, xmm0, 00eh
   sha256rnds2 xmm4, xmm5, xmm0
ENDM

SHA_NEXT MACRO a, b, c, d, off
   sha256msg1 a, b
   movdqa xmm0, d
   palignr xmm0, c, 4
   paddd a, xmm0
   sha256msg2 a, d
   SHA_ROUNDS a, off
ENDM

ALIGN 16
PUBLIC SharkSslSha256Ctx_processSHA
SharkSslSha256Ctx_processSHA PROC
   mov r9d, 1
   jmp SharkSslSha256Ctx_processBlocksSHA
SharkSslSha256Ctx_processSHA ENDP

; RCX = context, RDX = input, R8 = constants, R9D = blocks.
ALIGN 16
PUBLIC SharkSslSha256Ctx_processBlocksSHA
SharkSslSha256Ctx_processBlocksSHA PROC FRAME
   sub rsp, 56
   .allocstack 56
   movdqa XMMWORD PTR [rsp], xmm6
   .savexmm128 xmm6, 0
   movdqa XMMWORD PTR [rsp + 16], xmm7
   .savexmm128 xmm7, 16
   movdqa XMMWORD PTR [rsp + 32], xmm8
   .savexmm128 xmm8, 32
   .endprolog
   test r9d, r9d
   jz sha256_return

   ; Low to high lanes in XMM4 and XMM5 are F,E,B,A and H,G,D,C.
   movdqu xmm1, XMMWORD PTR [rcx + 8]
   movdqu xmm2, XMMWORD PTR [rcx + 24]
   pshufd xmm1, xmm1, 0b1h
   pshufd xmm2, xmm2, 01bh
   movdqa xmm4, xmm1
   palignr xmm4, xmm2, 8
   movdqa xmm5, xmm2
   psrldq xmm1, 8
   punpcklqdq xmm5, xmm1

ALIGN 16
sha256_block:
   movdqa xmm7, xmm4
   movdqa xmm8, xmm5
   movdqa xmm0, XMMWORD PTR [sha256_swap]
   movdqu xmm1, XMMWORD PTR [rdx]
   movdqu xmm2, XMMWORD PTR [rdx + 16]
   movdqu xmm3, XMMWORD PTR [rdx + 32]
   movdqu xmm6, XMMWORD PTR [rdx + 48]
   pshufb xmm1, xmm0
   pshufb xmm2, xmm0
   pshufb xmm3, xmm0
   pshufb xmm6, xmm0

   SHA_ROUNDS xmm1,   0
   SHA_ROUNDS xmm2,  16
   SHA_ROUNDS xmm3,  32
   SHA_ROUNDS xmm6,  48
   SHA_NEXT xmm1, xmm2, xmm3, xmm6,  64
   SHA_NEXT xmm2, xmm3, xmm6, xmm1,  80
   SHA_NEXT xmm3, xmm6, xmm1, xmm2,  96
   SHA_NEXT xmm6, xmm1, xmm2, xmm3, 112
   SHA_NEXT xmm1, xmm2, xmm3, xmm6, 128
   SHA_NEXT xmm2, xmm3, xmm6, xmm1, 144
   SHA_NEXT xmm3, xmm6, xmm1, xmm2, 160
   SHA_NEXT xmm6, xmm1, xmm2, xmm3, 176
   SHA_NEXT xmm1, xmm2, xmm3, xmm6, 192
   SHA_NEXT xmm2, xmm3, xmm6, xmm1, 208
   SHA_NEXT xmm3, xmm6, xmm1, xmm2, 224
   SHA_NEXT xmm6, xmm1, xmm2, xmm3, 240

   paddd xmm4, xmm7
   paddd xmm5, xmm8
   add rdx, 64
   dec r9d
   jnz sha256_block

   ; Restore the native A,B,C,D,E,F,G,H layout.
   pshufd xmm1, xmm4, 01bh
   pshufd xmm2, xmm5, 0b1h
   psrldq xmm2, 8
   punpcklqdq xmm1, xmm2
   pshufd xmm4, xmm4, 0b1h
   pshufd xmm5, xmm5, 01bh
   psrldq xmm5, 8
   punpcklqdq xmm4, xmm5
   movdqu XMMWORD PTR [rcx + 8], xmm1
   movdqu XMMWORD PTR [rcx + 24], xmm4

   pxor xmm0, xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   pxor xmm4, xmm4
   pxor xmm5, xmm5
sha256_return:
   movdqa xmm6, XMMWORD PTR [rsp]
   movdqa xmm7, XMMWORD PTR [rsp + 16]
   movdqa xmm8, XMMWORD PTR [rsp + 32]
   add rsp, 56
   ret
SharkSslSha256Ctx_processBlocksSHA ENDP

; 
; Public CPU dispatch: SHA (CPUID.7.0:EBX[29]), SSSE3 (1:ECX[9]) and
; SSE2 (1:EDX[26]). No AVX or OSXSAVE state is used by this kernel.
; 
ALIGN 16
PUBLIC sharkssl_sha256_hw_probe
sharkssl_sha256_hw_probe PROC FRAME
   push rbx
   .pushreg rbx
   .endprolog
   xor eax, eax
   cpuid
   cmp eax, 7
   jb sha256_no
   mov eax, 1
   cpuid
   test edx, 004000000h
   jz sha256_no
   test ecx, 000000200h
   jz sha256_no
   mov eax, 7
   xor ecx, ecx
   cpuid
   shr ebx, 29
   and ebx, 1
   mov eax, ebx
   jmp sha256_probe_return
sha256_no:
   xor eax, eax
sha256_probe_return:
   pop rbx
   ret
sharkssl_sha256_hw_probe ENDP

;
; Hash_DRBG Hashgen (NIST SP 800-90A Rev. 1, section 10.1.1.4) for the
; 440-bit SHA-256 data value. RSI points to one padded block: data in
; bytes 0..54, 80h, five zero bytes and the bit length 000001B8h. Each
; output is SHA-256(data); data is then incremented modulo 2^440.
; R8..R11, RAX, RBX and RBP hold the first 56 block bytes as big-endian
; quadwords; adding 100h to the last one increments data. Two blocks are
; compressed in parallel: XMM2/XMM3 and XMM4/XMM5 hold their states,
; XMM6..XMM9 and XMM10..XMM13 their schedules. Only the public block
; count controls branches. The updated block is written back.
; RCX = output (32 * blocks bytes), RDX = block, R8 = constants, R9D = blocks;
; the body uses RDI, RSI, RDX and ECX as the System V version does.
;
.const
ALIGN 16
hashgen_iv DWORD 09b05688ch, 0510e527fh, 0bb67ae85h, 06a09e667h
           DWORD 05be0cd19h, 01f83d9abh, 0a54ff53ah, 03c6ef372h
hashgen_len QWORD 01b8h, 0
hashgen_swap QWORD 00001020304050607h, 008090a0b0c0d0e0fh

.code
HASHGEN_ROUNDS MACRO a, b, off
   movdqu xmm1, XMMWORD PTR [rdx + off]
   movdqa xmm0, xmm1
   paddd xmm0, a
   paddd xmm1, b
   sha256rnds2 xmm3, xmm2, xmm0
   pshufd xmm0, xmm0, 00eh
   sha256rnds2 xmm2, xmm3, xmm0
   movdqa xmm0, xmm1
   sha256rnds2 xmm5, xmm4, xmm0
   pshufd xmm0, xmm1, 00eh
   sha256rnds2 xmm4, xmm5, xmm0
ENDM

HASHGEN_NEXT MACRO a, b, c, d, e, f, g, h, off
   sha256msg1 a, b
   sha256msg1 e, f
   movdqa xmm0, d
   movdqa xmm1, h
   palignr xmm0, c, 4
   palignr xmm1, g, 4
   paddd a, xmm0
   paddd e, xmm1
   sha256msg2 a, d
   sha256msg2 e, h
   HASHGEN_ROUNDS a, e, off
ENDM

; Schedule words W0..W15 of the current data value, W0 in the low lane.
HASHGEN_LOAD MACRO w0, w1, w2, w3
   movq w0, r8
   movq xmm0, r9
   movq w1, r10
   movq xmm1, r11
   punpcklqdq w0, xmm0
   punpcklqdq w1, xmm1
   movq w2, rax
   movq xmm0, rbx
   movq w3, rbp
   punpcklqdq w2, xmm0
   punpcklqdq w3, XMMWORD PTR [hashgen_len]
   pshufd w0, w0, 0b1h
   pshufd w1, w1, 0b1h
   pshufd w2, w2, 0b1h
   pshufd w3, w3, 0b1h
ENDM

HASHGEN_INC MACRO
   add rbp, 0100h
   adc rbx, 0
   adc rax, 0
   adc r11, 0
   adc r10, 0
   adc r9, 0
   adc r8, 0
ENDM

; Digest bytes A..H big-endian from the F,E,B,A and H,G,D,C lanes.
HASHGEN_STORE MACRO lo, hi, off
   movdqa xmm0, lo
   punpckhqdq xmm0, hi
   punpcklqdq lo, hi
   pshufb xmm0, xmm14
   pshufb lo, xmm14
   movdqu XMMWORD PTR [rdi + off], xmm0
   movdqu XMMWORD PTR [rdi + off + 16], lo
ENDM

; Save XMM6..XMM14 at RSP + base, as .savexmm128 records them.
HASHGEN_SAVE MACRO base
   movdqa XMMWORD PTR [rsp + base], xmm6
   .savexmm128 xmm6, base
   movdqa XMMWORD PTR [rsp + base + 16], xmm7
   .savexmm128 xmm7, base + 16
   movdqa XMMWORD PTR [rsp + base + 32], xmm8
   .savexmm128 xmm8, base + 32
   movdqa XMMWORD PTR [rsp + base + 48], xmm9
   .savexmm128 xmm9, base + 48
   movdqa XMMWORD PTR [rsp + base + 64], xmm10
   .savexmm128 xmm10, base + 64
   movdqa XMMWORD PTR [rsp + base + 80], xmm11
   .savexmm128 xmm11, base + 80
   movdqa XMMWORD PTR [rsp + base + 96], xmm12
   .savexmm128 xmm12, base + 96
   movdqa XMMWORD PTR [rsp + base + 112], xmm13
   .savexmm128 xmm13, base + 112
   movdqa XMMWORD PTR [rsp + base + 128], xmm14
   .savexmm128 xmm14, base + 128
ENDM

HASHGEN_RESTORE MACRO base
   movdqa xmm6, XMMWORD PTR [rsp + base]
   movdqa xmm7, XMMWORD PTR [rsp + base + 16]
   movdqa xmm8, XMMWORD PTR [rsp + base + 32]
   movdqa xmm9, XMMWORD PTR [rsp + base + 48]
   movdqa xmm10, XMMWORD PTR [rsp + base + 64]
   movdqa xmm11, XMMWORD PTR [rsp + base + 80]
   movdqa xmm12, XMMWORD PTR [rsp + base + 96]
   movdqa xmm13, XMMWORD PTR [rsp + base + 112]
   movdqa xmm14, XMMWORD PTR [rsp + base + 128]
ENDM

ALIGN 16
PUBLIC SharkSslSha256_hashgenSHA
SharkSslSha256_hashgenSHA PROC FRAME
   push rbx
   .pushreg rbx
   push rbp
   .pushreg rbp
   push rdi
   .pushreg rdi
   push rsi
   .pushreg rsi
   sub rsp, 152
   .allocstack 152
   HASHGEN_SAVE 0
   .endprolog
   mov rdi, rcx
   mov rsi, rdx
   mov rdx, r8
   mov ecx, r9d
   test ecx, ecx
   jz hashgen_return
   mov r8, QWORD PTR [rsi]
   mov r9, QWORD PTR [rsi + 8]
   mov r10, QWORD PTR [rsi + 16]
   mov r11, QWORD PTR [rsi + 24]
   mov rax, QWORD PTR [rsi + 32]
   mov rbx, QWORD PTR [rsi + 40]
   mov rbp, QWORD PTR [rsi + 48]
   bswap r8
   bswap r9
   bswap r10
   bswap r11
   bswap rax
   bswap rbx
   bswap rbp
   movdqa xmm14, XMMWORD PTR [hashgen_swap]

ALIGN 16
hashgen_pair:
   HASHGEN_LOAD xmm6, xmm7, xmm8, xmm9
   HASHGEN_INC
   HASHGEN_LOAD xmm10, xmm11, xmm12, xmm13
   cmp ecx, 2
   jb hashgen_single
   HASHGEN_INC
hashgen_single:
   movdqa xmm2, XMMWORD PTR [hashgen_iv]
   movdqa xmm3, XMMWORD PTR [hashgen_iv + 16]
   movdqa xmm4, xmm2
   movdqa xmm5, xmm3

   HASHGEN_ROUNDS xmm6, xmm10,   0
   HASHGEN_ROUNDS xmm7, xmm11,  16
   HASHGEN_ROUNDS xmm8, xmm12,  32
   HASHGEN_ROUNDS xmm9, xmm13,  48
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13,  64
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10,  80
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11,  96
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 112
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13, 128
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10, 144
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11, 160
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 176
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13, 192
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10, 208
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11, 224
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 240

   paddd xmm2, XMMWORD PTR [hashgen_iv]
   paddd xmm3, XMMWORD PTR [hashgen_iv + 16]
   paddd xmm4, XMMWORD PTR [hashgen_iv]
   paddd xmm5, XMMWORD PTR [hashgen_iv + 16]
   HASHGEN_STORE xmm2, xmm3, 0
   cmp ecx, 2
   jb hashgen_done
   HASHGEN_STORE xmm4, xmm5, 32
   add rdi, 64
   sub ecx, 2
   jnz hashgen_pair

hashgen_done:
   bswap r8
   bswap r9
   bswap r10
   bswap r11
   bswap rax
   bswap rbx
   bswap rbp
   mov QWORD PTR [rsi], r8
   mov QWORD PTR [rsi + 8], r9
   mov QWORD PTR [rsi + 16], r10
   mov QWORD PTR [rsi + 24], r11
   mov QWORD PTR [rsi + 32], rax
   mov QWORD PTR [rsi + 40], rbx
   mov QWORD PTR [rsi + 48], rbp
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor eax, eax
   pxor xmm0, xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   pxor xmm4, xmm4
   pxor xmm5, xmm5
hashgen_return:
   HASHGEN_RESTORE 0
   add rsp, 152
   pop rsi
   pop rdi
   pop rbp
   pop rbx
   ret
SharkSslSha256_hashgenSHA ENDP

;
; Two SHA-256 messages of equal length, compressed in parallel with the
; HASHGEN_ROUNDS schedule. RSI points to the first padded message and the
; second follows it after 64 * blocks bytes. The 32-byte digests of both
; are stored at RDI and RDI + 32. Only the public block count controls
; branches. The chaining values saved on the stack are erased.
; RCX = output (64 bytes), RDX = messages, R8 = constants, R9D = blocks.
;
ALIGN 16
PUBLIC SharkSslSha256_pairSHA
SharkSslSha256_pairSHA PROC FRAME
   push rdi
   .pushreg rdi
   push rsi
   .pushreg rsi
   sub rsp, 216
   .allocstack 216
   HASHGEN_SAVE 64
   .endprolog
   mov rdi, rcx
   mov rsi, rdx
   mov rdx, r8
   mov ecx, r9d
   test ecx, ecx
   jz pair_return
   mov eax, ecx
   shl rax, 6
   movdqa xmm14, XMMWORD PTR [sha256_swap]
   movdqa xmm2, XMMWORD PTR [hashgen_iv]
   movdqa xmm3, XMMWORD PTR [hashgen_iv + 16]
   movdqa xmm4, xmm2
   movdqa xmm5, xmm3

ALIGN 16
pair_block:
   movdqu XMMWORD PTR [rsp], xmm2
   movdqu XMMWORD PTR [rsp + 16], xmm3
   movdqu XMMWORD PTR [rsp + 32], xmm4
   movdqu XMMWORD PTR [rsp + 48], xmm5
   movdqu xmm6, XMMWORD PTR [rsi]
   movdqu xmm7, XMMWORD PTR [rsi + 16]
   movdqu xmm8, XMMWORD PTR [rsi + 32]
   movdqu xmm9, XMMWORD PTR [rsi + 48]
   movdqu xmm10, XMMWORD PTR [rsi + rax]
   movdqu xmm11, XMMWORD PTR [rsi + rax + 16]
   movdqu xmm12, XMMWORD PTR [rsi + rax + 32]
   movdqu xmm13, XMMWORD PTR [rsi + rax + 48]
   pshufb xmm6, xmm14
   pshufb xmm7, xmm14
   pshufb xmm8, xmm14
   pshufb xmm9, xmm14
   pshufb xmm10, xmm14
   pshufb xmm11, xmm14
   pshufb xmm12, xmm14
   pshufb xmm13, xmm14

   HASHGEN_ROUNDS xmm6, xmm10,   0
   HASHGEN_ROUNDS xmm7, xmm11,  16
   HASHGEN_ROUNDS xmm8, xmm12,  32
   HASHGEN_ROUNDS xmm9, xmm13,  48
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13,  64
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10,  80
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11,  96
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 112
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13, 128
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10, 144
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11, 160
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 176
   HASHGEN_NEXT xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13, 192
   HASHGEN_NEXT xmm7, xmm8, xmm9, xmm6, xmm11, xmm12, xmm13, xmm10, 208
   HASHGEN_NEXT xmm8, xmm9, xmm6, xmm7, xmm12, xmm13, xmm10, xmm11, 224
   HASHGEN_NEXT xmm9, xmm6, xmm7, xmm8, xmm13, xmm10, xmm11, xmm12, 240

   movdqu xmm0, XMMWORD PTR [rsp]
   movdqu xmm1, XMMWORD PTR [rsp + 16]
   paddd xmm2, xmm0
   paddd xmm3, xmm1
   movdqu xmm0, XMMWORD PTR [rsp + 32]
   movdqu xmm1, XMMWORD PTR [rsp + 48]
   paddd xmm4, xmm0
   paddd xmm5, xmm1
   add rsi, 64
   dec ecx
   jnz pair_block

   movdqa xmm14, XMMWORD PTR [hashgen_swap]
   HASHGEN_STORE xmm2, xmm3, 0
   HASHGEN_STORE xmm4, xmm5, 32
   pxor xmm0, xmm0
   movdqu XMMWORD PTR [rsp], xmm0
   movdqu XMMWORD PTR [rsp + 16], xmm0
   movdqu XMMWORD PTR [rsp + 32], xmm0
   movdqu XMMWORD PTR [rsp + 48], xmm0
   pxor xmm1, xmm1
   pxor xmm2, xmm2
   pxor xmm3, xmm3
   pxor xmm4, xmm4
   pxor xmm5, xmm5
pair_return:
   HASHGEN_RESTORE 64
   add rsp, 216
   pop rsi
   pop rdi
   ret
SharkSslSha256_pairSHA ENDP

END
