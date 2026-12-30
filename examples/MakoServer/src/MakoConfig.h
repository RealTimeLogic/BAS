/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 Barracuda Embedded Web-Server
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: MakoConfig.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2012 - 2026
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */
/* Host options. Loaded after MakoExt1.ch and before MakoExt2.ch uses them.
 * Library options (including the Lua module interface and syslog) belong in
 * BaConfigOpts.h or definitions applied to every translation unit.
 */
#ifndef _MakoConfig_h
#define _MakoConfig_h
#include <TargConfig.h>

/* Host policy shared by Mako and Xedge. Keep provider roots independent
 * of the legacy softTPM key headers and callbacks.
 */
#ifndef BA_ENABLE_SOFTTPM_KEY_MATERIAL
#define BA_ENABLE_SOFTTPM_KEY_MATERIAL (!SHARKSSL_PSA_CONSUMER)
#endif
#if (BA_ENABLE_SOFTTPM_KEY_MATERIAL != 0) && (BA_ENABLE_SOFTTPM_KEY_MATERIAL != 1)
#error BA_ENABLE_SOFTTPM_KEY_MATERIAL must be 0 or 1
#endif


#if SHARKSSL_PSA_CONSUMER && BA_ENABLE_SOFTTPM_KEY_MATERIAL
#error PSA hosts require BA_ENABLE_SOFTTPM_KEY_MATERIAL=0
#endif

#ifndef BA_ENABLE_SHARKTRUST
#define BA_ENABLE_SHARKTRUST 1
#endif
#if (BA_ENABLE_SHARKTRUST != 0) && (BA_ENABLE_SHARKTRUST != 1)
#error BA_ENABLE_SHARKTRUST must be 0 or 1
#endif

#ifndef BA_ENABLE_ZIP_PASSWORD
#define BA_ENABLE_ZIP_PASSWORD 0
#endif
#if (BA_ENABLE_ZIP_PASSWORD != 0) && (BA_ENABLE_ZIP_PASSWORD != 1)
#error BA_ENABLE_ZIP_PASSWORD must be 0 or 1
#endif

#ifndef BA_ENABLE_ZIP_SIGNATURE
#define BA_ENABLE_ZIP_SIGNATURE 0
#endif
#if (BA_ENABLE_ZIP_SIGNATURE != 0) && (BA_ENABLE_ZIP_SIGNATURE != 1)
#error BA_ENABLE_ZIP_SIGNATURE must be 0 or 1
#endif

#ifndef BA_REQUIRE_ZIP_PASSWORD
#define BA_REQUIRE_ZIP_PASSWORD 0
#endif
#if (BA_REQUIRE_ZIP_PASSWORD != 0) && (BA_REQUIRE_ZIP_PASSWORD != 1)
#error BA_REQUIRE_ZIP_PASSWORD must be 0 or 1
#endif


#if BA_REQUIRE_ZIP_PASSWORD && !BA_ENABLE_ZIP_PASSWORD
#error BA_REQUIRE_ZIP_PASSWORD requires BA_ENABLE_ZIP_PASSWORD=1
#endif

#ifndef MAKO_ENABLE_EMBEDDED_ZIP_FALLBACK
#define MAKO_ENABLE_EMBEDDED_ZIP_FALLBACK 1
#endif
#if (MAKO_ENABLE_EMBEDDED_ZIP_FALLBACK != 0) && (MAKO_ENABLE_EMBEDDED_ZIP_FALLBACK != 1)
#error MAKO_ENABLE_EMBEDDED_ZIP_FALLBACK must be 0 or 1
#endif

#ifndef MAKO_USE_CUSTOM_PLATFORM
#define MAKO_USE_CUSTOM_PLATFORM 0
#endif
#if (MAKO_USE_CUSTOM_PLATFORM != 0) && (MAKO_USE_CUSTOM_PLATFORM != 1)
#error MAKO_USE_CUSTOM_PLATFORM must be 0 or 1
#endif


/* Optional string literal MAKO_SYSTEM_CONFIG_DIR replaces the executable
 * directory for mako.conf only. An explicit -c file always takes priority.
 * MAKO_SYSTEM_DB_DIR sets mako.dbdir, the default parent of sqlutil's
 * data/ directory. A dbdir setting in mako.conf takes priority.
 * The POSIX system trace file and its open mode are independent settings.
 */
#ifndef MAKO_SYSTEM_LOG_FILE
#define MAKO_SYSTEM_LOG_FILE "/var/log/mako.log"
#endif
#ifndef MAKO_ENABLE_SYSTEM_LOG_APPEND
#define MAKO_ENABLE_SYSTEM_LOG_APPEND 0
#endif
#if (MAKO_ENABLE_SYSTEM_LOG_APPEND != 0) && (MAKO_ENABLE_SYSTEM_LOG_APPEND != 1)
#error MAKO_ENABLE_SYSTEM_LOG_APPEND must be 0 or 1
#endif

#define MAKO_SQL_NONE 0
#define MAKO_SQL_SQLITE 1
#define MAKO_SQL_ITTIA 2
#ifndef MAKO_SQL_BACKEND
#define MAKO_SQL_BACKEND MAKO_SQL_SQLITE
#endif
#if MAKO_SQL_BACKEND != MAKO_SQL_NONE && MAKO_SQL_BACKEND != MAKO_SQL_SQLITE && MAKO_SQL_BACKEND != MAKO_SQL_ITTIA
#error MAKO_SQL_BACKEND must select NONE, SQLITE or ITTIA
#endif

/* Optional function-name token: void function(lua_State* L).
 * Define MAKO_OPEN_BINDINGS and supply its declaration/implementation in
 * host-owned code. It runs at the regular binding-registration point, including
 * PSA builds; it is independent of makoOpenAUX and key provisioning.
 */

#ifndef MAKO_SOFTTPM_KEY_HEADER
#define MAKO_SOFTTPM_KEY_HEADER "EncryptionKey.h"
#endif

#endif /* _MakoConfig_h */
