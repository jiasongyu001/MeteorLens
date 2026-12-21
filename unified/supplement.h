#pragma once
namespace supplement {
// Only promote existing weak lines after the primary result has been frozen.
// This keeps candidate density, ranking, and every existing vote unchanged.
bool eligible(const Feature& z,int count){
 const auto& l=z.l;
 if(z.bright||l.hits||count>6||l.score<12)return false;
 const auto [s,f,t,c,r,L,tex,m,o]=z.f;
 const auto [p,a,b,v,left,right,d,e,g,sky,ch,hi]=z.q;
 return L>=30&&f>=.62&&s>=1.20&&t>=.85&&m>=1.10&&c>=.55&&s-o>=.85&&r>2&&r<9
     &&ch<6&&v>1.0&&max({a,b,e,g})<1.75&&max(p,d)<.85;
}
void apply(Rows &rows,const Data& data){
 for(int i=1;i+1<int(rows.size());i++){
  auto& ls=rows[i].lines;
  if(rows[i].error||rows[i-1].error||rows[i+1].error||rows[i+1].ts-rows[i-1].ts>=180)continue;
  int count=int(count_if(data[i].begin(),data[i].end(),[](auto&z){return !z.bright;}));
  for(auto& z:data[i]){
   if(!eligible(z,count))continue;
   auto l=z.l;
   auto it=find_if(ls.begin(),ls.end(),[&](auto&a){return a.x==l.x&&a.y==l.y&&a.u==l.u&&a.v==l.v;});
   if(it==ls.end()||it->mode<=1||it->plane||it->vote)continue;
   if(any_of(ls.begin(),ls.end(),[&](auto&a){return (a.mode<=1||a.plane)&&l.same(a);}))continue;
   const auto t=aircraft::follow(rows,data,i,l);
   if(t.count>=2||aircraft::reject(l,t,z.evidence))continue;
   it->mode=1;it->faint=true;
  }
 }
}
}
