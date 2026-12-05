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
 *   $Id: SharkSslKeccak_ESP32S3.S 6880 2026-11-21 22:24:58Z gianluca $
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
 * ESP32-S3 LX7. SRC uses SAR to rotate a pair of 32-bit registers.
 * Only a2..a11 are clobbered, also valid for call0. The 64-byte frame
 * includes 40 bytes of parity, the end constant pointer and spill space. 
 */
#ifdef __XTENSA_EB__
#error SharkSslKeccak_ESP32S3.S requires little-endian Xtensa
#endif
.text
.align 4
.global sharkssl_keccak_f1600
.type sharkssl_keccak_f1600, @function
sharkssl_keccak_f1600:
#if defined(__XTENSA_CALL0_ABI__)
        addi a1, a1, -64
#elif defined(__XTENSA_WINDOWED_ABI__)
        entry a1, 64
#else
#error Unsupported Xtensa calling convention
#endif
        movi a4, 192
        add a4, a3, a4
        s32i a4, a1, 40
        movi a4, 200
        add a4, a2, a4
.Lkeccak_round:
        mov a5, a2
        mov a10, a1
        addi a11, a2, 40
.Lkeccak_parity:
        l32i a6, a5, 0
        l32i a7, a5, 40
        xor a6, a6, a7
        l32i a7, a5, 80
        xor a6, a6, a7
        l32i a7, a5, 120
        xor a6, a6, a7
        l32i a7, a5, 160
        xor a6, a6, a7
        s32i a6, a10, 0
        addi a10, a10, 4
        addi a5, a5, 4
        bne a5, a11, .Lkeccak_parity

.macro KAPPLY pos
        l32i a10, a2, (\pos)
        l32i a11, a2, (\pos+4)
        xor a10, a10, a8
        xor a11, a11, a9
        s32i a10, a2, (\pos)
        s32i a11, a2, (\pos+4)
.endm
.macro KTHETA pos, prev, next
        l32i a6, a1, (\next)
        l32i a7, a1, (\next+4)
        src a8, a6, a7
        src a9, a7, a6
        l32i a10, a1, (\prev)
        l32i a11, a1, (\prev+4)
        xor a8, a8, a10
        xor a9, a9, a11
        KAPPLY \pos
        KAPPLY (\pos+40)
        KAPPLY (\pos+80)
        KAPPLY (\pos+120)
        KAPPLY (\pos+160)
.endm
        ssai 31
        KTHETA 0, 32, 8
        KTHETA 8, 0, 16
        KTHETA 16, 8, 24
        KTHETA 24, 16, 32
        KTHETA 32, 24, 0

.macro KROT pos, bits, lowreg, highreg
        ssai (32-\bits)
        src a8, a6, a7
        src a9, a7, a6
        l32i a6, a2, \pos
        l32i a7, a2, (\pos+4)
        s32i \lowreg, a2, \pos
        s32i \highreg, a2, (\pos+4)
.endm
.macro KRHO pos, bits
        KROT \pos, \bits, a8, a9
.endm
.macro KRHO32 pos, bits
        KROT \pos, \bits, a9, a8
.endm
        l32i a6, a2, 8
        l32i a7, a2, 12
#include "../SharkSslKeccakRhoPi.inc"

.macro KCHI pos, lane, nb, nb2
        and a11, \nb, \nb2
        xor a11, a11, \nb2
        xor a11, a11, \lane
        s32i a11, a5, \pos
.endm
.macro KHALF pos
        l32i a6, a5, (\pos+0)
        l32i a7, a5, (\pos+8)
        l32i a8, a5, (\pos+16)
        l32i a9, a5, (\pos+24)
        l32i a10, a5, (\pos+32)
        KCHI (\pos+0), a6, a7, a8
        KCHI (\pos+8), a7, a8, a9
        KCHI (\pos+16), a8, a9, a10
        KCHI (\pos+24), a9, a10, a6
        KCHI (\pos+32), a10, a6, a7
.endm
        mov a5, a2
.Lkeccak_row:
        KHALF 0
        KHALF 4
        addi a5, a5, 40
        beq a5, a4, .Lkeccak_iota
        j .Lkeccak_row
.Lkeccak_iota:
        l32i a6, a3, 0
        l32i a7, a3, 4
        l32i a8, a2, 0
        l32i a9, a2, 4
        xor a8, a8, a6
        xor a9, a9, a7
        s32i a8, a2, 0
        s32i a9, a2, 4
        addi a3, a3, 8
        l32i a11, a1, 40
        beq a3, a11, .Lkeccak_done
        j .Lkeccak_round
.Lkeccak_done:
        movi a6, 0
        movi a7, 0
        movi a8, 0
        movi a9, 0
        movi a10, 0
        mov a5, a1
        addi a11, a1, 40
.Lkeccak_clear:
        s32i a6, a5, 0
        addi a5, a5, 4
        bne a5, a11, .Lkeccak_clear
#if defined(__XTENSA_CALL0_ABI__)
        addi a1, a1, 64
        ret
#else
        retw
#endif
.size sharkssl_keccak_f1600, .-sharkssl_keccak_f1600
.section .note.GNU-stack,"",@progbits
