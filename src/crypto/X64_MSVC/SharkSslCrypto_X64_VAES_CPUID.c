/*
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
 *   $Id: SharkSslCrypto_X64_VAES_CPUID.c 7039 2026-11-30 20:47:43Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2010 - 2026
 *
 *   This software is copyrighted by and is the sole property of Real
 *   Time Logic LLC.  All rights, title, ownership, or other interests in
 *   the software remain the property of Real Time Logic LLC. This
 *   software may only be used in accordance with the terms and
 *   conditions stipulated in the corresponding license agreement under
 *   which the software has been supplied. Any unauthorized use,
 *   duplication, transmission, distribution, or disclosure of this
 *   software is expressly forbidden.
 *
 *   This Copyright notice may not be removed or modified without prior
 *   written consent of Real Time Logic LLC.
 *
 *   Real Time Logic LLC. reserves the right to modify this software
 *   without notice.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

/* Runtime feature detection for the SharkSSL Microsoft x64 VAES backend. */

#if defined(_MSC_VER) && defined(_M_X64)
#include <intrin.h>
#include <immintrin.h>

int
sharkssl_x86_64_vaes_available(void)
{
   int cpuInfo[4];

   __cpuid(cpuInfo, 0);
   if(cpuInfo[0] < 7)
      return 0;

   __cpuidex(cpuInfo, 1, 0);
   if(0 == (cpuInfo[2] & (1 << 27)))  /* OSXSAVE */
      return 0;
   if(0 == (cpuInfo[2] & (1 << 28)))  /* AVX */
      return 0;
   if(0 == (cpuInfo[2] & (1 << 1)))   /* PCLMULQDQ, used by the kernel tails */
      return 0;
   if(0 == (cpuInfo[2] & (1 << 9)))   /* SSSE3, used by the kernel tails */
      return 0;
   if(0 == (cpuInfo[2] & (1 << 25)))  /* AES-NI, used by the kernel tails */
      return 0;
   if((_xgetbv(0) & 0x6) != 0x6)      /* XMM and YMM state; 256-bit kernel */
      return 0;

   __cpuidex(cpuInfo, 7, 0);
   if(0 == (cpuInfo[1] & (1 << 5)))   /* AVX2 */
      return 0;
   if(0 == (cpuInfo[2] & (1 << 9)))   /* VAES */
      return 0;
   if(0 == (cpuInfo[2] & (1 << 10)))  /* VPCLMULQDQ */
      return 0;

   return 1;
}
#else
int
sharkssl_x86_64_vaes_available(void)
{
   return 0;
}
#endif
