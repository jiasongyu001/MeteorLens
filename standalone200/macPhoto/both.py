import subprocess as sp,concurrent.futures as cf,sys
def build(a):
 for stage in ['app','link']:
  with open(a+'.'+stage+'.err','wb') as e:
   if sp.call([sys.executable,'build.py',a,stage],stderr=e,stdout=e):print(a,stage,'failed');return
 print(a,'done')
with cf.ThreadPoolExecutor(2) as pool:list(pool.map(build,['aarch64','x86_64']))
