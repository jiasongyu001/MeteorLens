changed=[]
sides=[]
byname={name(r):r for r in new}
idx={name(r):i for i,r in enumerate(new)}
def nearby(ls,j):
 return sum(any((name(new[idx[n]+j]),coords(l)) in ls and near(q,coords(l)) for l in old[idx[n]+j]['lines']) for n,q,t in truth if t>=60)
titles=['精简候选','标准检测','深度找回','全部线索']
for m,title in enumerate(titles):
 byname={name(r):r for r in old};a,h=measure(old,m)
 byname={name(r):r for r in new};b,k=measure(new,m)
 assert not b-a and h==k
 sides.append([title,nearby(a,-1),nearby(b,-1),nearby(a,1),nearby(b,1),len(a)-len(b)])
 if m==3:
  for n,l in sorted(a-b):
   assert not any(n==s and near(l,q) for s,q,t in truth)
   v=next(t for t in old[idx[n]]['lines'] if coords(t)==l)
   changed.append([n,titles[v['mode']],str(l)])
assert before==after
assert not unseen and not lost.intersection({s for s,q,t in truth})
assert {'DSC09189','DSC09407'}<=lost
assert all((n,q) in B for n,q in A if n in ('DSC00156','DSC08098'))
print(sides)
with (here/'changes.csv').open('w',encoding='utf-8-sig',newline='') as f:
 w=csv.writer(f);w.writerow(['被过滤轨迹所在照片','V1.3 最早可见档位','端点坐标（1152×768）']);w.writerows(changed)

