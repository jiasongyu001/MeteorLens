import struct,plistlib,hashlib,zipfile

from pathlib import Path as P

from struct import unpack_from as un,pack_into as put

def be(*a):return struct.pack('>'+'I'*len(a),*a)

def h(x):return hashlib.sha256(x).digest()

identifier='org.meteorlens.stars.video'

info=plistlib.dumps(dict(CFBundleName='MeteorLensVideo',CFBundleDisplayName='星迹 视频侦测',CFBundleExecutable='MeteorLensVideo',CFBundleIconFile='Star.icns',CFBundleIdentifier=identifier,CFBundleInfoDictionaryVersion='6.0',CFBundlePackageType='APPL',CFBundleVersion='2.0.0',CFBundleShortVersionString='2.0.0',LSMinimumSystemVersion='12.0',NSHighResolutionCapable=True,NSPrincipalClass='NSApplication',CFBundleDevelopmentRegion='zh_CN',NSPicturesFolderUsageDescription='读取选中的视频并导出复检结果。'))

ico=P('../../star.ico').read_bytes();parts=b''

for a in struct.iter_unpack('<BBBBHHII',ico[6:6+16*ico[4]]):

 t={16:b'icp4',32:b'icp5',64:b'icp6',128:b'ic07',0:b'ic08'}.get(a[0])

 if t:parts+=t+be(8+a[-2])+ico[a[-1]:a[-1]+a[-2]]

files={'Resources/Star.icns':b'icns'+be(8+len(parts))+parts,'Resources/Notices.txt':P('../notices.txt').read_bytes()+b'\n'+P('../../opencv-4.8.1/LICENSE').read_bytes()}

res=plistlib.dumps(dict(files={k:hashlib.sha1(v).digest() for k,v in files.items()},files2={k:dict(hash2=h(v)) for k,v in files.items()},rules={'^Resources/':True},rules2={'^.*':True,'^Info\\.plist$':dict(omit=True,weight=20),'^Resources/':dict(weight=20)}))

files['Info.plist']=info;files['_CodeSignature/CodeResources']=res

def signed(arch):

 b=bytearray(P(arch+'/MeteorLens').read_bytes())

 nc,size=un('<II',b,16);i=32;sig=None;links=[]

 for _ in range(nc):

  cmd,l=un('<II',b,i)

  if cmd==25:

   name=bytes(b[i+8:i+24]).rstrip(b'\0')

   if name==b'__LINKEDIT':link=i

   if name==b'__TEXT':text=un('<Q',b,i+48)[0]

  if cmd==29:sig=i

  if cmd==12:links.append(bytes(b[i+24:i+l]).rstrip(b'\0'))

  if cmd==50:assert un('<II',b,i+8)==(1,0xc0000)

  i+=l

 assert links==[b'/usr/lib/libSystem.B.dylib'] and b'<!doctype html>' in b and b'MeteorHandler' in b

 if sig:b=b[:un('<I',b,sig+8)[0]]

 else:

  assert b[i:i+16]==bytes(16)

  put('<II',b,16,nc+1,size+16);sig=i

 b+=bytes(-len(b)%16);end=len(b)

 ident=identifier.encode()+b'\0'

 req=be(0xfade0c01,12,0)

 slots=h(res)+h(req)+h(info)

 pages=14 if arch=='aarch64' else 12

 step=1<<pages;count=(end+step-1)//step

 offset=88+len(ident)+len(slots);length=offset+count*32

 cd=be(0xfade0c02,length,0x20400,2,offset,88,3,count,end)+bytes([32,2,0,pages])+be(0,0,0,0)+struct.pack('>QQQQ',0,0,text,1)+ident+slots

 assert len(cd)==offset

 n=28+length+len(req);padded=(n+15)&~15

 put('<IIII',b,sig,29,16,end,padded)

 fs=end+padded-un('<Q',b,link+40)[0];put('<Q',b,link+48,fs);put('<Q',b,link+32,(fs+step-1)&-step)

 cd+=b''.join(h(b[j:j+step]) for j in range(0,end,step))

 b+=be(0xfade0cc0,n,2,0,28,2,28+length)+cd+req+bytes(padded-n)

 return b

fat=bytearray(be(0xcafebabe,2)+bytes(40))

for i,arch in enumerate(['x86_64','aarch64']):

 b=signed(arch);fat+=bytes(-len(fat)%16384);cpu,sub=un('<II',b,4)

 put('>IIIII',fat,8+20*i,cpu,sub,len(fat),len(b),14);fat+=b

files['MacOS/MeteorLensVideo']=fat

out=P('../publication/MeteorLensVideo-2.0.0-macOS.zip')

out.parent.mkdir(parents=True,exist_ok=True)

with zipfile.ZipFile(out,'w',compression=8) as z:

 for k,v in files.items():

  a=zipfile.ZipInfo('MeteorLensVideo.app/Contents/'+k);a.create_system=3;a.external_attr=(0o100755 if k.startswith('MacOS/') else 0o100644)<<16;a.compress_type=8

  z.writestr(a,v)

print(out,out.stat().st_size)



