# Device console for the C++ REST example

This Svelte application lets you try the [native REST service](../README.md)
from a browser. It displays server health, lets you set a simulated output
pin, and shows how the API handles streaming and concurrent requests.

To use the prebuilt console, follow the [native release build](../README.md#build-and-run).
To edit the interface, install
Node.js 20.19 or newer in the 20.x series, or Node.js 22.12 or newer, plus npm.

## Develop against the native server

During development, Vite serves the page while the native application answers
API requests. You can edit the interface and see the result without rebuilding
the C++ server.

Start the native example and open [its health endpoint](http://127.0.0.1:9357/api/health).
Once it returns `{"status":"ok"}`, open a second terminal in this `client`
directory and start the development server.

```sh
npm ci
npm run dev
```

Open [http://127.0.0.1:5173](http://127.0.0.1:5173). Vite forwards `/api`
requests to the native server. If the server uses another address or port,
set the optional URL string `BAS_REST_API_ORIGIN` before starting Vite.
Its default is `http://127.0.0.1:9357`.

Windows Command Prompt

```bat
rem Match the port used by your native server.
set "BAS_REST_API_ORIGIN=http://127.0.0.1:9388"
npm run dev
```

Linux and macOS

```sh
# Match the port used by your native server.
BAS_REST_API_ORIGIN=http://127.0.0.1:9388 npm run dev
```

## Build static content

```sh
# Build the browser assets, then preview the generated files locally.
npm run build
npm run preview
```

The build writes HTML, CSS, and JavaScript to `dist/`. Open the
[local preview](http://127.0.0.1:4173) to see the result. When you deploy
the console, serve those files and the native `/api` routes from the same origin.

To include your changes in the native executable, follow
[Committed embedded UI](../README.md#committed-embedded-ui). For another
BAS/BWS application, serve the assets from an embedded ZIP or a filesystem
through `HttpResRdr`.

The console includes its own CSS and icons, so the browser can load the
interface directly from the device while offline from the internet.
