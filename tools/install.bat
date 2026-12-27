@echo off
setlocal EnableExtensions EnableDelayedExpansion
rem ---------------------------------------------------------------------------
rem  ChronoBeat simple installer (Windows x64)
rem  Copyright (C) 2026 xup61069 - SPDX-License-Identifier: GPL-3.0-or-later
rem
rem  Copies:
rem    Plug-ins\ChronoBeat\ChronoBeat.aex
rem    Scripts\ScriptUI Panels\ChronoBeat.jsx
rem  into every After Effects 2026 / 2027 folder it can find (registry and
rem  %ProgramFiles%\Adobe\Adobe After Effects 20xx). Previous files are backed
rem  up under %USERPROFILE%\ChronoBeat-Backups\<timestamp>-bat\.
rem
rem  Options:
rem    "folder"                 install only into this AE folder or its Support Files
rem    /nopause                 do not wait for a key at the end
rem    CHRONOBEAT_AE_DIR=<dir>  same as the folder argument (environment variable)
rem ---------------------------------------------------------------------------

set "SRC=%~dp0"
if "%SRC:~-1%"=="\" set "SRC=%SRC:~0,-1%"
set "NO_PAUSE=0"
set "ARG_TARGET="
:parse_args
if "%~1"=="" goto :args_done
if /i "%~1"=="/nopause" (
  set "NO_PAUSE=1"
) else (
  if not defined ARG_TARGET set "ARG_TARGET=%~1"
)
shift
goto :parse_args
:args_done
if defined CHRONOBEAT_NO_PAUSE set "NO_PAUSE=1"

if not exist "%SRC%\Plug-ins\ChronoBeat\ChronoBeat.aex" goto :missing_payload
if not exist "%SRC%\Scripts\ScriptUI Panels\ChronoBeat.jsx" goto :missing_payload

rem ---- require administrator rights (elevate once) --------------------------
net session >nul 2>&1
if not errorlevel 1 goto :elevated
echo Requesting administrator rights...
set "ELEV_ARGS="
if defined ARG_TARGET set "ELEV_ARGS='%ARG_TARGET%'"
if "%NO_PAUSE%"=="1" (
  if defined ELEV_ARGS (
    set "ELEV_ARGS=!ELEV_ARGS!,'/nopause'"
  ) else (
    set "ELEV_ARGS='/nopause'"
  )
)
if defined ELEV_ARGS (
  powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath '%~f0' -ArgumentList !ELEV_ARGS! -Verb RunAs" >nul 2>&1
) else (
  powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath '%~f0' -Verb RunAs" >nul 2>&1
)
if errorlevel 1 (
  echo.
  echo [ERROR] Administrator rights are required.
  echo     Right-click Install.bat and choose "Run as administrator".
  if "%NO_PAUSE%"=="0" pause
  exit /b 1
)
exit /b 0
:elevated

rem ---- make sure After Effects is closed (CHRONOBEAT_TEST_SKIP_PROCESS_CHECK=1: tests only) ----
if defined CHRONOBEAT_TEST_SKIP_PROCESS_CHECK goto :process_check_done
tasklist /FI "IMAGENAME eq AfterFX.exe" 2>nul | find /I "AfterFX.exe" >nul
if not errorlevel 1 (
  echo.
  echo [ERROR] After Effects is running.
  echo     Save your project, close every After Effects window, then run Install.bat again.
  goto :fail
)
tasklist /FI "IMAGENAME eq aerender.exe" 2>nul | find /I "aerender.exe" >nul
if not errorlevel 1 (
  echo.
  echo [ERROR] aerender.exe is running. Wait for it to finish, then run Install.bat again.
  goto :fail
)
:process_check_done

rem ---- backup folder name --------------------------------------------------
set "STAMP="
for /f "usebackq delims=" %%T in (`powershell -NoProfile -Command "Get-Date -Format yyyyMMdd-HHmmss"`) do set "STAMP=%%T"
if not defined STAMP set "STAMP=backup"
set "BACKUP=%USERPROFILE%\ChronoBeat-Backups\%STAMP%-bat"
set "OKS=0"
set "IDX=0"
set "TARGETS="
set "TARGETS_LIST="

rem ---- find After Effects folders ------------------------------------------
if defined ARG_TARGET (
  call :add_target "%ARG_TARGET%"
) else if defined CHRONOBEAT_AE_DIR (
  call :add_target "%CHRONOBEAT_AE_DIR%"
) else (
  for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\Adobe\After Effects" /s /v InstallPath 2^>nul ^| findstr /I "InstallPath"') do call :add_target "%%B"
  for /d %%D in ("%ProgramFiles%\Adobe\Adobe After Effects 20*") do call :add_target "%%~fD"
)

if not defined TARGETS (
  echo.
  echo No After Effects 2026 / 2027 folder was found automatically.
  echo Drag your After Effects folder ^(or its Support Files folder^) into this window and press Enter.
  set "MANUAL="
  set /p "MANUAL=AE folder: "
  call :add_target "!MANUAL!"
)
if not defined TARGETS (
  echo.
  echo [ERROR] Could not find an After Effects folder with AfterFX.exe, Plug-ins and Scripts.
  echo     Or copy the Plug-ins and Scripts folders from this ZIP into your AE Support Files folder by hand.
  goto :fail
)

for %%T in (!TARGETS_LIST!) do call :install_one "%%~T"

echo.
if "!OKS!"=="0" (
  echo [ERROR] Nothing was installed.
  goto :fail
)
echo Installed to !OKS! After Effects folder^(s^).
echo Restart After Effects, then open:
echo   Effect  ^> Generate ^> ChronoBeat
echo   Window  ^> ChronoBeat
if exist "!BACKUP!" echo.
if exist "!BACKUP!" echo Previous files were backed up to:
if exist "!BACKUP!" echo   !BACKUP!
echo.
if "%NO_PAUSE%"=="0" pause
exit /b 0

:fail
echo.
if "%NO_PAUSE%"=="0" pause
exit /b 1

:missing_payload
echo.
echo [ERROR] This folder is incomplete: Plug-ins\ChronoBeat\ChronoBeat.aex or Scripts\ScriptUI Panels\ChronoBeat.jsx is missing.
echo     Extract the whole ChronoBeat ZIP first, then run Install.bat from the extracted folder.
if "%NO_PAUSE%"=="0" pause
exit /b 1

rem ===========================================================================
rem  :add_target  "folder or Support Files"
rem  Accepts an AE folder or its Support Files folder; adds the canonical
rem  Support Files path once to the |TARGETS| list.
rem ===========================================================================
:add_target
set "P=%~1"
if not defined P goto :eof
set "P=%P:"=%"
if not defined P goto :eof
if "%P:~-1%"=="\" set "P=%P:~0,-1%"
if not exist "%P%\" goto :eof
if exist "%P%\Support Files\AfterFX.exe" set "P=%P%\Support Files"
if not exist "%P%\AfterFX.exe" goto :eof
if not exist "%P%\Plug-ins\" goto :eof
if not exist "%P%\Scripts\" goto :eof
echo "!TARGETS!" | find /I "|%P%|" >nul
if not errorlevel 1 goto :eof
set "TARGETS=!TARGETS!|%P%|"
set "TARGETS_LIST=!TARGETS_LIST!"!P!" "
goto :eof

rem ===========================================================================
rem  :install_one  "<canonical Support Files path>"
rem ===========================================================================
:install_one
set "ROOT=%~1"
set /a IDX+=1
echo.
echo === !ROOT! ===
set "AEX=!ROOT!\Plug-ins\ChronoBeat\ChronoBeat.aex"
set "JSX=!ROOT!\Scripts\ScriptUI Panels\ChronoBeat.jsx"

set "DUP=0"
for /f "delims=" %%F in ('dir /s /b "!ROOT!\Plug-ins\ChronoBeat.aex" 2^>nul') do (
  if /i not "%%~fF"=="!AEX!" (
    echo   [X] Another ChronoBeat.aex was found:
    echo       %%~fF
    set "DUP=1"
  )
)
if "!DUP!"=="1" (
  echo   Skipped: move the other ChronoBeat.aex away first to avoid loading two copies.
  set "FAILED=1"
  goto :eof
)

set "AE_NAME=!ROOT!"
for %%I in ("!ROOT!\..") do set "AE_NAME=%%~nxI"
set "BK=!BACKUP!\!IDX!-!AE_NAME!"

call :backup "!ROOT!\Plug-ins\ChronoBeat\ChronoBeat.aex" "Plug-ins\ChronoBeat\ChronoBeat.aex"
call :backup "!ROOT!\Plug-ins\ChronoBeat.aex" "Plug-ins\ChronoBeat.aex"
call :backup "!ROOT!\Scripts\ScriptUI Panels\ChronoBeat.jsx" "Scripts\ScriptUI Panels\ChronoBeat.jsx"
call :backup "!ROOT!\Scripts\ChronoBeat.jsx" "Scripts\ChronoBeat.jsx"
call :backup "!ROOT!\Scripts\ChronoBeat MIDI.jsx" "Scripts\ChronoBeat MIDI.jsx"
call :backup "!ROOT!\Scripts\ScriptUI Panels\ChronoBeat MIDI.jsx" "Scripts\ScriptUI Panels\ChronoBeat MIDI.jsx"

for %%R in ("Plug-ins\ChronoBeat.aex" "Scripts\ChronoBeat.jsx" "Scripts\ChronoBeat MIDI.jsx" "Scripts\ScriptUI Panels\ChronoBeat MIDI.jsx") do (
  if exist "!ROOT!\%%~R" del /f /q "!ROOT!\%%~R" >nul 2>&1
)

if not exist "!ROOT!\Plug-ins\ChronoBeat" mkdir "!ROOT!\Plug-ins\ChronoBeat" >nul 2>&1
if not exist "!ROOT!\Scripts\ScriptUI Panels" mkdir "!ROOT!\Scripts\ScriptUI Panels" >nul 2>&1

copy /Y "%SRC%\Plug-ins\ChronoBeat\ChronoBeat.aex" "!AEX!" >nul
if errorlevel 1 goto :copy_failed
copy /Y "%SRC%\Scripts\ScriptUI Panels\ChronoBeat.jsx" "!JSX!" >nul
if errorlevel 1 goto :copy_failed
fc /b "%SRC%\Plug-ins\ChronoBeat\ChronoBeat.aex" "!AEX!" >nul
if errorlevel 1 goto :verify_failed
fc /b "%SRC%\Scripts\ScriptUI Panels\ChronoBeat.jsx" "!JSX!" >nul
if errorlevel 1 goto :verify_failed

echo   [OK] Installed ChronoBeat.aex and ChronoBeat.jsx
set /a OKS+=1
goto :eof

:copy_failed
echo   [X] Copy failed. Close After Effects and check write permissions, or run as administrator.
set "FAILED=1"
goto :eof

:verify_failed
echo   [X] Installed files did not match the ZIP contents. Run Install.bat again.
set "FAILED=1"
goto :eof

rem ===========================================================================
rem  :backup  "<existing file>"  "<relative path under the backup folder>"
rem ===========================================================================
:backup
if not exist "%~1" goto :eof
for %%D in ("!BK!\%~2") do if not exist "%%~dpD" mkdir "%%~dpD" >nul 2>&1
copy /Y "%~1" "!BK!\%~2" >nul
if not errorlevel 1 echo   backed up: %~2
goto :eof
