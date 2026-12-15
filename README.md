# Ananthaksh — C++ Game Engine

**Ananthaksh** is inspired by the Sanskrit name **Anantākṣa (अनन्ताक्ष)**, meaning **“infinite view,” “limitless vision,” or “having endless eyes.”** The name reflects the project's vision of exploring real-time graphics and rendering.

Ananthaksh is a C++ game engine built using Microsoft DirectX 11. The project brings together real-time rendering, global illumination, lighting, shadow techniques, physics, audio, and other engine systems.

A major highlight of the project is the implementation of **Rasterized Voxel-Based Dynamic Global Illumination**, achieving real-time global illumination with point lights and directional lights, along with corresponding shadow techniques.

## Demo Video

Watch Ananthaksh in action:

[Ananthaksh — C++ DirectX 11 Game Engine Demo](https://youtu.be/kkHBpQAb6to)

## Key Graphics Features

### Rasterized Voxel-Based Dynamic Global Illumination

Implementation of rasterized voxel-based global illumination based on the technique presented in *GPU Pro 4*.

- Rasterized voxel-based scene representation.
- Dynamic global illumination achieved in real time.
- Support for point lights and directional lights.
- Integration of lighting and shadow information into the rendering pipeline.

### Lighting and Shadows

- Point light rendering.
- Directional light rendering.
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
├── BUILD/                  # Build output
├── CONFIG/                 # Configuration files
├── ENGINE/                 # Engine source code
│   ├── AUDIO/
│   ├── EFFECTS/
│   ├── GEOMETRY/
│   ├── INPUT/
│   ├── MATH/
│   ├── MESH/
│   ├── PHYSICS/
│   ├── RENDERER/
│   ├── SCENE/
│   ├── SHADER/
│   ├── UF/
│   ├── UI/
│   └── WINDOW/
├── EXTERNAL/                # External dependencies
│   ├── Bullet/
│   ├── DirectX11/
│   │   ├── includes/        # Populate from the DirectX SDK
│   │   └── lib/
│   │       └── x64/         # Populate from the DirectX SDK
│   └── ImGui/
├── MEDIA/                   # Models, textures, shaders and audio
├── main.cpp
├── build.bat
├── run.bat
└── README.md
```

## System Requirements

### Operating System

- Microsoft Windows 10 (64-bit)

### Development Environment

- Microsoft Visual Studio C++ Build Tools (MSVC)
- x64 Native Tools Command Prompt for Visual Studio
- Windows SDK version `10.0.22000.0` (the version currently referenced by `build.bat`)
- Microsoft DirectX SDK (June 2010)

### Graphics Hardware

- DirectX 11-compatible graphics card
- NVIDIA GeForce GTX 1650 (tested configuration)
- Sufficient system memory and graphics memory to run the demo

## Tested Environment

- **Operating System:** Windows 10 Home (64-bit)
- **Graphics Card:** NVIDIA GeForce GTX 1650
- **Graphics API:** DirectX 11
- **Compiler:** Microsoft (R) C/C++ Optimizing Compiler, Version 19.36.32534 (x64)
- **C++ Standard:** C++14

## Dependencies

| Dependency | Purpose | Setup |
|---|---|---|
| Microsoft DirectX SDK (June 2010) | DirectX headers and libraries, including legacy DirectX components used by the project | Download and install separately; follow the setup instructions below |
| DXUT11 sample files from the DirectX SDK | `DXUT.h` and the `SDKwavefile` audio helper source | Obtain separately from the DirectX SDK sample files; follow the setup instructions below |
| Windows SDK | Windows headers and libraries | Install separately |
| Bullet Physics | Physics simulation | `EXTERNAL/Bullet/` |
| Dear ImGui | Debug interface and UI | `EXTERNAL/ImGui/` |
| XAudio2 | Audio support | Windows SDK / system libraries |

The Microsoft DirectX SDK headers, libraries, and `SDKwavefile` sample files are not bundled in this repository. The `EXTERNAL/DirectX11/` directories are provided as the destination structure for the required SDK headers and x64 libraries. Users must obtain the Microsoft SDK components separately and comply with their applicable terms.

Refer to `THIRD_PARTY_NOTICES.md` and the licence files distributed with each dependency for applicable third-party copyright and licence information.

## Getting the Source Code

Clone the repository:

```cmd
git clone <repository-url>
```

Alternatively, download the repository as a ZIP archive and extract it.

Keep the directory structure unchanged because the build and runtime scripts use relative paths.

## DirectX SDK Setup

Ananthaksh uses Microsoft DirectX 11 and components from the **Microsoft DirectX SDK (June 2010)**. The SDK files are not included in this repository.

### 1. Download and Install the DirectX SDK

Download and install the [Microsoft DirectX SDK (June 2010)](https://www.microsoft.com/en-us/download/details.aspx?id=6812).

### 2. Populate the DirectX Include Folder

Locate the `Include` folder in the DirectX SDK installation.

Copy the **contents** of the SDK's `Include` folder into:

```text
EXTERNAL/DirectX11/includes/
```

### 3. Populate the DirectX x64 Library Folder

Locate the `Lib/x64` folder in the DirectX SDK installation.

Copy the **contents** of the SDK's `Lib/x64` folder into:

```text
EXTERNAL/DirectX11/lib/x64/
```

Use the x64 libraries because the supplied build script creates a 64-bit application.

### 4. Set Up SDKWaveFile and DXUT

Ananthaksh uses Microsoft's `SDKwavefile.cpp` and `SDKwavefile.h` sample files for WAV audio loading. These files are not included in this repository.

Obtain the following files from the DirectX SDK's DXUT11 sample source:

- `SDKwavefile.cpp`
- `SDKwavefile.h`

Copy both files into:

```text
ENGINE/AUDIO/
```

Update the path in `build.bat`.

The `SDKwavefile.cpp` source includes `DXUT.h`. The supplied `build.bat` therefore also requires the DXUT11 Core directory to be available.

By default, `build.bat` expects the DXUT11 Core directory at:

```text
C:\Program Files (x86)\Microsoft DirectX SDK (June 2010)\Samples\C++\DXUT11\Core
```

If the SDK is installed in a different location, update the corresponding DXUT11 Core include path in `build.bat`.

### 5. Check the Windows SDK Path

The supplied `build.bat` currently references Windows SDK version `10.0.22000.0` for its include and library paths.

If you have a different Windows SDK version installed, update the corresponding paths in `build.bat` to match your installation.

## Building the Project

### 1. Install the Development Tools

Install:

- Visual Studio C++ Build Tools (MSVC)
- Windows SDK
- Microsoft DirectX SDK (June 2010)

Complete the DirectX SDK setup described above before building.

### 2. Open the Build Environment

Open **x64 Native Tools Command Prompt for Visual Studio**.

### 3. Navigate to the Project Directory

```cmd
cd path\to\Ananthaksh
```

### 4. Build

```cmd
build.bat
```

The script compiles the engine and application source files, compiles the Windows resource file, and links the required libraries.

The generated executable is:

```text
BUILD/ananthaksh.exe
```

### Build Options

**Normal build**

```cmd
build.bat
```

**Rebuild object files**

```cmd
build.bat rebuild
```

**Clean build artifacts**

```cmd
build.bat clean
```

## Running the Demo

After a successful build, execute:

```cmd
run.bat
```

The script launches:

```text
BUILD/ananthaksh.exe
```

The application runs with the project root as its working directory. This is important because the engine uses relative paths to locate configuration files and media resources.

## Configuration and Resources

Configuration files are maintained under:

```text
CONFIG/
```

The `MEDIA` directory contains resources used by the engine, including models, textures, shaders, and audio assets.

Keep the original directory structure unless corresponding resource paths are updated.

## Acknowledgements

With the divine grace and blessings of **Lord Ganapati and Param Pujya Aai Shri Kalavati Devi**, I have been able to undertake and complete the development of Ananthaksh.

I would also like to express my sincere gratitude to the institutions where I learned and developed my programming and technical foundations:

- [Astromedicomp](https://www.astromedicomp.org/)
- [CoreCode Programming Academy](https://www.corecode.academy/)

The knowledge, learning, and experiences gained through these institutions have contributed to my journey as a programmer and to the development of this project.

## AI Assistance

ChatGPT was used to assist with generating repetitive code segments.
The design, implementation approach, technical decisions, integration, and validation of the project were carried out by me, drawing on my years of study and development experience in computer graphics.

## Credits

Ananthaksh uses external libraries, tools, and technologies. I gratefully acknowledge their respective developers and communities.

- **Bullet Physics** — Physics simulation.
- **Dear ImGui** — Immediate-mode graphical user interface.
- **Microsoft DirectX 11** — Graphics API.
- **XAudio2** — Audio technology.

Please refer to `THIRD_PARTY_NOTICES.md` and the respective projects' licence files for copyright and licensing information.

## Microsoft DirectX SDK Components

Ananthaksh uses Microsoft DirectX 11 and XAudio2. It also requires certain components from the Microsoft DirectX SDK (June 2010), including DirectX headers, libraries, and DXUT11 sample files.

These Microsoft SDK files are **not bundled in this repository**. Users must obtain them separately from Microsoft and follow the applicable Microsoft licence terms.

The `SDKwavefile.cpp` and `SDKwavefile.h` files are Microsoft sample-code components required by the engine's audio implementation. They must be obtained separately and placed in `ENGINE/AUDIO` as described in the DirectX SDK Setup section.

Microsoft retains all applicable rights to its original components. Ananthaksh is an independent project and is not affiliated with or endorsed by Microsoft.

## References

The following books and technical publications were important references during the development of Ananthaksh.

### DirectX 11 Programming

**Book - Introduction to 3D Game Programming with DirectX 11 by Frank Luna**

A technical reference for learning and implementing DirectX 11 graphics programming concepts.

### Global Illumination

**Book - GPU Pro 4 : "Rasterized Voxel-Based Dynamic Global Illumination"**

Reference for the rasterized voxel-based dynamic global illumination technique implemented in Ananthaksh.

### Shadow Techniques

**Book - GPU Pro 6 : "Tile-Based Omnidirectional Shadows"**

Used as a technical reference for understanding tile-based omnidirectional shadow techniques and informing the point-light shadow implementation in Ananthaksh.

Source-code examples accompanying these publications were also used as technical references during development. Any third-party code included or adapted in this project must retain its original copyright notices and comply with its applicable licence terms.

## License

Ananthaksh is licensed under the **GNU General Public License v3.0 (GPL-3.0-only)**.

You may use, study, modify, and redistribute Ananthaksh under the terms and conditions of GPL-3.0. If you distribute the program or a work based on it, you must comply with the applicable GPL-3.0 requirements.

See the [`LICENSE`](LICENSE) file for the complete licence text.

The copyright holder may also offer separate commercial licensing terms for original Ananthaksh code they own or are authorised to license. Third-party components and contributions from other copyright holders remain subject to their respective rights and licence terms. A commercial licence is not required merely because an organisation uses the GPL-licensed version; use and distribution under GPL-3.0 remain available subject to its terms.

## Project Status

The Ananthaksh engine demo has reached its completion milestone. A demonstration video is available on YouTube.
