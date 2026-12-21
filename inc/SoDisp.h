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
 *   $Id: SoDisp.h 7209 2026-12-17 02:37:29Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2002-2026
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

/** @file SoDisp.h
 * @brief Run the socket event loop and choose which connections it watches.
 * @see \ref SoDispDesign, \ref SoDispGuide
 */

#ifndef _SoDisp_h
#define _SoDisp_h

#include <HttpCfg.h>
#include <BaSocketConfig.h>
#include <ThreadLib.h>


struct SoDispCon;
struct HttpServer;

/*! \page SoDispGuide Using the SoDisp socket dispatcher
 * \snippet{doc} sodisp.md sodisp-intro
 *
 * \section sodisp_first_client Start with one TLS client
 * \snippet{doc} sodisp.md sodisp-client
 *
 * \snippet{doc} sodisp.md sodisp-probe
 *
 * The <a target="_blank" href="https://realtimelogic.com/ba/doc/en/C/shark/SharkSslOpenSslExampleNetwork.html">HTTPS client with SoDisp</a>
 * includes the complete setup, request, response, TLS shutdown and cleanup.
 *
 * \section sodisp_readiness What a readiness callback tells you
 * \snippet{doc} sodisp.md sodisp-readiness
 *
 * \snippet{doc} sodisp.md sodisp-data-path
 *
 * \snippet{doc} sodisp.md sodisp-write
 *
 * \snippet{doc} sodisp.md sodisp-write-retry
 *
 * \snippet{doc} sodisp.md sodisp-buffered
 *
 * \section sodisp_own_connection When you own the connection
 * \snippet{doc} sodisp.md sodisp-connection
 *
 * \snippet{doc} sodisp.md sodisp-stream
 *
 * \section sodisp_wakeup How a worker wakes the dispatcher
 *
 * \anchor sodisp_notify
 * \anchor sodisp_ports
 * \anchor sodisp_config
 * A worker may enable events for a socket while the dispatcher is
 * waiting on other sockets. See \ref sodisp_design_wakeup for an
 * illustrated example and \ref sodisp_design_config for idle waits.
 *
 * \section sodisp_shutdown Locking and shutdown
 * \snippet{doc} sodisp.md sodisp-locking
 *
 * \snippet{doc} sodisp.md sodisp-cleanup
 *
 * \snippet{doc} sodisp.md sodisp-shutdown
 *
 * See SoDisp.h for the event loop, SoDispCon.h for connection operations,
 * \ref DispatcherMutext for locking, \ref sodisp_port_choose for port
 * selection and \ref MaxSockets for connection capacity.
 */

/*! \page DispatcherMutext Threading and Synchronization

One thread runs the socket dispatcher. An HTTP handler can run on that
thread or on a worker, depending on how you configure the server. In either
case, the dispatcher mutex protects shared server state.

\section dispatcher_mutex_context Who holds the dispatcher mutex

SoDisp releases its mutex while waiting for socket activity and takes it
again before calling a connection's receive or send-ready callback. A callback
can change the events it wants while it holds the lock. Keep the callback
short so other connections get a turn. HttpDir and HttpPage service functions
also enter with the server's dispatcher mutex held, including when they run
on an HttpCmdThreadPool worker.

From another task, acquire the dispatcher's mutex before looking up a shared
connection, changing its events, or closing it. Release the mutex when that
work is done. Acquiring it twice on the same thread can deadlock. Enter
SoDisp::run with the mutex released so the loop can manage the lock itself.

\section dispatcher_mutex_work Choosing how to handle a slow request

For a status page, a short callback can read the latest sample and return.
If the browser is sending a large file, \ref AsyncHttpDesign "asynchronous HTTP"
lets the dispatcher handle other sockets between blocks. If a handler
needs its own thread, HttpCmdThreadPool creates one worker per configured
HttpCommand. Increasing the connection count alone does not add workers.
See \ref MaxSockets for the two pools.

Moving a handler to a worker still leaves it holding the mutex on entry.
If the worker waits for a device while holding the lock, the dispatcher
cannot run another protected callback. Before releasing the mutex for
blocking work, arrange independent storage for the work and keep its
dependencies alive. Reacquire the mutex before accessing shared state
and check that the operation is still current. For Lua bindings, follow
\ref LRelMutex "the binding-specific locking rules".

\section dispatcher_mutex_callbacks Timers and shutdown

The SharkSSL OpenSSL dispatcher helper uses a BaTimer with this same mutex.
Its step and completion callbacks can run on either the socket task or the
timer task. Both enter with the lock held. See \ref SoDispGuide.

At shutdown, stop new work and finish pending callbacks before freeing
their data. Stop the worker pool before destroying its server, and keep
the dispatcher and mutex alive through server cleanup.

\sa ThreadMutex, SoDisp::getMutex, SoDisp::mutexSet,
SoDisp::mutexRelease,
HttpServer::getDispatcher, HttpRequest::getServer,
HttpResponse::getRequest, SoDispCon::getDispatcher,
<a href="../../introduction.html#threads">Using multiple threads</a>.
*/


/** Socket event loop shared by a set of connections.
 *
 * Each SoDispCon represents one socket. Register it with addConnection(),
 * then enable the direction you need with activateRec() or activateSend().
 * When a socket is ready, run() calls its receive or send-ready callback
 * with the dispatcher mutex held. The callback tries the I/O and decides
 * what to wait for next. The network port supplies the wait mechanism.
 *
 * The application owns the dispatcher and its mutex. Registration borrows
 * each connection from its owner, who keeps it at the same address until removal.
 * An HttpServer or a SharkSSL OpenSSL client can share a running dispatcher.
 * See \ref SoDispDesign for the event loop, \ref SoDispGuide for a
 * walkthrough, \ref DispatcherMutext for locking, and \ref NativeStart
 * for server startup.
 * The <a href="../../introduction.html#oo_c">C/C++ mapping</a> explains
 * how to use these operations from C.
 */
typedef struct SoDisp
{
#ifdef __cplusplus

      void *operator new(size_t s) { return ::baMalloc(s); }
      void operator delete(void* d) { if(d) ::baFree(d); }
      void *operator new(size_t, void *place) { return place; }
      void operator delete(void*, void *) { }

      /** Initialize the dispatcher. Call run() when ready to handle events.
       * @param[in] mutex Borrowed ThreadMutex that outlives the dispatcher.
       * The OpenSSL helper requires a non-NULL mutex shared with its BaTimer.
       * NULL is only suitable for ports configured to run without a mutex.
       */
      SoDisp(ThreadMutex* mutex);

      /** Acquire the dispatcher mutex from a thread that does not own it.
       * Pair each call with mutexRelease(). Socket callbacks already own it.
       */
      void mutexSet();

      /** Release the mutex currently owned by this thread.
       * Recursive acquisition/release is not portable across ThreadLib ports.
       * Releases the mutex set with function SoDisp::mutexSet.
       */
      void mutexRelease();

      /** @return Borrowed configured mutex, possibly NULL in a no-mutex setup.
       * Does not acquire it.
       */
      ThreadMutex* getMutex();

      /** Register a connection without enabling events.
       * @param[in,out] con Borrowed initialized connection associated with this
       * dispatcher, not already registered. Call activateRec/activateSend next. */
      void addConnection(SoDispCon* con);
      /** Ask the dispatcher to call the connection's receive callback.
       * @param[in,out] con Registered connection whose receive events are
       * currently inactive. Install the callback before enabling it. A peer
       * closing the stream can also make the socket readable. */
      void activateRec(SoDispCon* con);
      /** Disable receive events without closing or unregistering the connection.
       * @param[in,out] con Registered connection with receive events active. */
      void deactivateRec(SoDispCon* con);
      /** Ask for a callback when a write can make progress. Disable send
       * events once the write finishes to avoid repeated callbacks.
       * @param[in,out] con Registered valid connection with a send callback and
       * send events currently inactive. Requires BA_HAVE_SOCKET_WRITE_EVENTS.
       * On ports without that capability this call has no effect. */
      void activateSend(SoDispCon* con);
      /** Disable send-ready events without closing or unregistering the connection.
       * @param[in,out] con Registered connection with send events active.
       * On ports without BA_HAVE_SOCKET_WRITE_EVENTS this call has no effect. */
      void deactivateSend(SoDispCon* con);
      /** Unregister a connection without closing or freeing it.
       * @param[in,out] con Registered connection. Deactivate both receive and
       * send events before removal; repeated removal is incorrect usage. */
      void removeConnection(SoDispCon* con);

      /** Ask the active run() loop to return when it next checks its exit flag.
       * A callback can request exit directly. From another task, hold the
       * dispatcher mutex. A socket wait may continue until a port event or
       * timeout wakes it. The generic port clears the flag on entry to run().
       */
      void setExit();

      /** Wait for socket activity and invoke callbacks on the calling thread.
       * Call from one thread per dispatcher with its mutex released. The loop
       * acquires the mutex for callbacks and releases it while waiting.
       * @param[in] timeout Signed wait interval in milliseconds. A negative
       * value (C++ default -1) runs until an exit request. On the generic
       * select port a nonnegative value allows return after an idle wait.
       * Zero polls monitored sockets. With no sockets the port sleeps for its
       * internal poll delay. Continuous activity can keep the call running.
       * Other ports have their own wait behavior. Use a timer for a protocol
       * deadline. The loop returns no socket error status.
       * See \ref SoDispDesign for the event loop and
       * \ref sodisp_design_wakeup for activation from a worker thread.
       */
      void run(S32 timeout=-1);
#endif
      DISPATCHER_DATA;
      ThreadMutex* mutex;
      void* timeoutO; /* Port-private, borrowed under the dispatcher mutex. */
      BaBool doExit;
} SoDisp;

#ifdef __cplusplus
extern "C" {
#endif
/** @copydoc SoDisp::SoDisp
 * @param[in,out] o Caller-owned dispatcher instance. */
BA_API void SoDisp_constructor(SoDisp* o, ThreadMutex* mutex);
#ifndef SoDisp_destructor
/** Run the port's dispatcher cleanup after run() has returned and all users
 * have released their connections. Ports that need no cleanup leave this empty.
 * @param[in,out] o Caller-owned SoDisp. Its mutex must still be valid. */
#define SoDisp_destructor(o)
#endif
/** @copydoc SoDisp::addConnection
 * @param[in,out] o Caller-owned dispatcher instance. */
BA_API void SoDisp_addConnection(SoDisp* o, struct SoDispCon* con);
/** @copydoc SoDisp::activateRec
 * @param[in,out] o Caller-owned dispatcher instance. */
BA_API void SoDisp_activateRec(SoDisp* o, struct SoDispCon* con);
/** @copydoc SoDisp::deactivateRec
 * @param[in,out] o Caller-owned dispatcher instance. */
BA_API void SoDisp_deactivateRec(SoDisp* o, struct SoDispCon* con);
#if !BA_HAVE_SOCKET_WRITE_EVENTS
/** @copydoc SoDisp::activateSend
 * @param[in,out] o Caller-owned dispatcher instance. */
#define SoDisp_activateSend(o, con)
/** @copydoc SoDisp::deactivateSend
 * @param[in,out] o Caller-owned dispatcher instance. */
#define SoDisp_deactivateSend(o, con)
#else
/** @copydoc SoDisp::activateSend
 * @param[in,out] o Caller-owned dispatcher instance. */
BA_API void SoDisp_activateSend(SoDisp* o, struct SoDispCon* con);
/** @copydoc SoDisp::deactivateSend
 * @param[in,out] o Caller-owned dispatcher instance. */
BA_API void SoDisp_deactivateSend(SoDisp* o, struct SoDispCon* con);
#endif
/** @copydoc SoDisp::removeConnection
 * @param[in,out] o Caller-owned dispatcher instance. */
BA_API void SoDisp_removeConnection(SoDisp* o, struct SoDispCon* con);
/** @copydoc SoDisp::run
 * @param[in,out] o Caller-owned dispatcher instance. */
BA_API void SoDisp_run(SoDisp* o, S32 timeout);
#ifdef OSE
union SIGNAL* SoDisp_receive(SoDisp* o, S32 time, SIGSELECT* sel);
#endif
/** @param[in] o Dispatcher, or NULL.
 * @return Borrowed configured mutex, or NULL for no dispatcher/mutex. */
#define SoDisp_getMutex(o) ((o) ? ((o)->mutex) : 0)
/** Acquire the configured mutex; do not acquire recursively.
 * @param[in,out] o Initialized dispatcher with a usable mutex. */
#define SoDisp_mutexSet(o) ThreadMutex_set((o)->mutex)
/** Release the configured mutex owned by this thread.
 * @param[in,out] o Initialized dispatcher. */
#define SoDisp_mutexRelease(o) ThreadMutex_release((o)->mutex)
/** @copydoc SoDisp::setExit
 * @param[in,out] o Dispatcher whose active run loop should exit. */
#define SoDisp_setExit(o) (o)->doExit=TRUE

BA_API void SoDisp_newCon(SoDisp*, struct SoDispCon*);

#ifdef __cplusplus
}
inline SoDisp::SoDisp(ThreadMutex* mutex) {
   SoDisp_constructor(this, mutex); }
inline void SoDisp::addConnection(SoDispCon* con) {
   SoDisp_addConnection(this, con); }
inline void SoDisp::activateRec(SoDispCon* con) {
   SoDisp_activateRec(this, con); }
inline void SoDisp::deactivateRec(SoDispCon* con) {
   SoDisp_deactivateRec(this, con); }
inline void SoDisp::activateSend(SoDispCon* con) {
   SoDisp_activateSend(this, con); }
inline void SoDisp::deactivateSend(SoDispCon* con) {
   SoDisp_deactivateSend(this, con); }
inline void SoDisp::removeConnection(SoDispCon* con) {
   SoDisp_removeConnection(this, con); }
inline void SoDisp::run(S32 timeout) {
   SoDisp_run(this, timeout); }
inline ThreadMutex* SoDisp::getMutex() {
   return this->mutex; }
#ifdef OSE
inline union SIGNAL* SoDisp::receive(S32 time, SIGSELECT* sel) {
   return SoDisp_receive(this, time, sel); }
#endif
inline void SoDisp::mutexSet() { SoDisp_mutexSet(this); }
inline void SoDisp::mutexRelease() {SoDisp_mutexRelease(this);}
inline void SoDisp::setExit() { SoDisp_setExit(this); }

#endif

void SoDisp_setTimeout(
   SoDisp* o, BaTime t, void (*cb)(void* object), void* object);


#endif
