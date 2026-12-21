/*
 * This software may only be used in accordance with the terms and
 * conditions stipulated in the corresponding license agreement under
 * which it has been supplied, or, at your option, under the terms of
 * the MIT License.
 *
 * The MIT License text follows below.
 *
 * No attribution or contribution is required when copying, modifying,
 * or redistributing this file.
 *
 * MIT License:
 * Copyright (c) 2025 - 2026 Real Time Logic
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */


/*
  Select this file instead of led.c for the UDP callback example.
  https://realtimelogic.com/ba/doc/en/C/reference/html/md_en_C_md_LuaBindings.html#AsynchC2Lua

  Install the receivers in an Xedge application's .preload script:

  function _G.udpmsg(msg)
      trace("UDP 8080 bytes", #msg)
  end
  UDPTST.install(function(msg)
      trace("UDP 8090 bytes", #msg)
  end)

  Clear _G.udpmsg and call UDPTST.install(nil) when the application
  stops. Reinstalling a receiver replaces it for the next lookup.
  The listeners belong to the host and last until the process exits.
  Define UDP_DEMO_ADDR=INADDR_LOOPBACK for a local IPv4 test.
*/

#include "xedge.h"
#include <stdlib.h>
#include <limits.h>

#define PORT_EX1 8080 /* UDP listen port number for Example 1 */
#define PORT_EX2 8090
#define MAXLINE 1024
#ifndef UDP_DEMO_ADDR
#define UDP_DEMO_ADDR INADDR_ANY
#endif

/* The LThreadMgr configured in xedge.c */
extern LThreadMgr ltMgr;
/* The Socket Dispatcher (SoDisp) mutex protecting everything. */
static ThreadMutex* soDispMutex;
/* Lua REGISTRY index reference to callback installed when calling
 * UDPTST.install(). See function installUdpCallbackEx2() below.
 */
static int luaFuncRefEx2 = LUA_NOREF;

/* The received bytes follow this header in the same allocation. */
typedef struct
{
   ThreadJob super;
   size_t len;
} UdpJob;

static void callReceiver(ThreadJob* job, int msgh)
{
   UdpJob* event = (UdpJob*)job;
   lua_State* L = job->Lt;
   lua_pushlstring(L, (const char*)(event + 1), event->len);
   (void)lua_pcall(L, 1, 0, msgh);
}

/* This callback is called by one of the threads managed by LThreadMgr
 * when a job is taken off the queue and executed. The callback
 * attempts to find the global Lua function 'udpmsg', and if the
 * function is found, it will be executed.
 */
static void runLuaEx1(ThreadJob* job, int msgh, LThreadMgr* mgr)
{
   lua_State* L = job->Lt;
   (void)mgr;
   lua_pushglobaltable(L);
   lua_pushliteral(L, "udpmsg");
   lua_rawget(L, -2);
   if (lua_isfunction(L, -1))
   {
      callReceiver(job, msgh);
   }
   else
   {
      HttpTrace_printf(0, "Err: global lua function 'udpmsg' missing\n");
   }
}

/* This callback is similar to runLuaEx1() above, but instead of
 * looking up a global Lua function, it uses the Lua function
 * referenced by the luaFuncRefEx2 variable. This variable is set when
 * Lua code calls UDPTST.install().
 */
static void runLuaEx2(ThreadJob* job, int msgh, LThreadMgr* mgr)
{
   (void)mgr;
   if(luaFuncRefEx2 != LUA_NOREF)
   {
      lua_State* L = job->Lt;
      lua_rawgeti(L, LUA_REGISTRYINDEX, luaFuncRefEx2);
      baAssert(lua_isfunction(L, -1));
      callReceiver(job, msgh);
   }
   else
   {
      HttpTrace_printf(0,"No UDP callback installed for port 8090\n");
   }
}


/* This is a socket dispatcher (SoDisp) callback function. The
 * function is called by the SoDisp instance when we receive an UDP
 * message. The function is responsible for reading socket data,
 * creating a job by calling ThreadJob_lcreate, and dispatching the
 * job by calling LThreadMgr_run. This function is used by both
 * example 1 and example 2 code.
 */
static void asyncDispRecEv(SoDispCon* con, ThreadJob_LRun callback)
{
   char buffer[MAXLINE + 1];
   int n = recvfrom(con->httpSocket.hndl, buffer, sizeof(buffer), 0, NULL, NULL);
   if(n > 0 && n <= MAXLINE)
   {
      UdpJob* job = (UdpJob*)ThreadJob_lcreate(sizeof(UdpJob) + n, callback);
      if(job)
      {
         job->len = (size_t)n;
         memcpy(job + 1, buffer, job->len);
         /* SoDisp already owns the dispatcher mutex here. */
         baAssert(ThreadMutex_isOwner(soDispMutex));
         (void)LThreadMgr_run(&ltMgr, &job->super);
      }
   }
}

/* SoDisp callback for example 1
 */
static void asyncDispRecEvEx1(SoDispCon* con)
{
   asyncDispRecEv(con, runLuaEx1);
}

/* SoDisp callback for example 2
 */
static void asyncDispRecEvEx2(SoDispCon* con)
{
   asyncDispRecEv(con, runLuaEx2);
}

/* Register one process-lifetime UDP listener with SoDisp. */
static void openServerSock(int port,SoDispCon_DispRecEv callback)
{
   SoDispCon* con;
   struct sockaddr_in servaddr;
#ifdef _WIN32
   SOCKET sockfd = socket(AF_INET, SOCK_DGRAM, 0);
   /* The Windows HttpSocket port stores its handle in an int. */
   if(sockfd == INVALID_SOCKET || sockfd > INT_MAX)
#else
   int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
   if(sockfd < 0)
#endif
   {
      perror("socket creation failed");
      exit(1);
   }
   memset(&servaddr, 0, sizeof(servaddr));
   servaddr.sin_family = AF_INET;
   servaddr.sin_addr.s_addr = htonl(UDP_DEMO_ADDR);
   servaddr.sin_port = htons(port);
   if(bind(sockfd,(const struct sockaddr *)&servaddr,sizeof(servaddr)) < 0)
   {
      perror("bind failed");
      exit(2);
   }
   /* This example keeps both listeners for the life of the process. */
   con = (SoDispCon*)baMalloc(sizeof(SoDispCon));
   if(!con)
      exit(3);
   SoDispCon_constructor(con, ltMgr.server->dispatcher, callback);
   con->httpSocket.hndl = (int)sockfd;
   SoDisp_addConnection(ltMgr.server->dispatcher, con);
   SoDisp_activateRec(ltMgr.server->dispatcher, con);
}

/* Open and install the two UDP socket objects used in this example.
 */
static void initSocketServer(void)
{
   openServerSock(PORT_EX1, asyncDispRecEvEx1);
   openServerSock(PORT_EX2, asyncDispRecEvEx2);
}

/* This Lua binding is registered by the xedgeOpenAUX() function below
 * and is invoked when Lua code calls UDPTST.install(). The binding
 * saves a reference to the specified function (argument 1) in the
 * luaFuncRefEx2 variable, which is used by the runLuaEx2() function
 * to push the function onto the Lua stack.
 */
static int installUdpCallbackEx2(lua_State* L)
{
   int next = LUA_NOREF;
   if(!lua_isnil(L, 1))
   {
      luaL_checktype(L, 1, LUA_TFUNCTION);
      lua_pushvalue(L, 1);
      next = luaL_ref(L, LUA_REGISTRYINDEX);
   }
   luaL_unref(L, LUA_REGISTRYINDEX, luaFuncRefEx2);
   luaFuncRefEx2 = next;
   return 0;
}


/* Xedge startup hook. See led.c for optional board initialization. */
int xedgeOpenAUX(XedgeOpenAUX* aux)
{
   soDispMutex = HttpServer_getMutex(ltMgr.server);
   initSocketServer();
   static const luaL_Reg reg[] = {
      {"install", installUdpCallbackEx2},
      {NULL, NULL}
   };
   luaL_newlib(aux->L, reg);
   lua_setglobal(aux->L, "UDPTST");
   return 0;
}
