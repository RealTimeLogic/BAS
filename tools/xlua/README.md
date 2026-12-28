# xlua, the Lua interpreter with a built-in web server {#xlua}

xlua runs Lua scripts from the command line and includes the Barracuda App Server (BAS). You can use it to send an HTTPS request from a script or serve a page while you work at the Lua prompt. The server starts with no listening ports. Your Lua code chooses when and where to accept connections.

If you have the BAS SDK, xlua is in its `bin` directory. With that directory on your `PATH`, run `xlua` to open the interactive prompt, or `xlua myscript.lua` to run a script. xlua normally exits when the script finishes.

At startup, xlua reads 48 random bytes from the operating system to seed
its random number generator. If that fails, xlua prints a warning and
continues running your script, but calls such as `ba.rndbs(32)` raise an
error. Restore access to the operating system's random source and restart
xlua before using TLS or generating keys.

During development, run `xlua myapp` from the parent directory or `xlua .` inside `myapp`. Both run `main.lua`. After packaging the directory's contents, run `xlua myapp.zip` without changing your scripts. Use `require` for modules and `appio:dofile()` or `appio:loadfile()` for scripts relative to the application root. See the [application example](https://realtimelogic.com/ba/doc/en/xlua.html#xlua_zip) for the file layout and search order.

## Serve a page from the Lua prompt {#xlua_listener}

Save the following as `hello.lua` in your working directory.

```lua
-- Register a handler for requests to /probe/.
dir = ba.create.dir("probe")
dir:setfunc(function(_ENV)
   response:write("Hello from xlua")
   return true
end)
dir:insert()

-- Accept requests from this computer only. Keep the handle so you can close it at the prompt.
listener = assert(ba.create.servcon(18085, {intf = "127.0.0.1"}))
```

Run `xlua -i hello.lua`. The `-i` option opens the prompt after the script finishes, so the server can handle requests while xlua waits for your next command. Open `http://127.0.0.1:18085/probe/` in a browser. The page displays **Hello from xlua**. Enter `listener:close()` at the Lua prompt to close the port.

The prompt reads from standard input, and `print` writes to standard output. To leave the prompt or end a script with a specific exit status, use `os.exit(code, true)`. xlua waits for its workers and runs Lua finalizers before exiting. Call this form from the command-line script, the prompt, or a Lua coroutine on the same native thread. A server callback or BAS worker that calls it gets a Lua error because it would have to wait for itself. Use `os.exit(code)` for an immediate process exit from either context. The optional status code is an integer (default `0`), or a boolean (`true` for success, `false` for failure).

## Build xlua from source {#xlua_build}

Place the matching [BAS-Resources](https://github.com/RealTimeLogic/BAS-Resources) checkout beside the BAS directory, or set `BASRESOURCEDIR` to its path. The build needs a C compiler, GNU Make 3.81 or later, Info-ZIP's `zip`, and standard command-line file utilities.

On Linux or macOS, run these commands from the BAS root.

```sh
# Put the executable in build/xlua and check that it can run Lua.
make -f xlua.mk ODIR=build/xlua
build/xlua/xlua -e 'print(_VERSION)'
```

On Windows, use an MSVC developer command prompt with a compiler that supports `/std:c11` and `/sourceDependencies`. Put the BAS SDK's `bin` directory first on `PATH`, or supply equivalent tools, including GNU `sed` and `find`. From the BAS root, run the same Make command, then run `build\xlua\xlua.exe -e "print(_VERSION)"`.

The version check prints the Lua version on either platform. The executable embeds its Lua modules and trusted certificate authorities, so you can run it independently of the build tools and source trees.

In the full SDK, `make -f BuildTools.mk lua` builds xlua for the host and installs it in `bin`. The SDK's `BuildTools` target also includes xlua. The SDK build compiles `amalgamation/BAS.c`. In the public BAS repository, the makefile compiles `src/BAS.c` along with the thread, network and disk sources for the target.

xlua uses Mako Server's SharkSSL assembler selection. Run `make -f xlua.mk sharkssl-info` with your usual target and compiler settings to see which backend and files it selects. Both layouts support MSVC assembly for Win32 and x64, and GCC assembly for x64 and Arm64 on Linux and QNX. Other targets use C. To disable automatic assembly, build with `make -f xlua.mk SHARKSSL_ASM=off`.

## Choose plugins {#xlua_plugins}

Make reports which plugins it includes. For the plugins in the table, paths are relative to the BAS root. To use sources in another location, set the directory variable on the Make command line. To omit a plugin, set its directory variable to an empty value, for example `LPEGDIR=`.

| Plugin | Default source directory | Make variable | What Lua can use |
| --- | --- | --- | --- |
| LPeg | `../LPeg` | `LPEGDIR` | The `lpeg` and `re` pattern-matching modules. |
| Lua Protobuf | `../lua-protobuf` | `PROTOBUFDIR` | `pb`, `protoc`, `serpent` and the Sparkplug B resources. |
| SQLite | SDK `xrc/sql` or public `src` | `SQLITEDIR` | `luasql.sqlite()`. Point the variable at the directory containing `sqlite3.c` and its headers, or use `NO_SQL=1` to omit SQLite. |

For example, place LPeg beside BAS and run the following from the full SDK root. The match consumes the three `a` characters and returns `4`, the position of the next character.

```sh
# Build xlua with LPeg, then try the bundled re module.
make -f BuildTools.mk lua
bin/xlua -e "print(require('re').match('aaab', [=['a'+]=]))"
```

The multicast DNS (mDNS) responder, Lua debugger and Mako binary module interface are enabled by default. Set `XLUA_MDNS=0`, `XLUA_DEBUGGER=0` or `XLUA_MODULE_INTERFACE=0` to turn off the corresponding feature. When mDNS is enabled, the script creates its responder explicitly.

### OPC UA profiles {#xlua_opcua}

Make selects the full OPC UA (OPC Unified Architecture) profile when the native provider and its BAS-Resources Lua modules are available. To choose a profile yourself, set `BA_ENABLE_LUA_OPCUA` to one of these numbers.

| Value | What the build includes |
| --- | --- |
| `0` | Omits OPC UA. |
| `1` | Bundles the full provider and its Lua modules. |
| `2` | Registers an external provider. Supply matching BAS headers, the provider's objects or sources, and its Lua modules. |
| `3` | Bundles the minimal provider and the Lua modules listed in the minimal profile manifest. Requires matching BAS headers and the minimal native provider. |

### Add your own bindings or Lua modules {#xlua_bindings}

Set `XLUA_CUSTOM_SOURCES` to a space-separated list of C source files and `XLUA_OPEN_BINDINGS` to the name of your registration function. xlua calls the function with the signature `void name(lua_State* L)` during startup. If you use the Mako tutorial's `MyCustomBindings.c` and `MyCustomBindings_wrap.c`, put them in the BAS root and Make picks them up automatically.

To bundle your own Lua modules or data files, set `XLUA_LUA_DIR` to their directory. The build preserves its subdirectory structure in the embedded resources.

## Build for a different target {#xlua_targets}

By default, Make puts each operating system, compiler architecture and debug or release configuration in its own directory under `obj/xlua`. Use `DEBUG=1` for a debug build, `XLUA_OBJROOT` to move the output tree, or `ODIR` to choose the exact output directory. Make tracks changes to compiler flags, sources, headers and embedded resources. Give simultaneous builds with different settings separate output directories.

Run the command that matches your target from the BAS root.

```sh
# Use the epoll dispatcher on Linux.
make -f xlua.mk BA_USE_EPOLL=1

# Cross-compile for 64-bit Arm Linux with the GNU toolchain.
make -f xlua.mk XLUA_TARGET=Linux CROSS_COMPILE=aarch64-linux-gnu-

# For 64-bit x86 QNX, first load the QNX Software Development Platform (SDP) environment.
make -f xlua.mk OS=QNX QNX_VARIANT=gcc_ntox86_64
```

QNX uses the poll dispatcher by default. Cross builds leave xlua in the target output directory. To embed the resource ZIP, Make compiles the supplied `bin2c.c` with a compiler that runs on the build host. Set `HOSTCC` to select that compiler, or set `BIN2C` to an existing host executable. For example, in a Windows QNX SDP command prompt, use `make -f xlua.mk OS=QNX BIN2C=C:/barracuda/bin/bin2c.exe`.

