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
 *   $Id: SharkSslX25519_X64_Adapter.c 7247 2026-12-21 20:34:02Z gianluca $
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

/**
 *   Microsoft x64 X25519 backend adapter
 */

#ifndef BA_LIB
#define BA_LIB
#endif
#include "SharkSslBigInt.h"
#include "SharkSslEndian.h"

#if defined(SHARKSSL_X25519_ASM_HOOK) && SHARKSSL_X25519_ASM_HOOK
#if (!defined(_MSC_VER) || !defined(_M_X64) || defined(_M_ARM64EC))
#error This X25519 adapter requires the Microsoft x64 ABI
#endif
#if ((!SHARKSSL_USE_ECC) || (!SHARKSSL_ECC_USE_CURVE25519) || (!SHARKSSL_X25519_DEDICATED))
#error This X25519 adapter requires dedicated Curve25519 with ECC enabled
#endif
#if SHARKSSL_X25519_ASM
#error This X25519 adapter cannot be combined with the Cortex-M4 backend
#endif

#include <intrin.h>
extern int sharkssl_x25519_adx_available(void);
extern void sharkssl_x25519_adx(U8 out[32], const U8 scalar[32], const U8 u[32]);

#if SHARKSSL_X25519_FIXED_BASE
#include "../X64/SharkSslX25519_X64.h"
extern int sharkssl_x25519_base_available(void);
extern void sharkssl_x25519_base_adx(U8 out[32], const U8 scalar[32], const U64 *table, U32 level);
#endif


/* 0 for C, 1 for the ladder, 2 for the ladder and the fixed base. */
static int sharkssl_x25519_backend(void)
{
   static volatile long cached = -1;
   long value = _InterlockedCompareExchange(&cached, -1, -1);

   if (value < 0)
   {
      value = sharkssl_x25519_adx_available();
      #if SHARKSSL_X25519_FIXED_BASE
      if (value && sharkssl_x25519_base_available())
      {
         value = 2;
      }
      #endif
      _InterlockedExchange(&cached, value);
   }
   return (int)value;
}


#if SHARKSSL_X25519_FIXED_BASE
const U64 *sharkssl_ed25519_table(void)
{
   return (2 == sharkssl_x25519_backend()) ? sharkssl_x25519_base : NULL;
}
#endif


/**
 * Return 0 without touching inputs/result when the CPU lacks BMI2/ADX.
 * Otherwise process all scalar bits with SharkSSL's existing word placement,
 * including short inputs, and return 1 with a canonical eight-word result.
 * result may alias either input. Clamping and zero-secret rejection stay in
 * the public API; the assembly masks coordinate bit 255.
 */
int SharkSslX25519_tryAsm(SharkSslBigInt *result, const SharkSslBigInt *k, const SharkSslBigInt *u)
{
   U8 ub[32];
   int w, backend = sharkssl_x25519_backend();
   if (backend)
   {
      U8 kb[32], ob[32];
      #if SHARKSSL_X25519_FIXED_BASE
      U32 diff = 0;
      #endif
      for (w = 0; w < 8; ++w)
      {
         U32 v = (w < (int)u->len) ? u->beg[u->len - 1 - w] : 0;
         #if SHARKSSL_X25519_FIXED_BASE
         diff |= v ^ (w ? 0 : 9);
         #endif
         PUT_U32_LE(v, ub, 4 * w);
         v = (w < (int)k->len) ? k->beg[w] : 0;
         PUT_U32_LE(v, kb, 4 * (7 - w));
      }
      #if SHARKSSL_X25519_FIXED_BASE
      /* Only the public u-coordinate selects the fixed base. */
      if ((2 == backend) && (0 == diff))
      {
         sharkssl_x25519_base_adx(ob, kb, sharkssl_x25519_base, SHARKSSL_X25519_FIXED_BASE);
      }
      else
      #endif
      {
         sharkssl_x25519_adx(ob, kb, ub);
      }
      for (w = 0; w < 8; ++w)
      {
         U32 v;
         GET_U32_LE(v, ob, 4 * (7 - w));
         result->beg[w] = v;
      }
      result->len = 8;
      for (w = 0; w < 32; ++w)
      {
         ((volatile U8*)kb)[w] = 0;
         ((volatile U8*)ob)[w] = 0;
      }
      return 1;
   }
   return 0;
}
#endif
