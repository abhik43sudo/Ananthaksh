# Ananthaksh — C++ Game Engine

**Ananthaksh** is inspired by the Sanskrit name **Anantākṣa (अनन्ताक्ष)**, meaning **“infinite view,” “limitless vision,” or “having endless eyes.”** The name reflects the project's vision of exploring real-time graphics and rendering.

Ananthaksh is a C++ game engine built using Microsoft DirectX 11. It brings together real-time rendering, global illumination, lighting, shadow techniques, physics, audio, scene management, and other engine systems.

A major feature of the project is **Rasterized Voxel-Based Dynamic Global Illumination**, which provides real-time global illumination with point lights and directional lights, together with their corresponding shadow techniques.

## Demo Video

Watch Ananthaksh in action:

[Ananthaksh — C++ DirectX 11 Game Engine Demo](https://youtu.be/kkHBpQAb6to)

## Key Graphics Features

### Rasterized Voxel-Based Dynamic Global Illumination

Implementation of rasterized voxel-based global illumination based on the technique presented in *GPU Pro 4*.

- Rasterized voxel-based scene representation.
- Dynamic global illumination in real time.
- Support for point lights and directional lights.
- Integration of lighting and shadow information into the rendering pipeline.

### Lighting and Shadows

- Point-light rendering.
- Directional-light rendering.
- Omnidirectional shadow rendering for point lights.
- Point-light shadow implementation informed by the tile-based omnidirectional shadow technique discussed in *GPU Pro 6*.

### Other Engine Features

- DirectX 11-based rendering.
- Deferred rendering and GBuffer.
- Mesh and material loading.
- Scene management.
- Bullet Physics integration.
- Audio support using XAudio2.
- Debug interface using Dear ImGui.
- Windows application and input handling.
- Post-processing effects.

## Technology

- **Programming language:** C++
- **C++ language standard:** C++14
- **Graphics API:** Microsoft DirectX 11
- **Physics:** Bullet Physics
- **Debug UI:** Dear ImGui
- **Audio:** XAudio2
- **Platform:** Windows x64

## Project Structure

```text
Ananthaksh/
│
├── Build/                  # Build output (generated)
├── Config/                 # Configuration files
├── Engine/                 # Engine source code
│   ├── Audio/
│   ├── Effects/
│   ├── Geometry/
│   ├── Input/
│   ├── Math/
│   ├── Mesh/
│   ├── Physics/
│   ├── Renderer/
│   ├── Scene/
│   ├── Shader/
│   ├── Uf/
│   ├── Ui/
│   └── Window/
├── External/                # External dependencies
│   ├── Bullet/
│   │   ├── include/
│   │   └── lib/x64/Release/
│   ├── DirectX11/
│   │   ├── includes/
│   │   └── lib/x64/
│   └── ImGui/
├── Media/                   # Models, textures, shaders and audio
├── main.cpp
├── build.bat
├── run.bat
└── README.md
```

Keep the directory structure unchanged. The build and run scripts use paths relative to the project root.

## System Requirements

### Operating System

- Microsoft Windows 10 (64-bit).

### Development Environment

- Microsoft Visual Studio C++ Build Tools (MSVC).
- **x64 Native Tools Command Prompt for Visual Studio.**
- Windows SDK version `10.0.22000.0` (the version referenced by the supplied `build.bat`).
- Microsoft DirectX SDK (June 2010), for the DirectX headers and libraries required by this project.

### Graphics Hardware

- DirectX 11-compatible graphics card.
- NVIDIA GeForce GTX 1650 (tested configuration).
- Sufficient system memory and graphics memory to run the demo.

## Tested Environment

- **Operating System:** Windows 10 Home (64-bit)
- **Graphics Card:** NVIDIA GeForce GTX 1650
- **Graphics API:** DirectX 11
- **Compiler:** Microsoft (R) C/C++ Optimizing Compiler, Version 19.36.32534 (x64)
- **C++ Standard:** C++14

## Dependencies

| Dependency | Purpose | Setup |
|---|---|---|
| Microsoft DirectX SDK (June 2010) | Legacy DirectX headers and libraries, including D3DX11 components; the build script also contains a DXUT11 Core include path | Install separately, copy the required headers and x64 libraries into `EXTERNAL/DirectX11/`, and verify the SDK paths in `build.bat` |
| Windows SDK `10.0.22000.0` | Windows headers and system libraries | Install through Visual Studio Installer or the Windows SDK installer |
| Bullet Physics | Physics simulation | Headers and x64 Release libraries are expected under `EXTERNAL/Bullet/` |
| Dear ImGui | Debug interface and UI | ImGui source and DirectX 11 / Win32 backend files are compiled from `EXTERNAL/ImGui/` by `build.bat` |
| XAudio2 | Audio support | Windows SDK / system libraries |

The engine uses XAudio2 for audio. XAudio2 is linked through the Windows SDK and system libraries.

Refer to `THIRD_PARTY_NOTICES.md` and the licence files distributed with each dependency for applicable third-party copyright and licence information.

## Getting the Source Code

### Option 1: Clone the repository

On the Ananthaksh GitHub repository page, select **Code**, choose **HTTPS**, and copy the repository URL. Then run the following command in a terminal:

```cmd
git clone <repository-url>
```

### Option 2: Download the ZIP archive

On the GitHub repository page, select **Code → Download ZIP**, then extract the archive to a folder on your machine.

For either option, keep the extracted project directory structure unchanged. The build and run scripts use relative paths.

## Prepare the Dependencies

Complete these steps before running `build.bat`.

### 1. Install Visual Studio C++ Build Tools

Install Visual Studio or Visual Studio Build Tools with the **Desktop development with C++** workload. Make sure the installation includes:

- MSVC C++ build tools for x64.
- Windows SDK `10.0.22000.0`.
- Windows resource compiler (`rc.exe`) and linker (`link.exe`), which are included with the build tools.

The supplied build script uses the fixed Windows SDK version `10.0.22000.0`. If that SDK version is not installed, install it through Visual Studio Installer under **Individual components**. After installation, verify the DirectX SDK `DXUT11\Core` path and the Windows SDK `um`, `shared`, and x64 library paths in `build.bat`; update them to match your installation if necessary.

### 2. Install the Microsoft DirectX SDK (June 2010)

Download and install the [Microsoft DirectX SDK (June 2010)](https://www.microsoft.com/en-us/download/details.aspx?id=6812).

The SDK provides legacy DirectX headers and libraries used by the project. The SDK's standard installation location is:

```text
C:\Program Files (x86)\Microsoft DirectX SDK (June 2010)\
```

### 3. Populate the DirectX include directory

Open the DirectX SDK installation directory and locate its `Include` folder. Copy the **contents** of that folder into:

```text
EXTERNAL/DirectX11/includes/
```

Copy the files and subdirectories inside `Include`; do not create an extra nested `Include` directory.

### 4. Populate the DirectX x64 library directory

Locate the SDK's `Lib/x64` folder. Copy the **contents** of that folder into:

```text
EXTERNAL/DirectX11/lib/x64/
```

Use the x64 libraries because `build.bat` links a 64-bit application. Do not copy the SDK's Win32 libraries into this directory.

The DirectX SDK files are subject to Microsoft's terms. They are not part of the Ananthaksh source code licence.

### 5. Verify the DXUT11 Core include path

The supplied `build.bat` contains this additional DirectX SDK include path:

```text
C:\Program Files (x86)\Microsoft DirectX SDK (June 2010)\Samples\C++\DXUT11\Core
```

This path is added in the `INCLUDES` variable in `build.bat`. Check that the `DXUT11\Core` directory exists at that location on your machine. If you installed the DirectX SDK in another directory, update this include path in `build.bat` to point to your installation's `Samples\C++\DXUT11\Core` folder.

### 6. Check the Bullet Physics files

The build script expects the Bullet headers and prebuilt x64 Release libraries at these locations:

```text
EXTERNAL/Bullet/include/
EXTERNAL/Bullet/lib/x64/Release/
```

The following library files are required by the supplied build script:

```text
BulletDynamics.lib
BulletCollision.lib
LinearMath.lib
```

Check that all three files and the Bullet headers are present. If they are not included in your checkout, obtain Bullet Physics, build the required libraries for **x64 Release**, and place the headers and libraries in the paths above.

### 7. Check the Dear ImGui files

The build script compiles Dear ImGui and its Win32 / DirectX 11 backends from the repository. Check that the following files are present:

```text
EXTERNAL/ImGui/imgui.cpp
EXTERNAL/ImGui/imgui_draw.cpp
EXTERNAL/ImGui/imgui_tables.cpp
EXTERNAL/ImGui/imgui_widgets.cpp
EXTERNAL/ImGui/backends/imgui_impl_win32.cpp
EXTERNAL/ImGui/backends/imgui_impl_dx11.cpp
```

No separate ImGui library build is required by the supplied batch file.

### 8. Verify the Windows SDK paths

The supplied `build.bat` refers to Windows SDK version `10.0.22000.0` at the following locations:

**Include directories** (listed in the `INCLUDES` variable):

```text
C:\Program Files (x86)\Windows Kits\10\Include\10.0.22000.0\um
C:\Program Files (x86)\Windows Kits\10\Include\10.0.22000.0\shared
```

**Library directory** (listed in the `LIBPATHS` variable):

```text
C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22000.0\um\x64
```

After installing the Windows SDK, verify that these folders exist on your machine. If your SDK is installed in a different location or you have a different SDK version, update the corresponding paths in both `INCLUDES` and `LIBPATHS` in `build.bat`. Keep the library path set to the **x64** library directory because the project is built for x64.

## Build the Project

Follow these steps in order on the machine where you want to build Ananthaksh.

### 1. Open the x64 build environment

From the Windows Start menu, open:

**x64 Native Tools Command Prompt for Visual Studio**

Use the x64 prompt, not the x86 or Win32 prompt. The supplied `build.bat` checks that the MSVC environment targets x64.

### 2. Navigate to the project root

Change directory to the folder that contains `build.bat`, `run.bat`, `main.cpp`, `ENGINE/`, `EXTERNAL/`, `CONFIG/` and `MEDIA/`.

Example:

```cmd
cd C:\path\to\Ananthaksh
```

### 3. Run the build script

Execute:

```cmd
build.bat
```

The script compiles the engine and application source files, compiles the Windows resource file, and links the required libraries. Build output and intermediate object files are placed under `BUILD/`.

After a successful build, the executable is created at:

```text
BUILD/ananthaksh.exe
```

### Build options

**Normal build** — compile and link the project:

```cmd
build.bat
```

**Rebuild object files** — remove existing object files and compile again:

```cmd
build.bat rebuild
```

**Clean build artifacts** — remove the `BUILD/` directory and its generated files:

```cmd
build.bat clean
```

After cleaning, run `build.bat` again to create a new executable.

## Run the Demo

After the build completes successfully, run the application from the project root:

```cmd
run.bat
```

The script launches:

```text
BUILD/ananthaksh.exe
```

`run.bat` sets the project root as the application's working directory. This is important because the engine uses relative paths to load configuration files and resources. Keep `CONFIG/` and `MEDIA/` in their original locations, and run the application through `run.bat` or otherwise set the working directory to the project root.

## Troubleshooting

### `build.bat` reports that the x64 MSVC environment is required

Close the current terminal and open **x64 Native Tools Command Prompt for Visual Studio**. Then navigate back to the project root and run `build.bat` again.

### A DirectX header cannot be found

Check that the contents of the DirectX SDK `Include` folder were copied into `EXTERNAL/DirectX11/includes/`. Make sure the files were not copied into an additional nested folder.

### A DirectX library cannot be found during linking

Check that the contents of the SDK's `Lib/x64` folder were copied into `EXTERNAL/DirectX11/lib/x64/` and that the x64 files are present. Also verify the Windows SDK x64 library path in the `LIBPATHS` variable in `build.bat`.

### A Bullet header or `.lib` file cannot be found

Check `EXTERNAL/Bullet/include/` and `EXTERNAL/Bullet/lib/x64/Release/`. Confirm that `BulletDynamics.lib`, `BulletCollision.lib`, and `LinearMath.lib` are available in the latter folder.

### The Windows SDK include or library path cannot be found

Install Windows SDK `10.0.22000.0`, or update the Windows SDK `um`, `shared`, and x64 library paths in the `INCLUDES` and `LIBPATHS` variables in `build.bat` to match the version and installation location on your machine. Also verify that the DirectX SDK `DXUT11\Core` include path points to the correct folder.

### The application cannot find configuration files or media resources

Run `run.bat` from the project root and preserve the original `CONFIG/` and `MEDIA/` directory structure.

## Preparing OBJ Models in Blender

Ananthaksh uses the Wavefront OBJ format for mesh assets. Models created or edited in Blender must be exported with the following settings:

1. **Triangulate all faces.** Enable face triangulation during OBJ export, or triangulate the mesh in Blender before exporting. The engine's OBJ loader reads each face as a triangle; quads and n-gons are not supported by this loader.
2. **Export material groups and material assignments.** Preserve the material groups when exporting so the OBJ file retains its group (`g`) and material (`usemtl`) information. The loader uses this information to organise mesh subgroups and associate them with materials.
3. **Export the material library.** Export the companion `.mtl` file with the OBJ file. Keep the `.mtl` file and any referenced texture files available at the paths specified by the OBJ/MTL files.
4. **Keep the asset files together in the expected resource structure.** Place the OBJ, MTL, and texture files under the appropriate locations in `MEDIA/`, and preserve their relative paths.

Before adding a model to a scene, check that its OBJ file contains triangular faces and that its material group and material references are preserved.

## Configuration and Resources

Configuration files are maintained under:

```text
CONFIG/
```

The `MEDIA/` directory contains the resources used by the engine, including models, textures, shaders, and audio assets. Keep the original directory structure unless the corresponding resource paths are updated in the source code or configuration files.

## Acknowledgements

With the divine grace and blessings of **Lord Ganapati and Param Pujya Aai Shri Kalavati Devi**, I have been able to undertake and complete the development of Ananthaksh.

I would also like to express my sincere gratitude to the institutions where I learned and developed my programming and technical foundations:

- [Astromedicomp](https://www.astromedicomp.org/)
- [CoreCode Programming Academy](https://www.corecode.academy/)

The knowledge, learning, and experiences gained through these institutions have contributed to my journey as a programmer and to the development of this project.

## AI Assistance

ChatGPT was used only to assist with adding repetitive code segments. The design, implementation approach, technical decisions, integration, and validation of Ananthaksh were carried out by me, based on my study and development experience in computer graphics.

## Credits

Ananthaksh uses external libraries, tools, and technologies. I gratefully acknowledge their respective developers and communities.

- **Bullet Physics** — Physics simulation.
- **Dear ImGui** — Immediate-mode graphical user interface.
- **Microsoft DirectX 11** — Graphics API.
- **XAudio2** — Audio technology.

Please refer to `THIRD_PARTY_NOTICES.md` and the respective projects' licence files for copyright and licensing information.

## Microsoft DirectX SDK Components

Ananthaksh uses Microsoft DirectX 11 and selected components from the **Microsoft DirectX SDK (June 2010)**. The DirectX SDK headers and x64 libraries required by the build must be obtained separately and placed in the `EXTERNAL/DirectX11/` directories as described above.

The Microsoft DirectX SDK is not part of the Ananthaksh source-code licence. Microsoft retains all applicable rights to its SDK components. Ananthaksh is an independent project and is not affiliated with or endorsed by Microsoft.

## References

The following books and technical publications were important references during the development of Ananthaksh.

### DirectX 11 Programming

**Introduction to 3D Game Programming with DirectX 11**

A technical reference for learning and implementing DirectX 11 graphics programming concepts.

### Global Illumination

**GPU Pro 4 — Rasterized Voxel-Based Dynamic Global Illumination**

Reference for the rasterized voxel-based dynamic global illumination technique implemented in Ananthaksh.

### Shadow Techniques

**GPU Pro 6 — Tile-Based Omnidirectional Shadows**

Used as a technical reference for understanding tile-based omnidirectional shadow techniques and informing the point-light shadow implementation in Ananthaksh.

Source-code examples accompanying these publications were also used as technical references during development. Any third-party code included or adapted in this project must retain its original copyright notices and comply with its applicable licence terms.

## License

Ananthaksh is licensed under the **GNU General Public License v3.0 (GPL-3.0-only)**.

You may use, study, modify, and redistribute Ananthaksh under the terms and conditions of GPL-3.0. If you distribute the program or a work based on it, you must comply with the applicable GPL-3.0 requirements.

See the [`LICENSE`](LICENSE) file for the complete licence text.

The copyright holder may also offer separate commercial licensing terms for original Ananthaksh code they own or are authorised to license. Third-party components and contributions from other copyright holders remain subject to their respective rights and licence terms. A commercial licence is not required merely because an organisation uses the GPL-licensed version; use and distribution under GPL-3.0 remain available subject to its terms.

## Project Status

The Ananthaksh engine demo has reached its completion milestone. A demonstration video is available on YouTube.
