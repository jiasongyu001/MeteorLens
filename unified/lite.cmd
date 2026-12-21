@echo off
if not defined VSCMD_VER call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if not exist unified\publication mkdir unified\publication
rc /fo unified\lite.res unified\lite.rc
if errorlevel 1 exit /b 1
call unified\build.cmd /DPORTABLE /DLITE unified\main.cpp /Fo:unified\app.obj unified\lite.res /Fe:unified\publication\MeteorLens-2.0.0-Lite-x64.exe
