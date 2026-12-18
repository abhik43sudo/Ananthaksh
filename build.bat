@echo off
setlocal

rem Always build from the project root so relative source/include paths remain valid.
cd /d "%~dp0"

rem Clean build artifacts.
if /I "%~1"=="clean" (
    if exist "Build" rmdir /S /Q "Build"
    echo Cleaned build artifacts.
    exit /b 0
)

rem Rebuild object files.
if /I "%~1"=="rebuild" (
    if exist "Build\obj" del /Q "Build\obj\*.obj"
)

rem Require the x64 MSVC build environment.
if /I not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    echo ERROR: This script requires the x64 MSVC build environment.
    echo Run it from "x64 Native Tools Command Prompt for Visual Studio".
    echo Alternatively, initialize the x64 environment by calling vcvars64.bat first.
    exit /b 1
)

if not exist "Build" mkdir "Build"
if not exist "Build\obj" mkdir "Build\obj"

set "INCLUDES=/I . /I .\Engine\Uf /I .\Engine\Input /I .\Engine\Ui /I .\Engine\Geometry /I .\Engine\Audio /I .\Engine\Physics /I .\Engine\Effects /I .\Engine\Window /I .\Engine /I .\Engine\Renderer /I .\Engine\Math /I .\Engine\Mesh /I .\Engine\Shader /I .\Engine\Scene /I .\Engine\Scene\SCENE0 /I .\External\DirectX11\includes /I .\External\ImGui /I .\External\ImGui\backends /I .\External\Bullet\include /I "C:\Program Files (x86)\Microsoft DirectX SDK (June 2010)\Samples\C++\DXUT11\Core" /I "C:\Program Files (x86)\Windows Kits\10\Include\10.0.22000.0\um" /I "C:\Program Files (x86)\Windows Kits\10\Include\10.0.22000.0\shared""

set "SOURCES=main.cpp .\Engine\Window\Window.cpp .\Engine\Scene\Camera.cpp .\Engine\Shader\LoadShader.cpp .\Engine\Renderer\Quad.cpp .\Engine\Renderer\Voxel.cpp .\Engine\Scene\DirectionalLight.cpp .\Engine\Renderer\GBuffer.cpp .\Engine\Renderer\GlobalIllum.cpp .\Engine\Renderer\PointLightShadowmap.cpp .\Engine\Scene\PointLight.cpp .\Engine\Effects\LampLight.cpp .\Engine\Renderer\GridIllum.cpp .\Engine\Renderer\LightPropagate.cpp .\Engine\Mesh\MeshLoader.cpp .\Engine\Mesh\MeshRenderer.cpp .\Engine\Mesh\ObjLoader.cpp .\Engine\Mesh\Mesh.cpp .\Engine\Renderer\FinalProcessor.cpp .\Engine\Engine.cpp .\Engine\Scene\SceneLoader.cpp .\Engine\Scene\SceneObject.cpp .\Engine\Scene\Scene.cpp .\Engine\Scene\SceneManager.cpp .\Engine\Renderer\Picker.cpp .\Engine\Renderer\Renderer.cpp .\Engine\Shader\ShaderManager.cpp .\Engine\Geometry\Sphere.cpp .\External\ImGui\imgui.cpp .\External\ImGui\imgui_draw.cpp .\External\ImGui\imgui_tables.cpp .\External\ImGui\imgui_widgets.cpp .\External\ImGui\backends\imgui_impl_win32.cpp .\External\ImGui\backends\imgui_impl_dx11.cpp .\Engine\Ui\UIManager.cpp .\Engine\Effects\GodRays.cpp .\Engine\Effects\Smoke.cpp .\Engine\Physics\Physics.cpp .\Engine\Audio\Audio.cpp  .\Engine\Uf\PathManager.cpp .\Engine\Input\InputManager.cpp"

set "LIBPATHS=/LIBPATH:"C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22000.0\um\x64" /LIBPATH:.\External\DirectX11\lib\x64 /LIBPATH:.\External\Bullet\lib\x64\Release"

set "LIBS=winmm.lib d3d11.lib d3dcompiler.lib d3dx11.lib dxerr.lib dxguid.lib DXGI.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib BulletDynamics.lib BulletCollision.lib LinearMath.lib xaudio2.lib x3daudio.lib"

echo Compiling (x64)...
cl.exe /MP /FS /c /DUNICODE /D_UNICODE /nologo /Od /Zi /Fd"Build\vc140.pdb" /EHsc /Fo"Build\obj\\" %INCLUDES% %SOURCES%
if errorlevel 1 (
    echo Compilation failed!
    exit /b 1
)

echo Compiling resources...
rc.exe /nologo /fo "Build\Engine.res" "Engine\Engine.rc"
if errorlevel 1 (
    echo Resource compilation failed!
    exit /b 1
)

echo Linking (x64)...
link.exe /nologo /DEBUG /INCREMENTAL /OUT:Build\ananthaksh.exe /PDB:Build\ananthaksh.pdb /ILK:Build\ananthaksh.ilk /MACHINE:X64 /SUBSYSTEM:WINDOWS %LIBPATHS% Build\obj\*.obj Build\Engine.res %LIBS%
if errorlevel 1 (
    echo Linking failed!
    exit /b 1
)

echo Build succeeded: Build\ananthaksh.exe
echo Runtime working directory remains the project root. Keep runtime INI files and relative-path assets there.

endlocal
