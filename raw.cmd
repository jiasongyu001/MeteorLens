if not defined VSCMD_VER call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
cd LibRaw-0.22.3
nmake /f Makefile.msvc "COPT_OPT=/MT /Gy /Gw /DUSE_JPEG /I..\opencv-4.8.1\3rdparty\libjpeg-turbo\src /I..\cv\3rdparty\libjpeg-turbo" lib\libraw_static.lib > ..\raw.log 2>&1
