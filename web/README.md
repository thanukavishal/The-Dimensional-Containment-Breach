# Browser prototype

This is a separate Emscripten build of the C++ simulation. The Visual Studio
projects still build the Windows application. Keep browser work on
`web/emscripten-prototype` until it is ready to merge.

## Requirements

- Emscripten SDK **4.0.23**, installed and activated.
- CMake 3.20 or newer, Ninja, and Git.
- A desktop browser with WebGL enabled and a keyboard.

GL4ES is fetched at commit `afa2a3466a91b6e84c284e95e7586107c4cbd869` during
configuration. Its OpenGL compatibility layer preserves the existing immediate
mode geometry, fixed-function lighting, display lists and wireframe rendering.
The dependency stays in the build directory; it is not copied into the source tree.

## Build on Windows

From the repository root, install the local SDK once:

```powershell
git clone https://github.com/emscripten-core/emsdk.git .tools/emsdk
./.tools/emsdk/emsdk.bat install 4.0.23
./.tools/emsdk/emsdk.bat activate 4.0.23
```

Then build:

```powershell
./web/build.ps1
```

The script also recognizes the CMake and Ninja tools bundled with Visual Studio
18 Community at its standard installation path. For another installation, put
those tools on PATH. For an existing SDK elsewhere, pass `-SdkPath C:/path/to/emsdk`.

Alternatively, in an activated Emscripten shell on Windows, Linux or macOS:

```sh
emcmake cmake -S web -B build-web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-web --parallel 4
```

## Run locally

```powershell
python -m http.server 8080 --bind 127.0.0.1 --directory build-web
```

Visit <http://localhost:8080/demo.html>. Use HTTP rather than opening the HTML
file directly, because the runtime fetches WebAssembly and packaged textures.
Click the scene to focus it before using the keyboard.

The generated site consists of `index.html`, `demo.html`, `demo.js`, `demo.wasm`
and `demo.data`, plus `GL4ES-LICENSE.txt`. Deploy these files together, preserving their relative paths.
The initial texture payload is roughly 5 MB before HTTP compression.

## How it works

- `compat/glut.h` and `BrowserPlatform.cpp` adapt only the GLUT/GLU calls this
  application uses. They create a WebGL context, schedule frames through
  Emscripten, forward keyboard input, and generate the sphere/torus primitives.
- Browser image preloading replaces the Windows SOIL2 binary. Images are flipped
  vertically and resized to power-of-two dimensions for WebGL 1 texture wrapping.
- HUD text uses a transparent 2D canvas over the 3D canvas. Game panels and the
  rest of the scene are still rendered by the original C++ code. Text uses one
  high-contrast color rather than reproducing every desktop text color.
- Windows-only includes and texture loading are selected with `__EMSCRIPTEN__`.
  The `.slnx` and `.vcxproj` files do not need browser dependencies.
- Escape closes puzzle panels; it does not terminate the browser application.
  Reload the page to restart. Mobile touch controls are not implemented.

## Prototype validation

The Emscripten Release build and the original Debug/Win32 build both pass.
Browser checks covered exterior textures/vegetation, keyboard movement,
fullscreen, wireframe, entrance-lock rotation and submission, the transition
into the temple, and mask collection. A full flood-and-spillway playthrough and
testing across multiple browser engines remain outstanding.

## GitHub Pages

The Pages site uses a separate `gh-pages` branch containing only the generated
site, its dependency license, `.nojekyll`, and `build-info.json`. The source code
remains on `web/emscripten-prototype`; publishing does not update `main`.

After building locally, publish from the prototype branch:

```powershell
./web/build.ps1
./web/publish.ps1
```

The publishing script uses a separate Git checkout at `.tools/pages-site`, pushes
only `gh-pages`, and checks that remote `main` has not changed. It requires GitHub
push access. GitHub Pages must be configured to deploy from `gh-pages` at `/`.
Deployment is manual; pushing source changes alone does not publish a new build.

Site: <https://thanukavishal.github.io/The-Dimensional-Containment-Breach/>

Simulation: <https://thanukavishal.github.io/The-Dimensional-Containment-Breach/demo.html>

GL4ES is MIT licensed; its source and license are at
<https://github.com/ptitSeb/gl4es>. Retain the dependency's license when
redistributing the generated application.
