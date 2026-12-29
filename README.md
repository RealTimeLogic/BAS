# Barracuda Web Server and App Server

Give your device a browser interface, expose its data through a REST API, or connect it to industrial equipment and IoT services. Write the application in C/C++, or use Lua for web pages and application logic while keeping hardware access in native code.

This repository contains two C libraries:

- **[Barracuda Embedded Web Server (BWS)](https://realtimelogic.com/products/barracuda-web-server/)** provides HTTP, HTTPS, and WebSockets for C/C++ applications. Its built-in SharkSSL stack supports post-quantum key exchange and device identities backed by a platform key store.
- **[Barracuda App Server (BAS)](https://realtimelogic.com/products/barracuda-application-server/)** includes BWS and adds Lua, [Lua Server Pages (LSP)](https://realtimelogic.com/products/lua-server-pages/), and IoT protocols. A BAS application can read a meter over [Modbus](https://realtimelogic.com/products/modbus/), show the reading in a browser, and publish it over [MQTT](https://realtimelogic.com/products/lua-mqtt/). BAS also supports [OPC UA](https://realtimelogic.com/products/opc-ua/) for industrial data exchange, [Sparkplug](https://realtimelogic.com/products/lua-mqtt/#sparkplug) for industrial messaging over MQTT, and [Simple Message Queue (SMQ)](https://realtimelogic.com/products/simplemq/) for live messaging between devices and browsers.

Each library is *amalgamated*: its core source is combined into one file. Compile `src/BWS.c` or `src/BAS.c`, then add the thread, network, and optional filesystem files for your target. Both libraries use the same [porting layers](doc/compiling.md#porting-layers), with ports for Linux, Windows, QNX, VxWorks, FreeRTOS, Zephyr, ThreadX, and other systems.

## Get started

For a first look at BAS, choose a [precompiled package for your platform](https://realtimelogic.com/downloads/bas/) or try the [Lua and LSP tutorials in your browser](https://tutorial.realtimelogic.com/).

To build a C or C++ service, choose a [native example](#examples). To run a Lua application, choose **Mako Server** for a desktop, server, or embedded Linux system, or **Xedge** for device firmware with a browser-based editor. Both hosts run the Lua code alongside the native C server. [Compiling Mako Server and Xedge](doc/compiling.md)

The Lua startup files, libraries, and browser assets for Mako and Xedge live in BAS-Resources. Mako can load them from `mako.zip`. Standalone Xedge embeds its resource ZIP in the firmware, so a device can ship only the files it needs. The [resource build guide](https://github.com/RealTimeLogic/BAS-Resources/blob/main/build/README.md) covers both packages.

For OpenWrt and Alpine Linux, see the [musl linker note](doc/compiling.md#platforms-using-musl-openwrt-and-alpine-linux).

## Device security with SharkSSL

BWS and BAS include SharkSSL for Transport Layer Security (TLS) 1.2 and 1.3. You can introduce post-quantum cryptography (PQC) for TLS 1.3 key exchange while continuing to use the RSA or elliptic-curve certificates already installed on your devices. [SharkSSL overview](https://realtimelogic.com/products/sharkssl/)

- **Protect recorded traffic.** Both libraries enable hybrid TLS 1.3 key exchange by default. When peers negotiate a group such as X25519MLKEM768, both a classical elliptic-curve exchange and the post-quantum ML-KEM algorithm contribute to the session keys. Applications can require a hybrid exchange per connection. [Post-quantum build options](doc/compiling.md#optional-shake-and-post-quantum-cryptography)
- **Verify a signed firmware image as it arrives.** Native SharkSSL can verify ML-DSA-44, -65, and -87 signatures in chunks, so the device can check an image without buffering it all in RAM. Separate build options enable ML-DSA certificates and TLS 1.3 signatures for products that also need post-quantum authentication. [Signature APIs](inc/SharkSslCrypto.h)
- **Keep a device identity in its key store.** With a Platform Security Architecture (PSA) Crypto provider, SharkSSL can authenticate a device using a key handle. On the NXP FRDM-RW612, for example, Trusted Firmware-M keeps private signing keys isolated from the Xedge application. Mako and Xedge applications can use provider-managed keys through the Lua `ba.tpm` API. [PSA build guide](doc/compiling.md#use-a-psa-crypto-provider) · [RW612 board integration](https://github.com/RealTimeLogic/Xedge4Zephyr/blob/main/doc/frdm-rw612.md)

On a 360 MHz ESP32-P4 rev. 1.3 running Xedge32 with ESP-IDF 6.1, native SharkSSL delivered **2.4× the HTTPS download throughput** of the performance-tuned ESP-IDF PSA provider (6.73 versus 2.85 MiB/s). These are median rates for 2 MiB served from RAM over Ethernet with TLS 1.3 and AES-256-GCM, excluding the handshake. Both builds used classical key exchange, `-O2`, and a 16 KiB TCP send buffer. PSA was faster for hashing and P-256 signature verification on the same board. [ESP32-P4 acceleration options](https://realtimelogic.com/ba/doc/en/C/shark/port_esp32p4_gcc.html)

## Examples

| Example | What you can build |
| --- | --- |
| [C RESTful Service](examples/C-RESTful-Service/README.md) | A REST API using the BWS C APIs directly. Start here for a C-only toolchain or when you want to manage routing and memory use yourself. |
| [Modern C++ REST Service](examples/Modern-Cpp-REST-Service/README.md) | A REST API with typed route parameters, response helpers, and a Svelte device console. Requires C++11 or newer and the included `cpp/rest` library. |
| [C++ WebSockets](examples/C-WebSockets/README.md) | A browser chat application that exchanges text and JPEG images. Shows multiple clients, broadcasts, and web content served from disk or embedded in the executable. |
| [SharkTrustX](https://github.com/RealTimeLogic/SharkTrustX) | Automatic HTTPS certificate management. The [native C example](examples/SharkTrustX/readme.html) obtains and renews its certificate through Let's Encrypt staging or your own [SharkCA](https://github.com/RealTimeLogic/SharkCA) private certificate authority portal. |
| [Mako Server](examples/MakoServer/) | The standalone BAS host. Use these sources to customize startup, native extensions, Windows service support, or resource packaging. See the [Mako build guide](doc/compiling.md#mako-server-hlos). |
| [Xedge](examples/xedge/) | The BAS host for firmware and real-time operating systems (RTOS). Use it to integrate storage, hardware bindings, and embedded application resources. See the [Xedge build guide](doc/compiling.md#xedge-rtos). |

The two REST examples use the same BWS server. Choose between direct C APIs and the C++ routing library according to your toolchain and application needs.

For Lua/LSP application code to run on Mako or Xedge, browse the [LSP examples](https://github.com/RealTimeLogic/LSP-Examples).

## AI-assisted development

If you use an AI coding assistant, point it to [AGENTS.md](AGENTS.md) or choose from the [skills index](skills/README.md):

- [Native C/C++ applications](skills/build-bas-bws-native-apps/SKILL.md): servers, services, resources, and platform integration.
- [Mako/Xedge Lua applications](skills/build-xedge-mako-lua-apps/SKILL.md): Lua/LSP application development, packaging, and deployment.
- [Lua bindings in C/C++](skills/build-bas-lua-bindings/SKILL.md): native modules, hardware access, callbacks, and object ownership.

## Xedge ports

Xedge brings the same browser-based Lua and LSP development workflow to several
embedded platforms. Explore the port that fits your hardware and RTOS.

- [Xedge32](https://github.com/RealTimeLogic/Xedge32): Xedge for ESP32 devices.
- [Xedge for ThreadX](https://github.com/RealTimeLogic/Xedge4ThreadX): Xedge integrated with ThreadX, NetX Duo, and FileX.
- [Xedge for Zephyr](https://github.com/RealTimeLogic/Xedge4Zephyr): Xedge for the Zephyr RTOS.
- [Xedge for FreeRTOS](https://realtimelogic.com/downloads/bas/rt1020/): Ready-to-run project for the NXP i.MX RT1020 evaluation board.
- [Xedge for NuttX](https://nuttx.apache.org/docs/latest/applications/examples/xedge_demo/index.html): Example and build instructions in the Apache NuttX documentation.
- [Generic Xedge port](doc/compiling.md#xedge-rtos): BAS build instructions for integrating Xedge with your own RTOS target.

## Extended Lua (xlua)

`xlua` is the BAS command-line Lua interpreter with a built-in web server. You can try BAS APIs at the interactive prompt, run a Lua script, or serve a web page from that script.

[<img src="https://get.microsoft.com/images/en-us%20dark.svg" width="200" alt="Download xlua for Windows from the Microsoft Store" />](https://get.microsoft.com/installer/download/9p22n52jrzth?referrer=appbadge)

To [build xlua](https://realtimelogic.com/ba/doc/en/C/reference/html/xlua.html), place the matching [BAS-Resources](https://github.com/RealTimeLogic/BAS-Resources) checkout beside this one and run `make -f xlua.mk` from the BAS root. See the [online xlua documentation](https://realtimelogic.com/ba/doc/en/lua/lua.html#xlua).

## License

BAS and BWS Amalgamated are available under three license options:

1. [GNU General Public License version 2 (GPLv2)](LICENSE)
2. [Free commercial license for small companies](https://realtimelogic.com/startuplic/)
3. [Standard royalty-free commercial license](https://realtimelogic.com/contactus/license/)

Commercial licensing is available for users who cannot use BAS or BWS under GPLv2.

### GPLv2 Clarification

BAS and BWS are available under [GPLv2](LICENSE) or, alternatively, under a commercial license from Real Time Logic.

When BAS or BWS is used under GPLv2, the standard terms and conditions of GPLv2 apply. No additional restrictions or conditions beyond GPLv2 are imposed by this clarification.

Applications that incorporate, link with, or otherwise form a derivative work of BAS or BWS must comply with GPLv2 when distributed under the GPLv2 licensing option. This includes application code using the BAS or BWS C APIs and server-side Lua/LSP application code that uses BAS-specific APIs and executes as part of a BAS application.

Independent data or content does not become subject to GPLv2 merely because it is stored, transmitted, or served by BAS or BWS.

Users who wish to distribute BAS or BWS, or derivative works based on BAS or BWS, under terms incompatible with GPLv2 may obtain an applicable commercial license from Real Time Logic.


### Export Restrictions

This distribution includes [cryptographic software](https://realtimelogic.com/products/sharkssl/). The country in which you reside may restrict the import, possession, use, or re-export of encryption software. Before using any encryption software, check your country's laws, regulations, and policies. See the [Wassenaar Arrangement](https://www.wassenaar.org/) for more information.

The U.S. Government Department of Commerce, Bureau of Industry and Security (BIS), has classified this software as Export Commodity Control Number (ECCN) 5D002.C.1. This includes information security software using or performing cryptographic functions with asymmetric algorithms. The form and manner of this distribution makes it eligible for export under License Exception ENC Technology Software Unrestricted (TSU), as described in BIS Export Administration Regulations, Section 740.13, for both object code and source code.

Details on the included cryptographic software are available here:

https://github.com/RealTimeLogic/SharkSSL
