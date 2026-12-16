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
;   $Id: SharkSslBigInt_X64.asm 7188 2026-12-14 20:49:18Z gianluca $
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
; /
; 
; 
; Original multiple-precision multiplication and Montgomery reduction from
; Handbook of Applied Cryptography, Algorithms 14.12 and 14.32:
; https://cacr.uwaterloo.ca/hac/about/chap14.pdf
; Instruction semantics: Intel 64 and IA-32 Architectures SDM, volume 2.
; No third-party implementation is used.
; 
; Arrays hold native U32 digits most significant first, radix 2^32.
; Lengths, pointer equality and buffer extents are public. The result must
; not overlap an input; the two multiplication inputs may be identical.
; MUL writes alen+blen words. REDC accepts 2*n+1 words containing T,
; 0<=T<mod*R, mod<R=2^(32*n), odd mod and mu=-mod^-1 modulo 2^32.
; Its canonical result occupies t[1..n]; t[0] and t[n+1..2*n] are zero.
; Leading zero digits and odd word counts are supported.
; 
; MUL uses paired U64 digits, with ROR32 translating native U32
; word order. MUL forms the full U128 product; product+digit+carry fits
; U128. Even REDC lifts mu by u64=u32*(2+mod_low64*u32) modulo 2^64.
; For odd REDC and unpaired words IMUL uses zero-extended operands,
; and product+digit+carry fits U64. In REDC, R8 holds a single
; carry bit for the next row. No intervening product reaches that digit.
; Subtraction always runs and CMOV selects the result without a secret
; branch or address. No division, optional CPU feature, SIMD state, call
; or dynamic stack allocation. CT assumes data-independent MUL/IMUL
; latency on the deployment processor; this is not an ISA guarantee.
; Working registers are cleared before saved registers are restored.
; These timing/cache properties do not provide power/EM resistance.
; /

; Win64 argument shims and unwind metadata; arithmetic core matches GNU.

OPTION CASEMAP:NONE
.code

save_regs MACRO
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
   push rdi
   .pushreg rdi
   push rsi
   .pushreg rsi
   .endprolog
ENDM

restore_regs MACRO
   xor eax, eax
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
   pop rsi
   pop rdi
   pop r15
   pop r14
   pop r13
   pop r12
   pop rbp
   pop rbx
   ret
ENDM


digit_product MACRO displ
   mov eax, DWORD PTR [rsi - 4 - displ]
   imul rax, r9
   mov edx, DWORD PTR [rdi - displ]
   add rax, rdx
   add rax, r10
   mov DWORD PTR [rdi - displ], eax
   shr rax, 32
   mov r10, rax
ENDM

digit_row MACRO
   LOCAL row_four, row_tail, row_one, row_carry
   xor r10d, r10d
   cmp ecx, 4
   jb row_tail
row_four:
   digit_product 0
   digit_product 4
   digit_product 8
   digit_product 12
   sub rsi, 16
   sub rdi, 16
   sub ecx, 4
   cmp ecx, 4
   jae row_four
row_tail:
   test ecx, ecx
   jz row_carry
row_one:
   digit_product 0
   sub rsi, 4
   sub rdi, 4
   dec ecx
   jnz row_one
row_carry:
ENDM

; The accumulator stays in U64 order across rows. Only the input
; pair needs a rotation in the inner loop.
pair_product MACRO displ
   mov rax, QWORD PTR [rsi - 8 - displ]
   ror rax, 32
   mul r9
   add rax, QWORD PTR [rdi - displ]
   adc rdx, 0
   add rax, r10
   adc rdx, 0
   mov QWORD PTR [rdi - displ], rax
   mov r10, rdx
ENDM

; Accumulate RCX pairs times R9. RDI then points to the next digit
; and R10 holds the carry.
pair_row MACRO
   LOCAL row_four, row_tail, row_one, row_done
   xor r10d, r10d
   cmp ecx, 4
   jb row_tail
row_four:
   pair_product 0
   pair_product 8
   pair_product 16
   pair_product 24
   sub rsi, 32
   sub rdi, 32
   sub ecx, 4
   cmp ecx, 4
   jae row_four
row_tail:
   test ecx, ecx
   jz row_done
row_one:
   pair_product 0
   sub rsi, 8
   sub rdi, 8
   dec ecx
   jnz row_one
row_done:
ENDM

swap_pair MACRO displ
   mov rax, QWORD PTR [rdi + displ]
   ror rax, 32
   mov QWORD PTR [rdi + displ], rax
ENDM

ALIGN 16
PUBLIC sharkssl_bigint_mul_x64
sharkssl_bigint_mul_x64 PROC FRAME
   save_regs
   mov rdi, rcx
   mov rsi, rdx
   mov rdx, r8
   mov ecx, r9d
   mov r8d, DWORD PTR [rsp + 104]
   mov r12, rdi
   mov ebp, ecx
   mov r15d, r8d
   lea r13, [rsi + rbp*4]
   lea r14, [rdx + r15*4]
   add ecx, r8d
   lea rbx, [rdi + rcx*4]
   test ebp, ebp
   jz L_mul_zero
   test r15d, r15d
   jnz L_mul_nonzero
L_mul_zero:
   xor eax, eax
   rep stosd
   jmp L_mul_done
L_mul_nonzero:
   xor r11d, r11d
   mov eax, ebp
   or eax, r15d
   test eax, 1
   jz L_mul_pair_start

; Put an odd length in B. If either operand is a single word,
; use it as the multiplier and skip the paired product.
   test r15d, 1
   jz L_mul_exchange
   cmp ebp, 1
   jne L_mul_odd
L_mul_exchange:
   xchg rbp, r15
   xchg r13, r14
L_mul_odd:
   add r12, 4
   cmp r15d, 1
   jne L_mul_save
   xor eax, eax
   rep stosd
   jmp L_mul_high_b
L_mul_save:
   mov r11d, r15d
   shl r11, 32
   or r11, rbp
   test ebp, 1
   jz L_mul_pair_start
   add r12, 4
L_mul_pair_start:
   shr ebp, 1
   shr r15d, 1
   lea r8d, [rbp + r15]
   mov rsi, r13
   mov ecx, ebp
   cmp ebp, r15d
   jne L_mul_first
   cmp r13, r14
   jne L_mul_first

; For a square, R8D = 0. The cross-products start at digit 1
; and leave both end digits zero. A single pair has no cross-products.
   xor r8d, r8d
   mov QWORD PTR [rbx - 8], 0
   mov QWORD PTR [r12], 0
   dec ecx
   jz L_square_add
   dec r15d
   sub rbx, 8
   sub rsi, 8

; The first row initializes the product. All later rows read only
; digits already written, including the carry of the previous row.
L_mul_first:
   sub r14, 8
   sub rbx, 8
   mov r9, QWORD PTR [r14]
   ror r9, 32
   mov rdi, rbx
   xor r10d, r10d
L_mul_first_pair:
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
   jnz L_mul_first_pair
   mov QWORD PTR [rdi], r10
   test r8d, r8d
   jz L_square_outer
   dec r15d
   jz L_mul_swap
L_mul_pair_outer:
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
   jnz L_mul_pair_outer
L_mul_swap:
   mov rdi, r12
   mov ecx, r8d
L_mul_pairs:
   swap_pair 0
   add rdi, 8
   dec ecx
   jnz L_mul_pairs
   test r11, r11
   jnz L_mul_high
   jmp L_mul_done

; For equal input pointers and lengths, form each cross-product once.
; Row j starts at digit 2*j+1 and stops at n+j-1. The next digit
; has not been written by any previous row and receives the carry.
L_square_outer:
   dec r15d
   jz L_square_double
   sub r14, 8
   sub rbx, 16
   mov r9, QWORD PTR [r14]
   ror r9, 32
   mov rdi, rbx
   mov rsi, r14
   mov ecx, r15d
   pair_row
   mov QWORD PTR [rdi], r10
   jmp L_square_outer

; Double the cross-products. LEA and DEC preserve CF.
L_square_double:
   lea rbx, [r12 + rbp*8]
   lea rbx, [rbx + rbp*8]
   mov rdi, rbx
   lea ecx, [rbp + rbp]
   clc
L_square_twice:
   mov rax, QWORD PTR [rdi - 8]
   adc rax, rax
   mov QWORD PTR [rdi - 8], rax
   lea rdi, [rdi - 8]
   dec ecx
   jnz L_square_twice

; Add the diagonal squares and put each pair back in U32 order.
L_square_add:
   xor r10d, r10d
L_square_diagonal:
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
   jnz L_square_diagonal
   test r11, r11
   jz L_mul_done
   mov r14, r13
   mov eax, r11d
   and eax, -2
   lea r13, [r13 + rax*4]

; R11 holds both word counts. A0 and B0 are the paired low words.
; Add the high word of A times B0, if present, then the high word
; of B times all of A. R13 points past A and R14 points to B0.
L_mul_high:
   mov ebp, r11d
   shr r11, 32
   test ebp, 1
   jz L_mul_high_b
   mov rax, rbp
   neg rax
   mov r9d, DWORD PTR [r13 + rax*4]
   lea ecx, [r11 - 1]
   lea rsi, [r14 + rcx*4]
   lea rdi, [r12 + rcx*4 - 4]
   digit_row
   mov DWORD PTR [rdi], r10d
   sub r12, 4
L_mul_high_b:
   mov r9d, DWORD PTR [r14 - 4]
   mov rsi, r13
   lea rdi, [r12 + rbp*4 - 4]
   mov ecx, ebp
   digit_row
   mov DWORD PTR [rdi], r10d
L_mul_done:
   restore_regs
sharkssl_bigint_mul_x64 ENDP

ALIGN 16
PUBLIC sharkssl_bigint_redc_x64
sharkssl_bigint_redc_x64 PROC FRAME
   save_regs
   mov rdi, rcx
   mov rsi, rdx
   mov edx, r8d
   mov ecx, r9d
   mov r12, rdi
   mov ebp, edx
   mov r15d, ecx
   mov r14d, edx
   lea r13, [rsi + rbp*4]
   lea rbx, [rdi + rbp*8]
   add rbx, 4
   xor r8d, r8d
   test ebp, ebp
   jz L_redc_done
   test ebp, 1
   jz L_redc_pair_start
L_redc_outer:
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
   jnz L_redc_outer
   add DWORD PTR [r12], r8d
   jmp L_redc_correct

; Convert the low half of T once. Each row introduces one more
; U64 digit at the high end. Convert that digit with its carry.
L_redc_pair_start:
   mov rax, QWORD PTR [r13 - 8]
   ror rax, 32
   imul rax, r15
   add rax, 2
   imul r15, rax
   shr ebp, 1
   shr r14d, 1
   lea rdi, [r12 + rbp*8 + 4]
   mov ecx, ebp
L_redc_low_pairs:
   swap_pair 0
   add rdi, 8
   dec ecx
   jnz L_redc_low_pairs
L_redc_pair_outer:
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
   jnz L_redc_pair_outer
   add DWORD PTR [r12], r8d
   lea rdi, [r12 + 4]
   mov ecx, ebp
   add ebp, ebp
L_redc_high_pairs:
   swap_pair 0
   add rdi, 8
   dec ecx
   jnz L_redc_high_pairs

; The low n words are now zero. Use them for the trial subtraction.
; The borrow from the extra word selects the result for all n words.
; Neither LEA nor DEC changes CF. Clear the scratch as we go.
L_redc_correct:
   lea rdi, [r12 + rbp*4]
   mov rsi, r13
   mov ecx, ebp
   clc
L_redc_subtract:
   mov eax, DWORD PTR [rdi]
   sbb eax, DWORD PTR [rsi - 4]
   mov DWORD PTR [rdi + rbp*4], eax
   lea rdi, [rdi - 4]
   lea rsi, [rsi - 4]
   dec ecx
   jnz L_redc_subtract
   mov eax, DWORD PTR [r12]
   sbb eax, 0
   mov DWORD PTR [r12], 0
   lea rdi, [r12 + rbp*4]
   mov ecx, ebp
L_redc_select:
   mov eax, DWORD PTR [rdi]
   cmovnc eax, DWORD PTR [rdi + rbp*4]
   mov DWORD PTR [rdi], eax
   mov DWORD PTR [rdi + rbp*4], 0
   lea rdi, [rdi - 4]
   dec ecx
   jnz L_redc_select
L_redc_done:
   restore_regs
sharkssl_bigint_redc_x64 ENDP


ALIGN 16
PUBLIC SharkSslBigInt_add
SharkSslBigInt_add PROC
   mov r8, QWORD PTR [rcx + 8]
   movzx r11d, WORD PTR [rcx + 16]
   mov r9, QWORD PTR [rdx + 8]
   movzx edx, WORD PTR [rdx + 16]
   mov ecx, r11d
   lea r8, [r8 + rcx*4 - 4]
   lea r9, [r9 + rdx*4 - 4]
   cmp edx, ecx
   cmova edx, ecx
; TEST clears CF. LEA, DEC and JRCXZ preserve it.
   sub ecx, edx
   mov r10d, ecx
   mov ecx, edx
   and ecx, 3
   shr edx, 2
   test edx, edx
   jz full_add_tail
full_add_four:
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
   jnz full_add_four
full_add_tail:
   jrcxz full_add_prefix
full_add_one:
   mov eax, DWORD PTR [r9]
   adc DWORD PTR [r8], eax
   lea r8, [r8 - 4]
   lea r9, [r9 - 4]
   dec ecx
   jnz full_add_one
full_add_prefix:
   mov ecx, r10d
   jrcxz full_add_done
full_add_carry:
   adc DWORD PTR [r8], 0
   lea r8, [r8 - 4]
   dec ecx
   jnz full_add_carry
full_add_done:
   sbb eax, eax
   neg eax
   xor ecx, ecx
   xor edx, edx
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   ret
SharkSslBigInt_add ENDP

ALIGN 16
PUBLIC SharkSslBigInt_sub
SharkSslBigInt_sub PROC
   mov r8, QWORD PTR [rcx + 8]
   movzx r11d, WORD PTR [rcx + 16]
   mov r9, QWORD PTR [rdx + 8]
   movzx edx, WORD PTR [rdx + 16]
   mov ecx, r11d
   lea r8, [r8 + rcx*4 - 4]
   lea r9, [r9 + rdx*4 - 4]
   cmp edx, ecx
   cmova edx, ecx
; TEST clears CF. LEA, DEC and JRCXZ preserve it.
   sub ecx, edx
   mov r10d, ecx
   mov ecx, edx
   and ecx, 3
   shr edx, 2
   test edx, edx
   jz full_sub_tail
full_sub_four:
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
   jnz full_sub_four
full_sub_tail:
   jrcxz full_sub_prefix
full_sub_one:
   mov eax, DWORD PTR [r9]
   sbb DWORD PTR [r8], eax
   lea r8, [r8 - 4]
   lea r9, [r9 - 4]
   dec ecx
   jnz full_sub_one
full_sub_prefix:
   mov ecx, r10d
   jrcxz full_sub_done
full_sub_carry:
   sbb DWORD PTR [r8], 0
   lea r8, [r8 - 4]
   dec ecx
   jnz full_sub_carry
full_sub_done:
   sbb eax, eax
   xor ecx, ecx
   xor edx, edx
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   ret
SharkSslBigInt_sub ENDP

ALIGN 16
PUBLIC SharkSslBigInt_shiftr
SharkSslBigInt_shiftr PROC
   mov r8, QWORD PTR [rcx + 8]
   movzx r11d, WORD PTR [rcx + 16]
   mov ecx, r11d
   xor r9d, r9d
   test ecx, ecx
   jz full_shiftr_done
full_shiftr_loop:
   mov eax, DWORD PTR [r8]
   mov edx, eax
   shl edx, 31
   shr eax, 1
   or eax, r9d
   mov DWORD PTR [r8], eax
   mov r9d, edx
   add r8, 4
   dec ecx
   jnz full_shiftr_loop
full_shiftr_done:
   xor eax, eax
   xor ecx, ecx
   xor edx, edx
   xor r8d, r8d
   xor r9d, r9d
   xor r10d, r10d
   xor r11d, r11d
   ret
SharkSslBigInt_shiftr ENDP

END
