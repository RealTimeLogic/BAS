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
 *   $Id: SharkSslCrypto_X64_CPUID.c 7280 2026-12-30 21:45:56Z wini $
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

/* Runtime feature detection for the SharkSSL Microsoft x64 backend. */

#if defined(__cplusplus)
#define SHARKSSL_X86_64_EXTERN_C extern "C"
#else
#define SHARKSSL_X86_64_EXTERN_C
#endif

#if defined(_MSC_VER) && defined(_M_X64)
#include <intrin.h>
#include <immintrin.h>

SHARKSSL_X86_64_EXTERN_C
int sharkssl_x86_64_gcm_available(void)
{
   int cpuInfo[4];

   __cpuid(cpuInfo, 0);
   if(cpuInfo[0] < 1)
   {
      return 0;
   }

   __cpuidex(cpuInfo, 1, 0);
   return ((cpuInfo[2] & (1 << 1)) != 0) && ((cpuInfo[2] & (1 << 9)) != 0) && ((cpuInfo[2] & (1 << 25)) != 0);
}

SHARKSSL_X86_64_EXTERN_C
int sharkssl_x86_64_avx2_available(void)
{
   int cpuInfo[4];

   __cpuid(cpuInfo, 0);
   if(cpuInfo[0] < 1)
   {
      return 0;
   }

   __cpuidex(cpuInfo, 1, 0);
   if(0 == (cpuInfo[2] & (1 << 27)))  /* OSXSAVE */
   {
      return 0;
   }
   if(0 == (cpuInfo[2] & (1 << 28)))  /* AVX */
   {
      return 0;
   }

   if((_xgetbv(0) & 0x6) != 0x6)      /* XMM and YMM state */
   {
      return 0;
   }

   __cpuid(cpuInfo, 0);
   if(cpuInfo[0] < 7)
   {
      return 0;
   }

   __cpuidex(cpuInfo, 7, 0);
   return (cpuInfo[1] & (1 << 5)) != 0;  /* AVX2 */
}
#else
SHARKSSL_X86_64_EXTERN_C
int sharkssl_x86_64_gcm_available(void)
{
   return 0;
}

SHARKSSL_X86_64_EXTERN_C
int sharkssl_x86_64_avx2_available(void)
{
   return 0;
}
#endif

#undef SHARKSSL_X86_64_EXTERN_C
