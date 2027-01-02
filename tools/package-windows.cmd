@echo off
rem SPDX-License-Identifier: MIT
setlocal
powershell.exe -NoProfile -File "%~dp0package-windows.ps1" %*
exit /b %ERRORLEVEL%
