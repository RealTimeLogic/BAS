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
 *   $Id: SharkSslCrypto_X64_VAES_CPUID.c 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2010 - 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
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
