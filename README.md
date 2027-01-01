# The Dimensional Containment Breach

An interactive 3D Computer Graphics simulation built in C++ using **OpenGL**, **GLUT**, and **SOIL2**. The application features an ancient high-tech containment chamber securing an unstable multi-ring relic surrounded by structural pillars, custom procedural geometry, dynamic lighting, texture mapping, and a first-person drone camera with bounding-box collision detection.

---

## Jungle entrance puzzle

An experimental browser build is available on the `web/emscripten-prototype`
branch. See [web/README.md](web/README.md) for Emscripten build and local preview instructions.
The existing Visual Studio build remains available.

The exterior now uses a triangulated soil-and-moss heightfield, chipped paving,
simple pine trees with straight eight-sided trunks and three stacked cone crowns, and a continuous
irregular cliff boundary with scattered faceted boulders. Soil, bark and rock
detail maps are generated locally at startup; no additional asset downloads are
required. Static scenery is cached in OpenGL display lists for solid and wireframe
modes. The camera follows gentle side banks while retaining its altitude controls;
the path, spawn positions and puzzle pads stay level.

The undergrowth uses small rosettes and broad plants with flat diamond leaves,
triangular grass blades and simple leafy hanging vines on the facade. Plants are generated
in uneven patches with varied sizes and colors, following the terrain and
reserving clear space around the path and puzzle props. Double-sided opaque leaf
meshes render in the existing solid/wireframe modes and static scenery cache;
vegetation remains decorative so it does not introduce new movement obstacles.

Exterior atmosphere combines warm directional sunlight, cool sky fill, a gentle
warm facade fill, exponential distance haze and slow-moving ground mist. Soft
additive shafts suggest sunlight passing through canopy gaps. Mist is kept thin
near the entrance and puzzle props, fades close to the camera, and is sorted
back-to-front with depth testing so opaque scenery occludes it. **M** toggles
distance haze and ground mist while outside; wireframe hides atmospheric overlays.
Lighting and fog state is restored after each exterior frame so the temple's
torch, relic and flood presentation retain their own settings. These effects use
fixed-function OpenGL and procedural textures, without external assets or shaders.

### Mask collection and flooding trap

Interior atmosphere uses dim overhead bounce, four independently flickering warm
sources representing the paired wall sconces, subtle cool navigation fill and
localized relic lighting. Low, slow-moving mist sits around room edges and rubble;
the altar and podium remain readable. **M** toggles interior mist independently
of the exterior setting, and **L** toggles warm sconce/overhead illumination.
Mist fades as water covers the floor and returns during drainage. Collecting the
mask removes its cool light; a new game restores it. Both scenes restore their
OpenGL lighting state after rendering. Existing wall texture files, their loading,
UV mapping, wall materials and wall geometry are unchanged.

Sparse interior rosettes, diamond leaves and triangular grass grow around the column bases and
damp floor corners. Tapered roots wrap over the column plinths and spread low
across the floor, with the explorer remains kept exposed. The plants share the
exterior leaf generator with an explicit flat-floor height, while their layout
reserves the altar, doorways and spillway approach. Vegetation adds no collision
obstacles and is rendered before mist and water, so flooding submerges it normally.
Interior roots and plants use cached solid/wireframe geometry; no wall textures,
materials, UV coordinates or architecture are altered.

The northwest ruin includes two differently sized fluted shaft sections with
jagged ends and faceted exposed stone, a chipped stepped capital, and varied
angular rubble and small chips. Debris placement is deterministic and confined
to the existing blocked rubble footprints. Rotated fragments are placed using
their lowest transformed vertex so they rest on the floor. Solid/wireframe ruin
geometry is cached separately; wall texture files and wall rendering are unchanged.

The central relic now has beveled jade features, carved ear accents, raised gold
filigree and a small inset crest gem. The original `gold.jpg` texture remains on
the nose, teeth, crest inlay, chin ornaments and added filigree. Almond eye frames
and softer cyan pupils keep the carving visible. The two rings use engraved
astrolabe bands with fine rim trims, scale marks and dim pulsing turquoise inlays;
they counter-rotate slowly around different axes with gentle precession. Collecting
the mask removes its ornamentation, gem, eyes and embers, stops the rings through
the existing animation state, and extinguishes their energy accents. A new game
restores the relic through the existing gameplay flow. Wall textures are unchanged.

Inside, approach the edge of the central altar at normal viewing height and press
**E** to take the mask. The mask and blue embers disappear, the rings stop, and all
four portcullises descend. The exit becomes unavailable immediately. After the
doors finish closing (two seconds), water begins rising from four wall outlets.
The HUD shows possession of the mask and a health bar; the view gains a
blue tint below the surface. Filling takes approximately two minutes and stops
at the chamber ceiling, triggering a new expedition outside. Existing altitude controls remain available.

Health starts at 100% and decreases in proportion to the rising water, reaching
zero when the chamber fills. Solving the spillway stops further health loss;
draining does not heal damage. Health replaces the water percentage in both the
HUD and escape puzzle panel. A full chamber automatically closes any panel and
restarts outside at the original jungle spawn with full health, both puzzles
reset, grass concealing the podium again, the mask restored, and water cleared.
A brief fade-in smooths respawn. **R** during the trap also starts a fresh game
outside (close any puzzle panel first).

Flooding adds a subtle angular camera shake that builds with the water level
and settles after the spillway is released. Player position, collision checks,
HUD and puzzle panels remain steady. New games clear the effect immediately.
The escape mechanism is partially concealed by tall grass around the existing podium in the
southeast alcove (the right side when entering the chamber). Its small exposed
cyan glow helps locate it. Approach at normal viewing height and press **E** to
part the grass outward, then **E** again to inspect the spillway. Narrow blades
grow along the sides and back, leaving the stone podium recognizable rather than
enclosing it in solid foliage.

### Hidden spillway puzzle

Rotate the nine channel tiles to connect the **left inlet** to the **right drain**.
Cyan channels show the route reached by the inlet; unused tiles do not need to
connect. Connections must meet on both sides of each tile.

- **Arrows** select a tile; **1–9** selects directly in row order.
- **Space** rotates clockwise; **Q** rotates counterclockwise.
- **Enter** tests the route and releases the spillway if the trap is active.
- **Backspace / Escape** closes the panel. Water continues rising while inspecting.

Four tapered open spouts replace the block-shaped water sources. Each has an
oval intake, a sloped channel, raised rims and a wedge-shaped stone support.
During flooding, water runs down the trough, arcs off its lip and meets the
rising surface with small expanding ripples. Streams stop when the spillway is
released and are hidden as their outlets become submerged. These changes leave
the existing wall textures and puzzle interaction rules intact.

The podium can be discovered and its channels arranged before taking the mask,
but the pressure seal can only be released after collection. Solve before the
room fills: reaching full water starts a fresh game outside automatically.
Success stops the inflow immediately, raises all four doors over two seconds,
and drains the water (at most twelve seconds). The exit unlocks when the doors
finish rising. Drainage continues outside, and returning keeps the mask collected
and the room cleared. **R** starts a new expedition, including the entrance puzzle.

### Solving the entrance

Start outside and follow the stone path. A carved stela on the left provides the
symbol order; the three-dial lock is on the right near the temple facade.
Approach either object at ground level and press **E** to inspect it.

- **Left/Right** or **1–3** selects a dial.
- **Up/Down** or **Space** rotates the selected symbol.
- **Enter** checks the combination and displays feedback.
- **Backspace / Escape** closes an inspection panel; Escape quits during exploration.
- Once unlocked, approach the doorway and press **E** to open it and fade inside.
  Use **E** at the interior south doorway to return. The lock stays solved for the session.

The clue reads left to right: **Sun, Moon, Wave**. Incorrect attempts are unlimited.
Movement pauses while inspecting the clue or lock. Existing flight, wireframe and
interior lighting controls remain available during exploration.

Logic checks can be built with MSBuild using `tests/EntrancePuzzleTests.vcxproj`
(`Configuration=Debug`, `Platform=Win32`) and run from
`App/Debug/tests/EntrancePuzzleTests.exe`.

---

## 🏛️ Features & Technical Overview

- **Modular Architecture**: 
  - `Lib` static library: Provides a procedural `Mesh` generator (textured boxes, cylinders, multi-ring tori, vertex/normal calculations) and a `MeshRenderer` for solid and wireframe rendering.
  - `App` executable: Manages the scene graph, input processing, dynamic lighting, texture binding, and collision detection.
- **Dynamic Relic Animation**:
  - Three concentric bronze rings rotating simultaneously along different 3D axes.
  - Periodic floating/levitation motion modeled with sinusoidal oscillation.
  - Central pulsating energy core with custom specular and emission material properties.
- **Lighting & Materials**:
  - Smooth Phong/Gouraud shading with positioned ambient, diffuse, and specular point light sources.
  - Multiple distinct material definitions (Bronze alloy, emissive energy core, matte stone textures).
- **First-Person Drone Exploration**:
  - Smooth camera translation and yaw rotation.
  - Vertical altitude control (elevation up/down).
  - Axis-Aligned Bounding Box (AABB) collision detection preventing camera penetration into walls, the dais, or pillars.
- **Texture Mapping**:
  - Tiled high-resolution texture mapping for floors, walls, and pillars using SOIL2.

---

## 🎮 Controls

| Key / Action | Function |
| :--- | :--- |
| <kbd>W</kbd> | Move Forward (in facing direction) |
| <kbd>S</kbd> | Move Backward |
| <kbd>A</kbd> | Strafe Left |
| <kbd>D</kbd> | Strafe Right |
| <kbd>←</kbd> (Left Arrow) | Rotate Camera Left (Yaw) |
| <kbd>→</kbd> (Right Arrow) | Rotate Camera Right (Yaw) |
| <kbd>↑</kbd> (Up Arrow) | Ascend (Increase altitude) |
| <kbd>↓</kbd> (Down Arrow) | Descend (Decrease altitude) |
| <kbd>ESC</kbd> | Exit Application |

---

## 📁 Project Structure

```
The-Dimensional-Containment-Breach/
├── .gitignore               # Comprehensive Git ignore rules for MSBuild/VS
├── README.md                # Project documentation and build guide
└── App/
    ├── App.slnx             # Visual Studio 2022 Solution file
    ├── App/                 # Application Entrypoint & Scene
    │   ├── App.vcxproj      # Application project file
    │   ├── Main.cpp         # Main scene rendering, camera, input & animation loop
    │   ├── dais.jpg         # Texture asset
    │   ├── floor.jpg        # Texture asset
    │   ├── pillar.jpg       # Texture asset
    │   ├── wall.jpg         # Texture asset
    │   └── glut32.dll       # GLUT runtime dynamic link library
    └── Lib/                 # Core Graphics Static Library
        ├── Lib.vcxproj      # Static library project file
        ├── Mesh.h / .cpp    # Procedural 3D mesh definitions (Boxes, Cylinders, Tori)
        ├── MeshRenderer.h   # Render pipeline abstractions (Solid & Wireframe)
        └── pch.h / .cpp     # Precompiled header files
```

---

## 🛠️ Build & Setup Instructions

### Prerequisites
- **Operating System**: Windows 10 / 11
- **IDE**: Visual Studio 2022 (v17.10 or newer recommended for `.slnx` solution support)
- **C++ Standard**: C++20
- **Target Architecture**: `x86` (Win32)
- **External Dependencies**:
  - [GLUT / FreeGLUT](https://www.opengl.org/resources/libraries/glut/) (header: `glut.h`, lib: `glut32.lib`, runtime: `glut32.dll`)
  - [SOIL2](https://github.com/SpartanJ/SOIL2) (header: `SOIL2.h`, lib: `soil2-debug.lib`)

### Building in Visual Studio
1. Clone the repository:
   ```bash
   git clone https://github.com/thanukavishal/The-Dimensional-Containment-Breach.git
   ```
2. Open `App/App.slnx` in Visual Studio 2022.
3. Configure target configuration to **Debug** and platform to **Win32 (x86)**.
4. Verify that the project's **Additional Include Directories** and **Additional Library Directories** point to your local installation paths for GLUT and SOIL2 (or set an environment variable).
5. Build the solution (`Ctrl + Shift + B`).
6. Run the project (`F5` or `Ctrl + F5`). Ensure `glut32.dll` and texture files (`*.jpg`) are located in the working directory alongside the executable.

---

## 📄 License
Academic & Educational Use - University of Peradeniya (UOP) Graphics LAB.
