@echo off
setlocal

rem usage: add-to-startup.bat [path\to\DRRTool.exe]
rem defaults to DRRTool.exe sitting next to this script

set "EXE_PATH=%~1"
if "%EXE_PATH%"=="" set "EXE_PATH=%~dp0DRRTool.exe"

if not exist "%EXE_PATH%" (
    echo [error] DRRTool.exe not found at "%EXE_PATH%"
    echo usage: %~nx0 [path\to\DRRTool.exe]
    exit /b 1
)

for %%I in ("%EXE_PATH%") do set "EXE_PATH=%%~fI"
set "SHORTCUT=%APPDATA%\Microsoft\Windows\Start Menu\Programs\Startup\DRRTool.lnk"

powershell -NoProfile -Command "$s = (New-Object -ComObject WScript.Shell).CreateShortcut($env:SHORTCUT); $s.TargetPath = $env:EXE_PATH; $s.WorkingDirectory = Split-Path $env:EXE_PATH; $s.Save()"
if errorlevel 1 (
    echo [error] could not create startup shortcut
    exit /b 1
)

echo [log] DRRTool added to startup: "%SHORTCUT%"
