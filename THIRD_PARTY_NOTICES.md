# Third-Party Notices

Ananthaksh includes or uses third-party software and technologies. Their
copyrights and licence terms remain with their respective copyright holders.
These notices do not replace the original licence files or notices that
accompany the relevant source files.

## Bullet Physics

- Component: Bullet Physics
- Location: `EXTERNAL/Bullet/`
- Copyright notices: Retain the notices present in the individual Bullet
  source files.
- Licence: See `EXTERNAL/Bullet/LICENSE.txt` and the notices in the Bullet
  source files.

The original Bullet notices and licence conditions must remain with the
relevant source files. Any modified Bullet source files must be clearly
identified as modified and must not be represented as the original Bullet
source.

## CLEW (OpenCL run-time loader)

- Location: `EXTERNAL/Bullet/include/clew/`
- `clew.c`: Copyright (c) 2009 Organic Vectory B.V.; written by George van
  Venrooij. The source identifies the Boost Software License, Version 1.0.
  See `EXTERNAL/Bullet/include/clew/license.txt`.
- `clew.h`: Copyright (c) 2009-2011 Organic Vectory B.V., KindDragon;
  written by George van Venrooij. The source identifies the MIT License.
  See `EXTERNAL/Bullet/include/clew/LICENSE-MIT.txt`.

The `clew.h` file also contains a separate Khronos Group copyright and
permission notice for material derived from the OpenCL specification.
Preserve that embedded notice in `clew.h`; the CLEW MIT notice does not
replace it.

## Dear ImGui

- Component: Dear ImGui
- Version identified in the supplied source: 1.93.1 WIP
- Location: `EXTERNAL/ImGui/`
- Copyright: Copyright (c) 2014-2026 Omar Cornut
- Licence: MIT License
- Licence file: `EXTERNAL/ImGui/LICENSE.txt`

Retain the original Dear ImGui copyright and licence notices in the source
distribution. Dear ImGui is a separate third-party component and is not
relicensed as Ananthaksh's original code.

## Microsoft DirectX SDK and Windows components

Ananthaksh uses Microsoft DirectX 11, XAudio2, and components from the
Microsoft DirectX SDK (June 2010) and Windows SDK.

The Microsoft SDK headers, libraries, and sample-code files are **not
bundled in this repository**. In particular, the public repository does not
include the contents that users are instructed to place in:

- `EXTERNAL/DirectX11/includes/`
- `EXTERNAL/DirectX11/lib/x64/`

The engine's audio implementation requires Microsoft's `SDKwavefile.cpp`
and `SDKwavefile.h` sample files. These files are also **not bundled**.
Users must obtain them from the applicable DirectX SDK sample source and
place them in `ENGINE/AUDIO/`, as described in the README. The DXUT11 Core
headers are also required by the build.

Users must obtain the required Microsoft SDK components separately and
comply with the applicable Microsoft licence and redistribution terms.
Microsoft retains all rights to its original components. This notice is
informational and does not grant permission to redistribute Microsoft
materials.

Ananthaksh is an independent project and is not affiliated with or endorsed
by Microsoft.

## Media assets

The `MEDIA/` directory contains models, textures, shaders and audio assets.
Some assets were obtained from free-asset listings on Sketchfab and Free3D
and were modified using Blender and GIMP. The original asset pages and
individual licence terms are not currently documented.

A free download or modification does not, by itself, establish permission
to redistribute an asset. Do not assume that the Ananthaksh GPL licence
applies to these assets. Confirm the licence and attribution requirements
for each asset before including it in a public source release. Assets whose
redistribution permissions cannot be confirmed should be omitted from the
public repository until they are cleared.

## Ananthaksh

The GNU General Public License applies to the original Ananthaksh code
identified as Ananthaksh-owned code and covered by the repository's
`LICENSE` file. It does not replace the separate licence terms for the
third-party components and assets listed above.
