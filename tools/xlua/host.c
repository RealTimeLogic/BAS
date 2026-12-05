/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 Barracuda Application Server
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: host.c 7080 2026-12-03 19:45:48Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2026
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

/* Start and stop the BAS services behind xlua. Scripts open their own listeners.
 * The interpreter holds the dispatcher mutex while running Lua. */
#include <barracuda.h>
#include <SharkSslCrypto.h>
#include <stdio.h>
#if BA_ENABLE_MDNS_LUA
#include <BamDNS.h>
#endif
#ifdef _WIN32
#include <bcrypt.h>
#endif
#if BA_ENABLE_LUA_OPCUA
#include <opcua_module.h>
#endif

extern ZipReader* xluaResources(void);
extern void xluaOpenOS(lua_State* L);
#ifdef XLUA_OPEN_BINDINGS
extern void XLUA_OPEN_BINDINGS(lua_State* L);
#endif
#if BA_ENABLE_LUA_LPEG
extern int luaopen_lpeg(lua_State* L);
#endif
#if BA_ENABLE_LUA_CBOR
extern int luaopen_org_conman_cbor_c(lua_State* L);
#endif
#if BA_ENABLE_LUA_PROTOBUF
extern int luaopen_pb(lua_State* L);
#endif
#if XLUA_SQLITE
extern int luaopen_luasql_sqlite3(lua_State* L);
#endif

static ThreadMutex mutex;
static SoDisp dispatcher;
static HttpServer server;
static HttpCmdThreadPool workers;
static BaTimer timer;
static LThreadMgr luaWorkers;
static DiskIo disk, home;
static NetIo net;
static ZipIo vm;
static Thread thread;
static int stopping, finished;

/* Skip the dispatcher entirely if a synchronous script finishes before it starts. */
static void dispatch(Thread* self)
{
   (void)self;
   ThreadMutex_set(&mutex);
   if(!stopping)
   {
      ThreadMutex_release(&mutex);
      SoDisp_run(&dispatcher, -1);
      ThreadMutex_set(&mutex);
   }
   finished = 1;
   ThreadMutex_release(&mutex);
}

/* Print the prompt and release the dispatcher mutex while stdin blocks. The
 * Lua stack keeps the prompt alive until the read returns. */
char* xluaReadLine(char* buffer, int capacity, const char* prompt)
{
   char* result;
   if(prompt)
   {
      fputs(prompt, stdout);
      fflush(stdout);
   }
   ThreadMutex_release(&mutex);
   result = fgets(buffer, capacity, stdin);
   ThreadMutex_set(&mutex);
   return result;
}

/* Send BAS diagnostics to stderr so they do not enter script output. */
static void traceOutput(char* bytes, int size)
{
   fwrite(bytes, 1, size, stderr);
   fflush(stderr);
}

/* Keep the standard Lua print contract even though BAS defaults to HttpTrace. */
static int consolePrint(lua_State* L)
{
   int index;
   int count = lua_gettop(L);
   for(index = 1; index <= count; index++)
   {
      size_t length;
      const char* s = luaL_tolstring(L, index, &length);
      if(index > 1)
      {
         fputc('\t', stdout);
      }
      fwrite(s, 1, length, stdout);
      lua_pop(L, 1);
   }
   fputc('\n', stdout);
   fflush(stdout);
   return 0;
}

/* Process Lua warning controls and output multi-part warnings as one line. */
static void consoleWarning(void* data, const char* message, int continues)
{
   static int enabled = 1, partial;
   (void)data;
   if(!partial && !continues && message[0] == '@')
   {
      if(!strcmp(message, "@on"))
      {
         enabled = 1;
      }
      else if(!strcmp(message, "@off"))
      {
         enabled = 0;
      }
      return;
   }
   if(enabled)
   {
      if(!partial)
      {
         fputs("Lua warning: ", stderr);
      }
      fputs(message, stderr);
      if(!continues)
      {
         fputc('\n', stderr);
         fflush(stderr);
      }
      partial = continues;
   }
}

/* Seed TLS and cryptography from the host before creating the Lua VM. */
static int seedHost(void)
{
   U8 seed[48];
   int status = -1;
#ifdef _WIN32
   if(BCryptGenRandom(NULL, seed, sizeof(seed), BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0)
#else
   FILE* random = fopen("/dev/urandom", "rb");
   size_t length = random ? fread(seed, 1, sizeof(seed), random) : 0;
   if(random)
   {
      fclose(random);
   }
   if(length == sizeof(seed))
#endif
   {
      status = sharkssl_entropyEx(seed, sizeof(seed));
   }
   sharkssl_clear(seed, sizeof(seed));
   return status;
}

/* Create the Lua state, mount its resources and start the dispatcher. Return
 * the state with the dispatcher mutex held, or NULL on startup failure. */
lua_State* xluaOpen(void)
{
   BaLua_param p = {0};
   HttpServerConfig config;
   lua_State* L;
#ifdef _WIN32
   WSADATA wsa;
   if(WSAStartup(MAKEWORD(2, 2), &wsa))
   {
      fprintf(stderr, "Cannot initialize Winsock.\n");
      return NULL;
   }
#endif
   if(seedHost())
   {
      fprintf(stderr, "Cannot seed the BAS random generator.\n");
      return NULL;
   }
   ThreadMutex_constructor(&mutex);
   SoDisp_constructor(&dispatcher, &mutex);
   /* Enable script diagnostics after the dispatcher startup banner. */
   HttpTrace_setFLushCallback(traceOutput);
   HttpServerConfig_constructor(&config);
   HttpServer_constructor(&server, &dispatcher, &config);
   BaTimer_constructor(&timer, &mutex, 10000, 25, ThreadPrioNormal, 0);
   ZipIo_constructor(&vm, xluaResources(), 2048, NULL);
   if(ZipIo_getECode(&vm) != ZipErr_NoError)
   {
      fprintf(stderr, "Invalid embedded xlua resources.\n");
      return NULL;
   }
   p.vmio = (IoIntf*)&vm;
   p.server = &server;
   p.timer = &timer;
   ThreadMutex_set(&mutex);
   L = balua_create(&p);
   if(!L)
   {
      return NULL;
   }
   DiskIo_constructor(&disk);
   DiskIo_constructor(&home);
   DiskIo_setRootDir(&home, "");
   NetIo_constructor(&net, &dispatcher);
   balua_iointf(L, "home", (IoIntf*)&home);
   balua_iointf(L, "disk", (IoIntf*)&disk);
   balua_iointf(L, "net", (IoIntf*)&net);
   balua_usertracker_create(L, 16, 4, 600);
   LThreadMgr_constructor(&luaWorkers, &server, ThreadPrioNormal, BA_THREAD_STACK_SIZE, 2, L, TRUE);
   balua_http(L);
   balua_socket(L);
   balua_crypto(L);
   balua_sharkssl(L);
   balua_luaio(L);
   balua_tracelogger(L, &luaWorkers);
#if BA_ENABLE_UBJSON
   balua_ubjson(L);
#endif
#if BA_ENABLE_LUA_DEBUGGER
   ba_ldbgmon(L, NULL, NULL);
#endif
#if BA_ENABLE_LUA_FORKPTY
   balua_forkpty(L);
#endif
#if BA_ENABLE_REVERSE_PROXY
   luaopen_ba_redirector(L);
#endif
#if BA_ENABLE_REVERSE_CONNECTION
   balua_revcon(L);
#endif
#if BA_ENABLE_LUA_LPEG
   luaL_requiref(L, "lpeg", luaopen_lpeg, 0);
   lua_pop(L, 1);
#endif
#if BA_ENABLE_LUA_PROTOBUF
   luaL_requiref(L, "pb", luaopen_pb, 0);
   lua_pop(L, 1);
#endif
#if BA_ENABLE_LUA_CBOR
   luaL_requiref(L, "org.conman.cbor_c", luaopen_org_conman_cbor_c, 0);
   lua_pop(L, 1);
#endif
#if BA_ENABLE_LUA_OPCUA
   luaopen_opcua_ns0_static(L);
#endif
#if XLUA_SQLITE
   luaopen_luasql_sqlite3(L);
#endif
#ifdef XLUA_OPEN_BINDINGS
   XLUA_OPEN_BINDINGS(L);
#endif
#if BA_ENABLE_MDNS_LUA
   BamDNS_luaopen(L, NULL);
#endif
   lua_setwarnf(L, consoleWarning, NULL);
   xluaOpenOS(L);
   lua_pushcfunction(L, consolePrint);
   lua_setglobal(L, "print");
   lua_settop(L, 0);
   HttpCmdThreadPool_constructor(&workers, &server, ThreadPrioNormal, BA_THREAD_STACK_SIZE);
   Thread_constructor(&thread, dispatch, ThreadPrioNormal, BA_THREAD_STACK_SIZE);
   Thread_start(&thread);
   return L;
}

/* Called by the console thread with the mutex held. Stop dispatch and join
 * workers before closing Lua so finalizers can still use the native objects. */
void xluaClose(lua_State* L)
{
   stopping = 1;
   while(!finished)
   {
      SoDisp_setExit(&dispatcher);
      ThreadMutex_release(&mutex);
      Thread_sleep(5);
      ThreadMutex_set(&mutex);
   }
   Thread_destructor(&thread);
   balua_relsocket(L);
   LThreadMgr_destructor(&luaWorkers);
   HttpCmdThreadPool_destructor(&workers);
   HttpServer_termAllSessions(&server);
   BaTimer_destructor(&timer);
   balua_close(L);
   IoIntf_destructor((IoIntf*)&vm);
   DiskIo_destructor(&home);
   DiskIo_destructor(&disk);
   NetIo_destructor(&net);
   HttpServer_destructor(&server);
   SoDisp_destructor(&dispatcher);
   ThreadMutex_release(&mutex);
   ThreadMutex_destructor(&mutex);
   HttpTrace_flush();
   HttpTrace_close();
#ifdef _WIN32
   WSACleanup();
#endif
}
