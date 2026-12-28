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
 *   $Id: SharkSslAes_X64.S 7266 2026-12-28 09:56:55Z gianluca $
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

/* SharkSSL AES-NI block cipher for x86-64 ELF/GAS (System V ABI), the
 * SHARKSSL_OPTIMIZED_AES_ASM backend of SharkSslAesCtx: ECB, CBC, CTR, CCM.
 * The key expansion and CMAC chaining routines use the SysV ABI.
 *
 * rk holds the nr + 1 FIPS 197 round keys as bytes (a decryption context:
 * the keys of the equivalent inverse cipher), prepared by the AES constructor.
 * AES-NI and the loads and stores are constant time: no key or data value
 * selects an address or a branch. The round count is public. The XMM
 * registers that held keys or data are cleared on return. */
.intel_syntax noprefix
.text

/* r10 = rk + 16 * nr, r11 = 16 - 16 * nr. Clobbers rax. */
.macro AES_SETUP rk, nr32
    mov eax, \nr32
    shl rax, 4
    lea r10, [\rk+rax]
    neg rax
    add rax, 16
    mov r11, rax
.endm

/* rdi = schedule, esi = round count. */
.macro MODE_LANES op, n, key=xmm4
    \op xmm0, \key
.if \n >= 2
    \op xmm1, \key
.endif
.if \n >= 4
    \op xmm2, \key
    \op xmm3, \key
.endif
.if \n >= 8
    \op xmm6, \key
    \op xmm7, \key
    \op xmm8, \key
    \op xmm9, \key
.endif
.if \n == 14
    .irp i,10,11,12,13,14,15
        \op xmm\i, \key
    .endr
.endif
.endm

/* For eight lanes xmm10..15 contain the first six round keys.
 * The 14-lane CBC loop streams the entire key schedule instead. */
.macro MODE_ROUNDS op, last, n
.if \n == 8
    MODE_LANES pxor, 8, xmm10
    .irp i,11,12,13,14,15
        MODE_LANES \op, 8, xmm\i
    .endr
.else
    movdqu xmm4, [rdi]
    MODE_LANES pxor, \n
    .irp off,16,32,48,64,80
        movdqu xmm4, [rdi+\off]
        MODE_LANES \op, \n
    .endr
.endif
    .irp off,96,112,128,144
        movdqu xmm4, [rdi+\off]
        MODE_LANES \op, \n
    .endr
    movdqu xmm4, [rdi+160]
    cmp esi, 10
    je .Llast\@
    MODE_LANES \op, \n
    movdqu xmm4, [rdi+176]
    MODE_LANES \op, \n
    movdqu xmm4, [rdi+192]
    cmp esi, 12
    je .Llast\@
    MODE_LANES \op, \n
    movdqu xmm4, [rdi+208]
    MODE_LANES \op, \n
    movdqu xmm4, [rdi+224]
.Llast\@:
    MODE_LANES \last, \n
.endm

/* xmm0 = one block, xmm4 = round key. Clobbers rax. */
.macro AES_ROUNDS1 op, last
    movdqu xmm4, XMMWORD PTR [r10+r11-16]
    pxor xmm0, xmm4
    mov rax, r11
    test rax, rax
    jz 2f
1:
    movdqu xmm4, XMMWORD PTR [r10+rax]
    \op xmm0, xmm4
    add rax, 16
    jnz 1b
2:
    movdqu xmm4, XMMWORD PTR [r10]
    \last xmm0, xmm4
.endm

/* xmm0-xmm1 = two blocks, xmm4 = round key. Clobbers rax. */
.macro AES_ROUNDS2
    movdqu xmm4, XMMWORD PTR [r10+r11-16]
    pxor xmm0, xmm4
    pxor xmm1, xmm4
    mov rax, r11
    test rax, rax
    jz 2f
1:
    movdqu xmm4, XMMWORD PTR [r10+rax]
    aesenc xmm0, xmm4
    aesenc xmm1, xmm4
    add rax, 16
    jnz 1b
2:
    movdqu xmm4, XMMWORD PTR [r10]
    aesenclast xmm0, xmm4
    aesenclast xmm1, xmm4
.endm

.macro AES_CLEAR
    pxor xmm0, xmm0
    pxor xmm1, xmm1
    pxor xmm2, xmm2
    pxor xmm3, xmm3
    pxor xmm4, xmm4
    pxor xmm5, xmm5
.endm

/* rdx = in, r8 = out, r9 = blocks */
.macro AES_ECB op, last
3:
    cmp r9, 4
    jb 4f
    movdqu xmm0, XMMWORD PTR [rdx]
    movdqu xmm1, XMMWORD PTR [rdx+16]
    movdqu xmm2, XMMWORD PTR [rdx+32]
    movdqu xmm3, XMMWORD PTR [rdx+48]
    MODE_ROUNDS \op, \last, 4
    movdqu XMMWORD PTR [r8], xmm0
    movdqu XMMWORD PTR [r8+16], xmm1
    movdqu XMMWORD PTR [r8+32], xmm2
    movdqu XMMWORD PTR [r8+48], xmm3
    add rdx, 64
    add r8, 64
    sub r9, 4
    jmp 3b
4:
    test r9, r9
    jz 5f
    movdqu xmm0, XMMWORD PTR [rdx]
    AES_ROUNDS1 \op, \last
    movdqu XMMWORD PTR [r8], xmm0
    add rdx, 16
    add r8, 16
    dec r9
    jmp 4b
5:
    AES_CLEAR
.endm

/* The AES probe also records whether the OS saves XMM and YMM state.
 * This flag is zero until a successful probe. Concurrent initializers
 * publish the same byte. No AVX instruction runs on AES-NI-only CPUs. */
.bss
.Laes_avx:
    .byte 0
.text

/* Avoid a transition from a caller with live upper YMM halves to legacy
 * AES-NI. The upper halves are caller-saved under the System V ABI. */
.macro AES_ENTER
    cmp BYTE PTR [rip+.Laes_avx], 0
    je .Llegacy\@
    vzeroupper
.Llegacy\@:
.endm

/* int sharkssl_aes_hw_probe(void): 1 when CPUID reports AES-NI */
.globl sharkssl_aes_hw_probe
.type sharkssl_aes_hw_probe, @function
sharkssl_aes_hw_probe:
.cfi_startproc
    push rbx
.cfi_adjust_cfa_offset 8
.cfi_offset rbx, -16
    xor eax, eax
    cpuid
    xor edx, edx
    cmp eax, 1
    jb 1f
    mov eax, 1
    xor ecx, ecx
    cpuid
    test ecx, 1 << 25
    jz .Lno_aes
    and ecx, 0x1c000000        /* XSAVE, OSXSAVE, AVX */
    cmp ecx, 0x1c000000
    jne .Laes_ready
    xor ecx, ecx
    xgetbv
    and eax, 6
    cmp eax, 6
    jne .Laes_ready
    mov BYTE PTR [rip+.Laes_avx], 1
.Laes_ready:
    mov edx, 1
    jmp 1f
.Lno_aes:
    xor edx, edx
1:
    mov eax, edx
    pop rbx
.cfi_adjust_cfa_offset -8
.cfi_restore rbx
    ret
.cfi_endproc
.size sharkssl_aes_hw_probe, .-sharkssl_aes_hw_probe

/* void sharkssl_aes_hw_ecb_encrypt(const U32 *rk, U32 nr, const U8 *in, U8 *out, U32 blocks) */
.globl sharkssl_aes_hw_ecb_encrypt
.type sharkssl_aes_hw_ecb_encrypt, @function
.p2align 4
sharkssl_aes_hw_ecb_encrypt:
.cfi_startproc
    AES_SETUP rdi, esi
    mov r9d, r8d
    mov r8, rcx
    AES_ECB aesenc, aesenclast
    ret
.cfi_endproc
.size sharkssl_aes_hw_ecb_encrypt, .-sharkssl_aes_hw_ecb_encrypt

/* void sharkssl_aes_hw_ecb_decrypt(const U32 *rk, U32 nr, const U8 *in, U8 *out, U32 blocks) */
.globl sharkssl_aes_hw_ecb_decrypt
.type sharkssl_aes_hw_ecb_decrypt, @function
.p2align 4
sharkssl_aes_hw_ecb_decrypt:
.cfi_startproc
    AES_SETUP rdi, esi
    mov r9d, r8d
    mov r8, rcx
    AES_ECB aesdec, aesdeclast
    ret
.cfi_endproc
.size sharkssl_aes_hw_ecb_decrypt, .-sharkssl_aes_hw_ecb_decrypt

/* Prefix XOR of the four words, then the broadcast key schedule word. */
.macro AES_PREFIX dst
    movdqa xmm3, \dst
    pslldq xmm3, 4
    pxor \dst, xmm3
    movdqa xmm3, \dst
    pslldq xmm3, 8
    pxor \dst, xmm3
    pxor \dst, xmm2
.endm

/* AESENCLAST on four copies of the last word applies SubWord to each.
 * With identical columns ShiftRows has no effect. Rotate by one byte
 * before applying the public round constant to the low byte. */
.macro AES_NEXT dst, src, rotate
    pshufd xmm2, \src, 0xff
.if \rotate
    psrldq xmm2, 1
    pshufd xmm2, xmm2, 0
    aesenclast xmm2, xmm4
.else
    aesenclast xmm2, xmm5
.endif
    AES_PREFIX \dst
.endm

/* rdi = schedule, rsi = key, edx = 10 or 14 rounds, ecx = decrypt.
 * AES-192 retains the portable key schedule. No key material spills. */
.globl sharkssl_aes_hw_expand
.type sharkssl_aes_hw_expand, @function
.p2align 4
sharkssl_aes_hw_expand:
.cfi_startproc
    movdqu xmm0, [rsi]
    pxor xmm5, xmm5
    movdqu [rdi], xmm0
    lea r8, [rdi+16]
    mov eax, 1
    movd xmm4, eax
    pshufd xmm4, xmm4, 0
    cmp edx, 10
    jne .Lkey256
    mov eax, 8
.Lkey128_loop:
    AES_NEXT xmm0, xmm0, 1
    movdqu [r8], xmm0
    add r8, 16
    paddd xmm4, xmm4
    dec eax
    jnz .Lkey128_loop
    mov eax, 27
    movd xmm4, eax
    pshufd xmm4, xmm4, 0
    AES_NEXT xmm0, xmm0, 1
    movdqu [r8], xmm0
    paddd xmm4, xmm4
    AES_NEXT xmm0, xmm0, 1
    movdqu [r8+16], xmm0
    add r8, 32
    jmp .Lkey_end
.Lkey256:
    movdqu xmm1, [rsi+16]
    movdqu [r8], xmm1
    mov eax, 6
.Lkey256_loop:
    AES_NEXT xmm0, xmm1, 1
    movdqu [r8+16], xmm0
    AES_NEXT xmm1, xmm0, 0
    movdqu [r8+32], xmm1
    add r8, 32
    paddd xmm4, xmm4
    dec eax
    jnz .Lkey256_loop
    AES_NEXT xmm0, xmm1, 1
    movdqu [r8+16], xmm0
    add r8, 32
.Lkey_end:
    test ecx, ecx
    jz .Lkey_clear
    movdqu xmm1, [rdi]
    movdqu [rdi], xmm0
    movdqu [r8-16], xmm1
    sub r8, 32
    add rdi, 16
.Lkey_inverse:
    movdqu xmm0, [rdi]
    movdqu xmm1, [r8]
    aesimc xmm0, xmm0
    aesimc xmm1, xmm1
    movdqu [r8], xmm0
    movdqu [rdi], xmm1
    add rdi, 16
    sub r8, 16
    cmp rdi, r8
    jbe .Lkey_inverse
.Lkey_clear:
    AES_CLEAR
    ret
.cfi_endproc
.size sharkssl_aes_hw_expand, .-sharkssl_aes_hw_expand

/* Cache the common CBC and CMAC round keys in registers. For each non-final
 * block combine the next whitened plaintext with the last round key.
 * This removes the feedback XOR from the dependent AES operations.
 * Read the next input before storing the current ciphertext. */
.macro AES_CHAIN mac
    AES_ENTER
    test r9d, r9d
    jz .Lenc_return\@
    movdqu xmm0, [rdx]
    movdqu xmm11, [rcx]
    movdqu xmm10, [rdi]
    pxor xmm0, xmm11
    pxor xmm0, xmm10
    .irp i,1,2,3,4,5,6,7,8,9
        movdqu xmm\i, [rdi+16*\i]
    .endr
    mov eax, esi
    shl eax, 4
    movdqu xmm12, [rdi+rax]
.Lenc_rounds\@:
    .irp i,1,2,3,4,5,6,7,8,9
        aesenc xmm0, xmm\i
    .endr
    cmp esi, 10
    je .Lenc_last\@
    movdqu xmm11, [rdi+160]
    aesenc xmm0, xmm11
    movdqu xmm11, [rdi+176]
    aesenc xmm0, xmm11
    cmp esi, 12
    je .Lenc_last\@
    movdqu xmm11, [rdi+192]
    aesenc xmm0, xmm11
    movdqu xmm11, [rdi+208]
    aesenc xmm0, xmm11
.Lenc_last\@:
    dec r9d
    jz .Lenc_final\@
    movdqu xmm11, [rcx+16]
    pxor xmm11, xmm10
    movdqa xmm13, xmm12
    pxor xmm13, xmm11
    aesenclast xmm0, xmm13
    add rcx, 16
.if !\mac
    pxor xmm11, xmm0
    movdqu [r8], xmm11
    add r8, 16
.endif
    jmp .Lenc_rounds\@
.Lenc_final\@:
    aesenclast xmm0, xmm12
.if !\mac
    movdqu [r8], xmm0
.endif
    movdqu [rdx], xmm0
    .irp i,6,7,8,9,10,11,12,13
        pxor xmm\i, xmm\i
    .endr
    AES_CLEAR
.Lenc_return\@:
    ret
.endm

.globl sharkssl_aes_hw_cmac
.type sharkssl_aes_hw_cmac, @function
.p2align 4
sharkssl_aes_hw_cmac:
.cfi_startproc
    mov r9d, r8d
    AES_CHAIN 1
.cfi_endproc
.size sharkssl_aes_hw_cmac, .-sharkssl_aes_hw_cmac

.globl sharkssl_aes_hw_cbc_encrypt
.type sharkssl_aes_hw_cbc_encrypt, @function
.p2align 5
sharkssl_aes_hw_cbc_encrypt:
.cfi_startproc
    AES_CHAIN 0
.cfi_endproc
.size sharkssl_aes_hw_cbc_encrypt, .-sharkssl_aes_hw_cbc_encrypt

/* CTR preincrements the entire little-endian counter. ADD/ADC and
 * SUB/SBB propagate the carry without testing any counter bit. */
.macro MODE_CTR reg
    add r10, 1
    adc r11, 0
    movq \reg, r10
    movq xmm5, r11
    punpcklqdq \reg, xmm5
.endm

/* Both halves of a partial group read the original input before
 * storing. Any overlapping lanes compute identical bytes. */
.macro MODE_BLOCK op, reg, offset
.ifc \op,load
    movdqu \reg, [rcx+\offset]
.endif
.ifc \op,store
    movdqu [r8+\offset], \reg
.endif
.ifc \op,ctr
    MODE_CTR \reg
.endif
.ifc \op,mix
    movdqu xmm4, [rcx+\offset]
    pxor \reg, xmm4
.endif
.ifc \op,chain
.ifc \reg,xmm0
    pxor xmm0, xmm5
.else
    movdqu xmm4, [rcx+\offset-16]
    pxor \reg, xmm4
.endif
.endif
.endm

/* For a partial CTR group rewind the counter by the overlap.
 * RAX indexes the second half in bytes, including for in-place XOR. */
.macro MODE_HALF op, n
.ifc \op,ctr
.if \n == 8
    cmp r9d, 8
    jae .Lfull\@
.endif
    mov eax, \n
    sub eax, r9d
    sub r10, rax
    sbb r11, 0
.if \n == 8
    lea eax, [r9-4]
    shl eax, 4
.Lfull\@:
.else
    lea eax, [r9-2]
    shl eax, 4
.endif
.endif
.endm

.macro MODE_MAP op, n
    MODE_BLOCK \op, xmm0, 0
.if \n >= 2
    MODE_BLOCK \op, xmm1, 16
.endif
.if \n == 4
    MODE_HALF \op, 4
    MODE_BLOCK \op, xmm2, rax
    MODE_BLOCK \op, xmm3, rax+16
.elseif \n == 8
    MODE_BLOCK \op, xmm2, 32
    MODE_BLOCK \op, xmm3, 48
    MODE_HALF \op, 8
    MODE_BLOCK \op, xmm6, rax
    MODE_BLOCK \op, xmm7, rax+16
    MODE_BLOCK \op, xmm8, rax+32
    MODE_BLOCK \op, xmm9, rax+48
.endif
.endm

.macro MODE_GROUP ctr, n
.if \ctr
    MODE_MAP ctr, \n
    MODE_ROUNDS aesenc, aesenclast, \n
    MODE_MAP mix, \n
.else
    MODE_MAP load, \n
    MODE_ROUNDS aesdec, aesdeclast, \n
    MODE_MAP chain, \n
.if \n == 8
    movdqu xmm5, [rcx+rax+48]
.elseif \n == 4
    movdqu xmm5, [rcx+rax+16]
.else
    movdqu xmm5, [rcx+16*(\n-1)]
.endif
.endif
    MODE_MAP store, \n
.endm

/* CBC decryption can fill all fourteen data lanes. One register
 * holds the previous ciphertext and one holds the current round key.
 * Consume all chaining inputs before writing any plaintext. */
.macro MODE_LONG
    cmp r9d, 14
    jb .Lgroup\@
.p2align 5
.Llong\@:
    .irp i,0,1,2,3
        movdqu xmm\i, [rcx+16*\i]
    .endr
    .irp i,6,7,8,9,10,11,12,13,14,15
        movdqu xmm\i, [rcx+16*(\i-2)]
    .endr
    MODE_ROUNDS aesdec, aesdeclast, 14
    pxor xmm0, xmm5
    .irp i,1,2,3
        movdqu xmm4, [rcx+16*(\i-1)]
        pxor xmm\i, xmm4
    .endr
    .irp i,6,7,8,9,10,11,12,13,14,15
        movdqu xmm4, [rcx+16*(\i-3)]
        pxor xmm\i, xmm4
    .endr
    movdqu xmm5, [rcx+208]
    .irp i,0,1,2,3
        movdqu [r8+16*\i], xmm\i
    .endr
    .irp i,6,7,8,9,10,11,12,13,14,15
        movdqu [r8+16*(\i-2)], xmm\i
    .endr
    add rcx, 224
    add r8, 224
    sub r9d, 14
    cmp r9d, 14
    jae .Llong\@
    .irp i,6,7,8,9,10,11,12,13,14,15
        pxor xmm\i, xmm\i
    .endr
.Lgroup\@:
.endm

/* CBC decrypt and CTR arguments in the SysV ABI:
 * rdi = keys, esi = rounds, rdx = IV or counter, rcx = input,
 * r8 = output, r9d = blocks. All dispatch uses public lengths. */
.macro MODE_STREAM ctr
    test r9d, r9d
    jz .Ldone\@
.if \ctr
    mov r10, [rdx]
    mov r11, [rdx+8]
.else
    movdqu xmm5, [rdx]
    MODE_LONG
    test r9d, r9d
    jz .Lfinish\@
.endif
.Lgroup\@:
    cmp r9d, 4
    ja .Lwide\@
    cmp r9d, 2
    je .Lpair\@
    jb .Lsingle\@
.if !\ctr
    lea eax, [r9-2]
    shl eax, 4
.endif
    MODE_GROUP \ctr, 4
    jmp .Lfinish\@
.Lsingle\@:
    MODE_GROUP \ctr, 1
    jmp .Lfinish\@
.Lpair\@:
    MODE_GROUP \ctr, 2
    jmp .Lfinish\@
.Lwide\@:
    /* Keep the first six round keys across eight-block groups. */
    .irp i,10,11,12,13,14,15
        movdqu xmm\i, [rdi+16*(\i-10)]
    .endr
    mov eax, 64
.Lbatch\@:
.if !\ctr
    cmp r9d, 8
    jae .Lwide_full\@
    lea eax, [r9-4]
    shl eax, 4
.Lwide_full\@:
.endif
    MODE_GROUP \ctr, 8
    add rcx, 128
    add r8, 128
    sub r9d, 8
    jbe .Lclear\@
    cmp r9d, 4
    ja .Lbatch\@
.Lclear\@:
    .irp i,6,7,8,9,10,11,12,13,14,15
        pxor xmm\i, xmm\i
    .endr
    test r9d, r9d
    jg .Lgroup\@
.Lfinish\@:
.if \ctr
    mov [rdx], r10
    mov [rdx+8], r11
    xor r10d, r10d
    xor r11d, r11d
.else
    movdqu [rdx], xmm5
.endif
    AES_CLEAR
.Ldone\@:
    ret
.endm

.globl sharkssl_aes_hw_cbc_decrypt
.type sharkssl_aes_hw_cbc_decrypt, @function
.p2align 5
sharkssl_aes_hw_cbc_decrypt:
.cfi_startproc
    AES_ENTER
    MODE_STREAM 0
.cfi_endproc
.size sharkssl_aes_hw_cbc_decrypt, .-sharkssl_aes_hw_cbc_decrypt

.globl sharkssl_aes_hw_ctr
.type sharkssl_aes_hw_ctr, @function
.p2align 5
sharkssl_aes_hw_ctr:
.cfi_startproc
    AES_ENTER
    MODE_STREAM 1
.cfi_endproc
.size sharkssl_aes_hw_ctr, .-sharkssl_aes_hw_ctr

/* CCM over complete blocks. rcx = state: the pending CBC-MAC block, then the
 * counter block, whose last four bytes are a big-endian counter; rdx = in,
 * r8 = out, rsi = blocks. Per block: increment the counter, encrypt the MAC
 * block and the counter together, then out = in ^ E(counter) and MAC ^= the
 * plaintext. xmm2 = counter block with its counter bytes zeroed, r9d = counter. */
.macro AES_CCM dec
    movdqu xmm0, XMMWORD PTR [rcx]
    movdqu xmm2, XMMWORD PTR [rcx+16]
    pslldq xmm2, 4
    psrldq xmm2, 4
    mov r9d, DWORD PTR [rcx+28]
    bswap r9d
3:
    test rsi, rsi
    jz 4f
    add r9d, 1
    mov eax, r9d
    bswap eax
    movd xmm1, eax
    pslldq xmm1, 12
    por xmm1, xmm2
    AES_ROUNDS2
    movdqu xmm3, XMMWORD PTR [rdx]
    pxor xmm1, xmm3
.if \dec
    pxor xmm0, xmm1
.else
    pxor xmm0, xmm3
.endif
    movdqu XMMWORD PTR [r8], xmm1
    add rdx, 16
    add r8, 16
    dec rsi
    jmp 3b
4:
    movdqu XMMWORD PTR [rcx], xmm0
    bswap r9d
    mov DWORD PTR [rcx+28], r9d
    AES_CLEAR
.endm

/* void sharkssl_aes_hw_ccm_encrypt(const U32 *rk, U32 nr, U8 state[32], const U8 *in, U8 *out, U32 blocks) */
.globl sharkssl_aes_hw_ccm_encrypt
.type sharkssl_aes_hw_ccm_encrypt, @function
.p2align 4
sharkssl_aes_hw_ccm_encrypt:
.cfi_startproc
    AES_SETUP rdi, esi
    xchg rcx, rdx
    mov esi, r9d
    AES_CCM 0
    ret
.cfi_endproc
.size sharkssl_aes_hw_ccm_encrypt, .-sharkssl_aes_hw_ccm_encrypt

/* void sharkssl_aes_hw_ccm_decrypt(const U32 *rk, U32 nr, U8 state[32], const U8 *in, U8 *out, U32 blocks)
 * Reads each block before it writes it: in == out works. */
.globl sharkssl_aes_hw_ccm_decrypt
.type sharkssl_aes_hw_ccm_decrypt, @function
.p2align 4
sharkssl_aes_hw_ccm_decrypt:
.cfi_startproc
    AES_SETUP rdi, esi
    xchg rcx, rdx
    mov esi, r9d
    AES_CCM 1
    ret
.cfi_endproc
.size sharkssl_aes_hw_ccm_decrypt, .-sharkssl_aes_hw_ccm_decrypt

.section .note.GNU-stack,"",@progbits
