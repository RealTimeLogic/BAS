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
;  *   $Id: SharkSslMLKEMRoots.inc 6880 2026-11-21 22:24:58Z gianluca $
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
;  * Entry i is 17^BitRev7(i) modulo 3329. The forward NTT starts at
;  * index 1, the inverse starts at 127, and base products use 64..127
;  * with alternating signs. Entry 0 keeps the table directly indexable.
;  * Each assembler defines MLK_ROOT for its data directive and encoding.
;  * The scalar kernels use 16-bit residues. IAR M4 emits the 32-bit
;  * scaled twiddles consumed by the packed DSP instructions.
;  */
        MLK_ROOT(1)
        MLK_ROOT(1729)
        MLK_ROOT(2580)
        MLK_ROOT(3289)
        MLK_ROOT(2642)
        MLK_ROOT(630)
        MLK_ROOT(1897)
        MLK_ROOT(848)
        MLK_ROOT(1062)
        MLK_ROOT(1919)
        MLK_ROOT(193)
        MLK_ROOT(797)
        MLK_ROOT(2786)
        MLK_ROOT(3260)
        MLK_ROOT(569)
        MLK_ROOT(1746)
        MLK_ROOT(296)
        MLK_ROOT(2447)
        MLK_ROOT(1339)
        MLK_ROOT(1476)
        MLK_ROOT(3046)
        MLK_ROOT(56)
        MLK_ROOT(2240)
        MLK_ROOT(1333)
        MLK_ROOT(1426)
        MLK_ROOT(2094)
        MLK_ROOT(535)
        MLK_ROOT(2882)
        MLK_ROOT(2393)
        MLK_ROOT(2879)
        MLK_ROOT(1974)
        MLK_ROOT(821)
        MLK_ROOT(289)
        MLK_ROOT(331)
        MLK_ROOT(3253)
        MLK_ROOT(1756)
        MLK_ROOT(1197)
        MLK_ROOT(2304)
        MLK_ROOT(2277)
        MLK_ROOT(2055)
        MLK_ROOT(650)
        MLK_ROOT(1977)
        MLK_ROOT(2513)
        MLK_ROOT(632)
        MLK_ROOT(2865)
        MLK_ROOT(33)
        MLK_ROOT(1320)
        MLK_ROOT(1915)
        MLK_ROOT(2319)
        MLK_ROOT(1435)
        MLK_ROOT(807)
        MLK_ROOT(452)
        MLK_ROOT(1438)
        MLK_ROOT(2868)
        MLK_ROOT(1534)
        MLK_ROOT(2402)
        MLK_ROOT(2647)
        MLK_ROOT(2617)
        MLK_ROOT(1481)
        MLK_ROOT(648)
        MLK_ROOT(2474)
        MLK_ROOT(3110)
        MLK_ROOT(1227)
        MLK_ROOT(910)
        MLK_ROOT(17)
        MLK_ROOT(2761)
        MLK_ROOT(583)
        MLK_ROOT(2649)
        MLK_ROOT(1637)
        MLK_ROOT(723)
        MLK_ROOT(2288)
        MLK_ROOT(1100)
        MLK_ROOT(1409)
        MLK_ROOT(2662)
        MLK_ROOT(3281)
        MLK_ROOT(233)
        MLK_ROOT(756)
        MLK_ROOT(2156)
        MLK_ROOT(3015)
        MLK_ROOT(3050)
        MLK_ROOT(1703)
        MLK_ROOT(1651)
        MLK_ROOT(2789)
        MLK_ROOT(1789)
        MLK_ROOT(1847)
        MLK_ROOT(952)
        MLK_ROOT(1461)
        MLK_ROOT(2687)
        MLK_ROOT(939)
        MLK_ROOT(2308)
        MLK_ROOT(2437)
        MLK_ROOT(2388)
        MLK_ROOT(733)
        MLK_ROOT(2337)
        MLK_ROOT(268)
        MLK_ROOT(641)
        MLK_ROOT(1584)
        MLK_ROOT(2298)
        MLK_ROOT(2037)
        MLK_ROOT(3220)
        MLK_ROOT(375)
        MLK_ROOT(2549)
        MLK_ROOT(2090)
        MLK_ROOT(1645)
        MLK_ROOT(1063)
        MLK_ROOT(319)
        MLK_ROOT(2773)
        MLK_ROOT(757)
        MLK_ROOT(2099)
        MLK_ROOT(561)
        MLK_ROOT(2466)
        MLK_ROOT(2594)
        MLK_ROOT(2804)
        MLK_ROOT(1092)
        MLK_ROOT(403)
        MLK_ROOT(1026)
        MLK_ROOT(1143)
        MLK_ROOT(2150)
        MLK_ROOT(2775)
        MLK_ROOT(886)
        MLK_ROOT(1722)
        MLK_ROOT(1212)
        MLK_ROOT(1874)
        MLK_ROOT(1029)
        MLK_ROOT(2110)
        MLK_ROOT(2935)
        MLK_ROOT(885)
        MLK_ROOT(2154)
