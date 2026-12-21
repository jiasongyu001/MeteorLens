assert len(old)==len(new)==4975 and len(truth)==316
assert {tuple(a['files']) for a in old}=={tuple(b['files']) for b in new}
assert all(not r['error'] for r in new)
assert len(set(map(name,new)))==len(new)
log=(here/'run.log').read_text()
assert 'complete' in log
ed={i for i,(n,q,t) in enumerate(truth) if edge(q)<=10}
changes=[];modes=[];lost=[];byold={name(r):r for r in old};bynew={name(r):r for r in new}
for m,title in enumerate(['精简候选','标准检测','深度找回','全部线索']):
 byname=byold;a,h=measure(old,m)
 byname=bynew;b,k=measure(new,m)
 print(m,summary(a,h),summary(b,k),'lost',[truth[i] for i in h-k],'gain',[truth[i] for i in k-h],'exact changes',len(a-b),len(b-a))
 lost.extend(h-k)
 modes.append([title,*summary(a,h)])
 modes.append([title+' 新',*summary(b,k)])
 if m==1:
  A,H,B,K=a,h,b,k
  missed=sorted({truth[i][0] for i in set(range(len(truth)))-k})
  print('photos +/-',sorted({s for s,l in b}-{s for s,l in a}),sorted({s for s,l in a}-{s for s,l in b}))
  print('edge',len(ed&H),len(ed&K),'mixed',len(mixed))
  for n,q in sorted(a^b):
   changes.append([n,'新增' if (n,q) in b else '移出',str(q),'是' if any(s==n and near(q,l) for s,l,t in truth) else '否'])
print('misses',missed,'changes',len(changes))
print('zone',sum(len(r['zones']) for r in new),'planes',sum(bool(l['plane'])for r in old for l in r['lines']),sum(bool(l['plane'])for r in new for l in r['lines']))
for g in [0,1]:
 results=[load(here/f'roof{g}{m}.json') for m in range(4)]
 oldroof=load(prev/'roof5'/f'test{g}0.json')
 def hits(r,m):
  return [(name(row),coords(l)) for row in r for l in row['lines'] if l['mode']<=m]
 assert not hits(oldroof,1)
 assert any(n.endswith('5235') and near((725,533,781,581),q) for n,q in hits(oldroof,2))
 for j,r in enumerate(results):
  if j==3:assert not hits(r,1);continue
  assert len(hits(r,1))==1
  n,q=hits(r,1)[0]
  assert n.endswith('5235') and near((725,533,781,581),q)
  if j!=1:assert hits(r,0)
assert not lost
with (here/'changes.csv').open('w',encoding='utf-8-sig',newline='') as f:
 w=csv.writer(f);w.writerow(['照片','标准检测','轨迹端点','附近有人工真轨迹']);w.writerows(changes)
headers=['模式','候选照片','轨迹数','命中照片 /306','命中轨迹 /316','亮 /32','暗 /95','混合照片 /38']

