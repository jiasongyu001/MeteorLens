#include "base.h"
bool accept(const Feature &z,int n){
 auto [s,f,t,c,r,L,tex,m,o]=z.f;
 auto [p,a,b,v,left,right,d,e,g,sky,ch,hi]=z.q;
 auto l=z.l;int h=l.hits;
 double pair=max(min(a,g),min(b,e)),mx=max({a,b,e,g}),side=min(left,right),prev=max(p,d);
 if(n>=10&&(r<1.6||sky<5||ch>100))return false;
 if(mx>3.35&&max(abs(a-e),abs(b-g))>1.9&&prev<1.28)return false;
 if(h&&r>8&&side>2.4&&t<1.4)return false;
 if(max(min(a,e),min(b,g))>2.55&&h&&prev<.6&&side>2.3)return false;
 if((r<1.55&&hi<16)||(r<1.6&&L<35))return false;
 if(n>=10&&(ch>17||(hi>=230&&ch>=8))&&!(sky<85&&hi<110&&v>2.5&&c>2&&L>=30))return false;
 if(n>=14&&(L>125||r<2.5)&&c<3.1)return false;
 if(pair>2.68||(pair>2.2&&h&&L>30)||(prev>1.9&&v-prev<1&&mx>2.6))return false;
 if(n<=7&&!h&&s>=1.45&&f>=.6&&t>=.38&&c>=.32&&m>=1.25&&r<11&&(L>=35||c>.9)&&v>=1.43&&mx<2.25&&s-o>.64&&L>=28)return true;
 if(n>=16&&(o>1.35||s-o<2||c<1.8))return false;
 if(r>10||s<1.2||f<.59||t<.6||c<.24||s-o<.65||(h>=3&&l.raw<50))return false;
 if(l.score>=20&&!h&&m>1.1)return true;
 return f>=.69&&t>=.83&&c>=.65&&s>=1.5&&(l.score>=15||(s>=1.85&&f>.76&&c>1.2&&h<2));
}
bool extra(const Feature &z,int n,int k){
 auto [s,f,t,c,r,L,tex,m,o]=z.f;
 auto [p,a,b,v,left,right,d,e,g,sky,ch,hi]=z.q;
 auto l=z.l;double mx=max({a,b,e,g}),pr=max(p,d),diff=max(abs(a-e),abs(b-g));
 if(!z.bright)return !l.hits&&n<=6&&s>1.4&&f>.66&&m>1.25&&t>.56&&c>.85&&L>=28&&r>2&&r<11&&ch<5&&v>1.25&&s-o>.3&&mx<1.85;
 int x=abs(l.x-l.u),y=abs(l.y-l.v),border=min({l.x,l.y,l.u,l.v,1152-l.x,1152-l.u,768-l.y,768-l.v});
 if(border<1||max(l.x,l.u)>=1151||max(l.y,l.v)>=767)if(L<55||x<5||y<5)return false;
 if(L>=16&&L<32&&r>2.5&&r<6&&s>=2.7&&f>.9&&t>1.7&&c>1.35&&v>2.6&&ch<4&&pr<.95&&mx<3&&x>2&&y>2&&k<=40)return true;
 if(n>=12&&(L<30||(L<65&&y<3)))return false;
 if(k>24||(mx>3.25&&diff>1.15)||(max(left,right)>3.65&&min(left,right)>2.8&&k>=3))return false;
 if((L<23&&r<8&&s<3.6)||(L<24&&x<2)||ch>13||sky<8||hi>251||r<1.8||r>15)return false;
 if(s-o<1.25||pr>1.85||s<2.33||f<.79||t<1.5||c<1.25||m<2.1||v<2.12)return false;
 if(max(min(a,g),min(b,e))>2.6&&diff>1.3)return false;
 if(k>6&&(s<2.75||r>7||L<20||t<1.8))return false;
 if(L<16||(L<24&&!(f>.87&&t>1.8&&c>1.8&&s>2.55&&o<1&&(r<6||k==1))))return false;
 if(L<30&&(border<=2||((x<2||y<2)&&s>4.25)))return false;
 return !(r>9&&(L>60||f<.86||c<1.8||k>1));
}
double soft(const Feature &z,int n,int k){
 auto [s,f,t,c,r,L,tex,m,o]=z.f;
 auto [p,a,b,v,left,right,d,e,g,sky,ch,hi]=z.q;
 if(f<.49||s<.85||v<.65)return 0;
 auto l=z.l;
 bool edge=(min({l.x,l.u,1152-l.x,1152-l.u})<3&&abs(l.x-l.u)>4)||(min({l.y,l.v,768-l.y,768-l.v})<3&&abs(l.y-l.v)>4);
 return min(1.8,s/1.6)+min(1.35,f/.68)+min(1.25,t/1.05)+min(1.15,c/1.15)+min(1.3,(s-o)/1.15)+min(1.3,v/1.7)
 -max(0.,max(min(a,g),min(b,e))-2.1)*1.4-max(0.,max({a,b,e,g})-3)*.9-min(2.5,ch/10)-max(0.,2-r)-max(0.,r-9)*.12-min(2.,k*.08)-min(1.2,n*.06)-max(0.,23-L)*.14-min(2.,l.hits*.95)+(edge?.95:0);
}
bool match(const Lines&ls,Line l){return any_of(ls.begin(),ls.end(),[&](Line a){return l.same(a);});}
bool better(Line a,Line b){return tie(a.score,a.x,a.y,a.u,a.v)>tie(b.score,b.x,b.y,b.u,b.v);}
#include "aircraft.h"
#include "supplement.h"
void classify(Rows &rows,Data &data){
 int size=int(rows.size());
 for(int i=0;i<size;i++){
 auto &all=data[i];int n=int(count_if(all.begin(),all.end(),[](auto&f){return !f.bright;}));
 for(auto &z:all){
 auto &l=z.l;double L=l.L(),s=l.raw;
 if(z.bright){l.score=l.raw=round(z.f[0]*sqrt(z.f[5])*100)/100;continue;}
 int h=0,density=0;
 for(int j=max(0,i-4);j<min(size,i+5);j++)if(i!=j&&abs(rows[i].ts-rows[j].ts)<=360)
 for(auto &b:data[j])if(!b.bright){
 auto a=b.l;double dist=l.dist(a)/2;
 if(l.cross(a)<=.15*L*a.L()&&dist>max(5.,.42*L)&&dist<max(160.,L*3)*abs(j-i)&&l.offset(a)<2*L*max(6.,.07*dist)){h++;break;}}
 int start=i/100*100;
 for(int j=max(0,start-150);j<min(size,start+250);j++)for(auto &b:data[j])if(!b.bright&&(b.l.x+b.l.u)/64==(l.x+l.u)/64&&(b.l.y+b.l.v)/64==(l.y+l.v)/64)density+=2;
 double score=min(31.,s)-min(21,8*h)-min(3,n/5)-min(24.,max(0,density-5)*1.4)-min(16.,max(0,n-10)*.45);
 if(h>=2)score-=8;if(s>=42&&h<=3)score=max(score,13+min(9.,(s-42)/5));
 if(!h&&s>=12&&n<7)score=max(score,11.1);
 if(s<10&&density>5)score-=4;if(s<16&&!h&&density<7)score+=2;
 l.score=round(score*100)/100;l.hits=h;
 }
 stable_sort(all.begin(),all.end(),[](const Feature&a,const Feature&b){return a.bright==b.bright?better(a.l,b.l):!a.bright;});
 }
 for(int i=0;i<size;i++){
 auto &all=data[i];int n=int(count_if(all.begin(),all.end(),[](auto&f){return !f.bright;})),k=int(all.size())-n;
 Lines base,extras,moving,keep,glow;vector<pair<double,Line>> weak;
 for(auto &z:all){
 auto l=z.l;if(!z.bright&&l.score<9)continue;
 if(!z.bright&&base.size()<6&&accept(z,n)){l.mode=l.score>=20?0:1;base.push_back(l);}
 if(extra(z,n,k))extras.push_back(l);
 double w=soft(z,n,k);if(w>=4)weak.emplace_back(w,l);
 }
 if(i&&k<=12&&rows[i].ts-rows[i-1].ts<=90){
 for(auto &z:data[i-1])if(!z.bright){Line a=z.l;
 if(a.raw>=95&&a.hits<=1&&a.L()>=55)for(auto &b:all)if(!b.bright&&b.l.raw>=12&&b.l.hits<=2&&a.same(b.l)&&b.l.L()>20){glow.push_back(b.l);break;}
 if(n<=8&&a.raw>30)for(Line anchor:base)if(anchor.raw>=30){
 auto aligned=[&](Line l){double L=anchor.L();return !anchor.same(l)&&anchor.cross(l)<.19*L*l.L()&&anchor.offset(l)<9*L&&anchor.dist(l)<max(90.,7*L);};
 if(aligned(a))for(auto &b:all)if(!b.bright&&b.l.raw>=14&&aligned(b.l))glow.push_back(b.l);}
 }}
 extras.insert(extras.end(),glow.begin(),glow.end());sort(extras.begin(),extras.end(),better);keep=base;int added=0;
 for(auto l:extras){if(match(keep,l)||match(moving,l))continue;
 int hits=0;bool adj=false;double L=l.L();
 for(int j=max(0,i-2);j<min(size,i+3);j++)if(i!=j&&abs(rows[i].ts-rows[j].ts)<=120)for(auto &z:data[j]){
 auto a=z.l;if(l.cross(a)<.15*L*a.L()&&l.offset(a)<14*L&&l.dist(a)>.8*L&&l.dist(a)<max(140.,5*L)*abs(j-i)){hits++;adj|=abs(i-j)==1;break;}}
 if(!match(glow,l)&&(hits>=2||(adj&&l.score<30))){moving.push_back(l);continue;}
 l.mode=l.score>=28?0:1;keep.push_back(l);if(++added==2)break;}
 sort(weak.begin(),weak.end(),[](auto&a,auto&b){return a.first>b.first;});
 for(auto [s,l]:weak)if(!match(moving,l)&&!match(keep,l)){l.mode=s>=6.95?1:2;keep.push_back(l);}
 int deep=0;
 for(auto &z:all)if(!z.bright){Line l=z.l;l.mode=l.score>=5&&deep++<6?2:3;
 if(none_of(keep.begin(),keep.end(),[&](Line a){return a.x==l.x&&a.u==l.u&&a.y==l.y&&a.v==l.v;}))keep.push_back(l);}
 rows[i].lines=move(keep);
 }
 aircraft::filter(rows,data);
 supplement::apply(rows,data);
#include "filter.inc"
 for(int i=0;i<size;i++){
  auto &ls=rows[i].lines;
  for(auto l:rows[i].zones){
   if(any_of(ls.begin(),ls.end(),[&](auto a){return a.same(l)&&(a.mode<=1||a.plane);}))continue;
   auto t=aircraft::follow(rows,data,i,l);
   if(t.count>=2||aircraft::reject(l,t,{}))continue;
   auto it=find_if(ls.begin(),ls.end(),[&](auto a){return a.same(l);});
   if(it==ls.end())ls.push_back(l);else it->mode=min(it->mode,l.mode);
  }
 }

}




