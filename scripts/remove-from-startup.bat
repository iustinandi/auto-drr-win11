@echo off
setlocal

set "SHORTCUT=%APPDATA%\Microsoft\Windows\Start Menu\Programs\Startup\DRRTool.lnk"

if not exist "%SHORTCUT%" (
    echo [log] DRRTool is not in startup, nothing to do
    exit /b 0
)

del "%SHORTCUT%"
echo [log] DRRTool removed from startup
