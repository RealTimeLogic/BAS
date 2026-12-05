# C++ REST library for BAS and BWS

Use this C++11 library to add REST routes to a native
[Barracuda App Server](https://realtimelogic.com/products/barracuda-application-server/)
(BAS) or [Barracuda Web Server](https://realtimelogic.com/products/barracuda-web-server/)
(BWS) application. It handles route matching, typed parameters, request bodies,
and responses. Mount a `RestService` in the server's
[Virtual File System (VFS)](https://realtimelogic.com/ba/doc/en/VirtualFileSystem.html)
alongside your other pages and resources.

For a complete build you can run, start with the
[REST service and device console example](../../examples/Modern-Cpp-REST-Service/README.md).
This guide covers integration and API behavior.

The router uses fixed capacities and does not allocate memory during route
dispatch. It needs no regular-expression engine, run-time type information
(RTTI), coroutines, `std::function`, or `std::string`.

## Files

- [Rest.h](inc/bas/rest/Rest.h) declares the public API and defines the router's storage limits.
- [Rest.cpp](src/Rest.cpp) implements route matching, parameter parsing, and response helpers.

Add both `cpp/rest/inc` and the normal BAS/BWS include directories to the
C++ include path. Compile `cpp/rest/src/Rest.cpp` as C++11 or newer. Compile
the selected BAS/BWS amalgamation and porting layers as C, then link the final
program with a C++ linker.

With `cpp/rest/inc` on the include path, include the public header in your application.

```cpp
#include <bas/rest/Rest.h>
```

## Minimal use

This shortened example mounts `/api/health` and a device-control route.
Supply your own `updateDevice()` function. Call `installApi()` once during
server startup, and check route-registration results in application code.

```cpp
#include <bas/rest/Rest.h>

static RestRouter router;

static void installApi(HttpServer& server)
{
   router.get("/health",
      [](RestContext&, RestRequest&, RestResponse& response) -> RestResult {
         return response.json(200, "{\"status\":\"ok\"}");
      });

   router.post("/gpio/{pin:int}/set/{state:uint}",
      [](RestContext& context, RestRequest& request,
         RestResponse& response) -> RestResult {
         S32 pin;
         U32 state;
         if(!request.getIntParameter("pin", pin) ||
            !request.getUnsignedParameter("state", state))
            return response.error(400, "Invalid parameters");

         bool ok = context.withServerUnlocked([&] {
            return updateDevice(pin, state); // no BAS/BWS calls here
         });
         return ok ? response.noContent() :
            response.error(500, "Device update failed");
      });

   static RestService service("api", router);
   server.insertRootDir(service.getHttpDir());
}
```

Register every route before constructing `RestService`. Its constructor
freezes the router, and later registration returns `RestRouteStatus_Frozen`.
The router and service must live as long as the server uses them. The
[complete example](../../examples/Modern-Cpp-REST-Service/src/RestExample.cpp)
checks each registration and stops startup if a route cannot be installed.

## Routing contract

Patterns begin with `/` relative to the `RestService` mount. Supported
parameters are:

- `{name}` or `{name:string}`: one non-empty bounded segment;
- `{name:int}`: strict signed 32-bit decimal;
- `{name:uint}`: strict unsigned 32-bit decimal;
- `{name:path}`: a bounded non-empty remainder and therefore the final pattern
  component.

Static components take precedence over numeric parameters, numeric parameters
over string parameters, and string parameters over path remainders. This is
independent of registration order. Duplicate routes and same-method numeric
ambiguities are rejected during registration.

The supported methods are `GET`, `HEAD`, `POST`, `PUT`, `PATCH`, and `DELETE`.
`RestService` handles `OPTIONS` automatically.

Trailing slashes are strict: `/health` and `/health/` are different. A `HEAD`
request falls back to its matching `GET` handler, and BAS/BWS suppresses the
body while calculating the length.

| Request | Response |
| --- | --- |
| Recognized path with an unsupported method | `405` with the supported methods in the `Allow` header |
| Unknown path | `404` |
| Malformed typed parameter with no other matching route | `400` |
| Request path exceeds `BAS_REST_MAX_REQUEST_PATH` | `414` |

BAS/BWS percent-decodes and performs its dot-segment processing before calling
an `HttpDir_Service`. It rejects malformed escapes and encoded NUL/control
bytes before this layer runs. Consequently, the router matches the normalized
decoded path and does not decode it again. An encoded separator such as `%2F`
is therefore a path separator, not segment data.

## Ownership and allocation

`RestStringView` is borrowed and length-delimited. A missing value has a null
`data()` pointer; a present-but-empty value has non-null data and size zero.
Views returned for route parameters, headers, query parameters, cookies, URI,
and authenticated-user names are valid only during the active handler. Use
`copyTo()` or a buffer owned by your application before retaining data or
handing it to asynchronous work.

Route patterns and small callable objects are copied into the router during
startup. Dispatch itself uses router-owned immutable data and stack-local
parameter state. It does not allocate from the heap. A callable capture larger
than `BAS_REST_HANDLER_SIZE` fails at compile time; use the function-pointer
plus context overload to keep a larger application-owned handler elsewhere.
A callable's own constructor may still allocate.

BAS/BWS may allocate while processing its normal server features, including
header storage, cookie parsing, sessions, and response header growth. The REST
layer does not change those existing policies.

Size each router for the routes your application registers. The first four
limits below affect route registration. The next two bound incoming requests,
and the last sets the storage available for a handler.

| Macro | Default | What the limit controls |
| --- | ---: | --- |
| `BAS_REST_MAX_ROUTES` | 8 | One slot per HTTP method and pattern. Each added slot increases every router's size. A full router returns `RestRouteStatus_RouteCapacity`. |
| `BAS_REST_MAX_SEGMENTS` | 8 | Components per pattern. For example, `/devices/{id}/outputs/{pin}` uses four. Each extra component reserves space in every route slot. Exceeding the limit returns `RestRouteStatus_SegmentCapacity`. |
| `BAS_REST_MAX_PARAMS` | 4 | Named parameters per pattern. Increasing this limit grows the matching state on the stack. Exceeding it returns `RestRouteStatus_ParameterCapacity`. |
| `BAS_REST_MAX_PATTERN_LENGTH` | 96 | Pattern bytes, excluding the terminating NUL, stored in every route slot. The maximum setting is 255. A longer pattern returns `RestRouteStatus_PatternTooLong`. |
| `BAS_REST_MAX_REQUEST_PATH` | 256 | Bytes inspected in the decoded path relative to the service. Longer paths return `414`. This scan limit requires no path buffer. The server may enforce a smaller request-line limit. |
| `BAS_REST_MAX_PARAMETER_LENGTH` | 64 | Bytes in one captured value, including a `{name:path}` remainder. An oversized value is malformed (`400` if no route matches). The router borrows the value from the request. |
| `BAS_REST_HANDLER_SIZE` | 24 | Bytes reserved per route slot for a callable such as a capturing lambda. A larger capture fails to compile. Use the function-pointer and context overload for larger application-owned state. |

Apply the same settings when compiling the library and its callers. Pass
options such as `-DBAS_REST_MAX_ROUTES=12` and `-DBAS_REST_MAX_REQUEST_PATH=192`
to the compiler, or include a shared configuration header before `Rest.h`.

## Dispatcher mutex and application concurrency

BAS/BWS enters the service callback with the dispatcher mutex locked.
`RestContext::withServerUnlocked()` and `RestServerUnlock` use the native
`ThreadReleaseLock(HttpRequest*)` mechanism. The outermost region releases the
mutex and always reacquires it before returning, including exception unwinding
when exceptions are enabled. Nested regions are allowed and do not unlock or
relock twice.

Treat an unlocked region as application-only code:

1. validate and copy all required request input while locked;
2. perform blocking device, database, or other non-BAS work while unlocked;
3. write the response only after the mutex has been reacquired.

Do not call `RestRequest`, `RestResponse` or other BAS/BWS APIs while
unlocked. Releasing the server mutex also removes its incidental
serialization of application state; protect shared device or database
state with an application-owned mutex.

## Bodies and responses

`RestBodyReader` is a stack wrapper over [HttpRecData](https://realtimelogic.com/ba/doc/en/C/reference/html/structHttpRecData.html). It supports bounded incremental consumption without forcing the complete request into RAM. Check `RestRequest::validateBody()` or the reader's validation code, enforce an application-specific maximum, and consume or destroy the reader before the handler returns. Multipart upload and asynchronous upload lifecycles remain the responsibility of the existing `HttpUpload`, `MultipartUpload`, and `HttpAsynchReq` APIs.

`RestResponse` writes directly through `HttpResponse`. `write()`, `send()`,
`beginStreaming()`, and `flush()` propagate native errors such as a peer
disconnect. BAS/BWS chooses buffering and HTTP transfer framing. The `text()`
and `json()` conveniences are for already encoded small bodies. In particular,
`json()` sets the JSON content type but does not validate, escape, or otherwise
encode its argument. Once committed, status and header changes return the
native `E_IS_COMMITTED` error. Header names and values are checked for response
splitting characters, and unknown BAS status codes are rejected.

Use `nativeCommand()`, `nativeRequest()`, `nativeResponse()`, and `writer()` to
access BAS/BWS features directly. Their lifetime and
locking rules remain unchanged.

## JSON parsing and encoding

Both the BAS and BWS C code libraries include native JSON facilities. No
additional JSON library is required:

- [JParser](https://realtimelogic.com/ba/doc/en/C/reference/html/structJParser.html) incrementally parses JSON;
- [JParserValFact](https://realtimelogic.com/ba/doc/en/C/reference/html/structJParserValFact.html) can build a `JVal` tree from parser events;
- [JVal](https://realtimelogic.com/ba/doc/en/C/reference/html/structJVal.html) provides typed extraction from that tree;
- [JEncoder](https://realtimelogic.com/ba/doc/en/C/reference/html/structJEncoder.html) safely escapes and writes JSON to a [BufPrint](https://realtimelogic.com/ba/doc/en/C/reference/html/structBufPrint.html) such as the active
  HTTP response writer.

These APIs complement the REST layer. `RestBodyReader` provides bounded access
to the request body, and `RestResponse::writer()` connects `JEncoder` directly
to the response. The following basic endpoint accepts
`{"message":"hello"}` and returns `{"echo":"hello"}`. The request is fed to
the streaming parser in small chunks; the complete JSON document is never
copied into a fixed-size input buffer:

```cpp
#include <bas/rest/Rest.h>
#include <JEncoder.h>
#include <JParser.h>
#include <JVal.h>

static bool isJsonContentType(RestStringView contentType)
{
   static const char mediaType[] = "application/json";
   size_t i;
   if(!contentType.isPresent() ||
      contentType.size() < sizeof(mediaType) - 1)
      return false;
   for(i = 0; i < sizeof(mediaType) - 1; ++i)
   {
      char ch = contentType.data()[i];
      if(ch >= 'A' && ch <= 'Z')
         ch = (char)(ch + ('a' - 'A'));
      if(ch != mediaType[i])
         return false;
   }
   while(i < contentType.size() &&
         (contentType.data()[i] == ' ' || contentType.data()[i] == '\t'))
      ++i;
   return i == contentType.size() || contentType.data()[i] == ';';
}

static RestResult writeEcho(RestResponse& response, const char* message)
{
   RestResult result = response.setStatus(200);
   if(result.succeeded())
   {
      result = response.setContentType("application/json; charset=UTF-8");
      if(result.succeeded())
      {
         result = response.beginStreaming();
         if(result.succeeded())
         {
            JErr error;
            JEncoder encoder(&error, response.writer());
            int encodeResult = encoder.set("{s}", "echo", message);
            int flushResult = encoder.flush();
            result = RestResult::fromNative(
               encodeResult ? encodeResult : flushResult);
         }
      }
   }
   return result;
}

static RestResult echoJson(RestContext&, RestRequest& request,
                           RestResponse& response)
{
   if(!isJsonContentType(request.contentType()))
      return response.error(415, "Expected application/json");

   RestBodyReader body(request);
   if(!body.isValid())
      return response.error(400, "Invalid request body");

   AllocatorIntf* allocator = AllocatorIntf::getDefault();
   JParserValFact values(allocator, allocator);
   char memberName[64];
   JParser parser(static_cast<JParserIntf*>(&values),
                  memberName, sizeof(memberName), allocator);

   U8 input[256];
   S32 count;
   while((count = body.read(input, sizeof(input))) > 0)
   {
      if(parser.parse(input, (U32)count) < 0)
         break;
   }
   if(count < 0)
      return response.error(400, "Cannot read request body");
   if(parser.getStatus() != JParsStat_DoneEOS)
      return response.error(400, "Malformed JSON");

   const char* message = 0;
   JErr error;
   JVal* root = values.getFirstVal();
   if(root)
      root->get(&error, "{s}", "message", &message);
   if(!root || error.isError() || !message)
      return response.error(400, "String member 'message' required");

   return writeEcho(response, message);
}

static RestRouteStatus registerJsonRoute(RestRouter& router)
{
   // Call during startup, before RestService freezes the router.
   return router.post("/echo", echoJson);
}
```

`JParserValFact` owns the generated `JVal` tree, so extracted string pointers
remain valid only until the factory is destroyed at the end of the handler.
The 256-byte array is only a reusable input chunk; `JParser` retains its parse
state between reads. `JParserValFact` still allocates the generated tree nodes
and strings. The example uses the default BAS/BWS allocator, but a
memory-constrained target should supply an application-owned bounded allocator
and enforce any application-specific document limits. See the [JSON Library Tutorial](https://realtimelogic.com/ba/doc/en/C/reference/html/md_en_C_md_JSON.html) for details.

## Language and error model

The required language level is C++11. RTTI is not used. Normal failures use
`RestResult`, `RestRouteStatus`, and native BAS/BWS codes. Builds may disable
exceptions. When exceptions are enabled, `RestService` catches all exceptions
at the C callback boundary and emits a controlled `500` if the response is not
already committed; no exception crosses into C.

Handler captures are shared immutable route state. If a handler mutates a
captured application object, synchronization is the application developer's
responsibility, particularly inside unlocked regions.

For access control, attach the existing `HttpDir` authenticator/authorizer to
`RestService::getHttpDir()`. Put route-specific validation in a handler or a
small wrapper function. Use the request and response APIs to read headers,
write cross-origin resource sharing (CORS) headers, and add logging. The
library does not provide a middleware chain.
