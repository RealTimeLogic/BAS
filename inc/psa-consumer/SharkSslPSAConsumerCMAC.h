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
 *   $Id: SharkSslPSAConsumerCMAC.h 7280 2026-12-30 21:45:56Z wini $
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

#ifndef SHARKSSL_PSA_CONSUMER_CMAC_H
#define SHARKSSL_PSA_CONSUMER_CMAC_H

#include "SharkSSL.h"

#if (!SHARKSSL_PSA_CONSUMER)
#error SharkSslPSAConsumerCMAC.h requires SHARKSSL_PSA_CONSUMER
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Compute AES-CMAC with your PSA key. The key must allow SIGN_MESSAGE. On
 * success, the function returns zero. On failure, it clears mac and returns
 * -1.
 */
SHARKSSL_API int SharkSslPSACMAC_compute(psa_key_id_t key, const U8 *message, U32 messageLen,
                                         U8 *mac, U16 macSize, U16 *macLen);

/** Verify AES-CMAC with your PSA key. The key must allow VERIFY_MESSAGE. */
SHARKSSL_API int SharkSslPSACMAC_verify(psa_key_id_t key, const U8 *message, U32 messageLen,
                                        const U8 *mac, U16 macLen);

#ifdef __cplusplus
}
#endif

#endif
