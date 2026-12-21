from pathlib import Path as P
import subprocess as sp,sys,concurrent.futures as cf,os
os.chdir(P(__file__).parent)
zig='../../v131/mac/tools/ziglang/zig.exe'
cv=P('../../cv')
src=P('../../opencv-4.8.1/modules')
arch=sys.argv[1]
o=P(arch);o.mkdir(exist_ok=True)
(o/'opencv2').mkdir(exist_ok=True)
for d in [o,o/'opencv2']:
 (d/'cvconfig.h').write_text('#define CV_ENABLE_INTRINSICS\n')
(o/'cv_cpu_config.h').write_text('#define CV_CPU_COMPILE_NEON 1\n#define CV_CPU_BASELINE_COMPILE_NEON 1\n#define CV_CPU_BASELINE_FEATURES 0,CV_CPU_NEON\n#define CV_CPU_DISPATCH_FEATURES 0\n' if arch=='aarch64' else (cv/'cv_cpu_config.h').read_text())
flags=[zig,'c++','-target',arch+'-macos.12.0','-std=c++17','-O2','-fblocks','-DNDEBUG','-w','-I'+arch,'-I../../cv','-I../../cv/modules/core','-I../../cv/modules/imgproc','-I../../opencv-4.8.1/modules/core/include','-I../../opencv-4.8.1/modules/imgproc/include']
def cc(f):
 obj=o/(f.parent.parent.name+'_'+f.stem+'.o')
 if obj.exists():return
 p=sp.run(flags+['-D__OPENCV_BUILD','-D_USE_MATH_DEFINES','-c',str(f),'-o',str(obj)],capture_output=True)
 if p.returncode:
  (o/(obj.stem+'.err')).write_bytes(p.stderr);print('error',f,flush=True)
 else: print(obj,flush=True)
if sys.argv[2]=='cv':
 files=[f for m in ['core','imgproc'] for f in (src/m/'src').glob('*.cpp') if not f.stem.endswith(('_winrt','_win32'))]
 with cf.ThreadPoolExecutor(10) as pool:list(pool.map(cc,files))

if sys.argv[2]=='more':
 files=[f for sub in ['parallel','utils'] for f in (src/'core/src'/sub).glob('*.cpp') if f.stem not in ['parallel_openmp','parallel_tbb']]
 with cf.ThreadPoolExecutor(4) as pool:list(pool.map(cc,files))
if sys.argv[2]=='app':
 def read(n):return P('../../v133/'+n).read_text(encoding='utf-8-sig')
 s=read('base.h')
 s=s[s.index('#include <filesystem>'):].replace('#include <opencv2/imgcodecs.hpp>','').replace('#include <libraw/libraw.h>','').replace('../json.hpp','../../json.hpp')
 s=s.replace('wstring','string').replace('L"','"').replace('CharLowerBuffW(a.data(),DWORD(a.size()));','for(auto& c:a)if(c>=65&&c<=90)c+=32;').replace('Sleep(80)','this_thread::sleep_for(chrono::milliseconds(80))').replace('-11644473600LL','')
 s=s[:s.index('#include "jpeg.h"')]+'#include "image.h"\n'+s[s.index('double percentile'):]
 s=s.replace('#include "device.h"','').replace('cv::imencode(".jpg",b,buf,{1,96});cv::imdecode(buf,16).convertTo(f.a,CV_32F);','Mat tmp;cv::cvtColor(b,tmp,cv::COLOR_BGR2GRAY);cv::resize(tmp,tmp,{1152,768},0,0,cv::INTER_AREA);tmp.convertTo(f.a,CV_32F);')
 batch=read('batch.h');batch=batch[batch.index('struct Batch'):batch.index('  int meta')]+' for(auto &j:jobs){vector<cv::Vec4i> a;'+batch[batch.index('cv::HoughLinesP'):]
 core=read('core.h').replace('MEMORYSTATUSEX ram{sizeof(ram)};GlobalMemoryStatusEx(&ram);','').replace('int(ram.ullAvailPhys/(450ull<<20))','int(sysconf(_SC_PHYS_PAGES)*sysconf(_SC_PAGESIZE)/(850ull<<20))')
 s=s.replace('#include "batch.h"',batch).replace('#include "core.h"',core)
 import re
 s=re.sub(r'if\(!accel::enabled\|\|!accel::engine\.[^(]+\([^)]*\)\)','',s)
 s+=read('rank.h').replace('#include "base.h"','')
 s=s[:s.index('void checkpoint()')]+'#include "image.h"\n'
 (o/'port.h').write_text(s,encoding='utf8')
 sp.run(flags+['-I.','-I../../v133','-c','mac.cpp','-o',str(o/'app.o')],check=True)
if sys.argv[2]=='link':
 objs=[str(f) for f in [o/'app.o',*(f for f in (P('../../v131/mac')/arch).glob('*.o') if f.name!='app.o')] if not any(k in f.name for k in ['.avx','.sse','.lasx','.neon','.rvv','.vsx'])]
 sp.run(flags+objs+['-Wl,-headerpad,0x1000','-o',str(o/'MeteorLens')],check=True)




