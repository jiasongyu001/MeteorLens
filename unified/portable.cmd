@echo off
if not defined VSCMD_VER call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if not exist unified\publication mkdir unified\publication
rc /fo unified\portable.res unified\portable.rc
if errorlevel 1 exit /b 1
call unified\build.cmd /DPORTABLE unified\main.cpp /Fo:unified\app.obj unified\portable.res /Fe:unified\publication\MeteorLens-2.0.0-x64.exe
