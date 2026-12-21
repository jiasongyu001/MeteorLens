from pathlib import Path as P
import re,shutil
def read(f):return P(f).read_text(encoding='utf-8-sig')
for v in (False,True):
 kind='Video' if v else 'Photo'
 name='MeteorLens'+kind
 label='视频侦测' if v else '照片侦测'
 out=P('../../standalone200/mac'+kind);out.mkdir(exist_ok=True)
 def write(f,s):(out/f).write_text(s,encoding='utf8')
 for f in ['both.py','image.h']+(['movie.h','detect.h'] if v else []):shutil.copy(f,out)
 s=read('mac.cpp')
 def cut(a,b):
  global s
  i=s.index(a);s=s[:i]+s[s.index(b,i):]
 s=s.replace('星迹    MeteorLens   2.0.0   ·   Mac CPU','星迹  MeteorLens '+kind+'  2.0.0  ·  '+label)
 if v:
  cut('Rows rows;','atomic<int> done')
  cut('void update(){','void message(')
  cut(' if(op=="mode")',' if(op=="source"){')
  cut(' return;}\n if(op=="source"||',' }catch(...){alertMsg("操作未完成')
  s=s.replace('bool inVideo=false,isExport=false;','bool isExport=false;').replace('many&&inVideo','many').replace('state=0;if(inVideo){','state=0;')
  cut('return;}update();if(!problem','\n}\nvoid quitting')
 else:
  cut('#include "movie.h"','vector<P> pick')
  cut(' if(op=="mode")',' if(op=="source"||')
  cut('if(inVideo){if(isExport','update();if(!problem')
  s=s.replace('many&&inVideo','false').replace(',"AVFoundation","CoreVideo","CoreMedia"','')
 write('mac.cpp',s)
 build=read('build.py')
 if v:build=build.replace(" (o/'port.h').write_text",''' s=s[:s.index('void checkpoint()')]+'#include "image.h"\\n'
 (o/'port.h').write_text''')
 write('build.py',build)
 s=read('page.inc')
 s=re.sub('<header>.*?<button id="src"',f'<header><strong style="color:#60e7ca">星迹 · {label}</strong><button id="src"',s)
 cut('function switchTo','function endWait')
 s=s.replace('let video=false,stores=[],timer=0,box=null','const video='+str(v).lower()+';let timer=0,box=null')
 if v:
  s=s.replace('full=false','full=true').replace('选择照片文件夹','选择视频/文件夹').replace('选择一个或多个素材文件夹，优先读取 JPG','选择视频或文件夹，建议使用 MP4 或 MOV').replace('同名 RAW 会随照片一同复制，原始文件保持不变。','按文件名和时间复检，已保留片段导出为 MOV。').replace('查看全图','隐藏定位圈').replace('<span hidden id="prefs">','<span id="prefs">').replace('<option>精简候选</option>','<option hidden disabled>精简候选</option>').replace('深度找回','灵敏检测').replace('全部线索','含干扰轨迹')
  cut('function show(i,j','function swap()')
 else:
  cut('<span hidden id="prefs">','<button onclick="swap()"')
  cut('function positionRing','function clearFolders')
  s=s.replace("call('export',m,p,Math.max(0,+$('pre').value),Math.max(0,+$('post').value),$('merge').checked)","call('export',m,p)")
 write('page.inc',s)
 write('ui.js',s.split('<script>')[1].split('</script>')[0])
 s=read('package.py').replace('org.meteorlens.stars','org.meteorlens.stars.'+kind.lower()).replace('MeteorLens',name).replace("arch+'/"+name+"'", "arch+'/MeteorLens'").replace('星迹 '+name,'星迹 '+label).replace('照片和视频',label[:2])
 write('package.py',s)
 s=read('verify.py').replace("next(Path('../publication').glob('*.zip'))","Path('../publication/"+name+"-2.0.0-macOS.zip')").replace('MeteorLens.app',name+'.app')
 write('verify.py',s)
