/*
 **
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
 *   $Id: SharkSslSha256_ARM64.S 7192 2026-12-14 21:46:56Z gianluca $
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
 *
 */

#include "../../../inc/SharkSSL_cfg.h"
#if !defined(__aarch64__) || defined(__AARCH64EB__) || !defined(__LP64__)
#error "Requires little-endian AArch64 LP64"
#endif
.text
.arch armv8-a+crypto
#if (SHARKSSL_USE_SHA_256 && SHARKSSL_ARM64_SHA256_INTRINSICS && (!SHARKSSL_PSA_CONSUMER))
/**
 * x0 ctx (state at offset 8), x1 data, x2 round constants, w3 blocks (> 0).
 * Keep the chaining words in v0/v1 and the first 56 constants in v18-v31.
 * Only v0-v7 and v16/v17 hold message or state data. Clear them on return.
 */
.macro SHA4 w, k
    add v16.4s, \k\().4s, \w\().4s
    mov v17.16b, v0.16b
    sha256h q0, q1, v16.4s
    sha256h2 q1, q17, v16.4s
.endm

.macro SCHED a, b, c, d
    sha256su0 \a\().4s, \b\().4s
    sha256su1 \a\().4s, \c\().4s, \d\().4s
.endm

.p2align 4
.global SharkSslSha256Ctx_processBlocks_arm64
.hidden SharkSslSha256Ctx_processBlocks_arm64
.type SharkSslSha256Ctx_processBlocks_arm64, %function
SharkSslSha256Ctx_processBlocks_arm64:
.cfi_startproc
    add x0, x0, #8
    ldp q0, q1, [x0]
    ldp q18, q19, [x2]
    ldp q20, q21, [x2, #32]
    ldp q22, q23, [x2, #64]
    ldp q24, q25, [x2, #96]
    ldp q26, q27, [x2, #128]
    ldp q28, q29, [x2, #160]
    ldp q30, q31, [x2, #192]
.Lsha256_block:
    ldp q4, q5, [x1], #32
    ldp q6, q7, [x1], #32
    mov v2.16b, v0.16b
    mov v3.16b, v1.16b
    rev32 v4.16b, v4.16b
    rev32 v5.16b, v5.16b
    rev32 v6.16b, v6.16b
    rev32 v7.16b, v7.16b
    SHA4 v4, v18
    SCHED v4, v5, v6, v7
    SHA4 v5, v19
    SCHED v5, v6, v7, v4
    SHA4 v6, v20
    SCHED v6, v7, v4, v5
    SHA4 v7, v21
    SCHED v7, v4, v5, v6
    SHA4 v4, v22
    SCHED v4, v5, v6, v7
    SHA4 v5, v23
    SCHED v5, v6, v7, v4
    SHA4 v6, v24
    SCHED v6, v7, v4, v5
    SHA4 v7, v25
    SCHED v7, v4, v5, v6
    SHA4 v4, v26
    SCHED v4, v5, v6, v7
    SHA4 v5, v27
    SCHED v5, v6, v7, v4
    SHA4 v6, v28
    SCHED v6, v7, v4, v5
    SHA4 v7, v29
    SCHED v7, v4, v5, v6
    SHA4 v4, v30
    SHA4 v5, v31
    ldp q4, q5, [x2, #224]
    SHA4 v6, v4
    SHA4 v7, v5
    add v0.4s, v0.4s, v2.4s
    add v1.4s, v1.4s, v3.4s
    subs w3, w3, #1
    b.ne .Lsha256_block
    stp q0, q1, [x0]
    movi v0.16b, #0
    movi v1.16b, #0
    movi v2.16b, #0
    movi v3.16b, #0
    movi v4.16b, #0
    movi v5.16b, #0
    movi v6.16b, #0
    movi v7.16b, #0
    movi v16.16b, #0
    movi v17.16b, #0
    ret
.cfi_endproc
.size SharkSslSha256Ctx_processBlocks_arm64, .-SharkSslSha256Ctx_processBlocks_arm64
#endif
.section .note.GNU-stack,"",%progbits
