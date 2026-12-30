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
 *   $Id: HttpMuxDir.h 7280 2026-12-30 21:45:56Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2008
 *
 *   For the license terms applicable to this software, see the
 *   accompanying licensing information or your license agreement
 *   with Real Time Logic LLC.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

/** @file HttpMuxDir.h */

#ifndef __HttpMuxDir_h
#define __HttpMuxDir_h

#include <HttpServer.h>


/** HttpMuxDir HttpDir Multiplexer captures many resource requests and
    feeds all resource requests to one page.
    The HttpMuxDir class makes it possible to have an LSP or CSP page
    handle multiple URL's. The HttpMuxDir class is typically used in
    Representational State Transfer (REST) design. Another use for this
    class is to design a template based page design, where all pages
    use a common header and footer.

   The page can get the full URI by calling:

   C/C++ code HttpResponse::getRequestURI.

   LSP: request:uri()

   The URI is typically used as a path for opening HTML page fragments
   or for searching in a database.

   The page can signal that it did not handle the request by leaving the response untouched: no output operation, no
   committed response, and status code still 200. The virtual
   file system will, in this case, continue searching for the requested resource.

*/
typedef struct HttpMuxDir
#ifdef __cplusplus
: public HttpDir
{
 /** Create an HttpMuxDir instance.
   \param name Borrowed NUL-terminated HttpDir name, valid throughout use;
   NULL selects an empty name.

   \param startDir Required borrowed directory from which to resolve the
   target. It must outlive this multiplexer.

   \param muxResource Required borrowed NUL-terminated path from startDir
   to a CSP or LSP page. One leading slash is ignored. Keep this string valid
   and unchanged for the lifetime of the multiplexer.
 
   \param priority Signed directory priority, default zero; see HttpDir.
   Construction does not resolve the target or report whether it exists.
*/
      HttpMuxDir(const char* name,
                 HttpDir* startDir,
                 const char* muxResource,
                 S8 priority=0);

#else
#if 0
}
#endif
{
   HttpDir super; /* Inherits from HttpDir */
#endif
   HttpDir_Service orgService;
   HttpDir* startDir;
   const char* muxResource;
} HttpMuxDir;

#ifdef __cplusplus
extern "C" {
#endif 
/** Initialize a multiplexer; see HttpMuxDir::HttpMuxDir.
 * @param[out] o Caller-owned object.
 * @param[in] name Borrowed directory name, valid throughout use; NULL means empty.
 * @param[in] startDir Borrowed target directory, valid throughout use.
 * @param[in] muxResource Borrowed NUL-terminated target path, valid throughout use.
 * @param[in] priority Signed directory priority.
 * No target lookup is performed until a request is served. */
void HttpMuxDir_constructor(
   HttpMuxDir* o,
   const char* name,
   HttpDir* startDir,
   const char* muxResource,
   S8 priority);
#ifdef __cplusplus
}
inline HttpMuxDir::HttpMuxDir(const char* name,
                              HttpDir* startDir,
                              const char* muxResource,
                              S8 priority) {
   HttpMuxDir_constructor(this,name,startDir,muxResource,priority);
}
#endif

#endif
