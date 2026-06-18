@echo off
setlocal EnableExtensions EnableDelayedExpansion
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSWHERE_OUT=%TEMP%\rifemv-vswhere.txt"

if not defined VSCMD_VER (
    echo Initializing MS Build Tools...
    if not exist "%VSWHERE%" (
        echo vswhere.exe was not found.
        exit /b 1
    )
    "%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%VSWHERE_OUT%"
    if errorlevel 1 exit /b 1
    set /p VSINSTALL=<"%VSWHERE_OUT%"
    del /q "%VSWHERE_OUT%" >nul 2>nul
    if not defined VSINSTALL (
        echo Visual Studio C++ build tools were not found.
        exit /b 1
    )
    call "!VSINSTALL!\VC\Auxiliary\Build\vcvarsall.bat" x64
    if errorlevel 1 exit /b 1
) else (
    echo MS Build Tools environment already initialized.
)

where ninja >nul 2>nul
if errorlevel 1 (
    echo ninja was not found in PATH.
    exit /b 1
)

echo Compiling: %~dp0build
ninja -C "%~dp0build"

if errorlevel 1 (
    echo Aborting after running ninja.
    exit /b 1
)

if not exist "%~dp0build\rife.dll" (
    echo Error: newly built rife.dll was not found.
    exit /b 1
)

echo Staging as rifemv.dll...
copy /Y "%~dp0build\rife.dll" "%~dp0build\rifemv.dll" >nul
if errorlevel 1 (
    echo Error: failed to replace rifemv.dll.
    exit /b 1
)

:: If file exists at target (renamed) location, print its full path and size
if exist "%~dp0build\rifemv.dll" (
    for %%F in ("%~dp0build\rifemv.dll") do (
        echo File: %%~fF
        echo Size: %%~zF bytes
    )
) else (
    echo Error: rifemv.dll not found after attempting to rename.
    exit /b 1
)

echo Done.
exit /b 0
