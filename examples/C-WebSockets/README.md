# C++ WebSocket chat example

Build a chat server that sends text and JPEG images between browser clients.
The server is written in C++, the client in JavaScript, and communication
uses the [Barracuda Embedded Web Server (BWS) WebSocket API](https://realtimelogic.com/ba/doc/en/C/reference/html/group__WebSockets.html).

![Barracuda Embedded Web Server](https://realtimelogic.com/GZ/images/BarracudaWebServer.svg)

The supplied Linux and Windows projects compile `src/BWS.c`. You can also
use the example in a Barracuda App Server (BAS) application that compiles
`src/BAS.c`; compile only one of those libraries. For application logic in
Lua, see the [BAS Lua WebSocket API](https://realtimelogic.com/ba/doc/en/lua/SockLib.html#WebSockets)
and [interactive tutorials](https://tutorial.realtimelogic.com/).

<a id="how-to-compile-and-run-the-websocket-chat-example"></a>

## Try the chat

Build on your computer first, then adapt the startup and porting layers
for your device.

1. [Build the server](#build-the-server) and start it.
2. Read the HTTP port in the startup output. Open `http://localhost:<port>/` in two browser windows on the same computer.
3. Enter a message in the text box at the bottom of either window.
4. Drop a JPEG image of at most 65,535 bytes into either window.

Messages and images appear in both windows. The client sends messages as WebSocket text frames and JPEGs as binary frames.

![Host Build](HostBuild.gif)

<a id="how-to-compile-the-c-code"></a>

## Build the server

### Linux

With GCC, G++, and Make installed, run these commands from the repository root.

```sh
cd examples/C-WebSockets
make
./ChatServer
```

### Windows

For a first run, open [VcMake/example.sln](VcMake/example.sln) in Visual Studio,
select `Debug|Win32`, and run the project. This configuration reads the
browser files from [html](html), so you can edit them and reload the page.

The `Release|Win32` configuration embeds the same files. With `zip.exe` and
`bin2c.exe` on your path, run these commands in Command Prompt from
`examples\C-WebSockets`, then build the Release configuration in Visual Studio.

```bat
if not exist obj\release mkdir obj\release
BuildZip.bat
```

The project compiles the generated `obj\release\html.zip.c` into the executable.

### RTOS

For a real-time operating system (RTOS), choose how to store the browser
files: embed them in the firmware, or serve them from a filesystem.
Embedding the files lets you try the example before adding filesystem
support.

The following Linux build shows how to embed the files. It needs `zip`
and the C/C++ toolchain. Run it from `examples/C-WebSockets`:

```sh
# Build the resource tool, then create the ZIP and C array in a subprocess.
mkdir -p obj/release
gcc -o obj/release/bin2c ../../tools/bin2c.c
PATH="$PWD/obj/release:$PATH" bash BuildZip.sh
# GCC selects C++ for ChatServer.cpp; link the C++ runtime explicitly.
gcc -o ChatServer -I../../inc -I../../inc/arch/Posix -I../../inc/arch/NET/Posix\
    ../../src/BWS.c\
    ../../src/arch/Posix/ThreadLib.c ../../src/arch/NET/generic/SoDisp.c\
    ../HostInit/HostInit.c ../HostInit/Main.c\
    src/ChatServer.cpp\
    obj/release/html.zip.c\
    -lpthread -lm -lstdc++
```

For the device build, add these files to your project:

| File | Purpose |
| --- | --- |
| `src/BWS.c` | Web server library. |
| `src/arch/<OS>/ThreadLib.c` | Thread port for your RTOS. |
| `src/arch/NET/<NET>/SoDisp.c` | Dispatcher for your network stack. |
| `examples/C-WebSockets/src/ChatServer.cpp` | Chat service. |
| `src/DiskIo/<FS>/BaFile.c` | Filesystem port, if using disk resources. |

Paths in this table are relative to the repository root. Select the
matching headers from [Porting Layers](../../doc/compiling.md#porting-layers).
Replace `Main.c` and `HostInit.c` with your target's startup code, then call
`barracuda()` from a dedicated task after initializing the platform and
network. The [Xedge integration guide](../../doc/compiling.md#xedge-rtos)
also describes this startup pattern.

#### Option 1: Using an embedded filesystem

Compile `BaFile.c` and define `BAIO_DISK`. Copy the contents of `html` to
the device, then set the `DiskIo` root in `installVirtualDir()` in
`src/ChatServer.cpp` to that directory.

#### Option 2: Embedding the HTML files in the firmware

Compile `tools/bin2c.c` as a host tool and put `bin2c` on your path. From
`examples/C-WebSockets`, create the resource array:

```sh
# Keep index.html at the ZIP root and export the reader expected by ChatServer.cpp.
cd html
zip -D -r -9 ../html.zip *
cd ..
bin2c -z getZipReader html.zip html.zip.c
```

Add `html.zip.c` to the device build and leave `BAIO_DISK` undefined.

## Random-generator initialization

The [example RNG helper](../HostInit/ExampleRng.h) uses a predictable seed
for native SharkSSL. For production TLS or authentication, call
`sharkssl_entropyEx` with at least 48 bytes from a secure platform source
and check the result. Later native reseeds require at least 32 fresh bytes.
In a PSA Crypto build, the helper calls the provider's no-argument
initializer. Configure a secure entropy source in that provider.
