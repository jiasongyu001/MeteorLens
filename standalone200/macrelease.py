import subprocess as sp,concurrent.futures as cf,sys,pathlib
def run(mode):
 d='mac'+mode
 def step(*args):sp.run(args,cwd=d,check=True)
 step('node','--check','ui.js')
 for a in ('aarch64','x86_64'):
  for stage in ('app','link'):
   with open(d+'/'+a+'.'+stage+'.log','wb') as log:sp.run([sys.executable,'build.py',a,stage],cwd=d,stdout=log,stderr=log,check=True)
 step(sys.executable,'package.py');step(sys.executable,'verify.py')
with cf.ThreadPoolExecutor(2) as ex:list(ex.map(run,['Video','Photo']))
