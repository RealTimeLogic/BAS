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
 *   $Id: SharkSslBigInt_X64.S 7270 2026-12-28 15:24:18Z gianluca $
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

/**
 * Original multiple-precision multiplication and Montgomery reduction from
 * Handbook of Applied Cryptography, Algorithms 14.12 and 14.32:
 * https://cacr.uwaterloo.ca/hac/about/chap14.pdf
 * Instruction semantics: Intel 64 and IA-32 Architectures SDM, volume 2.
 * No third-party implementation is used.
 *
 * Arrays hold native U32 digits most significant first, radix 2^32.
 * Lengths, pointer equality and buffer extents are public. The result must
 * not overlap an input; the two multiplication inputs may be identical.
 * MUL writes alen+blen words. REDC accepts 2*n+1 words containing T,
 * 0<=T<mod*R, mod<R=2^(32*n), odd mod and mu=-mod^-1 modulo 2^32.
 * Its canonical result occupies t[1..n]; t[0] and t[n+1..2*n] are zero.
 * Leading zero digits and odd word counts are supported.
 *
 * MUL uses paired U64 digits, with ROR32 translating native U32
 * word order. MUL forms the full U128 product; product+digit+carry fits
 * U128. Even REDC lifts mu by u64=u32*(2+mod_low64*u32) modulo 2^64.
 * For odd REDC and unpaired words IMUL uses zero-extended operands,
 * and product+digit+carry fits U64. In REDC, R8 holds a single
 * carry bit for the next row. No intervening product reaches that digit.
 * Subtraction always runs and CMOV selects the result without a secret
 * branch or address. CPUID selects BMI2/ADX for long rows, the
 * diagonal squares and the final reduction. Timing resistance assumes
 * operand-independent integer multiply latency on the processor.
 * Working registers are cleared before saved registers are restored.
 * These timing/cache properties do not provide power/EM resistance.
 */
#if defined(__x86_64__) && defined(__ELF__) && !defined(__ILP32__)
.intel_syntax noprefix
.data
.Lbigint_adx: .byte 0
.text

/** Cache 1 for BMI2 and ADX, 2 for the baseline. */
.macro check_adx
   cmp BYTE PTR [rip + .Lbigint_adx], 0
   jne .Lchecked\@
   mov r10, rbx
   xor eax, eax
   cpuid
   cmp eax, 7
   jb .Lbaseline\@
   mov eax, 7
   xor ecx, ecx
   cpuid
   and ebx, 0x80100
   cmp ebx, 0x80100
   jne .Lbaseline\@
   mov BYTE PTR [rip + .Lbigint_adx], 1
   mov rbx, r10
   jmp .Lchecked\@
.Lbaseline\@:
   mov BYTE PTR [rip + .Lbigint_adx], 2
   mov rbx, r10
.Lchecked\@:
.endm

.macro save_regs
   push rbx
   .cfi_def_cfa_offset 16
   .cfi_offset rbx, -16
   push rbp
   .cfi_def_cfa_offset 24
   .cfi_offset rbp, -24
   push r12
   .cfi_def_cfa_offset 32
   .cfi_offset r12, -32
   push r13
   .cfi_def_cfa_offset 40
   .cfi_offset r13, -40
   push r14
   .cfi_def_cfa_offset 48
   .cfi_offset r14, -48
   push r15
   .cfi_def_cfa_offset 56
   .cfi_offset r15, -56
.endm

.macro restore_regs keep_eax=0
   .if !\keep_eax
   xor eax, eax
   .endif
   xor ecx, ecx
   xor edx, edx
   xor esi, esi
   xor edi, edi
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   xor ebx, ebx
   xor ebp, ebp
   xor r12d, r12d
   xor r13d, r13d
   xor r14d, r14d
   xor r15d, r15d
   pop r15
   .cfi_restore r15
   .cfi_def_cfa_offset 48
   pop r14
   .cfi_restore r14
   .cfi_def_cfa_offset 40
   pop r13
   .cfi_restore r13
   .cfi_def_cfa_offset 32
   pop r12
   .cfi_restore r12
   .cfi_def_cfa_offset 24
   pop rbp
   .cfi_restore rbp
   .cfi_def_cfa_offset 16
   pop rbx
   .cfi_restore rbx
   .cfi_def_cfa_offset 8
   ret
.endm

/** One radix-2^32 digit multiply/add, propagating its full U64 carry. */
.macro digit_product displ
   mov eax, DWORD PTR [rsi - 4 - \displ]
   imul rax, r9
   mov edx, DWORD PTR [rdi - \displ]
   add rax, rdx
   add rax, r10
   mov DWORD PTR [rdi - \displ], eax
   shr rax, 32
   mov r10, rax
.endm

.macro digit_row
   xor r10d, r10d
   cmp ecx, 4
   jb .Ldigit_tail\@
.Ldigit_four\@:
   digit_product 0
   digit_product 4
   digit_product 8
   digit_product 12
   sub rsi, 16
   sub rdi, 16
   sub ecx, 4
   cmp ecx, 4
   jae .Ldigit_four\@
.Ldigit_tail\@:
   test ecx, ecx
   jz .Ldigit_carry\@
.Ldigit_one\@:
   digit_product 0
   sub rsi, 4
   sub rdi, 4
   dec ecx
   jnz .Ldigit_one\@
.Ldigit_carry\@:
.endm

/**
 * The accumulator stays in U64 order across rows. Only the input
 * pair needs a rotation in the inner loop.
 */
.macro pair_adx displ, prev, high
   rorx rax, QWORD PTR [rsi - 8 - \displ], 32
   mulx \high, rax, rax
   adcx rax, \prev
   adox rax, QWORD PTR [rdi - \displ]
   mov QWORD PTR [rdi - \displ], rax
.endm

.macro pair_product displ
   mov rax, QWORD PTR [rsi - 8 - \displ]
   ror rax, 32
   mul r9
   add rax, QWORD PTR [rdi - \displ]
   adc rdx, 0
   add rax, r10
   adc rdx, 0
   mov QWORD PTR [rdi - \displ], rax
   mov r10, rdx
.endm

/**
 * Accumulate RCX pairs times R9. RDI then points to the next digit
 * and R10 holds the carry.
 */
.macro pair_row
   xor r10d, r10d
   cmp ecx, 8
   jb .Lrow_short\@
   cmp BYTE PTR [rip + .Lbigint_adx], 1
   jne .Lrow_short\@
   mov rdx, r9
.Lrow_eight\@:
   /* CF carries the previous high product, OF the accumulated digits. */
   xor eax, eax
   pair_adx 0, r10, r9
   pair_adx 8, r9, r10
   pair_adx 16, r10, r9
   pair_adx 24, r9, r10
   pair_adx 32, r10, r9
   pair_adx 40, r9, r10
   pair_adx 48, r10, r9
   pair_adx 56, r9, r10
   mov eax, 0
   adcx r10, rax
   adox r10, rax
   sub rsi, 64
   sub rdi, 64
   sub ecx, 8
   jz .Lrow_done\@
   cmp ecx, 8
   jae .Lrow_eight\@
   mov r9, rdx
.Lrow_short\@:
   cmp ecx, 4
   jb .Lrow_tail\@
.Lrow_four\@:
   pair_product 0
   pair_product 8
   pair_product 16
   pair_product 24
   sub rsi, 32
   sub rdi, 32
   sub ecx, 4
   cmp ecx, 4
   jae .Lrow_four\@
.Lrow_tail\@:
   test ecx, ecx
   jz .Lrow_done\@
.Lrow_one\@:
   pair_product 0
   sub rsi, 8
   sub rdi, 8
   dec ecx
   jnz .Lrow_one\@
.Lrow_done\@:
.endm

.macro swap_pair displ
   mov rax, QWORD PTR [rdi + \displ]
   ror rax, 32
   mov QWORD PTR [rdi + \displ], rax
.endm

.p2align 4
.globl sharkssl_bigint_mul_x64
.hidden sharkssl_bigint_mul_x64
.type sharkssl_bigint_mul_x64, @function
sharkssl_bigint_mul_x64:
   .cfi_startproc
   save_regs
   mov r12, rdi
   mov ebp, ecx
   mov r15d, r8d
   lea r13, [rsi + rbp*4]
   lea r14, [rdx + r15*4]
   add ecx, r8d
   lea rbx, [rdi + rcx*4]
   test ebp, ebp
   jz .Lmul_zero
   test r15d, r15d
   jnz .Lmul_nonzero
.Lmul_zero:
   xor eax, eax
   rep stosd
   jmp .Lmul_done
.Lmul_nonzero:
   xor r11d, r11d
   mov eax, ebp
   or eax, r15d
   test eax, 1
   jz .Lmul_pair_start

/**
 * Put an odd length in B. If either operand is a single word,
 * use it as the multiplier and skip the paired product.
 */
   test r15d, 1
   jz .Lmul_exchange
   cmp ebp, 1
   jne .Lmul_odd
.Lmul_exchange:
   xchg rbp, r15
   xchg r13, r14
.Lmul_odd:
   add r12, 4
   cmp r15d, 1
   jne .Lmul_save
   xor eax, eax
   rep stosd
   jmp .Lmul_high_b
.Lmul_save:
   mov r11d, r15d
   shl r11, 32
   or r11, rbp
   test ebp, 1
   jz .Lmul_pair_start
   add r12, 4
.Lmul_pair_start:
   check_adx
   shr ebp, 1
   shr r15d, 1
   lea r8d, [rbp + r15]
   mov rsi, r13
   mov ecx, ebp
   cmp ebp, r15d
   jne .Lmul_first
   cmp r13, r14
   jne .Lmul_first

/**
 * For a square, R8D = 0. The cross-products start at digit 1
 * and leave both end digits zero. A single pair has no cross-products.
 */
   xor r8d, r8d
   mov QWORD PTR [rbx - 8], 0
   mov QWORD PTR [r12], 0
   dec ecx
   jz .Lsquare_add
   dec r15d
   sub rbx, 8
   sub rsi, 8

/**
 * The first row initializes the product. All later rows read only
 * digits already written, including the carry of the previous row.
 */
.Lmul_first:
   sub r14, 8
   sub rbx, 8
   mov r9, QWORD PTR [r14]
   ror r9, 32
   mov rdi, rbx
   xor r10d, r10d
.Lmul_first_pair:
   mov rax, QWORD PTR [rsi - 8]
   ror rax, 32
   mul r9
   add rax, r10
   adc rdx, 0
   mov QWORD PTR [rdi], rax
   mov r10, rdx
   sub rsi, 8
   sub rdi, 8
   dec ecx
   jnz .Lmul_first_pair
   mov QWORD PTR [rdi], r10
   test r8d, r8d
   jz .Lsquare_outer
   dec r15d
   jz .Lmul_swap
.Lmul_pair_outer:
   mov r9, QWORD PTR [r14 - 8]
   ror r9, 32
   sub r14, 8
   sub rbx, 8
   mov rdi, rbx
   mov rsi, r13
   mov ecx, ebp
   pair_row
   mov QWORD PTR [rdi], r10
   dec r15d
   jnz .Lmul_pair_outer
.Lmul_swap:
   mov rdi, r12
   mov ecx, r8d
.Lmul_pairs:
   swap_pair 0
   add rdi, 8
   dec ecx
   jnz .Lmul_pairs
   test r11, r11
   jnz .Lmul_high
   jmp .Lmul_done

/**
 * For equal input pointers and lengths, form each cross-product once.
 * Row j starts at digit 2*j+1 and stops at n+j-1. The next digit
 * has not been written by any previous row and receives the carry.
 */
.Lsquare_outer:
   dec r15d
   jz .Lsquare_double
   sub r14, 8
   sub rbx, 16
   mov r9, QWORD PTR [r14]
   ror r9, 32
   mov rdi, rbx
   mov rsi, r14
   mov ecx, r15d
   pair_row
   mov QWORD PTR [rdi], r10
   jmp .Lsquare_outer

/** Double the cross-products. LEA and DEC preserve CF. */
.Lsquare_double:
   lea rbx, [r12 + rbp*8]
   lea rbx, [rbx + rbp*8]
   cmp BYTE PTR [rip + .Lbigint_adx], 1
   jne .Lsquare_plain

   /* CF doubles the cross-products. OF adds the diagonal squares. */
   mov ecx, ebp
   xor eax, eax
.Lsquare_adx:
   rorx rdx, QWORD PTR [r13 - 8], 32
   mulx r9, rax, rdx
   mov rdi, QWORD PTR [rbx - 8]
   mov rsi, QWORD PTR [rbx - 16]
   adcx rdi, rdi
   adox rdi, rax
   adcx rsi, rsi
   adox rsi, r9
   rorx rdi, rdi, 32
   rorx rsi, rsi, 32
   mov QWORD PTR [rbx - 8], rdi
   mov QWORD PTR [rbx - 16], rsi
   lea r13, [r13 - 8]
   lea rbx, [rbx - 16]
   lea rcx, [rcx - 1]
   jrcxz .Lsquare_finish
   jmp .Lsquare_adx
.Lsquare_plain:
   mov rdi, rbx
   lea ecx, [rbp + rbp]
   clc
.Lsquare_twice:
   mov rax, QWORD PTR [rdi - 8]
   adc rax, rax
   mov QWORD PTR [rdi - 8], rax
   lea rdi, [rdi - 8]
   dec ecx
   jnz .Lsquare_twice

/** Add the diagonal squares and put each pair back in U32 order. */
.Lsquare_add:
   xor r10d, r10d
.Lsquare_diagonal:
   mov rax, QWORD PTR [r13 - 8]
   ror rax, 32
   mul rax
   bt r10d, 0
   adc rax, QWORD PTR [rbx - 8]
   adc rdx, QWORD PTR [rbx - 16]
   setc r10b
   ror rax, 32
   ror rdx, 32
   mov QWORD PTR [rbx - 8], rax
   mov QWORD PTR [rbx - 16], rdx
   sub r13, 8
   sub rbx, 16
   dec ebp
   jnz .Lsquare_diagonal
.Lsquare_finish:
   test r11, r11
   jz .Lmul_done
   mov r14, r13
   mov eax, r11d
   and eax, -2
   lea r13, [r13 + rax*4]

/**
 * R11 holds both word counts. A0 and B0 are the paired low words.
 * Add the high word of A times B0, if present, then the high word
 * of B times all of A. R13 points past A and R14 points to B0.
 */
.Lmul_high:
   mov ebp, r11d
   shr r11, 32
   test ebp, 1
   jz .Lmul_high_b
   mov rax, rbp
   neg rax
   mov r9d, DWORD PTR [r13 + rax*4]
   lea ecx, [r11 - 1]
   lea rsi, [r14 + rcx*4]
   lea rdi, [r12 + rcx*4 - 4]
   digit_row
   mov DWORD PTR [rdi], r10d
   sub r12, 4
.Lmul_high_b:
   mov r9d, DWORD PTR [r14 - 4]
   mov rsi, r13
   lea rdi, [r12 + rbp*4 - 4]
   mov ecx, ebp
   digit_row
   mov DWORD PTR [rdi], r10d
.Lmul_done:
   restore_regs
   .cfi_endproc
.size sharkssl_bigint_mul_x64, .-sharkssl_bigint_mul_x64

.p2align 4
.globl sharkssl_bigint_redc_x64
.hidden sharkssl_bigint_redc_x64
.type sharkssl_bigint_redc_x64, @function
sharkssl_bigint_redc_x64:
   .cfi_startproc
   save_regs
   mov r12, rdi
   mov ebp, edx
   mov r15d, ecx
   mov r14d, edx
   lea r13, [rsi + rbp*4]
   lea rbx, [rdi + rbp*8]
   add rbx, 4
   xor r8d, r8d
   test ebp, ebp
   jz .Lredc_done
   test ebp, 1
   jz .Lredc_pair_start
.Lredc_outer:
   sub rbx, 4
   mov r9d, DWORD PTR [rbx]
   imul r9d, r15d
   mov rdi, rbx
   mov rsi, r13
   mov ecx, ebp
   digit_row
   bt r8d, 0
   adc DWORD PTR [rdi], r10d
   setc r8b
   dec r14d
   jnz .Lredc_outer
   add DWORD PTR [r12], r8d
   jmp .Lredc_correct

/**
 * Convert the low half of T once. Each row introduces one more
 * U64 digit at the high end. Convert that digit with its carry.
 */
.Lredc_pair_start:
   check_adx
   mov rax, QWORD PTR [r13 - 8]
   ror rax, 32
   imul rax, r15
   add rax, 2
   imul r15, rax
   shr ebp, 1
   shr r14d, 1
   lea rdi, [r12 + rbp*8 + 4]
   mov ecx, ebp
.Lredc_low_pairs:
   swap_pair 0
   add rdi, 8
   dec ecx
   jnz .Lredc_low_pairs
.Lredc_pair_outer:
   sub rbx, 8
   mov r9, QWORD PTR [rbx]
   imul r9, r15
   mov rdi, rbx
   mov rsi, r13
   mov ecx, ebp
   pair_row
   mov rax, QWORD PTR [rdi]
   ror rax, 32
   bt r8d, 0
   adc rax, r10
   setc r8b
   mov QWORD PTR [rdi], rax
   dec r14d
   jnz .Lredc_pair_outer
   add DWORD PTR [r12], r8d

   /* Subtract in U64 order. RORX and DEC preserve the borrow. */
   cmp BYTE PTR [rip + .Lbigint_adx], 1
   jne .Lredc_unpack
   lea rdi, [r12 + rbp*8 - 4]
   mov rsi, r13
   mov ecx, ebp
   clc
.Lredc_sub_pair:
   rorx rdx, QWORD PTR [rsi - 8], 32
   mov rax, QWORD PTR [rdi]
   sbb rax, rdx
   mov QWORD PTR [rdi + rbp*8], rax
   lea rdi, [rdi - 8]
   lea rsi, [rsi - 8]
   dec ecx
   jnz .Lredc_sub_pair
   mov eax, DWORD PTR [r12]
   sbb eax, 0
   mov DWORD PTR [r12], 0
   lea rdi, [r12 + 4]
   mov ecx, ebp
.Lredc_select_pair:
   mov rax, QWORD PTR [rdi]
   cmovnc rax, QWORD PTR [rdi + rbp*8]
   rorx rax, rax, 32
   mov QWORD PTR [rdi], rax
   mov QWORD PTR [rdi + rbp*8], 0
   lea rdi, [rdi + 8]
   dec ecx
   jnz .Lredc_select_pair
   jmp .Lredc_done
.Lredc_unpack:
   lea rdi, [r12 + 4]
   mov ecx, ebp
   add ebp, ebp
.Lredc_high_pairs:
   swap_pair 0
   add rdi, 8
   dec ecx
   jnz .Lredc_high_pairs

/**
 * The low n words are now zero. Use them for the trial subtraction.
 * The borrow from the extra word selects the result for all n words.
 * Neither LEA nor DEC changes CF. Clear the scratch as we go.
 */
.Lredc_correct:
   lea rdi, [r12 + rbp*4]
   mov rsi, r13
   mov ecx, ebp
   clc
.Lredc_subtract:
   mov eax, DWORD PTR [rdi]
   sbb eax, DWORD PTR [rsi - 4]
   mov DWORD PTR [rdi + rbp*4], eax
   lea rdi, [rdi - 4]
   lea rsi, [rsi - 4]
   dec ecx
   jnz .Lredc_subtract
   mov eax, DWORD PTR [r12]
   sbb eax, 0
   mov DWORD PTR [r12], 0
   lea rdi, [r12 + rbp*4]
   mov ecx, ebp
.Lredc_select:
   mov eax, DWORD PTR [rdi]
   cmovnc eax, DWORD PTR [rdi + rbp*4]
   mov DWORD PTR [rdi], eax
   mov DWORD PTR [rdi + rbp*4], 0
   lea rdi, [rdi - 4]
   dec ecx
   jnz .Lredc_select
.Lredc_done:
   restore_regs
   .cfi_endproc
.size sharkssl_bigint_redc_x64, .-sharkssl_bigint_redc_x64

/**
 * Combine multiplication and reduction for 16..128 U32 words in
 * groups of 16. Both operands have the width of the modulus. The
 * caller supplies n words of work and 2*n+1 words for the result.
 * Return zero without touching either buffer on CPUs without BMI2/ADX.
 *
 * R12 addresses the least significant U64 digit of the product.
 * R13 points past the packed operand. Each row leaves its carry in
 * the first unwritten digit. Keep U64 order until the final selection.
 * The bound on T and the result layout are the same as for REDC.
 */
.macro mont_step displ, prev, high
   mulx \high, rax, QWORD PTR [rsi - 8 - \displ]
   adcx rax, \prev
   adox rax, QWORD PTR [rdi - \displ]
   mov QWORD PTR [rdi - \displ], rax
.endm

/* Carry both chains across groups. LEA, JRCXZ and JMP preserve CF/OF. */
.macro mont_row
   xor r10d, r10d
   test ecx, 8
   jz .Lmont_sixteen\@
   .irp off,0,16,32,48
      mont_step \off, r10, r9
      mont_step (\off+8), r9, r10
   .endr
   lea rsi, [rsi - 64]
   lea rdi, [rdi - 64]
   lea ecx, [rcx - 8]
   jrcxz .Lmont_short\@
   jmp .Lmont_sixteen\@
.Lmont_short\@:
   jmp .Lmont_done\@
.Lmont_sixteen\@:
   .irp off,0,16,32,48,64,80,96,112
      mont_step \off, r10, r9
      mont_step (\off+8), r9, r10
   .endr
   lea rsi, [rsi - 128]
   lea rdi, [rdi - 128]
   lea ecx, [rcx - 16]
   jrcxz .Lmont_done\@
   jmp .Lmont_sixteen\@
.Lmont_done\@:
   mov eax, 0
   adcx r10, rax
   adox r10, rax
.endm

/**
 * Compute R^2 mod m only for a normalized PUBLIC verification modulus.
 * m and result use BigInt word order. The 2n-word scratch holds the
 * shifted remainder, initially (R-m)*R. The top bit of m is set, so
 * R-m < m. Each iteration of normalized long division advances one
 * radix-2^64 digit. The trial quotient is an upper bound and at most
 * two add-backs are necessary. DIV and the corrections use public
 * modulus data only. No signature, digest or private key is read.
 */
.p2align 4
.globl sharkssl_bigint_public_r2_x64
.hidden sharkssl_bigint_public_r2_x64
.type sharkssl_bigint_public_r2_x64, @function
sharkssl_bigint_public_r2_x64:
   .cfi_startproc
   save_regs
   mov r8d, edx
   mov rbx, rcx
   shr r8d, 1
   lea r12, [rbx + r8*8]
   mov rcx, r8
   clc
.Lr2_init:
   mov rax, QWORD PTR [rsi + rcx*8 - 8]
   movq xmm0, rax
   pshufd xmm0, xmm0, 0xb1
   movq rax, xmm0
   mov QWORD PTR [rdi + rcx*8 - 8], rax
   mov QWORD PTR [r12 + rcx*8 - 8], 0
   mov rdx, 0
   sbb rdx, rax
   mov QWORD PTR [rbx + rcx*8 - 8], rdx
   dec ecx
   jnz .Lr2_init
   pxor xmm0, xmm0
   mov r11, QWORD PTR [rdi]
.Lr2_next:
   mov rdx, QWORD PTR [rbx]
   mov rax, QWORD PTR [rbx + 8]
   mov r9, -1
   cmp rdx, r11
   jae .Lr2_max
   div r11
   mov r9, rax
.Lr2_max:
   mov rcx, r8
   xor r10d, r10d
.Lr2_mul:
   mov rax, r9
   mul QWORD PTR [rdi + rcx*8 - 8]
   add rax, r10
   adc rdx, 0
   sub QWORD PTR [rbx + rcx*8], rax
   adc rdx, 0
   mov r10, rdx
   dec ecx
   jnz .Lr2_mul
   mov rdx, QWORD PTR [rbx]
   sub rdx, r10
   jnc .Lr2_advance
.Lr2_fix:
   mov rcx, r8
   clc
.Lr2_add:
   mov rax, QWORD PTR [rdi + rcx*8 - 8]
   adc QWORD PTR [rbx + rcx*8], rax
   dec ecx
   jnz .Lr2_add
   adc rdx, 0
   jnz .Lr2_fix
.Lr2_advance:
   add rbx, 8
   cmp rbx, r12
   jne .Lr2_next
   mov ecx, r8d
.Lr2_out:
   mov rax, QWORD PTR [r12 + rcx*8 - 8]
   rol rax, 32
   mov QWORD PTR [rdi + rcx*8 - 8], rax
   dec ecx
   jnz .Lr2_out
   restore_regs
   .cfi_endproc
.size sharkssl_bigint_public_r2_x64, .-sharkssl_bigint_public_r2_x64

.p2align 4
.globl sharkssl_bigint_monpro_x64
.hidden sharkssl_bigint_monpro_x64
.type sharkssl_bigint_monpro_x64, @function
sharkssl_bigint_monpro_x64:
   .cfi_startproc
   save_regs
   mov r12, rdi
   mov r11, rsi
   mov r14, rdx
   mov r15, rcx
   mov ebp, r8d
   movd xmm4, r9d
   mov r13, QWORD PTR [rsp + 56]
   check_adx
   cmp BYTE PTR [rip + .Lbigint_adx], 1
   jne .Lmont_plain
   lea r12, [r12 + rbp*8 - 4]
   lea r13, [r13 + rbp*4]
   lea r14, [r14 + rbp*4]
   lea r15, [r15 + rbp*4]
   lea r11, [r11 + rbp*4]
   shr ebp, 1
   mov rbx, r12

   /* Pack the multiplicand and zero the low half of the product. */
   mov ecx, ebp
   pxor xmm1, xmm1
   neg rcx
.Lmont_pack:
   movdqu xmm0, XMMWORD PTR [r11 + rcx*8]
   pshufd xmm0, xmm0, 0xb1
   movdqu XMMWORD PTR [r13 + rcx*8], xmm0
   movdqu XMMWORD PTR [r12 + rcx*8 + 8], xmm1
   add rcx, 2
   jnz .Lmont_pack
   mov r8d, ebp
   cmp r11, r14
   je .Lmont_square
.Lmont_mul:
   rorx rdx, QWORD PTR [r14 - 8], 32
   mov rdi, rbx
   mov rsi, r13
   mov ecx, ebp
   mont_row
   mov QWORD PTR [rdi], r10
   sub rbx, 8
   sub r14, 8
   dec r8d
   jnz .Lmont_mul
   jmp .Lmont_reduce

   /* Each row starts just above the diagonal. */
.Lmont_square:
   sub rbx, 8
   mov r11, r13
   dec r8d
.Lmont_cross:
   sub r11, 8
   mov rdx, QWORD PTR [r11]
   mov rsi, r11
   mov rdi, rbx
   mov ecx, r8d
   xor r10d, r10d
   test ecx, 1
   jz .Lmont_even
   mulx r10, rax, QWORD PTR [rsi - 8]
   add QWORD PTR [rdi], rax
   adc r10, 0
   sub rsi, 8
   sub rdi, 8
.Lmont_even:
   test ecx, 2
   jz .Lmont_four
   mont_step 0, r10, r9
   mont_step 8, r9, r10
   mov eax, 0
   adcx r10, rax
   adox r10, rax
   sub rsi, 16
   sub rdi, 16
.Lmont_four:
   shr ecx, 2
   jz .Lmont_store
   test ecx, 1
   jz .Lmont_loop
   .irp off,0,16
      mont_step \off, r10, r9
      mont_step (\off+8), r9, r10
   .endr
   lea rsi, [rsi - 32]
   lea rdi, [rdi - 32]
   lea ecx, [rcx - 1]
   jrcxz .Lmont_last
   jmp .Lmont_loop
.Lmont_last:
   jmp .Lmont_carry
.Lmont_loop:
   .irp off,0,16,32,48
      mont_step \off, r10, r9
      mont_step (\off+8), r9, r10
   .endr
   lea rsi, [rsi - 64]
   lea rdi, [rdi - 64]
   lea ecx, [rcx - 2]
   jrcxz .Lmont_carry
   jmp .Lmont_loop
.Lmont_carry:
   mov eax, 0
   adcx r10, rax
   adox r10, rax
.Lmont_store:
   mov QWORD PTR [rdi], r10
   sub rbx, 16
   dec r8d
   jnz .Lmont_cross
   mov QWORD PTR [rbx], 0
   mov rbx, r12
   mov rsi, r13
   mov ecx, ebp
   xor eax, eax
.Lmont_diag:
   .irp off,0,8,16,24
      mov rdx, QWORD PTR [rsi - 8 - \off]
      mulx r9, rax, rdx
      mov rdi, QWORD PTR [rbx - 2*\off]
      mov r10, QWORD PTR [rbx - 2*\off - 8]
      adcx rdi, rdi
      adox rdi, rax
      adcx r10, r10
      adox r10, r9
      mov QWORD PTR [rbx - 2*\off], rdi
      mov QWORD PTR [rbx - 2*\off - 8], r10
   .endr
   lea rsi, [rsi - 32]
   lea rbx, [rbx - 64]
   lea rcx, [rcx - 4]
   jrcxz .Lmont_reduce
   jmp .Lmont_diag

   /* Reuse the same work area for the modulus. */
.Lmont_reduce:
   mov ecx, ebp
   neg rcx
.Lmont_mod:
   movdqu xmm0, XMMWORD PTR [r15 + rcx*8]
   pshufd xmm0, xmm0, 0xb1
   movdqu XMMWORD PTR [r13 + rcx*8], xmm0
   add rcx, 2
   jnz .Lmont_mod
   movd r15d, xmm4
   mov rax, QWORD PTR [r13 - 8]
   imul rax, r15
   add rax, 2
   imul r15, rax
   xor r11d, r11d
   mov rbx, r12
   mov r8d, ebp
.Lmont_outer:
   mov rdx, QWORD PTR [rbx]
   imul rdx, r15
   mov rdi, rbx
   mov rsi, r13
   mov ecx, ebp
   mont_row
   bt r11d, 0
   adc QWORD PTR [rdi], r10
   setc r11b
   sub rbx, 8
   dec r8d
   jnz .Lmont_outer

   /* Save the trial subtraction in the low half. Clear work as we go. */
   mov rdi, rbx
   mov rsi, r13
   mov rcx, rbp
   clc
.Lmont_sub:
   mov rax, QWORD PTR [rdi]
   sbb rax, QWORD PTR [rsi - 8]
   mov QWORD PTR [rdi + rbp*8], rax
   mov QWORD PTR [rsi - 8], 0
   lea rsi, [rsi - 8]
   lea rdi, [rdi - 8]
   dec ecx
   jnz .Lmont_sub
   sbb r11d, 0
   mov DWORD PTR [rdi + 4], 0
   mov ecx, ebp
.Lmont_select:
   mov rax, QWORD PTR [rbx]
   cmovnc rax, QWORD PTR [rbx + rbp*8]
   rorx rax, rax, 32
   mov QWORD PTR [rbx], rax
   mov QWORD PTR [rbx + rbp*8], 0
   lea rbx, [rbx - 8]
   dec ecx
   jnz .Lmont_select
   pxor xmm0, xmm0
   pxor xmm4, xmm4
   mov eax, 1
   jmp .Lmont_end
.Lmont_plain:
   pxor xmm4, xmm4
   xor eax, eax
.Lmont_end:
   restore_regs 1
   .cfi_endproc
.size sharkssl_bigint_monpro_x64, .-sharkssl_bigint_monpro_x64

.p2align 4
.globl SharkSslBigInt_add
.hidden SharkSslBigInt_add
.type SharkSslBigInt_add, @function
SharkSslBigInt_add:
   .cfi_startproc
   mov r8, QWORD PTR [rdi + 8]
   movzx r11d, WORD PTR [rdi + 16]
   mov r9, QWORD PTR [rsi + 8]
   movzx edx, WORD PTR [rsi + 16]
   mov ecx, r11d
   lea r8, [r8 + rcx*4 - 4]
   lea r9, [r9 + rdx*4 - 4]
   cmp edx, ecx
   cmova edx, ecx
/** TEST clears CF. LEA, DEC and JRCXZ preserve it. */
   sub ecx, edx
   mov r10d, ecx
   mov ecx, edx
   and ecx, 3
   shr edx, 2
   test edx, edx
   jz .Lfull_add_tail
.Lfull_add_four:
   mov eax, DWORD PTR [r9]
   adc DWORD PTR [r8], eax
   mov eax, DWORD PTR [r9 - 4]
   adc DWORD PTR [r8 - 4], eax
   mov eax, DWORD PTR [r9 - 8]
   adc DWORD PTR [r8 - 8], eax
   mov eax, DWORD PTR [r9 - 12]
   adc DWORD PTR [r8 - 12], eax
   lea r8, [r8 - 16]
   lea r9, [r9 - 16]
   dec edx
   jnz .Lfull_add_four
.Lfull_add_tail:
   jrcxz .Lfull_add_prefix
.Lfull_add_one:
   mov eax, DWORD PTR [r9]
   adc DWORD PTR [r8], eax
   lea r8, [r8 - 4]
   lea r9, [r9 - 4]
   dec ecx
   jnz .Lfull_add_one
.Lfull_add_prefix:
   mov ecx, r10d
   jrcxz .Lfull_add_done
.Lfull_add_carry:
   adc DWORD PTR [r8], 0
   lea r8, [r8 - 4]
   dec ecx
   jnz .Lfull_add_carry
.Lfull_add_done:
   sbb eax, eax
   neg eax
   xor ecx, ecx
   xor edx, edx
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   ret
   .cfi_endproc
.size SharkSslBigInt_add, .-SharkSslBigInt_add

.p2align 4
.globl SharkSslBigInt_sub
.hidden SharkSslBigInt_sub
.type SharkSslBigInt_sub, @function
SharkSslBigInt_sub:
   .cfi_startproc
   mov r8, QWORD PTR [rdi + 8]
   movzx r11d, WORD PTR [rdi + 16]
   mov r9, QWORD PTR [rsi + 8]
   movzx edx, WORD PTR [rsi + 16]
   mov ecx, r11d
   lea r8, [r8 + rcx*4 - 4]
   lea r9, [r9 + rdx*4 - 4]
   cmp edx, ecx
   cmova edx, ecx
/** TEST clears CF. LEA, DEC and JRCXZ preserve it. */
   sub ecx, edx
   mov r10d, ecx
   mov ecx, edx
   and ecx, 3
   shr edx, 2
   test edx, edx
   jz .Lfull_sub_tail
.Lfull_sub_four:
   mov eax, DWORD PTR [r9]
   sbb DWORD PTR [r8], eax
   mov eax, DWORD PTR [r9 - 4]
   sbb DWORD PTR [r8 - 4], eax
   mov eax, DWORD PTR [r9 - 8]
   sbb DWORD PTR [r8 - 8], eax
   mov eax, DWORD PTR [r9 - 12]
   sbb DWORD PTR [r8 - 12], eax
   lea r8, [r8 - 16]
   lea r9, [r9 - 16]
   dec edx
   jnz .Lfull_sub_four
.Lfull_sub_tail:
   jrcxz .Lfull_sub_prefix
.Lfull_sub_one:
   mov eax, DWORD PTR [r9]
   sbb DWORD PTR [r8], eax
   lea r8, [r8 - 4]
   lea r9, [r9 - 4]
   dec ecx
   jnz .Lfull_sub_one
.Lfull_sub_prefix:
   mov ecx, r10d
   jrcxz .Lfull_sub_done
.Lfull_sub_carry:
   sbb DWORD PTR [r8], 0
   lea r8, [r8 - 4]
   dec ecx
   jnz .Lfull_sub_carry
.Lfull_sub_done:
   sbb eax, eax
   xor ecx, ecx
   xor edx, edx
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   ret
   .cfi_endproc
.size SharkSslBigInt_sub, .-SharkSslBigInt_sub

.p2align 4
.globl SharkSslBigInt_shiftr
.hidden SharkSslBigInt_shiftr
.type SharkSslBigInt_shiftr, @function
SharkSslBigInt_shiftr:
   .cfi_startproc
   mov r8, QWORD PTR [rdi + 8]
   movzx r11d, WORD PTR [rdi + 16]
   mov ecx, r11d
   xor r9d, r9d
   test ecx, ecx
   jz .Lfull_shiftr_done
.Lfull_shiftr_loop:
   mov eax, DWORD PTR [r8]
   mov edx, eax
   shl edx, 31
   shr eax, 1
   or eax, r9d
   mov DWORD PTR [r8], eax
   mov r9d, edx
   add r8, 4
   dec ecx
   jnz .Lfull_shiftr_loop
.Lfull_shiftr_done:
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   ret
   .cfi_endproc
.size SharkSslBigInt_shiftr, .-SharkSslBigInt_shiftr

#endif
.section .note.GNU-stack,"",@progbits
