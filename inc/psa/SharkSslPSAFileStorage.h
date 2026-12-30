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
 *   $Id: SharkSslPSAFileStorage.h 7280 2026-12-30 21:45:56Z wini $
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

#ifndef SHARKSSL_PSA_FILE_STORAGE_H
#define SHARKSSL_PSA_FILE_STORAGE_H

#include "psa/SharkSslPSAStorage.h"

#define SHARKSSL_PSA_FILE_WRAPPING_KEY_SIZE  32
#ifdef __cplusplus
#define SHARKSSL_PSA_FILE_STORAGE_INIT       SharkSslPSAFileStorage()
#else
#define SHARKSSL_PSA_FILE_STORAGE_INIT       {0}
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Optional encrypted filesystem adapter for Windows and Linux hosts.
 * Initialize the object with SHARKSSL_PSA_FILE_STORAGE_INIT. Opening the
 * object does not register the callback table. Keep the object and table
 * alive for as long as the registration lasts. Do not copy an open object.
 */
typedef struct SharkSslPSAFileStorage
{
   SharkSslPSAKeyStorage storage;
   void *state;
} SharkSslPSAFileStorage;

/**
 * Open or create a private directory. The adapter holds an exclusive lock
 * until close. On Windows, supply directory in UTF-8. Provision the 32 bytes for wrapping_key independently. Keep the same key outside this directory across restarts. The adapter keeps a copy in memory, clears it
 * on close and never stores it on disk.
 * Use a local filesystem with trusted parent directories. An existing
 * directory must belong to the current user and exclude all other users.
 * Windows requires a protected, owner-only DACL. Linux requires mode 0700.
 * The adapter returns NOT_SUPPORTED if the target or configuration lacks
 * AES-256-GCM. It encrypts and authenticates files but cannot prevent
 * rollback to an older valid record or physically erase filesystem copies.
 * Nonces come from BCryptGenRandom/getrandom. Use a dedicated wrapping key and
 * manage its lifetime externally, including the random-IV GCM invocation limit.
 * After fork, the adapter rejects inherited contexts. Reopen the adapter in
 * a quiescent process.
 * If rollback I/O fails, the instance refuses further storage callbacks.
 * Repair storage and reconcile the affected ID before resuming after reopen.
 */
psa_status_t SharkSslPSAFileStorage_open(SharkSslPSAFileStorage *o, const char *directory,
                                         const uint8_t wrapping_key[SHARKSSL_PSA_FILE_WRAPPING_KEY_SIZE]);

/**
 * Unregister the callback table and quiesce all operations before close.
 * Destroy volatile keys and purge persistent caches before unregistering.
 * close releases the OS lock and clears the wrapping key. It does not remove
 * stored keys, automatically unregister callbacks, or provide physical erasure.
 */
void SharkSslPSAFileStorage_close(SharkSslPSAFileStorage *o);

#ifdef __cplusplus
}
#endif
#endif
