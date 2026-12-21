@echo off
if not defined VSCMD_VER call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if not exist unified\dist mkdir unified\dist
rc /fo unified\icon.res unified\icon.rc
if errorlevel 1 exit /b 1
call unified\build.cmd unified\main.cpp /Fo:unified\app.obj unified\icon.res /Fe:unified\dist\MeteorLens-2.0.0-x64.exe
