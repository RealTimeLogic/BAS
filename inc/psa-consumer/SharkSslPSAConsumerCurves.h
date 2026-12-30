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
 *   $Id: SharkSslPSAConsumerCurves.h 7280 2026-12-30 21:45:56Z wini $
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

#ifndef SHARKSSL_PSA_CONSUMER_CURVES_H
#define SHARKSSL_PSA_CONSUMER_CURVES_H

/**
 * These curve IDs belong to SharkSSL's standalone PSA APIs. Never send them
 * as TLS NamedGroup values.
 */
#define SHARKSSL_PSA_CURVE_ID_SECP224R1        0x8001
#define SHARKSSL_PSA_CURVE_ID_BRAINPOOLP224R1  0x8002
#define SHARKSSL_PSA_CURVE_ID_BRAINPOOLP320R1  0x8003
#define SHARKSSL_PSA_CURVE_ID_SECP256K1        0x8004

#endif
