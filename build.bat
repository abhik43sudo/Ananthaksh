@echo off
setlocal

rem Always build from the project root so relative source/include paths remain valid.
cd /d "%~dp0"

rem Clean build artifacts.
if /I "%~1"=="clean" (
    if exist "BUILD" rmdir /S /Q "BUILD"
    echo Cleaned build artifacts.
    exit /b 0
)

rem Rebuild object files.
if /I "%~1"=="rebuild" (
    if exist "BUILD\obj" del /Q "BUILD\obj\*.obj"
)

rem Require the x64 MSVC build environment.
if /I not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    echo ERROR: This script requires the x64 MSVC build environment.
    echo Run it from "x64 Native Tools Command Prompt for Visual Studio".
    echo Alternatively, initialize the x64 environment by calling vcvars64.bat first.
    exit /b 1
)

if not exist "BUILD" mkdir "BUILD"
if not exist "BUILD\obj" mkdir "BUILD\obj"

set "INCLUDES=/I . /I .\ENGINE\UF /I .\ENGINE\INPUT /I .\ENGINE\UI /I .\ENGINE\GEOMETRY /I .\ENGINE\AUDIO /I .\ENGINE\PHYSICS /I .\ENGINE\EFFECTS /I .\ENGINE\WINDOW /I .\ENGINE /I .\ENGINE\RENDERER /I .\ENGINE\MATH /I .\ENGINE\MESH /I .\ENGINE\SHADER /I .\ENGINE\SCENE /I .\ENGINE\SCENE\SCENE0 /I .\EXTERNAL\DirectX11\includes /I .\EXTERNAL\ImGui /I .\EXTERNAL\ImGui\backends /I .\EXTERNAL\Bullet\include /I "C:\Program Files (x86)\Microsoft DirectX SDK (June 2010)\Samples\C++\DXUT11\Core" /I "C:\Program Files (x86)\Windows Kits\10\Include\10.0.22000.0\um" /I "C:\Program Files (x86)\Windows Kits\10\Include\10.0.22000.0\shared""

set "SOURCES=main.cpp .\ENGINE\WINDOW\Window.cpp .\ENGINE\SCENE\Camera.cpp .\ENGINE\SHADER\LoadShader.cpp .\ENGINE\RENDERER\Quad.cpp .\ENGINE\RENDERER\Voxel.cpp .\ENGINE\SCENE\DirectionalLight.cpp .\ENGINE\RENDERER\GBuffer.cpp .\ENGINE\RENDERER\GlobalIllum.cpp .\ENGINE\RENDERER\PointLightShadowmap.cpp .\ENGINE\SCENE\PointLight.cpp .\ENGINE\EFFECTS\LampLight.cpp .\ENGINE\RENDERER\GridIllum.cpp .\ENGINE\RENDERER\LightPropagate.cpp .\ENGINE\MESH\MeshLoader.cpp .\ENGINE\MESH\MeshRenderer.cpp .\ENGINE\MESH\ObjLoader.cpp .\ENGINE\MESH\Mesh.cpp .\ENGINE\RENDERER\FinalProcessor.cpp .\ENGINE\Engine.cpp .\ENGINE\SCENE\SceneLoader.cpp .\ENGINE\SCENE\SceneObject.cpp .\ENGINE\SCENE\Scene.cpp .\ENGINE\SCENE\SceneManager.cpp .\ENGINE\RENDERER\Picker.cpp .\ENGINE\RENDERER\Renderer.cpp .\ENGINE\SHADER\ShaderManager.cpp .\ENGINE\GEOMETRY\Sphere.cpp .\EXTERNAL\ImGui\imgui.cpp .\EXTERNAL\ImGui\imgui_draw.cpp .\EXTERNAL\ImGui\imgui_tables.cpp .\EXTERNAL\ImGui\imgui_widgets.cpp .\EXTERNAL\ImGui\backends\imgui_impl_win32.cpp .\EXTERNAL\ImGui\backends\imgui_impl_dx11.cpp .\ENGINE\UI\UIManager.cpp .\ENGINE\EFFECTS\GodRays.cpp .\ENGINE\EFFECTS\Smoke.cpp .\ENGINE\PHYSICS\Physics.cpp .\ENGINE\AUDIO\Audio.cpp .\ENGINE\AUDIO\SDKwavefile.cpp .\ENGINE\UF\PathManager.cpp .\ENGINE\INPUT\InputManager.cpp"

set "LIBPATHS=/LIBPATH:"C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22000.0\um\x64" /LIBPATH:.\EXTERNAL\DirectX11\lib\x64 /LIBPATH:.\EXTERNAL\Bullet\lib\x64\Release"

set "LIBS=winmm.lib d3d11.lib d3dcompiler.lib d3dx11.lib dxerr.lib dxguid.lib DXGI.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib BulletDynamics.lib BulletCollision.lib LinearMath.lib xaudio2.lib x3daudio.lib"

echo Compiling (x64)...
cl.exe /MP /FS /c /DUNICODE /D_UNICODE /nologo /Od /Zi /Fd"BUILD\vc140.pdb" /EHsc /Fo"BUILD\obj\\" %INCLUDES% %SOURCES%
if errorlevel 1 (
    echo Compilation failed!
    exit /b 1
)

echo Compiling resources...
rc.exe /nologo /fo "BUILD\Engine.res" "ENGINE\Engine.rc"
if errorlevel 1 (
    echo Resource compilation failed!
    exit /b 1
)

echo Linking (x64)...
link.exe /nologo /DEBUG /INCREMENTAL /OUT:BUILD\ananthaksh.exe /PDB:BUILD\ananthaksh.pdb /ILK:BUILD\ananthaksh.ilk /MACHINE:X64 /SUBSYSTEM:WINDOWS %LIBPATHS% BUILD\obj\*.obj BUILD\Engine.res %LIBS%
if errorlevel 1 (
    echo Linking failed!
    exit /b 1
)

echo Build succeeded: BUILD\ananthaksh.exe
echo Runtime working directory remains the project root. Keep runtime INI files and relative-path assets there.

endlocal
