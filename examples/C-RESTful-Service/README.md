# Embedded REST services in C and C++

This example implements a small user-management API with the [Barracuda Embedded Web Server (BWS)](https://realtimelogic.com/products/barracuda-web-server/). It shows how to route requests, parse JSON, and send responses using the native C APIs. The accompanying tutorial, [Designing Embedded RESTful Services in C and C++](https://realtimelogic.com/articles/Designing-Embedded-RESTful-Services-in-C-and-C), explains the code.

Use this example with a C-only toolchain or when you want direct control over request handling. If you prefer typed route parameters and reusable response helpers, try the [Modern C++ REST Service](../Modern-Cpp-REST-Service/README.md), which requires C++11 and the included `cpp/rest` library. Both use the same BWS server and JSON APIs.

## Build and run

On Linux, use GCC and Make. Run these commands from the repository root.

```sh
cd examples/C-RESTful-Service
make
./restservice
```

On Windows, open [RestService.vcxproj](RestService.vcxproj) in Visual Studio, select `Debug|x64` or `Release|x64`, and run the project. Both the Makefile and the Visual Studio project build the C implementation.

Read the HTTP port in the startup output and open `http://localhost:<port>/api/users` in a browser. A fresh server returns `[]`, the empty list of users.

For an embedded target, select the appropriate [thread and network ports](../../doc/compiling.md#porting-layers) and replace the shared host startup with your device's startup code.

The example also opens an HTTPS listener when SharkSSL is enabled. Supply a
device certificate and platform entropy before using it in a product. Both
the C and C++ versions use the shared [example RNG helper](../HostInit/ExampleRng.h).

## Try the API

Start with an empty user table. Restart the example before repeating the test.
Open another terminal in this example directory. [TestApi.py](TestApi.py) uses HTTP port 80 by default. If your server chose a different port, edit the script's `BASE_URL` to match, for example `http://localhost:9357/api/users`. Run it with Python and the `requests` package.

```sh
python -m pip install requests
python TestApi.py
```

The script fills all ten slots and checks that the server rejects another user.
It also checks that you can fetch, update, delete, and replace user 10 and
that a request for user 11 returns HTTP 404.

## Find your way around the code

| File | Purpose |
| --- | --- |
| `src/RestService.c` / `src/RestService.cpp` | C and C++ versions of the service. |
| `src/RestJsonUtils.c` | JSON parsing and encoding helpers. |
| `../HostInit/Main.c` | Entry point for desktop and server operating systems. |
| `../HostInit/HostInit.c` | Shared host initialization. |
| `../../src/BWS.c` | Barracuda Embedded Web Server library. |
| `../../src/arch/Posix/ThreadLib.c` | POSIX thread port. |
| `../../src/arch/NET/generic/SoDisp.c` | Socket dispatcher. |
