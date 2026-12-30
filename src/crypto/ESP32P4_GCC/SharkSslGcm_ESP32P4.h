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
 *   $Id: SharkSslGcm_ESP32P4.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

#ifndef SHARKSSL_GCM_ESP32P4_H
#define SHARKSSL_GCM_ESP32P4_H

#include "SharkSslCrypto.h"

/* Return 1 only when no output was modified, allowing software fallback. */
int sharkssl_esp32p4_gcm_process(const U8 *key, U8 keyLen,
                                 const U8 vect[12], U8 tag[16],
                                 const U8 *auth, U16 authlen,
                                 const U8 *input, U8 *output,
                                 U32 len, int encrypt);

#endif
