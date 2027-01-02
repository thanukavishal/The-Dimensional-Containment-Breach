# Expedition showcase and browser prototype

The root page is **Enter the Containment Zone**, an original scroll-driven
Three.js recreation of the jungle, temple and relic. It is a storytelling layer,
not a replacement for the C++ game. `demo.html` still runs the original
Emscripten / GL4ES executable. The showcase never requests its JS, WASM or texture
payload until the visitor follows a Play link.

The game shell now opens with a jade/stone loading briefing, download progress,
controls and field notes. After the first ready frame it switches automatically
to a viewport-sized game with no page scroll. Its toolbar offers fullscreen,
pause/play, controls and exit to the showcase. Pause stops Emscripten's simulation
scheduler through a browser-only bridge; returning from a background tab requires
resuming explicitly. Controls can be reopened on the pause screen. The native
application and puzzle/flood logic remain unchanged.

The six chapters cover the approach, temple, interactive relic, breach, engine
and playable expedition. One persistent WebGL canvas provides camera transitions
and an interactive solid/wireframe preview. Geometry is generated locally;
stone/jade maps come from this repository. Fonts are bundled locally with their
OFL licenses. There are no runtime CDN dependencies, audio, or autoplay media.

The story and gallery remain accessible without WebGL or JavaScript. If graphics
initialization fails or a context is lost, actual screenshots from the C++ build
replace the live background. `public/media/provenance.json` records their capture
source. The embedded clip is silent, user-initiated gameplay footage.
Mobile visitors can read every chapter, drag or tap to inspect the showcase
relic, and view the gallery/footage; the original game requires a keyboard.

## Showcase requirements and development

- Node.js 22.12+ (or a supported newer LTS) and npm.
- The existing Emscripten requirements below for the playable executable.
- Chrome or Edge for the automated browser checks; set `BROWSER_PATH` for a
  different Chromium executable. On other systems, `npx --prefix web playwright
  install chromium` installs Playwright's matching browser.

```powershell
npm --prefix web ci
npm --prefix web run dev
```

The dev server previews the showcase. Its Play links require the assembled build
for the C++ game. The complete production workflow is:

```powershell
./web/build.ps1
npm --prefix web test
./web/publish.ps1
```

`build.ps1` installs the locked dependencies and builds both experiences through
CMake. The equivalent activated-SDK CMake commands below require `npm --prefix
web ci` first. Vite uses `base: './'`; CMake copies the landing page, bundled
assets, fonts, media, textures and Three.js license beside the Emscripten output.
Open the root URL to explore, or `demo.html` to play.

The tests serve the production build under a GitHub Pages-style project subpath.
They cover desktop and 360/390/768px layouts, pointer/keyboard relic inspection,
visible wireframe changes, reduced motion, trailer playback, no JavaScript,
WebGL disabled, and context loss. They also exercise the actual WASM runtime:
movement, wireframe, entrance lock, chamber transition, mask collection, flood
start and restart. Full escape and cross-browser playthroughs remain outside
this smoke test. Screenshots are written to `web/test-results/`.

The successful run writes `build-web/validation.json` with SHA-256 hashes of the
tested deployment payload. Publishing refuses missing, changed or untested
assets, preserves their line endings, and verifies the staged Git blobs against
the tested hashes before pushing. For a nondefault build directory set `BUILD_PATH` before running tests
and pass the matching `-BuildPath` to the build/publish scripts.

To recapture genuine gameplay, serve an existing build on port 8080, then run:

```powershell
node web/tests/capture-gameplay.mjs
```

This uses normal game input and writes three JPEGs, a silent WebM and provenance
to `web/public/media/`. Rebuild and retest after recapturing.

## Original game build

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
and `demo.data`, dependency licenses, `mark.svg`, `validation.json`, and the
`assets/`, `media/`, `textures/`, `fonts/` folders. Deploy these together, preserving their relative paths.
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
npm --prefix web test
./web/publish.ps1
```

The publishing script uses a separate Git checkout at `.tools/pages-site`, pushes
only `gh-pages`, verifies the validation hashes, and checks that remote `main` has not changed. It requires GitHub
push access. GitHub Pages must be configured to deploy from `gh-pages` at `/`.
Deployment is manual; pushing source changes alone does not publish a new build.
`build-info.json` records the source commit, whether the source checkout had
uncommitted changes, and the validation timestamp. Publishing does not push the
source branch.

Site: <https://thanukavishal.github.io/The-Dimensional-Containment-Breach/>

Simulation: <https://thanukavishal.github.io/The-Dimensional-Containment-Breach/demo.html>

GL4ES is MIT licensed; its source and license are at
<https://github.com/ptitSeb/gl4es>. Retain the dependency's license when
redistributing the generated application.
