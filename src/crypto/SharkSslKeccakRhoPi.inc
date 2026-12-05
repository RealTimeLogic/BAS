; /**
;  *     ____             _________                __                _
;  *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
;  *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
;  *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
;  * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
;  *                                                       /____/
;  *
;  *                 SharkSSL Embedded SSL/TLS Stack
;  ****************************************************************************
;  *   PROGRAM MODULE
;  *
;  *   $Id: SharkSslKeccakRhoPi.inc 6880 2026-11-21 22:24:58Z gianluca $
;  *
;  *   COPYRIGHT:  Real Time Logic LLC, 2026
;  *
;  *   This software is copyrighted by and is the sole property of Real
;  *   Time Logic LLC.  All rights, title, ownership, or other interests in
;  *   the software remain the property of Real Time Logic LLC.  This
;  *   software may only be used in accordance with the terms and
;  *   conditions stipulated in the corresponding license agreement under
;  *   which the software has been supplied.  Any unauthorized use,
;  *   duplication, transmission, distribution, or disclosure of this
;  *   software is expressly forbidden.
;  *
;  *   This Copyright notice may not be removed or modified without prior
;  *   written consent of Real Time Logic LLC.
;  *
;  *   Real Time Logic LLC. reserves the right to modify this software
;  *   without notice.
;  *
;  *               http://www.realtimelogic.com
;  *               http://www.sharkssl.com
;  ****************************************************************************
;  *
;  */

; /**
;  * Keccak-f[1600] rho and pi visit the 24 non-origin lanes in one cycle.
;  * The caller starts with lane (1,0). Each entry saves the destination's
;  * old lane for the next step and writes the rotated current lane there.
;  * The first operand is the destination byte offset in the 200-byte state.
;  * KRHO rotates left by the second operand, KRHO32 by 32 plus that operand.
;  * Lane (0,0) stays in place and needs no rotation.
;  *
;  * This assembly include lives in src/crypto because the CPU backends
;  * share this exact sequence. Each includer defines KRHO and KRHO32
;  * for its own registers and instructions before expanding the list.
;  */
        KRHO     80, 1
        KRHO     56, 3
        KRHO     88, 6
        KRHO     136, 10
        KRHO     144, 15
        KRHO     24, 21
        KRHO     40, 28
        KRHO32   128, 4
        KRHO32   64, 13
        KRHO32   168, 23
        KRHO     192, 2
        KRHO     32, 14
        KRHO     120, 27
        KRHO32   184, 9
        KRHO32   152, 24
        KRHO     104, 8
        KRHO     96, 25
        KRHO32   16, 11
        KRHO32   160, 30
        KRHO     112, 18
        KRHO32   176, 7
        KRHO32   72, 29
        KRHO     48, 20
        KRHO32   8, 12
