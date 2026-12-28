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
 *   $Id: balua.h 7268 2026-12-28 15:01:04Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2008 - 2026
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

 
/** @file balua.h */

#ifndef _balua_h
#define _balua_h

#ifndef BALUA_ENABLE_LEGACY_PEM_KEY_API
#define BALUA_ENABLE_LEGACY_PEM_KEY_API (!SHARKSSL_PSA_CONSUMER)
#endif
#if SHARKSSL_PSA_CONSUMER && BALUA_ENABLE_LEGACY_PEM_KEY_API
#error Legacy PEM private-key bindings require the native SharkSSL backend
#endif

#ifdef __cplusplus
extern "C" {
#endif

#include "lua.h"
#include "lauxlib.h"
#if BA_ENABLE_SHARKSSL
#include "SharkSSL.h"
#endif
#ifdef __cplusplus
}
#endif 

#include "AuthenticatedUser.h"
#include "ThreadLib.h"
#include "DoubleList.h"
#include "HttpCmdThreadPoolIntf.h"


/** @addtogroup LSP

   balua.h provides the public C API for creating, destroying, and
   configuring a BAS Lua/LSP VM.

   Access the VM only while holding its server mutex, including calls from
   application C code. Lua-entered bindings already hold it. APIs that allocate
   Lua objects may raise Lua errors; use protected Lua calls where required.
   Shutdown must stop all users before destroying the VM and borrowed resources.

   Creating and initializing a BAS Lua VM consists of calling
   balua_create() and calling balua_loadconfig().

   See the C startup source code for the two following examples for
   more information on how to initialize the LSP plugin:

   \li <a href="../../../../../examples/xedge/readme.html">
   Xedge</a>
   \li <a href="../../../../../examples/wfs/readme.html">
   Web File Server</a>
   @{
*/

#ifdef __cplusplus
extern "C" {
#endif

#ifdef BASLIB_VER_NO
#define BALUA_VERSION BASLIB_VER_NO
#else
#define BALUA_VERSION 1
#endif
#define BA_ENV_IX lua_upvalueindex(1)
#define BA_TABLE "_BA"
/** Create a BAS Lua VM.
    Use this macro instead of calling _balua_create() directly so the
    runtime can verify the BAS library version.
    Native hosts must initialize SharkSSL with at least 48 secure platform
    bytes via sharkssl_entropyEx before cryptographic use and worker startup.
    Lua state creation supplies no cryptographic entropy. A working Lua
    state does not imply that secure randomness is available.
    @param p Required pointer to initialized BaLua_param. The structure is copied;
    referenced resources are borrowed. In a normal server build, set L to NULL
    and provide vmio. BA_ENABLE_SERVER=0 instead requires an existing L.
    @return Initialized Lua state, or NULL for invalid parameters/version or
    initial allocation failure. Later VM initialization errors can invoke the
    fatal handler. Release a successful VM with balua_close().
 */
#define balua_create(p) _balua_create(p, BALUA_VERSION)

/* Push the metatable for a BAS type ID and return its Lua type.
   Use inside a BAS closure to access its environment directly. */
#define baluaENV_getmetatable(L,mtId) lua_rawgeti(L, BA_ENV_IX, mtId)
#define baluaENV_checkudata(L,ud,mtid) _baluaENV_isudtype(L,ud,mtid,TRUE)
#define baluaENV_isudtype(L,ud,mtid) _baluaENV_isudtype(L,ud,mtid,FALSE)
#define balua_pushbatab(L) lua_getfield(L,LUA_REGISTRYINDEX,BA_TABLE)
/* Similar to luaL_newlibtable, but sets batab as upvalue */
#ifdef BA_LIB
#define balua_newlib(L,l) \
  (luaL_newlibtable(L,l), balua_setEnvFuncs(L,l))
#else
#define balua_newlib(L,l) \
  (luaL_newlibtable(L,l), balua_pushbatab(L), luaL_setfuncs(L,l,1))
#endif
#define baluaENV_getmutex(L) baluaENV_getparam(L)->mutex
/** Get the SoDisp mutex associated with the Lua VM.
    @param L Required BAS Lua state.
    @return Borrowed mutex pointer, or NULL for a VM without a server mutex.
 */
#define balua_getmutex(L) balua_getparam(L)->mutex
/** Declare a borrowed server mutex pointer from a BAS Lua binding state.
    @param name Local variable to declare; no lock operation is performed.
    @param L Required Lua state whose binding environment supplies the mutex.
    Use balua_releasemutex(name) before blocking native work, then
    balua_setmutex(name) before accessing Lua again.
 */
#define BA_LUA_DECLARE_MUTEX(name, L) ThreadMutex* name = baluaENV_getmutex(L)
/** Release mutex m if it is not NULL.
    @param m Borrowed ThreadMutex pointer, currently owned by this thread, or NULL.
    Reacquire before touching the Lua VM again.
 */
#define balua_releasemutex(m) if(m) ThreadMutex_release(m)
/** Acquire mutex m, waiting if necessary.
    @param m Borrowed ThreadMutex pointer, or NULL for no operation.
 */
#define balua_setmutex(m) if(m) ThreadMutex_set(m)

#ifdef NDEBUG
#define balua_check(x,y) x
#else
#define balua_check(x,y) baAssert(y == x)
#endif

#ifndef BALUA_XH
#define BALUA_XH 0xA5
#endif

#define dmpstk1(L,x) \
   HttpTrace_printf(0,"%d: %s %p\n", __LINE__,lua_typename(L,lua_type(L,(x))), \
                    lua_topointer(L,x))
#define dmpstk2(L,x) {                                               \
      int ix=lua_absindex(L,x);                                         \
      HttpTrace_printf(0,"%4d: %2d %s\n",__LINE__,ix,luaL_tolstring(L,x,0)); \
      lua_pop(L,1);                                                     \
   }while(0)
#define dmptop(L)                                               \
   HttpTrace_printf(0,"%d: top %d\n",__LINE__,lua_gettop(L))
#define dmpTab(L, ix) do {                      \
      HttpTrace_printf(0,"%d: TAB %d %p\n",                        \
                       __LINE__, lua_absindex(L,ix), lua_topointer(L,ix)); \
      lua_pushnil(L);                                                   \
      while(lua_next(L, ix < 0 ? ix-1: ix) != 0)                        \
      {                                                                 \
         HttpTrace_printf(0,"\t%s = %s\n",                              \
                          luaL_tolstring(L,-3,0),                       \
                          luaL_tolstring(L,-1,0));                      \
         lua_pop(L,3);                                                  \
      }                                                                 \
   } while(0)


struct BaTimer;
struct LoginTracker;

/** Startup and runtime parameters for a BAS Lua VM.
    For param zipBinPwd and zipBinPwdLen, use
    [binpwd2str](https://github.com/RealTimeLogic/BAS/blob/main/tools/binpwd2str.c)
    for generating the password C code. See
    [Signed and Encrypted ZIP files](@ref SignEncZip) for details.
*/
typedef struct
{
   lua_State* L; /**< Input NULL with BA_ENABLE_SERVER=1; existing state with BA_ENABLE_SERVER=0. Internal copy stores the active state. */
   HttpServer* server; /**< Borrowed server, or NULL when server bindings are not needed. */
   struct BaTimer* timer; /**< Timer bindings activated if not NULL. */
   IoIntf* vmio; /**< Required VM I/O interface used for Lua resources. */
   ThreadMutex* mutex; /**< Derived from server with BA_ENABLE_SERVER=1; supplied directly with BA_ENABLE_SERVER=0. */
   struct LoginTracker* tracker; /**< Optional login tracker. */
   int errHndRef; /**< Initialize to zero; internal ba.seterrh reference. */
   const U8* zipPubKey;  /**< Borrowed SharkSSL ECC public key, or NULL to disable ZIP signature checks. */
   const U8* zipBinPwd; /**< Borrowed password bytes, or NULL for no default ZIP password. */
   U16 zipBinPwdLen; /**< Password byte count, matching zipBinPwd. */
   BaBool pwdRequired; /**< Nonzero requires encryption on all files in ZIP I/O using this policy. */
} BaLua_param;

typedef struct
{
      IoIntf*  i;
      int destroy;
} baio_t;


#ifdef BA_LEAK_CHECK
BA_API void* baLMallocL(lua_State* L, size_t size,const char* file, int line);
#define baLMalloc(L,size) baLMallocL(L,size,__FILE__,__LINE__)
BA_API void* baLReallocL(lua_State* L, void* p, size_t size,
                       const char* file, int line);
#define baLRealloc(L,p,size) baLReallocL(L,p,size,__FILE__,__LINE__)
BA_API char* baLStrdupL(lua_State* L, const char* str,
                      const char* file, int line);
#define baLStrdup(L,str) baLStrdupL(L,str,__FILE__,__LINE__)
#else
/** Allocate application memory, retrying after a full Lua GC on allocation failure.
    @param L Required live Lua state, with its mutex held.
    @param size Requested number of bytes; use a positive size.
    @return Caller-owned allocation to release with baFree, or NULL if both
    attempts fail. This helper does not raise an allocation error itself.
 */
BA_API void* baLMalloc(lua_State* L, size_t size);
/** Resize application memory, retrying after a full Lua GC on allocation failure.
    @param L Required live Lua state, with the dispatcher mutex held throughout.
    Keep the allocation's owner and Lua inputs reachable during collection,
    which can run finalizers.
    @param p Allocation compatible with baRealloc, or NULL for a new allocation.
    @param size Requested number of bytes. Zero delegates to baRealloc without
    collection or retry; its zero-size semantics apply.
    @return Replacement allocation to release with baFree, or NULL on failure.
    For positive sizes, failure leaves p and its contents unchanged. This helper
    does not raise an allocation error itself.
 */
BA_API void* baLRealloc(lua_State* L, void* p, size_t size);
/** Duplicate a string using baLMalloc, including its full-GC retry on failure.
    @param L Required live Lua state, with the dispatcher mutex held throughout.
    @param str NUL-terminated source, or NULL. Keep the source valid during
    collection, which can run finalizers; retain Lua-owned sources on the stack
    or through another strong reference until this function returns.
    @return Caller-owned copy to release with baFree, or NULL for a NULL source
    or if both allocation attempts fail. This helper does not raise an
    allocation error itself.
 */
BA_API char* baLStrdup(lua_State* L, const char* str);
#endif

/** @copydoc balua_create
    @param version Compile-time BALUA_VERSION; use the macro to supply this.
 */
BA_API lua_State* _balua_create(const BaLua_param* p, int version);

/** Close the BAS Lua VM, run finalizers, and free its copied parameters.
    @param L Required main state returned by balua_create; consumed by this call.
    Stop dispatching and terminate thread managers first. Hold the server mutex
    and retain borrowed server, timer, I/O, and tracker resources through cleanup.
    There is no return value and no subsequent Lua access is valid.
 */
BA_API void balua_close(lua_State* L);

/** 
    Install Lua bindings for the default login tracker.
    \anchor api_balua_usertracker_create
    See MakoMain.c and xedge.c for startup examples.
    \param L the state
    \param noOfLoginTrackerNodes tracker size
    \param maxNumberOfLogins how many login attempts before user (IP
    address) is banned
    \param banTime how long in seconds to ban an IP address
    @return 0 when bindings were installed, -1 if a tracker already exists or
    the ba table was unavailable. Allocation failures use Lua/native handling.
    Use the main state during startup; the VM owns the installed tracker.
    \sa #LoginTracker #LoginTrackerIntf
*/
BA_API int balua_usertracker_create(
   lua_State* L, U32 noOfLoginTrackerNodes, U32 maxNumberOfLogins,
   BaTime banTime);

/** Get the main state without changing the stack.
    @param L Required main state or coroutine belonging to the VM.
    @return Borrowed main state; valid until VM shutdown.
 */
BA_API lua_State* balua_getmainthread(lua_State* L);
BA_API int balua_typeerror(lua_State *L, int narg, const char *tname);
/* Read a strict Boolean, evaluating def only for nil or a missing argument.
   Use when computing the default has a cost or side effects. */
#define balua_optboolean(L,narg,def) luaL_opt(L, balua_checkboolean, narg, def)
BA_API int balua_checkboolean(lua_State *L, int narg);

/** A Lua ByteArray and its current view into the backing allocation. */
typedef struct LByteArray
{
   int startIx;  /**< Zero-based offset of the view in array. */
   int len;      /**< Number of bytes in the view. */
   int size;     /**< Capacity of the backing array in bytes. */
   U8 array[1];  /**< Inline storage for the allocation. */
} LByteArray;

/** Borrow the current ByteArray view or a string accepted by luaL_checklstring.
    @param L Lua state holding the argument.
    @param ix Stack index of the argument. Keep it on the stack while using the bytes.
    @param len Receives the byte count. This pointer is required.
    @return Pointer to the bytes. Use the byte count for ByteArray views, which
    may contain NUL bytes or end without a NUL terminator.
 */
BA_API const char* LByteArray_checklbytes(lua_State* L, int ix, size_t* len);

BA_API int baluaENV_newmetatable(lua_State *L, int mtid, int inheritmtid);
BA_API void baluaENV_register(
   lua_State *L, int mtid, int inheritmtid, const luaL_Reg* lib);
BA_API void* baluaENV_newuserdata(lua_State *L, int mtid, size_t size);
BA_API void* _baluaENV_isudtype(lua_State* L, int udIx, int mtid, int check);
BA_API HttpCommand* baluaENV_checkcmd(lua_State* L, int ix);
/** Get the VM's stored parameter copy without changing the stack.
    @param L Required initialized BAS state.
    @return Borrowed parameters, valid until balua_close; do not free.
 */
BA_API BaLua_param* balua_getparam(lua_State* L);
BA_API BaLua_param* baluaENV_getparam(lua_State* L);
BA_API int balua_errorhandler(lua_State* L);
BA_API void balua_manageerr(
   lua_State* L,const char* ewhere,const char* emsg,HttpCommand* cmd);
BA_API void balua_resumeerr(lua_State* L,const char* ewhere);
/** Compile a Lua source or bytecode file without executing it.
    @param L Required BAS state with its mutex held.
    @param filename Required NUL-terminated I/O path; NULL returns a file error.
    @param io Borrowed I/O interface; NULL returns a file error.
    @param envix Absolute stack index of the environment to set as the first
    upvalue, or zero to leave the chunk environment unchanged.
    @return 0 with a compiled function pushed; Lua load error status or
    LUA_ERRFILE with an error message pushed on failure. Returns -1 if the
    requested environment cannot be assigned; that path also leaves the chunk.
    The resource is closed before return; close errors are not reported.
 */
BA_API int balua_loadfile(
	lua_State *L, const char *filename, struct IoIntf* io, int envix);

/** Pushes onto the stack the first user value associated with the
 *  full userdata at the given index. This function is similar to
 *  lua_getiuservalue(), but creates a table at the first user value
 *  if it does not exist. Note index must be absolute i.e. not < 0.
 *  If the previous user value is non-nil, it is pushed unchanged.
 * @param L Required BAS state.
 * @param index Positive absolute index of full userdata with a first user-value
 * slot. Keep that slot nil or a table if a table is required by the caller.
 */
BA_API void
balua_getuservalue(lua_State* L, int index);


/** @defgroup WeakT Weak Table reference
    @ingroup LSP

    Functions designed to be similar to using luaL_ref(L,
    LUA_REGISTRYINDEX), lua_rawgeti(L, LUA_REGISTRYINDEX, ix), and
    luaL_unref(L, LUA_REGISTRYINDEX, ix), but with weak
    references. Weak references allow the Lua garbage collector to
    collect values even if they are still referenced in the weak table.
   @{
*/

/** Creates and returns a reference in the weak table, for the object
    on the top of the stack (and pops the object).
    \param L Required BAS state with a value on top.
    @return Integer weak reference; it does not keep the value alive.
 */
BA_API int balua_wkRef(lua_State* L);

/** Create a weak reference without popping the referenced value.
    @param L Required initialized BAS state.
    @param index Negative stack index relative to the stack before the call.
    @return Integer reference for balua_wkPush/balua_wkUnref. Stack is unchanged.
    The reference does not prevent collection.
 */
BA_API int balua_wkRefIx(lua_State* L, int index);

/** Pushes the value associated with the key 'index' on top of the
    stack. Pushes Lua nil if the reference was removed or its value collected.
    \param L the state
    \param reference the reference returned by balua_wkRef
 */
BA_API void balua_wkPush(lua_State* L, int reference);

/** Releases the reference ref from the weak table.
    \param L the state
    \param reference the reference returned by balua_wkRef
 */
BA_API void balua_wkUnref(lua_State* L, int reference);
/** @} */ /* Weak */



#ifdef _DOXYGEN
/** Load a Lua script and run the script at startup. You may call this
    function multiple times during startup.
    \param L the Lua state.
    \param io the I/O interface to use when loading script 'filename'.
    \param filename the path+name of the Lua script. The name defaults
    to .config if this parameter is NULL.
    @return 0 on success, or a Lua load/call status with an error message on top.
    Success restores the original stack. The script receives its filename as
    one argument. A missing .config is an error, not silently ignored.
 */
BA_API int balua_loadconfig(
   lua_State* L, struct IoIntf* io, const char* filename);
#else
#define balua_loadconfig(L, io, filename)       \
   balua_loadconfigExt(L, io, filename, 0)
#endif

/** Load a Lua script and run the script at startup. You may call this
    function multiple times during startup.
    This function is extends balua_loadconfig and enables you to get return
    values from the script.
    \param L the Lua state.
    \param io the I/O interface to use when loading script 'filename'.
    \param filename the path+name of the Lua script. The name defaults
    to .config if this parameter is NULL.
    \param nresults Nonnegative number of results to leave on the stack, or
    LUA_MULTRET for all results. The script receives its filename as one argument.
    @return 0 on success; a Lua load/call status on failure with an error message
    on top. With zero requested results, success restores the original stack.
 */
BA_API int balua_loadconfigExt(
   lua_State* L, struct IoIntf* io, const char* filename, int nresults);


BA_API IoIntf* baluaENV_checkIoIntf(lua_State *L, int udIx);

/** Register an IoIntf instance with the Lua VM. You may install any
    number of I/O interfaces, but each I/O interface must be
    registered with a unique name.

    \param L the Lua state.
    \param name the name makes it possible to fetch the I/O using the
    Lua function ba.openio(name). Required NUL-terminated string; an empty
    string selects "vm". Do not pass NULL.
    \param newio the IoIntf instance, such as DiskIo, ZipIo, NetIo, or
    your own implementation. NULL looks up the current registration.
    A non-NULL interface is borrowed and replaces the named registration.
    Keep every registered interface alive while Lua objects may still use it.
    @return Registered interface, or NULL when a lookup has no match. Stack is
    unchanged; this function neither destroys nor takes ownership of interfaces.
 */
BA_API IoIntf* balua_iointf(
   lua_State* L, const char* name, struct IoIntf* newio);
/** Push a Lua I/O userdata whose underlying interface is owned by Lua.
    @param L Required BAS state with its mutex held.
    @return Address of the userdata's initially NULL interface pointer. Assign
    a constructed baMalloc-allocated IoIntf. The Lua finalizer calls its
    destructor property and baFree. Keep the userdata reachable while using
    this pointer; do not separately destroy/free the assigned interface.
 */
BA_API struct IoIntf** balua_createiointf(lua_State* L);
BA_API HttpDir* baluaENV_toDir(lua_State* L, int ix);
BA_API HttpDir* baluaENV_createDir(lua_State* L,int mtId,size_t dirSize);
BA_API const char* balua_getStringField(
   lua_State *L, int ix, const char *k, const char *def);
BA_API lua_Integer balua_getIntField(
   lua_State *L, int ix, const char *k, lua_Integer defVal);
BA_API BaBool balua_getBoolField(
   lua_State *L, int ix, const char *k, BaBool defVal);
BA_API int balua_getTabField(lua_State *L, int ix, const char *k);
BA_API const char* balua_checkStringField(lua_State *L, int ix, const char *k);
BA_API lua_Integer balua_checkIntField(lua_State *L, int ix, const char *k);


/* Internal BAS binding helpers. The caller retains the dispatcher mutex. */

/* Push one Lua-owned userdata with size bytes of zeroed storage.
   The caller initializes the object and attaches its metatable. */
BAI_FUNC void* balua_newZeroedUserdata(lua_State* L, size_t size);

/* Add functions to the table on top with BA_TABLE as their only
   upvalue. No net stack change. */
BAI_FUNC void balua_setEnvFuncs(lua_State* L, const luaL_Reg* methods);

/* Set the top userdata's metatable from the BAS environment upvalue.
   The type must already be registered. No net stack change. */
BAI_FUNC void baluaENV_setmetatable(lua_State* L, int mtid);

/* Attach a named metatable to the userdata on top. No net stack change. */
BAI_FUNC void balua_setNamedMetatable(
   lua_State* L, const char* name, const luaL_Reg* methods);

/* Release only storage transferred to Lua from the BAS allocator. */
BAI_FUNC void* balua_freeString(
   void* ud, void* ptr, size_t osize, size_t nsize);

/* As balua_optboolean, with an already evaluated default. Stack unchanged. */
BAI_FUNC int balua_getOptBoolean(lua_State* L, int ix, int defVal);

/* Set a field on the table at the top. NULL pushes nil. Stack unchanged. */
BAI_FUNC void balua_setStringField(
   lua_State* L, const char* key, const char* value);

/* Give the table on top a new weak metatable. Stack unchanged. */
BAI_FUNC void balua_setWeakMode(lua_State* L, const char* mode);

/* Strong registry reference to a copy of ix. The stack is unchanged.
   Its owner must release the reference with luaL_unref. */
BAI_FUNC int balua_refIx(lua_State* L, int ix);

/* Push nil and a NUL-terminated message. Return the Lua result count. */
BAI_FUNC int balua_pushError(lua_State* L, const char* msg);

/* JSON and UBJSON encoders accept tables followed by an optional size in
   bytes. Keep just the tables on the stack and return their count. */
BAI_FUNC int balua_checkEncodeArgs(lua_State* L, int* startSize);

/* Call encode with the count input tables and a borrowed buffer pointer.
   Leaves results or the error on the stack. Owner must clean up on return. */
BAI_FUNC int balua_callEncode(
   lua_State* L, lua_CFunction encode, void* buf, int count);

/* Inside the protected encoder, replace its last argument (a buffer
   borrowed from the calling C frame) with a fresh recursion table. */
BAI_FUNC void* balua_beginEncode(lua_State* L);

/* After native cleanup, count all results, return nil and "mem" on an
   allocation failure, or rethrow the original Lua error. */
BAI_FUNC int balua_finishEncode(lua_State* L, int status);

/* Match only the Lua boolean true. No coercion or stack change. */
BAI_FUNC int balua_isTrue(lua_State* L, int ix);

/* Release an optional registry reference and reset its slot to zero.
   Zero means that the slot is already empty. Stack unchanged. */
BAI_FUNC void balua_clearRef(lua_State* L, int* ref);

/* Internally used by the xrc code */
BAI_FUNC void balua_setEncodedField(
   lua_State *L, int idx, const U8 k[], size_t kz);
BAI_FUNC void balua_setEncodedFunc(
   lua_State *L, lua_CFunction f, const U8 k[], size_t kz, int nup);

#if BA_ENABLE_SHARKSSL
typedef struct
{
   int (*pushCertificate)(lua_State *L, SoDispCon* con);
   int (*pushCipher)(lua_State *L, SoDispCon* con);
   void (*unlockSharkSSL)(lua_State *L,struct SharkSsl* super);
   struct SharkSsl* (*lockSharkSSL)(
      lua_State *L,int tabIx,SharkSsl_Role role,SharkSsl* lockedShark);
   int (*pushTlsInfo)(lua_State *L, SoDispCon* con);
} LSharkSSLFuncs;
 /* Auto set if using xrc/lua/lsharkssl.c */
extern const LSharkSSLFuncs* lSharkSSLFuncs;
#else
extern const void* lSharkSSLFuncs;
#endif

enum BaUserDataTypes {
   BA_VMPTR=1,
   BA_IOINTFTAB,
   BA_DIRTAB,
   BA_CMDTAB,
   BA_JSONPARSER,
   BA_TDIR,
   BA_TDIR_RSRDR,
   BA_TDIR_DAV,
   BA_TRESINTF,
   BA_TIOINTF,
   BA_TDIRITER,
   BA_THTTPCMD,
   BA_TCOOKIE,
   BA_TSESSION,
   BA_TSETRESPONSE,
   BA_TAUTHORIZERINTF,
   BA_TLUA_AUTHORIZER,
   BA_TUSERINTF,
   BA_TLUA_USER,
   BA_TJAUTHORIZER,
   BA_TJUSER,
   BA_TAUTHENTICATORINTF,
   BA_TAUTHENTICATOR,
   BA_TTIMER,
   BA_TUPLOAD,
   BA_TASYNCRESP,
   BA_TDIR_REDIRECTOR,
   BA_TDIR_TRACELOGGER,
   BA_DBGMON_NEWIO_CB, /* ldbgmon.c */
   BA_IOINTFPTRTAB /* balua_installZIO */
};


/** LHttpDir is the HttpDir instance used by Lua bindings and can be
    used by advanced Lua bindings creating new HttpDir type Lua
    interfaces.
<pre>
LHttpDir and Lua userdata memory layout:
+-----------+
| LHttpDir  |
+-----------+
| HttpDir   | <- Any type that inherits from HttpDir
+-----------+
</pre>
*/
typedef struct LHttpDir
{
      lua_State *LM;
      HttpDir_Service orgServiceFunc;
      struct LHttpDir* parent;
      int parentRef;
      int funcRef; /* Reference to Lua service function, if any: In registry */
      int authenticatorRef; /* authenticator if any: In ENV */
      int authorizerRef; /* authorizer if any: In ENV */
      int utabRef; /* Table associated with udata saved in BA_WKTABLE */
} LHttpDir;


BA_API int LHttpResRdr_loadLsp(
   lua_State* L, IoIntf* io, const char* pathname, IoStat* st);
/** Install the \ref UBJSONRef "UBJSON" Lua API.
    @param L Required initialized BAS state with its mutex held. Returns no value.
 */
BA_API void balua_ubjson(lua_State* L);
BA_API void balua_luaio(lua_State* L);
BA_API void luaopen_ba_redirector(lua_State *L);
BA_API void ba_ldbgmon(
   lua_State* L, void (*exitCb)(void*,BaBool), void* exitCbData);
BA_API void balua_revcon(lua_State* L);
BA_API void balua_mallinfo(lua_State* L);
struct CspReader;

/**
 * @brief Verify the signature of a ZIP file using a public key.
 *
 * This function reads ZIP data through the supplied CspReader and verifies
 * the archive signature with the provided public key.
 *
 * @param pubKey Pointer to the public key used for signature verification.
 * @param fileSize Size of the ZIP file in bytes.
 * @param reader Pointer to the CspReader structure used for reading the ZIP file.
 * @return 0 when verified, -1 for invalid pointers/callback or fewer than 512
 * bytes, E_MALLOC for allocation failure, or E_TLS_CRYPTOERR for read/verification
 * failure. No ownership transfers. pubKey uses SharkSSL ECC key encoding;
 * this verifies the BAS signed-ZIP format, not arbitrary ZIP signatures.
 */
BA_API int baCheckZipSignature(
   const U8* pubKey, U32 fileSize, struct CspReader* reader);
struct ZipReader;

/**
 * @brief Install a Zip I/O interface into the Lua environment.
 *
 * This function registers a ZIP reader with the Lua environment,
 * making it accessible via the provided name (the handle). It is
 * typically used to enable the Lua function ba.mkio() to open
 * embedded ZIP files.
 *
 * @param L Pointer to the Lua state.
 * @param name Name under which the ZIP reader will be installed in
 * Lua and made available to ba.mkio(name)
 * @param reader Borrowed initialized ZipReader, kept alive with its backing
 * storage for every Lua I/O opened from this registration. Registration is
 * stack-neutral and does not itself validate or copy the archive.
 */
BA_API void balua_installZIO(lua_State* L, const char* name, struct ZipReader* reader);


#ifdef __cplusplus
}
#endif


/** @} */ /* LSP Plugin */

#endif
