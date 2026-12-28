;****************************************************************************
;*     ____             _________                __                _
;*    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
;*   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
;*  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
;* /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
;*                                                       /____/
;*
;*                 SharkSSL Embedded SSL/TLS Stack
;****************************************************************************
;*   PROGRAM MODULE
;*
;*   $Id: SharkSslAes_X64.asm 7266 2026-12-28 09:56:55Z gianluca $
;*
;*   COPYRIGHT:  Real Time Logic LLC, 2026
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

; SharkSSL AES-NI block cipher for Microsoft x64 MASM, the
; SHARKSSL_OPTIMIZED_AES_ASM backend of SharkSslAesCtx: ECB, CBC, CTR, CCM.
; X64_GCC/SharkSslAes_X64.S uses the System V ABI and a different
; register allocation.
;
; rk holds the nr + 1 FIPS 197 round keys as bytes (a decryption context:
; the keys of the equivalent inverse cipher), written by SharkSslCrypto.c.
; AES-NI and the loads and stores are constant time: no key or data value
; selects an address or a branch. Round and block counts are public.
; Clear volatile vector temporaries and restore any nonvolatile registers.

OPTION CASEMAP:NONE

.data?
aes_avx BYTE ?

.code

; Clear the upper halves only when the caller can use AVX. The probe
; checks XSAVE, OSXSAVE, AVX and both required XCR0 bits before enabling
; the instruction. Concurrent initializers publish the same byte.
AES_ENTER MACRO
    LOCAL legacy
    cmp BYTE PTR [aes_avx], 0
    je legacy
    vzeroupper
legacy:
ENDM

; r10 = rk + 16 * nr, r11 = 16 - 16 * nr. Clobbers rax.
AES_SETUP MACRO rk, nr32
    mov eax, nr32
    shl rax, 4
    lea r10, [rk+rax]
    neg rax
    add rax, 16
    mov r11, rax
ENDM

; xmm0-xmm3 = four blocks, xmm4 = round key. Clobbers rax.
AES_ROUNDS4 MACRO op, last
    LOCAL round_loop, round_last
    movdqu xmm4, XMMWORD PTR [r10+r11-16]
    pxor xmm0, xmm4
    pxor xmm1, xmm4
    pxor xmm2, xmm4
    pxor xmm3, xmm4
    mov rax, r11
    test rax, rax
    jz round_last
round_loop:
    movdqu xmm4, XMMWORD PTR [r10+rax]
    op xmm0, xmm4
    op xmm1, xmm4
    op xmm2, xmm4
    op xmm3, xmm4
    add rax, 16
    jnz round_loop
round_last:
    movdqu xmm4, XMMWORD PTR [r10]
    last xmm0, xmm4
    last xmm1, xmm4
    last xmm2, xmm4
    last xmm3, xmm4
ENDM

; xmm0 = one block, xmm4 = round key. Clobbers rax.
AES_ROUNDS1 MACRO op, last
    LOCAL round_loop, round_last
    movdqu xmm4, XMMWORD PTR [r10+r11-16]
    pxor xmm0, xmm4
    mov rax, r11
    test rax, rax
    jz round_last
round_loop:
    movdqu xmm4, XMMWORD PTR [r10+rax]
    op xmm0, xmm4
    add rax, 16
    jnz round_loop
round_last:
    movdqu xmm4, XMMWORD PTR [r10]
    last xmm0, xmm4
ENDM

; xmm0-xmm1 = two blocks, xmm4 = round key. Clobbers rax.
AES_ROUNDS2 MACRO
    LOCAL round_loop, round_last
    movdqu xmm4, XMMWORD PTR [r10+r11-16]
    pxor xmm0, xmm4
    pxor xmm1, xmm4
    mov rax, r11
    test rax, rax
    jz round_last
round_loop:
    movdqu xmm4, XMMWORD PTR [r10+rax]
    aesenc xmm0, xmm4
    aesenc xmm1, xmm4
    add rax, 16
    jnz round_loop
round_last:
    movdqu xmm4, XMMWORD PTR [r10]
    aesenclast xmm0, xmm4
    aesenclast xmm1, xmm4
ENDM

AES_CLEAR MACRO
    pxor xmm0, xmm0
    pxor xmm1, xmm1
    pxor xmm2, xmm2
    pxor xmm3, xmm3
    pxor xmm4, xmm4
    pxor xmm5, xmm5
ENDM

; rdx = in, r8 = out, r9 = blocks
AES_ECB MACRO op, last
    LOCAL ecb_four, ecb_one, ecb_done
ecb_four:
    cmp r9, 4
    jb ecb_one
    movdqu xmm0, XMMWORD PTR [rdx]
    movdqu xmm1, XMMWORD PTR [rdx+16]
    movdqu xmm2, XMMWORD PTR [rdx+32]
    movdqu xmm3, XMMWORD PTR [rdx+48]
    AES_ROUNDS4 op, last
    movdqu XMMWORD PTR [r8], xmm0
    movdqu XMMWORD PTR [r8+16], xmm1
    movdqu XMMWORD PTR [r8+32], xmm2
    movdqu XMMWORD PTR [r8+48], xmm3
    add rdx, 64
    add r8, 64
    sub r9, 4
    jmp ecb_four
ecb_one:
    test r9, r9
    jz ecb_done
    movdqu xmm0, XMMWORD PTR [rdx]
    AES_ROUNDS1 op, last
    movdqu XMMWORD PTR [r8], xmm0
    add rdx, 16
    add r8, 16
    dec r9
    jmp ecb_one
ecb_done:
    AES_CLEAR
ENDM

; R8 = little-endian 128-bit counter, RSI:RDI = its low and high halves.
AES_CTR_BLOCK MACRO x
    add rsi, 1
    adc rdi, 0
    movq x, rsi
    movq xmm5, rdi
    punpcklqdq x, xmm5
ENDM

; int sharkssl_aes_hw_probe(void): 1 when CPUID reports AES-NI
PUBLIC sharkssl_aes_hw_probe
sharkssl_aes_hw_probe PROC FRAME
    push rbx
    .pushreg rbx
    .endprolog
    xor eax, eax
    cpuid
    xor edx, edx
    cmp eax, 1
    jb probe_done
    mov eax, 1
    xor ecx, ecx
    cpuid
    test ecx, 02000000h
    jz probe_no_aes
    and ecx, 01C000000h
    cmp ecx, 01C000000h
    jne probe_aes
    xor ecx, ecx
    xgetbv
    and eax, 6
    cmp eax, 6
    jne probe_aes
    mov BYTE PTR [aes_avx], 1
probe_aes:
    mov edx, 1
    jmp probe_done
probe_no_aes:
    xor edx, edx
probe_done:
    mov eax, edx
    pop rbx
    ret
sharkssl_aes_hw_probe ENDP

; void sharkssl_aes_hw_ecb_encrypt(const U32 *rk, U32 nr, const U8 *in, U8 *out, U32 blocks)
PUBLIC sharkssl_aes_hw_ecb_encrypt
ALIGN 16
sharkssl_aes_hw_ecb_encrypt PROC
    AES_SETUP rcx, edx
    mov rdx, r8
    mov r8, r9
    mov r9d, DWORD PTR [rsp+40]
    AES_ECB aesenc, aesenclast
    ret
sharkssl_aes_hw_ecb_encrypt ENDP

; void sharkssl_aes_hw_ecb_decrypt(const U32 *rk, U32 nr, const U8 *in, U8 *out, U32 blocks)
PUBLIC sharkssl_aes_hw_ecb_decrypt
ALIGN 16
sharkssl_aes_hw_ecb_decrypt PROC
    AES_SETUP rcx, edx
    mov rdx, r8
    mov r8, r9
    mov r9d, DWORD PTR [rsp+40]
    AES_ECB aesdec, aesdeclast
    ret
sharkssl_aes_hw_ecb_decrypt ENDP

; RCX = round keys, EDX = round count, R8 = IV, R9 = input.
; R10 = output, R11D = blocks. Fold the next plaintext and key zero
; into the current last round, keeping the dependency between blocks
; to the AES rounds. Recover the ciphertext in a separate register.
PUBLIC sharkssl_aes_hw_cbc_encrypt
ALIGN 16
sharkssl_aes_hw_cbc_encrypt PROC
    mov r11d, DWORD PTR [rsp+48]
    test r11d, r11d
    jz enc_return
    AES_ENTER
    mov r10, QWORD PTR [rsp+40]
    mov eax, edx
    shl eax, 4
    movdqu xmm0, XMMWORD PTR [r8]
    movdqu xmm3, XMMWORD PTR [r9]
    movdqu xmm5, XMMWORD PTR [rcx]
    movdqu xmm1, XMMWORD PTR [rcx+16]
    movdqu xmm2, XMMWORD PTR [rcx+rax]
    pxor xmm3, xmm5
    pxor xmm0, xmm3
enc_block:
    aesenc xmm0, xmm1
    FOR offkey, <32,48,64,80,96,112,128,144>
        movdqu xmm4, XMMWORD PTR [rcx+offkey]
        aesenc xmm0, xmm4
    ENDM
    cmp edx, 10
    je enc_last
    movdqu xmm4, XMMWORD PTR [rcx+160]
    aesenc xmm0, xmm4
    movdqu xmm4, XMMWORD PTR [rcx+176]
    aesenc xmm0, xmm4
    cmp edx, 12
    je enc_last
    movdqu xmm4, XMMWORD PTR [rcx+192]
    aesenc xmm0, xmm4
    movdqu xmm4, XMMWORD PTR [rcx+208]
    aesenc xmm0, xmm4
enc_last:
    dec r11d
    jz enc_final
    movdqu xmm3, XMMWORD PTR [r9+16]
    pxor xmm3, xmm5
    movdqa xmm4, xmm2
    pxor xmm4, xmm3
    aesenclast xmm0, xmm4
    pxor xmm3, xmm0
    movdqu XMMWORD PTR [r10], xmm3
    add r9, 16
    add r10, 16
    jmp enc_block
enc_final:
    aesenclast xmm0, xmm2
    movdqu XMMWORD PTR [r10], xmm0
    movdqu XMMWORD PTR [r8], xmm0
    AES_CLEAR
enc_return:
    ret
sharkssl_aes_hw_cbc_encrypt ENDP

; Share one unaligned key load across all active lanes.
AES_LANES MACRO op, lanes
    op xmm0, xmm4
IF lanes GE 2
    op xmm1, xmm4
ENDIF
IF lanes GE 4
    op xmm2, xmm4
    op xmm3, xmm4
ENDIF
IF lanes GE 6
    op xmm6, xmm4
    op xmm7, xmm4
ENDIF
IF lanes GE 8
    op xmm8, xmm4
    op xmm9, xmm4
ENDIF
IF lanes EQ 9
    op xmm10, xmm4
ENDIF
ENDM

AES_PARALLEL MACRO op, last, lanes
    LOCAL final_round
    movdqu xmm4, XMMWORD PTR [rcx]
    AES_LANES pxor, lanes
    FOR offkey, <16,32,48,64,80,96,112,128,144>
        movdqu xmm4, XMMWORD PTR [rcx+offkey]
        AES_LANES op, lanes
    ENDM
    movdqu xmm4, XMMWORD PTR [rcx+160]
    cmp edx, 10
    je final_round
    AES_LANES op, lanes
    movdqu xmm4, XMMWORD PTR [rcx+176]
    AES_LANES op, lanes
    movdqu xmm4, XMMWORD PTR [rcx+192]
    cmp edx, 12
    je final_round
    AES_LANES op, lanes
    movdqu xmm4, XMMWORD PTR [rcx+208]
    AES_LANES op, lanes
    movdqu xmm4, XMMWORD PTR [rcx+224]
final_round:
    AES_LANES last, lanes
ENDM

; For a partial group align the second half to the end of the input.
; Both halves read the original data before either stores. Duplicate
; lanes have identical chaining bytes or counters and write the same
; output, even for an in-place operation.
AES_LANE MACRO action, lane, pos
IFIDNI <action>, <load_input>
    movdqu lane, XMMWORD PTR [r9+pos]
ELSEIFIDNI <action>, <store_output>
    movdqu XMMWORD PTR [r10+pos], lane
ELSEIFIDNI <action>, <xor_input>
    movdqu xmm4, XMMWORD PTR [r9+pos]
    pxor lane, xmm4
ELSEIFIDNI <action>, <xor_chain>
    IFIDNI <lane>, <xmm0>
        pxor xmm0, xmm5
    ELSE
        movdqu xmm4, XMMWORD PTR [r9+pos-16]
        pxor lane, xmm4
    ENDIF
ELSE
    .ERR <Unknown AES lane action>
ENDIF
ENDM

AES_GROUP MACRO action, lanes
    AES_LANE action, xmm0, 0
IF lanes GE 2
    AES_LANE action, xmm1, 16
ENDIF
IF lanes EQ 4
    AES_LANE action, xmm2, rax
    AES_LANE action, xmm3, rax+16
ELSEIF lanes EQ 6
    AES_LANE action, xmm2, 32
    AES_LANE action, xmm3, rax
    AES_LANE action, xmm6, rax+16
    AES_LANE action, xmm7, rax+32
ELSEIF lanes EQ 9
    AES_LANE action, xmm2, 32
    AES_LANE action, xmm3, 48
    AES_LANE action, xmm6, 64
    AES_LANE action, xmm7, 80
    AES_LANE action, xmm8, 96
    AES_LANE action, xmm9, 112
    AES_LANE action, xmm10, 128
ELSEIF lanes EQ 8
    AES_LANE action, xmm2, 32
    AES_LANE action, xmm3, 48
    AES_LANE action, xmm6, rax
    AES_LANE action, xmm7, rax+16
    AES_LANE action, xmm8, rax+32
    AES_LANE action, xmm9, rax+48
ENDIF
ENDM

; RSI:RDI hold the low and high halves of the little-endian counter.
; The borrow for overlapping lanes, like the carry, is branchless.
AES_COUNTERS MACRO lanes
    LOCAL full_width
    AES_CTR_BLOCK xmm0
IF lanes GE 2
    AES_CTR_BLOCK xmm1
ENDIF
IF lanes EQ 8
    AES_CTR_BLOCK xmm2
    AES_CTR_BLOCK xmm3
    mov eax, 64
    cmp r11d, 8
    jae full_width
ENDIF
IF lanes GE 4
    mov eax, lanes
    sub eax, r11d
    sub rsi, rax
    sbb rdi, 0
    lea eax, [r11-lanes/2]
    shl eax, 4
full_width:
ENDIF
IF lanes EQ 4
    AES_CTR_BLOCK xmm2
    AES_CTR_BLOCK xmm3
ELSEIF lanes EQ 8
    AES_CTR_BLOCK xmm6
    AES_CTR_BLOCK xmm7
    AES_CTR_BLOCK xmm8
    AES_CTR_BLOCK xmm9
ENDIF
ENDM

AES_PROCESS MACRO isctr, lanes
IF isctr
    AES_COUNTERS lanes
    AES_PARALLEL aesenc, aesenclast, lanes
    AES_GROUP xor_input, lanes
ELSE
    IF lanes GE 4
        lea eax, [r11-lanes/2]
        shl eax, 4
    ENDIF
    AES_GROUP load_input, lanes
    AES_PARALLEL aesdec, aesdeclast, lanes
    AES_GROUP xor_chain, lanes
    IF lanes GE 4
        movdqu xmm5, XMMWORD PTR [r9+rax+8*lanes-16]
    ELSE
        movdqu xmm5, XMMWORD PTR [r9+16*lanes-16]
    ENDIF
ENDIF
    AES_GROUP store_output, lanes
ENDM

; The final one to four blocks use only volatile vector registers.
AES_TAIL MACRO isctr
    LOCAL single_lane, pair, finish
    cmp r11d, 2
    je pair
    jb single_lane
    AES_PROCESS isctr, 4
    jmp finish
single_lane:
    AES_PROCESS isctr, 1
    jmp finish
pair:
    AES_PROCESS isctr, 2
finish:
ENDM

; A partial group leaves a negative count, indicating that all valid
; blocks were consumed. Only positive remainders need a short tail.
AES_CTR_WIDE_LOOP MACRO
    LOCAL wide, finish
wide:
    AES_PROCESS 1, 8
    add r9, 128
    add r10, 128
    sub r11d, 8
    jbe finish
    cmp r11d, 4
    ja wide
finish:
ENDM

; The caller supplies four home slots above the return address. Use
; these for XMM8 and XMM9, keeping the local save area at 40 bytes.
AES_SAVE_WIDE MACRO home
    sub rsp, 40
    .allocstack 40
    movdqa XMMWORD PTR [rsp], xmm6
    .savexmm128 xmm6, 0
    movdqa XMMWORD PTR [rsp+16], xmm7
    .savexmm128 xmm7, 16
    movdqa XMMWORD PTR [rsp+home], xmm8
    .savexmm128 xmm8, home
    movdqa XMMWORD PTR [rsp+home+16], xmm9
    .savexmm128 xmm9, home+16
ENDM

AES_RESTORE_WIDE MACRO home
    movdqa xmm6, XMMWORD PTR [rsp]
    movdqa xmm7, XMMWORD PTR [rsp+16]
    movdqa xmm8, XMMWORD PTR [rsp+home]
    movdqa xmm9, XMMWORD PTR [rsp+home+16]
    add rsp, 40
ENDM

PUBLIC sharkssl_aes_hw_cbc_decrypt
ALIGN 16
sharkssl_aes_hw_cbc_decrypt PROC
    mov r11d, DWORD PTR [rsp+48]
    test r11d, r11d
    jz dec_return
    AES_ENTER
    mov r10, QWORD PTR [rsp+40]
    movdqu xmm5, XMMWORD PTR [r8]
    cmp r11d, 4
    jbe aes_dec_tail
    cmp r11d, 6
    ja aes_dec_wide
    jmp aes_dec_six
dec_return:
    ret
sharkssl_aes_hw_cbc_decrypt ENDP

ALIGN 16
aes_dec_tail PROC
    test r11d, r11d
    jle dec_store
    AES_TAIL 0
dec_store:
    movdqu XMMWORD PTR [r8], xmm5
    AES_CLEAR
    ret
aes_dec_tail ENDP

; Five or six blocks only need two nonvolatile registers.
ALIGN 16
aes_dec_six PROC FRAME
    sub rsp, 8
    .allocstack 8
    movdqa XMMWORD PTR [rsp+16], xmm6
    .savexmm128 xmm6, 16
    movdqa XMMWORD PTR [rsp+32], xmm7
    .savexmm128 xmm7, 32
    .endprolog
    AES_PROCESS 0, 6
    movdqu XMMWORD PTR [r8], xmm5
    AES_CLEAR
    movdqa xmm6, XMMWORD PTR [rsp+16]
    movdqa xmm7, XMMWORD PTR [rsp+32]
    add rsp, 8
    ret
aes_dec_six ENDP

ALIGN 16
aes_dec_wide PROC FRAME
    AES_SAVE_WIDE 48
    ; The output pointer and block count are now in R10 and R11D.
    ; Reuse their two eight-byte argument slots for the ninth lane.
    movdqa XMMWORD PTR [rsp+80], xmm10
    .savexmm128 xmm10, 80
    .endprolog
    cmp r11d, 9
    jb dec_partial
ALIGN 16
dec_loop:
    AES_GROUP load_input, 9
    AES_PARALLEL aesdec, aesdeclast, 9
    AES_GROUP xor_chain, 9
    movdqu xmm5, XMMWORD PTR [r9+128]
    AES_GROUP store_output, 9
    add r9, 144
    add r10, 144
    sub r11d, 9
    cmp r11d, 9
    jae dec_loop
    cmp r11d, 4
    jbe dec_finish
dec_partial:
    AES_PROCESS 0, 8
    xor r11d, r11d
dec_finish:
    movdqa xmm10, XMMWORD PTR [rsp+80]
    AES_RESTORE_WIDE 48
    jmp aes_dec_tail
aes_dec_wide ENDP

PUBLIC sharkssl_aes_hw_ctr
ALIGN 16
sharkssl_aes_hw_ctr PROC
    mov r11d, DWORD PTR [rsp+48]
    test r11d, r11d
    jz ctr_return
    AES_ENTER
    mov r10, QWORD PTR [rsp+40]
    cmp r11d, 4
    ja aes_ctr_wide
    jmp aes_ctr_tail
ctr_return:
    ret
sharkssl_aes_hw_ctr ENDP

ALIGN 16
aes_ctr_tail PROC FRAME
    push rsi
    .pushreg rsi
    mov QWORD PTR [rsp+16], rdi
    .savereg rdi, 16
    .endprolog
    mov rsi, QWORD PTR [r8]
    mov rdi, QWORD PTR [r8+8]
    AES_TAIL 1
    mov QWORD PTR [r8], rsi
    mov QWORD PTR [r8+8], rdi
    AES_CLEAR
    mov rdi, QWORD PTR [rsp+16]
    pop rsi
    ret
aes_ctr_tail ENDP

ALIGN 16
aes_ctr_wide PROC FRAME
    push rsi
    .pushreg rsi
    push rdi
    .pushreg rdi
    AES_SAVE_WIDE 64
    .endprolog
    mov rsi, QWORD PTR [r8]
    mov rdi, QWORD PTR [r8+8]
    AES_CTR_WIDE_LOOP
    mov QWORD PTR [r8], rsi
    mov QWORD PTR [r8+8], rdi
    test r11d, r11d
    jg ctr_remainder
    AES_CLEAR
    AES_RESTORE_WIDE 64
    pop rdi
    pop rsi
    ret
ctr_remainder:
    AES_RESTORE_WIDE 64
    pop rdi
    pop rsi
    jmp aes_ctr_tail
aes_ctr_wide ENDP

; CCM over complete blocks. rcx = state: the pending CBC-MAC block, then the
; counter block, whose last four bytes are a big-endian counter; rdx = in,
; r8 = out, the block count stays in its stack argument at [rsp+48]. Per
; block: increment the counter, encrypt the MAC block and the counter
; together, then out = in ^ E(counter) and MAC ^= the plaintext. xmm2 = the
; counter block with its counter bytes zeroed, r9d = counter.
AES_CCM MACRO dec
    LOCAL ccm_loop, ccm_done
    movdqu xmm0, XMMWORD PTR [rcx]
    movdqu xmm2, XMMWORD PTR [rcx+16]
    pslldq xmm2, 4
    psrldq xmm2, 4
    mov r9d, DWORD PTR [rcx+28]
    bswap r9d
ccm_loop:
    cmp DWORD PTR [rsp+48], 0
    je ccm_done
    add r9d, 1
    mov eax, r9d
    bswap eax
    movd xmm1, eax
    pslldq xmm1, 12
    por xmm1, xmm2
    AES_ROUNDS2
    movdqu xmm3, XMMWORD PTR [rdx]
    pxor xmm1, xmm3
IF dec
    pxor xmm0, xmm1
ELSE
    pxor xmm0, xmm3
ENDIF
    movdqu XMMWORD PTR [r8], xmm1
    add rdx, 16
    add r8, 16
    sub DWORD PTR [rsp+48], 1
    jmp ccm_loop
ccm_done:
    movdqu XMMWORD PTR [rcx], xmm0
    bswap r9d
    mov DWORD PTR [rcx+28], r9d
    AES_CLEAR
ENDM

; void sharkssl_aes_hw_ccm_encrypt(const U32 *rk, U32 nr, U8 state[32], const U8 *in, U8 *out, U32 blocks)
PUBLIC sharkssl_aes_hw_ccm_encrypt
ALIGN 16
sharkssl_aes_hw_ccm_encrypt PROC
    AES_SETUP rcx, edx
    mov rcx, r8
    mov rdx, r9
    mov r8, QWORD PTR [rsp+40]
    AES_CCM 0
    ret
sharkssl_aes_hw_ccm_encrypt ENDP

; void sharkssl_aes_hw_ccm_decrypt(const U32 *rk, U32 nr, U8 state[32], const U8 *in, U8 *out, U32 blocks)
; Reads each block before it writes it: in == out works.
PUBLIC sharkssl_aes_hw_ccm_decrypt
ALIGN 16
sharkssl_aes_hw_ccm_decrypt PROC
    AES_SETUP rcx, edx
    mov rcx, r8
    mov rdx, r9
    mov r8, QWORD PTR [rsp+40]
    AES_CCM 1
    ret
sharkssl_aes_hw_ccm_decrypt ENDP

END
