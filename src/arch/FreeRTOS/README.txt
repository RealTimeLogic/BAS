Barracuda Web Server and App Server on FreeRTOS
==============================================

Use this port to run Barracuda Embedded Web Server (BWS) or Barracuda
App Server (BAS) with FreeRTOS+TCP or lwIP. BWS provides native C/C++ web
services. BAS adds Lua and Lua Server Pages (LSP).

For a first BAS application, start with Xedge in examples/xedge. Its build
guide covers resources, startup and hardware bindings.
  https://github.com/RealTimeLogic/BAS/blob/main/doc/compiling.md#xedge-rtos

Choose the sources for your board
---------------------------------

Start with a working FreeRTOS network project. The following steps use
the full SDK and compile the core and port separately. For other layouts,
see "Full SDK source layout" below.

1. Define BA_FREERTOS for the server and application. Compile one core
   as C and add src/arch/FreeRTOS/ThreadLib.c.

     amalgamation/BWSCore.c    Native C/C++ application
     amalgamation/BASCore.c    Application using Lua or Xedge

   Enable timers, mutexes and task notifications in FreeRTOSConfig.h.
   Include xTaskGetCurrentTaskHandle, vTaskDelay and vTaskDelete.

2. Add one dispatcher and the matching include paths. Keep your board's
   kernel and network headers on the include path.

   FreeRTOS+TCP
     Source     src/arch/FreeRTOS/SoDisp.c
     Headers    inc/arch/FreeRTOS, inc

     Enable ipconfigSUPPORT_SELECT_FUNCTION=1 in FreeRTOSIPConfig.h.
     Define BA_FREERTOS_PLUS_TCP with an empty value for this source
     file (-DBA_FREERTOS_PLUS_TCP= with GCC, /DBA_FREERTOS_PLUS_TCP=
     with MSVC). The file tests the macro before including HttpCfg.h.
     Without it the file compiles but supplies no SoDisp_run function.

   lwIP
     Source     src/arch/NET/LwIP/SoDisp.c
     Headers    inc/arch/NET/LwIP, inc/arch/FreeRTOS, inc

     Define BA_LWIP throughout the build. Both port directories contain
     HttpCfg.h, so put the lwIP directory first. See "FreeRTOS and lwIP"
     below for the required lwipopts.h settings.

3. Add your application. Check the compiler's include trace for the
   selected HttpCfg.h and the FreeRTOS ThreadLibArch.h. Check the link
   map for a single definition of SoDisp_run.

Memory allocation
-----------------

The separate core build above uses the C runtime's malloc, realloc and
free by default. Lua makes frequent use of realloc.

To use dlmalloc, set BA_ALLOCATOR=BA_ALLOCATOR_DLMALLOC throughout the
build. Both SDK cores include xrc/malloc/dlmalloc.c with this setting.
Compiling it separately would duplicate the allocator. For a native BWS
build, set NO_MALLINFO=1 to omit the Lua memory statistics functions
and their Lua header dependency.

In your C startup file, reserve a dedicated heap and initialize it before
the first Barracuda allocation.

  #include <dlmalloc.h>

  /* Example heap size. Measure your application's peak use. */
  static char poolBuf[1024 * 1024];
  static void initServerHeap(void)
  {
     init_dlmalloc(poolBuf, poolBuf + sizeof(poolBuf));
  }

Call initServerHeap() from a task before starting the server. Its mutexes
require FreeRTOS support. Keep the buffer alive for the server's lifetime.
Budget separately for task stacks and network buffers.

Optional FreeRTOS+FAT storage
----------------------------

For writable files, add xrc/DiskIo/FreeRTOS-FAT/BaFile.c and initialize
the filesystem before using it. Barracuda calls its native filesystem
adapter DiskIo. It supports uses such as file uploads, WebDAV, and the
Web File Manager.

You can also keep the web application in an embedded ZIP and serve it
through ZipIo, without a native filesystem. NetIo provides another option
for loading files over the network during development.

Start the server
----------------

Install the board's fatal error handler with HttpServer_setErrHnd before
starting the server. The handler must not return. If you enable tracing,
use HttpTrace_setFLushCallback and write the supplied number of bytes.

Wait for the network interface to have an address. Run the server in a
dedicated task and check that xTaskCreate returns pdPASS. Choose its
priority for your system and measure the stack high-water mark under load.

For a first test, follow doc/en/Porting.html#first-request. It adapts
the SDK's status example to expose serveStatus() to a C task. If your
chosen example supplies barracuda() instead, call that entry point.
Handle startup errors and dispatcher exit in the task. Before using TLS,
initialize the board's entropy source and set the clock.

FreeRTOS and lwIP
-----------------

Use the netconn API with the RTOS. Set these options in lwipopts.h and
rebuild lwIP and the application with the same configuration.

#define NO_SYS                          0
#define LWIP_NETCONN                    1
#define LWIP_NETCONN_SEM_PER_THREAD     1
#define LWIP_DNS                        1
#define LWIP_SO_RCVTIMEO                1
#define LWIP_NETCONN_FULLDUPLEX         1

Check your lwIP version's full-duplex requirements. With per-thread
semaphores, the system port must implement LWIP_NETCONN_THREAD_SEM_GET,
LWIP_NETCONN_THREAD_SEM_ALLOC and LWIP_NETCONN_THREAD_SEM_FREE. Check
semaphore setup and cleanup for each task that uses the netconn API.
Building the Barracuda sources alone cannot check these hooks.

Optional IPv6 support requires lwIP 2.1 or later with both LWIP_IPV4=1 and
LWIP_IPV6=1. Compile BAS with BA_ENABLE_IPV6=1; leaving it disabled retains
the IPv4-only port. IPv6 sockets are IPv6-only, so create separate IPv4 and
IPv6 listeners when serving both families. Enable LWIP_IPV6_SCOPES for
link-local addresses. Scoped literals accept an interface index or lwIP
interface name, for example fe80::1%2 or fe80::1%ap1. Returned scoped
addresses include the numeric index. The application must configure IPv6
addresses on each interface; BAS does not configure the network stack.

The UDP port is shared across lwIP targets. The recorded ESP32-S3 tests
used the following limits and buffer settings: lwIP's 16-bit
pbuf total length limits ordinary IPv6 UDP payloads to 65487 bytes
(65535 minus 40 IP and 8 UDP header bytes); IPv4 permits 65507
bytes. Larger outgoing datagrams fail before allocation. Receiving
fragmented packets requires IPv6 reassembly and enough native
reassembly/driver buffers. The S3 tests use 64 reassembly pbufs and 64
dynamic Wi-Fi RX buffers; these are on-demand driver buffers, not a
BAS temporary receive allocation. Other targets must size their own
pools.

Warning: with IPv6 reassembly enabled, the tested ESP-IDF 6.1 stack on ESP32-S3
asserted in ip6_reass and rebooted on an incoming fragmented IPv6 UDP payload
of 65488 bytes; 65487 bytes passed. The failure occurs in lwIP before BAS
receives the packet, so BAS receive-buffer handling cannot prevent it.
Xedge32 uses the SDK's unmodified IPv6 reassembler and permits builds with
IPv6 reassembly enabled. This known native-stack issue remains until fixed
in the SDK; Xedge32 does not apply an automatic lwIP patch.

Mutex release remains conditional on the caller, blocking mode and
termination marker. Enabling IPv6 leaves this behavior unchanged. Retest
blocked read and write cancellation with both address families.

The lwIP netconn callback reports socket events but has no user-data
pointer. By default, the BAS port stores its pointer in an integer field,
which requires sizeof(int) == sizeof(void*). If those sizes differ on your
target, add a void* callbackData member at the end of lwIP's struct netconn
in api.h:

  netconn_callback callback;
  void* callbackData; /* User data for the BAS socket-event callback. */
};

Set the Boolean option BA_LWIP_USE_NETCONN_CALLBACK_DATA=1 consistently
across the build. Its default is 0. See src/arch/NET/LwIP/SoDisp.c for the
callback implementation.

Full SDK source layout
----------------------

The full SDK and the GitHub package use different source layouts. For an
SDK build with explicitly selected ports, use these equivalents:

  GitHub package                 Full SDK
  src/BAS.c                      amalgamation/BASCore.c
  src/BWS.c                      amalgamation/BWSCore.c
  src/arch/NET/                   src/arch/NET/
  inc/arch/NET/                   inc/arch/NET/
  src/DiskIo/                    xrc/DiskIo/
  src/dlmalloc.c                 Included by the core when selected

ThreadLib.c and the OS-specific header directories keep the same paths.
Both core files include zlib.

The SDK also provides amalgamation/BAS.c and amalgamation/BWS.c, which
include the default target ports. The BWS.c FreeRTOS profile selects
lwIP and defaults to dlmalloc. If you use a wrapper, omit the separate
core and port sources above. See amalgamation/README.txt for the SDK
source choices and examples/xedge/readme.html for Xedge builds.
