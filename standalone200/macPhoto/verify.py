import zipfile,hashlib,plistlib,struct
from pathlib import Path
from struct import unpack_from as get
H=lambda b:hashlib.sha256(b).digest()
z=zipfile.ZipFile(Path('../publication/MeteorLensPhoto-2.0.0-macOS.zip'))
read=lambda p:z.read('MeteorLensPhoto.app/Contents/'+p)
info=read('Info.plist');res=read('_CodeSignature/CodeResources')
p='MacOS/'+plistlib.loads(info)['CFBundleExecutable']
assert z.getinfo('MeteorLensPhoto.app/Contents/'+p).external_attr>>16&0o111==0o111
for k,v in plistlib.loads(res)['files2'].items():assert H(read(k))==v['hash2']
raw=read(p)
for j in range(2):
 cpu,sub,start,n,bits=get('>5I',raw,8+20*j)
 assert start%(1<<bits)==0 and cpu==[0x1000007,0x100000c][j]
 b=raw[start:start+n];assert get('<III',b)==(0xfeedfacf,cpu,sub)
 ptr=32
 for i in range(get('<I',b,16)[0]):
  cmd,l=get('<II',b,ptr)
  if cmd==29:end,sz=get('<II',b,ptr+8)
  if cmd==25 and b[ptr+8:ptr+18]==b'__LINKEDIT':assert sum(get('<QQ',b,ptr+40))==n
  ptr+=l
 assert end+sz==n
 m,s,c,t,o,r,q=get('>7I',b,end)
 assert (m,c,t,r)==(0xfade0cc0,2,0,2)
 d=b[end+o:end+q];a,length,v,flags,f,name,ns,np,size=get('>9I',d)
 assert a==0xfade0c02 and ns==3 and length==len(d) and size==end
 assert d[f-96:f]==H(res)+H(b[end+q:end+s])+H(info)
 step=1<<d[39]
 assert d[f:]==b''.join(H(b[x:min(x+step,end)]) for x in range(0,end,step))
 print('PASS',hex(cpu),n,np)

