@echo off
if not defined VSCMD_VER call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
cl /nologo /O2 /Gy /Gw /utf-8 /std:c++17 /EHsc /bigobj /MT /D_CRT_SECURE_NO_WARNINGS /DWIN32_LEAN_AND_MEAN /DNOMINMAX /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DLIBRAW_NODLL /Icv /Iopencv-4.8.1\3rdparty\include\opencl\1.2 /Iopencv-4.8.1\3rdparty\libjpeg-turbo\src /Icvfast\3rdparty\libjpeg-turbo /Iopencv-4.8.1\modules\core\include /Iopencv-4.8.1\modules\imgcodecs\include /Iopencv-4.8.1\modules\imgproc\include /ILibRaw-0.22.3 %* /link /MANIFEST:EMBED /OPT:REF /OPT:ICF LibRaw-0.22.3\lib\libraw_static.lib cv\lib\opencv_imgcodecs481.lib cv\lib\opencv_imgproc481.lib cv\lib\opencv_core481.lib cvfast\3rdparty\lib\libjpeg-turbo.lib cv\3rdparty\lib\zlib.lib user32.lib gdi32.lib ole32.lib comctl32.lib shell32.lib uuid.lib advapi32.lib comdlg32.lib > standalone200\build.log 2>&1



