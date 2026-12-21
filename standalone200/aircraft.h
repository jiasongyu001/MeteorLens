#pragma once
namespace aircraft {
constexpr int radius=4, slots=2*radius+1;
struct Track{
 int count=0,nearby=0,run=0;
 double shift=0;
};
struct Node{int step;double t,s,r,length;};
// Look in the unfiltered lists, including low scoring ends of a broken trail.
Track follow(const Rows& rows,const Data& data,int i,Line l){
 const double L=l.L();if(L<4)return {};
 double dx=(l.u-l.x)/L,dy=(l.v-l.y)/L;
 vector<Node> nodes;
 for(int j=max(i-radius,0);j<=min(i+radius,int(rows.size())-1);j++){
  double t=double(rows[j].ts-rows[i].ts);
  if(!t||abs(t)>180||abs(t)<abs(j-i)*.5||rows[j].error)continue;
  for(auto &f:data[j]){
   auto b=f.l;double m=b.L();
   if(m<6||l.cross(b)>L*m*min(.25,.09+2.2/min(L,m)))continue;
   double X=(b.x+b.u-l.x-l.u)*.5,Y=(b.y+b.v-l.y-l.v)*.5;
   double s=X*dx+Y*dy,r=X*dy-Y*dx;
   if(abs(s)<max({6.,.42*L,.32*(L+m)})||abs(r)>5+min(.13,2.5/L+.04)*abs(s))continue;
   if(abs(s)>max(210.,6*L)*abs(j-i))continue;
   nodes.push_back({j-i,t,s,r,m});
  }
 }
 Track best;
 for(auto a:nodes){
  if(abs(a.step)>3)continue;
  double residual[slots],offset[slots]{};fill_n(residual,slots,1e9);residual[radius]=0;
  for(auto b:nodes){
   if(b.t*b.s*a.t*a.s<=0||abs(b.s-a.s*b.t/a.t)>max({14.,.46*abs(b.s),.55*(b.length+L)}))continue;
   double err=abs(b.r-a.r*b.s/a.s);
   if(err>4+.037*abs(b.s))continue;
   int k=b.step+radius;
   if(err<residual[k]){residual[k]=err;offset[k]=b.s;}
  }
  Track tr;double previous=-1e10;int last=-10,continuous=0;
  for(int k=0;k<slots;k++)if(residual[k]<1e8){
   double s=offset[k]*(a.s*a.t>0?1:-1);
   if(s<previous+2&&k!=radius)continue;
   if(k!=radius){tr.count++;if(abs(k-radius)<=2)tr.nearby++;}
   continuous=last==k-1?continuous+1:1;tr.run=max(tr.run,continuous);
   last=k;previous=s;
  }
  tr.shift=a.s/a.step;
  if(tie(tr.count,tr.nearby,tr.run)>tie(best.count,best.nearby,best.run))best=tr;
 }
 return best;
}
int edge(Line l){return min({l.x,l.u,l.y,l.v,1152-l.x,1152-l.u,768-l.y,768-l.v});}
Evidence evidence(const Features&fs,Line l){
 for(const auto&z:fs)if(z.l.x==l.x&&z.l.y==l.y&&z.l.u==l.u&&z.l.v==l.v)return z.evidence;
 return {};
}
#include "edge.h"
int reject(Line l,Track t,Evidence e){
 double side=max({e.pl,e.pr,e.nl,e.nr});
 bool flashing=e.period>=4&&e.peaks>=4&&e.crest>18;
 bool parallel=e.twin>.45&&e.coverage>.6;
 bool border=edge(l)<=5;
 // Direct evidence of sustained displacement across at least five exposures.
 if(t.count>=4&&t.nearby>=1&&(t.run>=3||side>1.25||flashing||parallel))return 1;
 // Four distinct exposures can establish movement despite a missed segment.
 if(t.count>=3&&t.nearby>=1&&abs(t.shift)>=.55*l.L()&&abs(t.shift)<=2.4*l.L()
    &&(t.run>=3||side>2.2))return 5;
 if(t.count>=2&&t.nearby>=1&&side>2.45&&border)return 2;
 if(t.count>=2&&t.nearby>=1&&side>1.5&&(flashing||parallel))return 3;
 if(t.count>=1&&t.run>=2&&side>2.6&&flashing&&parallel)return 4;
 return 0;
}
#ifdef FLIGHT_REPORT
ofstream audit;
#endif
#include "mixed.h"
void filter(Rows& rows,const Data& data){
 for(int i=0;i<int(rows.size());i++){
  auto&r=rows[i];
  for(auto&l:r.lines)if(l.mode<=1){
   auto t=follow(rows,data,i,l);auto e=evidence(data[i],l);
   int reason=reject(l,t,e);
#ifdef FLIGHT_REPORT
   audit<<J{r.files[0].stem(),l,t.count,t.nearby,t.run,e,reason,t.shift}<<'\n';
#endif
   if(reason){l.mode=2;l.plane=reason;}
  }
 }
 mixedChecks(rows,data);
 for(auto& r:rows)checkFragments(r.lines);
}
}





