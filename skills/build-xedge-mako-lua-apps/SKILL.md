---
name: build-xedge-mako-lua-apps
description: Create, modify, review, package, deploy, and test Lua and Lua Server Pages applications for Mako Server, Xedge, and Xedge32. Use for .preload, .lua modules, .config packages, .xlua programs, LSP pages, BAS Lua VFS routes, browser interfaces, authentication, SMQ, SQLite, OPC UA, or Mako/Xedge application lifecycle work. Use the native BAS/BWS skill instead for C/C++-only server applications.
---

# Build Xedge and Mako Lua Apps

Build small, lifecycle-correct BAS Lua applications against the selected runtime and the vendored official API references. Keep Mako, Xedge, and Xedge32 capabilities distinct and verify the real application root before editing or running anything.

## Start With the Application

1. Read the nearest `AGENTS.md`, the selected application's `README.md`, and any files they identify as required.
2. Run `git status --short` and preserve unrelated work.
3. Identify:
   - runtime: Mako Server, Xedge, or Xedge32;
   - runnable root: directory, `www/`, variant directory, or ZIP;
   - application form: `.preload`, `.lua`, `.config`, `.xlua`, LSP, static browser assets, or a combination;
   - interface: full-page LSP, htmx fragment, fetch/REST, WebSocket, SMQ, file service, or background protocol client;
   - state owner and cleanup path;
   - required writable storage, network services, credentials, certificates, or hardware.
4. Validate the vendored upstream bundle before relying on it:

   ```text
   python scripts/update_components.py --check
   ```

   Resolve `scripts/` relative to this `SKILL.md`, not the application repository.
5. Search the applicable API source for every unfamiliar operation and read the surrounding contract. Do not guess an API from an example.

## Select the Runtime Deliberately

| Runtime | Appropriate use | Do not assume |
| --- | --- | --- |
| Mako Server | Desktop/server development, embedded Linux, services, VPS deployment, and testing compatible BAS apps | Xedge package management or Xedge32 hardware APIs |
| Xedge | Product-integrated BAS application packages, `.config`, `.preload`, LSP, and independent `.xlua` programs | Mako process/service controls or unrestricted host filesystem access |
| Xedge32 | Xedge application model on ESP32 with hardware APIs | Generic Xedge/Mako behavior proves board, timing, storage, or electrical behavior |

Mako is often the quickest development host, but test the final Xedge/Xedge32 package on its target. A desktop simulation validates application logic only.

## Route to Vendored Components

The component list, source URLs, and refresh metadata live in [references/upstream-sources.json](references/upstream-sources.json) and [references/upstream/manifest.json](references/upstream/manifest.json). Load only what the task needs:

| Task | Guidance or API source to consult |
| --- | --- |
| Any BAS Lua/LSP/Mako/Xedge API | Search relevant definitions in [basapi.md](references/upstream/basapi.md) |
| Xedge32 or ESP32 hardware | [esp32api.md](references/upstream/esp32api.md) |
| OPC UA Client, Server, or PubSub | [opcuaapi.md](references/upstream/opcuaapi.md) |
| VFS mounts, routing, resource readers, WFS/WebDAV, base URLs | [VFS-skill.md](references/upstream/VFS-skill.md) |
| Authentication or authorization | [Authentication-Authorization-Skill.md](references/upstream/Authentication-Authorization-Skill.md) |
| Public, administrative, upload, file, or device-control security | [OWASP-General-Security-Skill.md](references/upstream/OWASP-General-Security-Skill.md) and the authentication skill when identity is involved |
| SMQ topics, presence, or device messaging | [SMQ-Skill.md](references/upstream/SMQ-Skill.md) |
| SQLite schema or writes | [SQLite-Skill.md](references/upstream/SQLite-Skill.md). When an HTTP response depends on a writer-thread callback, also read [deferred-responses.md](references/deferred-responses.md). |
| Lua/C/C++ bindings | [BAS Lua binding skill](../build-bas-lua-bindings/SKILL.md), including the shared binding and hardware guides and native build guidance |
| Installing or operating Mako Server | [Deploy-Mako-Server-Skill.md](references/upstream/Deploy-Mako-Server-Skill.md) |
| LSP, htmx, fetch, WebSocket RPC, or SMQ browser UI | [Build-LSP-Web-Interfaces-Skill.md](references/upstream/Build-LSP-Web-Interfaces-Skill.md) |

## Target Headers and Snapshot Compatibility

The vendored upstream bundle is a dated snapshot. For this checkout's configuration macros, use the current `inc/BaConfig.h`, `inc/balua.h`, and host configuration headers. In older snippets, replace `GET_BAMUTEX;` with `BA_LUA_DECLARE_MUTEX(m, L);`, `USE_SYSLOG=1` with `BA_ENABLE_SYSLOG=1`, and defined `NO_ZLIB` with `BA_ENABLE_ZLIB=0`. The old `AUX_LUA_BINDINGS` / `myCustomBindings` pair is now the optional function-name setting `MAKO_OPEN_BINDINGS`; declare the selected function with C linkage where needed. For another BAS version, check that version's headers before translating macros. Keep the vendored snapshot and its integrity manifest together.

Official API references control names, signatures, and runtime behavior. If an example or skill conflicts with the applicable API source, report the conflict and follow the runtime-correct API.

Paths such as `inc/balua.h` inside an upstream component are relative to the target BAS checkout, not `references/upstream/`. The consolidated API bundles may also retain relative links from their original generated HTML documentation; search the downloaded Markdown bundle for the referenced symbol or section when such a navigation link has no vendored target.

## Keep the Implementation Small

- Implement the smallest design that satisfies the requested behavior,
  correctness, security, lifecycle, and established compatibility contracts.
- Leave out optional features, speculative hooks, compatibility aliases,
  configuration switches, fallbacks, dependencies, wrappers, and abstraction
  layers unless the user or an existing contract requires them.
- Prefer one direct module and one narrow interface. Split code when ownership,
  reuse, testability, or a security boundary makes the separation useful.
- Use the runtime's existing facilities before adding a framework, protocol, or
  helper. Do not add a generalized mechanism for one known call site.
- Remove unused branches, fields, functions, imports, and duplicated validation
  introduced by the change. Keep required cleanup and error handling.
- Preserve an established public or wire contract unless the user authorizes
  its replacement. Compatibility is required only for contracts still in scope.

When documenting the interface, give public arguments, configuration fields,
table members, callback values, return values, and event fields explicit types.
State optional status, defaults, accepted values or ranges, units, and ownership
where relevant. Include useful comments in examples explaining prerequisites,
lifecycle ownership, or non-obvious choices.

For native code, follow the native skill's
[source formatting rules](../build-bas-bws-native-apps/SKILL.md#preserve-bas-source-formatting-and-copyright).
Small implementations still use readable control blocks and preserve deliberate
compact argument parsing.

## Distinguish API Misuse From Operational Failure

For BAS Lua APIs and Lua/C bindings, raise errors for incorrect API usage, such
as invalid argument types, unsupported values, or invalid call order. Report
operational failures through the API's documented error returns, commonly
`nil` followed by an error string or code and any additional details. This
includes allocation failures detected by native code, I/O failures, timeouts,
and invalid data received from external sources. Do not turn these failures
into exceptions or successful empty results in a wrapper.

Classify the failure by its source: an invalid URL supplied by the programmer
is an API usage error; an invalid redirect URL received from a server is an
operational error. Document and test both paths. For existing APIs, preserve
their documented return shapes and inspect callers and compatibility
requirements before changing an established contract. Lua VM errors, including
allocation errors raised by the Lua C API, still require the runtime's protected
call and cleanup mechanisms.

## Preserve the BAS Application Model

- `.preload` owns application startup, shared services, mounts, timers, databases, and cleanup.
- `.lua/` contains private server-side modules.
- `.config` defines Xedge package metadata and startup/base-URL behavior.
- `.xlua` is an independent Xedge/Xedge32 background program with its own lifecycle.
- `*.lsp` executes per request and may mix Lua with response content.
- Static HTML, CSS, JavaScript, images, and fonts are browser resources.

Keep databases, logs, uploads, secrets, keys, and mutable configuration in writable data/home I/O, not inside a deployed application ZIP.

Use `appreq"module"` for application-private modules and `app.appreq"module"` when an LSP page loads one directly. Use normal `require` for built-in or deliberately process-shared modules. Do not add `mako.createloader(io)` to new applications merely to make private `require` calls work.

The creator of a mount, timer, thread, socket, database connection, subscription, or protocol client owns its cleanup. Provide `onunload()` where the application model requires it, unlink mounts, stop owned activity, and verify reload does not duplicate resources. Never retain request, response, command-environment, or request-reader objects after the request ends.

Keep state in the narrowest valid scope:

- request environment: one request and its includes/forwards;
- `page`: one LSP resource across requests, never per-user secrets;
- `app`: one application instance and its owned services;
- session: one browser/user session;
- `_G`: deliberate process-global facilities only.

## Route and Respond Correctly

- Prefer a named `ba.create.dir("name")` for a real sub-application or security boundary.
- Return `true` only when a Lua directory callback handled the request. Return `false` when lookup should continue; do not rely on `nil` or send a premature 404.
- Use priority only for deliberate filters, overrides, or fallbacks.
- Use `dir:baseuri()` and mount-aware URL helpers instead of assuming `/`.
- Keep `.preload`, `.lua`, databases, keys, and private configuration outside public resource space.
- Mount authentication and authorization at the directory boundary they protect. Hidden UI controls are not authorization.

Choose the smallest browser/protocol interface that fits:

- ordinary navigation: full-page LSP;
- one-region update: htmx plus an HTML fragment;
- programmatic request/response: fetch with a defined JSON, text, or binary contract;
- correlated persistent calls: WebSocket RPC with IDs, timeouts, disconnects, and error envelopes;
- topics, presence, and synchronized devices: SMQ with defined topics, payload types, authorization, reconnect, and state restoration.

When choosing controls for a browser UI, identify the oldest supported browser or deployed panel WebView. Prefer built-in HTML controls and CSS features that work there. Keep the ordinary link or form usable when an enhancement is unavailable.

Read the matching Markdown file in [Google's Modern Web Guidance guides](https://github.com/GoogleChrome/modern-web-guidance/tree/main/skills/modern-web-guidance/guides) for browser versions and fallbacks. The [raw navigation drawer guide](https://raw.githubusercontent.com/GoogleChrome/modern-web-guidance/main/skills/modern-web-guidance/guides/ui-components/navigation-drawer.md) is one example. Read the raw file directly or search a developer-local Git copy for offline use. Both work without Node.js.

Do not introduce JSON, WebSocket, or SMQ merely to avoid a page reload. Keep rendering in the browser and validation, authority, device logic, and secrets on the server.

## Bound Input, State, and Blocking Work

Define method/path or topic, input shape, size limits, authorization, output, errors, timeout, retry, idempotency, and side effects before implementation. Treat every client, file, database, network, and device input as untrusted and encode output for its actual context.

Use `request:rawrdr()` for one streamable request payload and multipart handling only when the protocol needs multipart fields/files. Do not use GET for state changes. Keep request handlers bounded.

When an LSP page or request handler queues asynchronous work and its HTTP
result depends on that work completing, use `response:deferred()` in the
original request context and complete the deferred response from a callback
running in a BAS Lua thread. Pass only the deferred object and required
application-owned state. Do not poll a flag, spin, or call `ba.sleep()` to keep
the request waiting for the callback. Read
[deferred-responses.md](references/deferred-responses.md) for method order,
ownership, queue rejection, and disconnect handling.

For SQLite, serialize schema changes and writes through one dedicated BAS writer thread per database. Let it own one persistent write connection, keep transactions short, and never use a request's normal response object from that writer.

## Native Lua Bindings

Use the [BAS Lua binding skill](../build-bas-lua-bindings/SKILL.md) for target
headers, ownership, garbage collection, callbacks, blocking work, and unload
order. Its [stack guidance](../build-bas-lua-bindings/SKILL.md#keep-lua-stack-use-bounded)
covers table iteration, helper stack effects, oversized-input checks, and
`LUA_USE_APICHECK`. Never call the Lua C API while the BAS dispatcher mutex is
released.

## Package and Verify

For Xedge packages, place `.config` at the ZIP root and avoid an unintended leading directory. Keep generated packages, databases, credentials, reference caches, and test output out of Git unless explicitly requested.

Verify in proportion to the change:

- startup, trace output, unload/reload, and restart without duplicate resources;
- HTTP method, path, status, content type, body, validation, authorization, and side effects;
- browser navigation, forms/fragments, responsive layout, console, network failures, and one failure path;
- database persistence, writer ownership, concurrency, cleanup, and restart;
- real WebSocket/SMQ handshake, two-client behavior when applicable, reconnect, malformed input, and denied actions;
- Xedge ZIP structure, install/start, base path, unload, and replacement;
- target deployment for Xedge32 hardware or external industrial protocols;
- foreground Mako startup before service installation, then service identity, paths, listeners, certificates, logs, stop/start, and boot behavior.

A successful file write, HTTP 200, or package load does not prove the intended Lua code executed. Inspect BAS/Mako/Xedge trace output after the relevant action.

## Refresh Upstream Components

`Lua-Binding-Skill.md` contains maintained local refinements recorded in the
manifest. Compare and merge a refreshed version before replacing it, preserve
those refinements, and update its manifest hash/byte count. The updater itself
does not merge edits; use `--component` for unrelated components until the
binding changes have been reconciled.

Vendored components make the skill usable offline. Do not silently refresh them during an unrelated application edit. Refresh when the user requests it, when maintaining this skill, or when a material source conflict suggests the snapshot is stale:

```text
python scripts/update_components.py --refresh
python scripts/update_components.py --check
```

Use `--component <filename>` to refresh or check selected components. The updater downloads to temporary files, rejects empty/HTML responses, validates every local component, replaces only changed files, and regenerates the hash manifest. Review every resulting diff; an upstream change is not permission to rewrite application code.

## Stop and Report

Stop instead of inventing a workaround when the official API is missing or contradictory, the target/runtime/app root is ambiguous, required hardware/services/credentials are unavailable, or validation needs unauthorized destructive changes.

Report the selected runtime and app root, files changed, exact tests and runtime used, upstream conflicts, and anything not exercised.
