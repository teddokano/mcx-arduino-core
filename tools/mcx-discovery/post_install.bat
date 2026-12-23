@echo off
rem Boards Manager runs this once, when it installs this version of
rem mcx-discovery, and before it removes the core being updated.
rem
rem Cores 0.12.0 to 1.0.0 run mcx-discovery-windows-amd64.exe from inside
rem their own folder, and Arduino IDE keeps it running. Windows will not
rem delete a running program, so removing such a core failed with
rem "Access is denied" (issue #7). Stop it and delete it here, so the
rem update goes through. This tool's own program is mcx-discovery.exe and
rem is left alone.
rem
rem This folder is packages\nxp\tools\mcx-discovery\<version>\, so the
rem cores are in packages\nxp\hardware\mcx\<version>\.

setlocal
set "CORES=%~dp0..\..\..\hardware\mcx"
set "OLD=tools\mcx-discovery\mcx-discovery-windows-amd64.exe"

taskkill /F /IM mcx-discovery-windows-amd64.exe >nul 2>&1

rem The program takes a moment to end and let go of its file: try for
rem about five seconds. (timeout fails without a console, ping does not.)
for /d %%V in ("%CORES%\*") do (
    if exist "%%~V\%OLD%" call :remove "%%~V\%OLD%"
)
exit /b 0

:remove
rem Labels rather than a ( ) block, which a ")" in the path would end.
set /a TRIES=0
:retry
del /f /q "%~1" >nul 2>&1
if not exist "%~1" goto removed
set /a TRIES+=1
if %TRIES% geq 5 goto failed
ping -n 2 127.0.0.1 >nul
goto retry
:removed
echo mcx-discovery: removed %~1 so that the old core can be updated
exit /b 0
:failed
echo mcx-discovery: could not remove %~1; if the update fails, close Arduino IDE and delete that core's folder
exit /b 0
