@echo off
rem ---------------------------------------------------------------------------
rem  ChronoBeat build script (Windows x64)
rem  Copyright (C) 2026 xup61069
rem  SPDX-License-Identifier: GPL-3.0-or-later
rem
rem    build.cmd host-test   test host callbacks with SDK mocks after kernel build
rem    build.cmd all         build the AE plug-in (dist\ChronoBeat.aex)
rem    build.cmd kernel      compile + embed the CUDA fatbin only
rem    build.cmd plugin      compile + link the plug-in (reuses the fatbin)
rem    build.cmd standalone  build the standalone CPU renderer (tools\render_test.cpp)
rem    build.cmd gpu-test    rebuild kernel, compare GPU and CPU, time CUDA launches
rem
rem  Required for "all" / "plugin":
rem    - Visual Studio 2022 Build Tools (or newer) with the C++ x64 toolset
rem    - After Effects SDK 25.6+ extracted somewhere; set AESDK_ROOT to its
rem      "Examples" folder (the one containing Headers\, Resources\, Util\)
rem    - CUDA 12.8+ nvcc; either on PATH, under %%CUDA_PATH%%, or set CUDA_NVCC
rem    - Node.js on PATH
rem
rem  Optional overrides (used by the developer checkout):
rem    AESDK_ROOT, CUDA_NVCC, CUDA_RUNTIME_INCLUDE
rem ---------------------------------------------------------------------------
setlocal DisableDelayedExpansion
set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"
set "STEP=%~1"
if "%STEP%"=="" set "STEP=all"
if /i not "%STEP%"=="all" if /i not "%STEP%"=="standalone" if /i not "%STEP%"=="kernel" if /i not "%STEP%"=="plugin" if /i not "%STEP%"=="gpu-test" if /i not "%STEP%"=="host-test" (
  echo Usage: build.cmd [all^|standalone^|kernel^|plugin^|gpu-test^|host-test]
  exit /b 1
)
set "BUILD=%ROOT%\build"
set "OUT=%ROOT%\dist"
set "SRC=%ROOT%\src"

rem ---------- Visual Studio environment ----------
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSINSTALL="
if exist "%VSWHERE%" (
  for /f "usebackq tokens=*" %%i in (`^""%VSWHERE%" -latest -version "[17.0,18.0)" -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath^"`) do set "VSINSTALL=%%i"
)
set "NVCC_ALLOW="
if not defined VSINSTALL (
  if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%i in (`^""%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath^"`) do set "VSINSTALL=%%i"
  )
  set "NVCC_ALLOW=-allow-unsupported-compiler"
)
if not defined VSINSTALL (
  echo [ChronoBeat] Visual Studio C++ Build Tools were not found.
  exit /b 1
)
call "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if not exist "%BUILD%" mkdir "%BUILD%"

if /i "%STEP%"=="standalone" goto :standalone
if /i "%STEP%"=="kernel" goto :kernel
if /i "%STEP%"=="gpu-test" goto :kernel
if not exist "%OUT%" mkdir "%OUT%"

rem ---------- After Effects SDK ----------
set "SDK=%AESDK_ROOT%"
if not defined SDK if exist "%ROOT%\sdk\ae-sdk\Examples\Headers\AE_Effect.h" set "SDK=%ROOT%\sdk\ae-sdk\Examples"
if not defined SDK if exist "%ROOT%\third_party\ae-sdk\Examples\Headers\AE_Effect.h" set "SDK=%ROOT%\third_party\ae-sdk\Examples"
if not defined SDK (
  echo [ChronoBeat] After Effects SDK not found. Set AESDK_ROOT to the SDK "Examples" folder.
  exit /b 1
)
if not exist "%SDK%\Headers\AE_Effect.h" (
  echo [ChronoBeat] AESDK_ROOT does not look like the SDK Examples folder: "%SDK%"
  exit /b 1
)

if /i "%STEP%"=="host-test" goto :plugin
if /i "%STEP%"=="plugin" goto :plugin

rem ---------- nvcc ----------
:kernel
set "NVCC=%CUDA_NVCC%"
if not defined NVCC if exist "%ROOT%\third_party\cuda\bin\nvcc.exe" set "NVCC=%ROOT%\third_party\cuda\bin\nvcc.exe"
if not defined NVCC if exist "%ROOT%\tools\cuda_nvcc_full\cuda_nvcc-windows-x86_64-12.8.93-archive\bin\nvcc.exe" set "NVCC=%ROOT%\tools\cuda_nvcc_full\cuda_nvcc-windows-x86_64-12.8.93-archive\bin\nvcc.exe"
if not defined NVCC if defined CUDA_PATH if exist "%CUDA_PATH%\bin\nvcc.exe" set "NVCC=%CUDA_PATH%\bin\nvcc.exe"
if not defined NVCC (
  for /f "delims=" %%i in ('where nvcc.exe 2^>nul') do if not defined NVCC set "NVCC=%%i"
)
if not defined NVCC (
  echo [ChronoBeat] nvcc.exe not found. Install the CUDA Toolkit 12.8+ or set CUDA_NVCC to nvcc.exe.
  exit /b 1
)
for %%i in ("%NVCC%") do set "CUDABIN=%%~dpi"
for %%i in ("%CUDABIN%..") do set "CUDAROOT=%%~fi"
set "NVCCINC=-I "%CUDAROOT%\include""
if defined CUDA_RUNTIME_INCLUDE set "NVCCINC=%NVCCINC% -I "%CUDA_RUNTIME_INCLUDE%""
if not defined CUDA_RUNTIME_INCLUDE if exist "%ROOT%\tools\cuda_runtime\nvidia\cuda_runtime\include\cuda_runtime.h" set "NVCCINC=%NVCCINC% -I "%ROOT%\tools\cuda_runtime\nvidia\cuda_runtime\include""

echo === [1/4] CUDA fatbin ===
rem CUDA 13 no longer supports compute_70. Keep Volta PTX on CUDA 12.
set "PTX_BASE=75"
"%NVCC%" --list-gpu-arch | findstr /x "compute_70" >nul && set "PTX_BASE=70"
"%NVCC%" -fatbin -O3 -std=c++17 -Xcompiler /utf-8 --threads 4 %NVCC_ALLOW% ^
  -gencode arch=compute_75,code=sm_75 ^
  -gencode arch=compute_86,code=sm_86 ^
  -gencode arch=compute_89,code=sm_89 ^
  -gencode arch=compute_120,code=sm_120 ^
  -gencode arch=compute_89,code=compute_89 ^
  -gencode arch=compute_%PTX_BASE%,code=compute_%PTX_BASE% ^
  -I "%SRC%" %NVCCINC% ^
  -o "%BUILD%\ChronoKernel.fatbin" "%SRC%\gpu\ChronoKernel.cu"
if errorlevel 1 exit /b 1

echo === [2/4] Embed fatbin ===
where node >nul 2>nul
if errorlevel 1 (
  echo [ChronoBeat] Node.js is required to embed the fatbin ^(tools\embed_fatbin.js^).
  exit /b 1
)
node "%ROOT%\tools\embed_fatbin.js" "%BUILD%\ChronoKernel.fatbin" "%SRC%\gpu\ChronoKernelImage.h"
if errorlevel 1 exit /b 1
if /i "%STEP%"=="kernel" exit /b 0
if /i "%STEP%"=="gpu-test" goto :gpu_test

:plugin
if not exist "%SRC%\gpu\ChronoKernelImage.h" (
  echo [ChronoBeat] src\gpu\ChronoKernelImage.h is missing. Run "build.cmd kernel" or "build.cmd all" first.
  exit /b 1
)

if /i "%STEP%"=="host-test" (
  pushd "%BUILD%" || exit /b 1
  cl /nologo /std:c++17 /utf-8 /O2 /MT /EHsc /W3 /D MSWindows /D WIN32 /D _WINDOWS /D _CRT_SECURE_NO_WARNINGS ^
    /I "%SRC%" /I "%SDK%\Headers" /I "%SDK%\Headers\SP" /I "%SDK%\Util" /I "%ROOT%\resources" ^
    "%ROOT%\tools\host_test.cpp" "%SDK%\Util\Smart_Utils.cpp" /Fe:host_test.exe
  if errorlevel 1 goto :failed
  host_test.exe
  if errorlevel 1 goto :failed
  popd
  exit /b 0
)

echo === [3/4] PiPL ===
cl /nologo /I "%SDK%\Headers" /EP "%ROOT%\resources\ChronoBeatPiPL.r" > "%BUILD%\ChronoBeatPiPL.rr"
if errorlevel 1 exit /b 1
"%SDK%\Resources\PiPLtool.exe" "%BUILD%\ChronoBeatPiPL.rr" "%BUILD%\ChronoBeatPiPL.rrc"
if errorlevel 1 exit /b 1
cl /nologo /D MSWindows /EP "%BUILD%\ChronoBeatPiPL.rrc" > "%BUILD%\ChronoBeatPiPL.rc"
if errorlevel 1 exit /b 1
rc /nologo /I "%SDK%\Headers" /fo "%BUILD%\ChronoBeatPiPL.res" "%BUILD%\ChronoBeatPiPL.rc"
if errorlevel 1 exit /b 1

echo === [4/4] Compile and link ===
pushd "%BUILD%" || exit /b 1
cl /nologo /std:c++17 /utf-8 /c /O2 /MT /EHsc /W3 /D MSWindows /D WIN32 /D _WINDOWS /D _CRT_SECURE_NO_WARNINGS ^
  /I "%SRC%" /I "%SDK%\Headers" /I "%SDK%\Headers\SP" /I "%SDK%\Util" /I "%ROOT%\resources" ^
  "%SRC%\ChronoBeat.cpp" "%SDK%\Util\Smart_Utils.cpp"
if errorlevel 1 goto :failed
link /nologo /DLL /OUT:"%OUT%\ChronoBeat.aex" /IMPLIB:"%BUILD%\ChronoBeat.lib" /SUBSYSTEM:WINDOWS /MACHINE:X64 ^
  ChronoBeat.obj Smart_Utils.obj ChronoBeatPiPL.res kernel32.lib user32.lib
if errorlevel 1 goto :failed
popd
echo BUILD OK: %OUT%\ChronoBeat.aex
exit /b 0

:standalone
echo === Standalone renderer ===
pushd "%BUILD%" || exit /b 1
cl /nologo /std:c++17 /utf-8 /O2 /EHsc /W3 /D _CRT_SECURE_NO_WARNINGS /I "%SRC%" "%ROOT%\tools\render_test.cpp" /Fe:"render_test.exe"
if errorlevel 1 goto :failed
popd
echo BUILD OK: %BUILD%\render_test.exe
exit /b 0

:gpu_test
echo === CUDA correctness and performance ===
pushd "%BUILD%" || exit /b 1
cl /nologo /std:c++17 /utf-8 /O2 /EHsc /W3 /I "%SRC%" /I "%CUDAROOT%\include" ^
  "%ROOT%\tools\gpu_test.cpp" "%CUDAROOT%\lib\x64\cuda.lib" /Fe:"gpu_test.exe"
if errorlevel 1 goto :failed
gpu_test.exe
if errorlevel 1 goto :failed
popd
exit /b 0

:failed
popd
exit /b 1
