@echo off
if not defined VSCMD_VER call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
set dir=standalone200
for %%m in (Photo Video) do (
 rc /fo %dir%\%%m.res %dir%\%%m.rc
 if errorlevel 1 exit /b 1
 call %dir%\build.cmd /DLITE %dir%\%%m.cpp /Fo:%dir%\%%m.obj %dir%\%%m.res /Fe:%dir%\publication\MeteorLens%%m-2.0.0-x64.exe
 if errorlevel 1 exit /b 1
)
