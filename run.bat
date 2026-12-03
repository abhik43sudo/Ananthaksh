@echo off
setlocal

rem Set the working directory to the project root so existing relative paths resolve.
cd /d "%~dp0"

if not exist "BUILD\ananthaksh.exe" (
    echo ERROR: BUILD\ananthaksh.exe was not found.
    echo Build the project first by running build.bat.
    exit /b 1
)

rem Launch the executable from BUILD, but retain the project root as its working directory.
start "" /D "%~dp0" "%~dp0BUILD\ananthaksh.exe"

endlocal
