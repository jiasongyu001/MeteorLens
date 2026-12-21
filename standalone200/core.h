
Lines spark(Frame&p,Frame&b,Frame&d){
 Lines ls,out;if(p.g.empty())return out;Batch batch;Mat t;if(!accel::enabled||!accel::engine.diff(p.bd,b.bh,d.bd,2,t)){Mat ref=cv::max(p.bd,d.bd),scaled;ref.convertTo(scaled,-1,.66);t=b.bh-scaled;}
 double noise=max(1.3,pct(t,.88,7));
 for(int i=0;i<2;i++){Mat a=i?b.bh:t;int n=i?16:13;double thr=i?max(11.,noise*4.5):max(5.,noise*2.6);
 Mat m=a>thr;if(cv::countNonZero(m)>48000)m=a>max(thr,pct(a,.9955,3));batch.add(m,n-2,n,4,120);}
 for(int y=0;y<1536;y+=384)for(int x=0;x<2304;x+=384){
 auto rect=cv::Rect(x-16,y-16,416,416)&cv::Rect(0,0,2304,1536);Mat a=t(rect);
 batch.add(a>max(4.,pct(a,.988,4)),10,12,4,12,rect.x,rect.y,true);}
 batch.run();for(auto &j:batch.jobs)ls.insert(ls.end(),j.result.begin(),j.result.end());
 stable_sort(ls.begin(),ls.end(),[](Line a,Line b){return a.L()>b.L();});
 for(auto l:ls){double L=l.L();if(L<12)continue;
 auto close=[&](int x,int y){return abs((x-l.x)*(l.v-l.y)-(y-l.y)*(l.u-l.x))<5*L;};
 if(any_of(out.begin(),out.end(),[&](Line k){return close(k.x,k.y)&&close(k.u,k.v)&&l.dist(k)<L+k.L();}))continue;
 int n=min(120,int(L)),s=0,h=0;for(int j=0;j<n;j++){double a=.03+.94*j/(n-1);int x=cvRound(l.x+a*(l.u-l.x)),y=cvRound(l.y+a*(l.v-l.y));s+=t.at<uchar>(y,x)>3;h+=b.bh.at<uchar>(y,x)>5;}
 if(s>=.49*n&&h>=.53*n)out.push_back(l);if(out.size()==90)break;}
 for(auto &l:out)l={cvRound(l.x*.5),cvRound(l.y*.5),cvRound(l.u*.5),cvRound(l.v*.5)};return out;
}
using F=array<double,9>;using Q=array<double,12>;
#include "evidence.h"
#include "ghost.h"
struct Feature{Line l;Ghost ghost{};F f{};Q q{};bool bright=false;Evidence evidence{};
 NLOHMANN_DEFINE_TYPE_INTRUSIVE(Feature,l,f,q,bright,evidence,ghost)
};
using Features=vector<Feature>;
Mat strip(Mat g,Line l,bool wide,double &L){
 double sx=g.cols/1152.,sy=g.rows/768.,x=(l.x+.5)*sx-.5,y=(l.y+.5)*sy-.5;
 double dx=(l.u-l.x)*(wide?1:sx),dy=(l.v-l.y)*(wide?1:sy);
 L=max(1.,hypot(dx,dy));dx/=L;dy/=L;
 int w=wide?384:min(320,int(L)+1),h=wide?49:37;Mat m(h,w,CV_32FC2),r;
 for(int i=0;i<h;i++)for(int j=0;j<w;j++){
 double n=wide?i*.5-12:i-18,t=wide?(2.*j/383-1)*max(65.,2*L)+L*.5:L*j/(w-1);
 m.at<cv::Vec2f>(i,j)={(float)(x+(t*dx-n*dy)*(wide?sx:1)),(float)(y+(t*dy+n*dx)*(wide?sy:1))};}
 cv::remap(g,r,m,Mat(),1,cv::BORDER_REFLECT_101);return r;
}
Mat ridge(Mat a,bool wide){
 a.convertTo(a,CV_32F);cv::GaussianBlur(a,a,{wide?5:3,3},wide?.85:.7);
 int d=wide?6:5;return a.rowRange(d,a.rows-d)-(a.rowRange(0,a.rows-2*d)+a.rowRange(2*d,a.rows))*.5;
}
double peak(Mat a){double v;cv::minMaxLoc(a,nullptr,&v);return v;}
F features(Mat g,Line l){
 double L;Mat a=strip(g,l,false,L);Mat z=ridge(a,false),tails;
 cv::vconcat(z.rowRange(0,8),z.rowRange(19,27),tails);
 double noise=max(1.,pct(tails)*1.48);z/=noise;
 Mat scores;cv::reduce(cv::min(cv::max(z,-3),5),scores,1,cv::REDUCE_AVG);
 int k=10;for(int i=11;i<=16;i++)if(scores.at<float>(i)>scores.at<float>(k))k=i;
 Mat p=z.row(k);vector<float> v(p.ptr<float>(),p.ptr<float>()+p.cols);double s=scores.at<float>(k),parts[5]={};
 for(int i=0,j=0;i<5;i++){int n=p.cols/5+(i<p.cols%5);for(int t=0;t<n;t++)parts[i]+=clamp(v[j++],-2.f,4.f)/n;}
 sort(parts,parts+5);return {s,cv::countNonZero(p>.85)/double(p.cols),parts[1],s-max(peak(scores.rowRange(0,7)),peak(scores.rowRange(20,27))),noise,L,0,percentile(v),0};
}
Q context(Mat p,Mat b,Mat d,Line l){
 Q q{};double med[3];int i=0;
 for(Mat g:{p,b,d}){double L;Mat a=strip(g.empty()?b:g,l,true,L);med[i]=pct(a,.5,3);if(i==1)q[11]=pct(a,.99);
 Mat z=ridge(a,true);z/=max(.9,pct(z)*1.48);cv::max(z,-2,z);cv::min(z,4,z);
 int h=max(1,int(96*L/max(65.,2*L))),w=max(20,int(h*1.4));Mat mean,sm;
 cv::reduce(z(cv::Rect(192-h,13,2*h,11)),mean,1,cv::REDUCE_AVG);cv::blur(z,sm,{w,1});sm=sm.rowRange(10,27);
 q[3*i]=peak(mean);q[3*i+1]=peak(sm.colRange(w/2,192-h-w/2));q[3*i+2]=peak(sm.colRange(192+h+w/2,384-(w+1)/2));i++;}
 q[9]=med[1];q[10]=max(abs(med[1]-med[0]),abs(med[1]-med[2]));return q;
}
#include "zones.h"
void analyze(Frame&p,Frame&b,Frame&d,Features&out){
 Frame &a=p.g.empty()?d:p,&c=d.g.empty()?p:d;
 for(bool bright:{false,true}){
 auto lines=bright?spark(a,b,c):detect(a,b,c);
 Mat prev=bright?a.big:p.gray,next=bright?c.big:d.gray,cur=bright?b.big:b.gray;
 for(Line l:lines){Feature z{l};z.bright=bright;if(!bright)z.ghost=probe(p,b,d,l);auto &f=z.f;
 if(!bright&&l.raw<7){out.push_back(z);continue;}
 f=features(cur,l);
 if(bright&&(f[0]<1.12||f[1]<.55||f[2]<.28||f[3]<.18))continue;
 if(!prev.empty())f[8]=features(prev,l)[0];
 if(!next.empty())f[8]=max(f[8],features(next,l)[0]);
 if(bright&&f[0]-f[8]<.4)continue;
 z.q=context(prev,cur,next,l);if(f[0]>=.8||l.raw>=12)z.evidence=samplePath(p,b,d,l);out.push_back(z);}
 }
}
using Data=vector<Features>;
Data scan(Rows&rows,function<void(int,int)> progress){
 int n=int(rows.size());Data data(n);atomic<int> cursor=0,done=0;
 auto get=[&](int i){try{if(i>=0&&i<n)return prep(rows[i]);}catch(...){}return Frame{};};
 vector<thread> pool;MEMORYSTATUSEX ram{sizeof(ram)};GlobalMemoryStatusEx(&ram);
 int workers=min({max(1,int(thread::hardware_concurrency())-1),max(1,int(ram.ullAvailPhys/(450ull<<20))),10,(n+31)/32});
 auto run=[&]{while(!stopped){int start=cursor.fetch_add(32);if(start>=n)return;Frame p=get(start-1),b=get(start),empty;
 for(int i=start;i<min(start+32,n);i++){checkpoint();if(stopped)return;Frame d=get(i+1);
 try{if(b.g.empty())rows[i].error=true;else {
 Frame& left=closeTime(rows,i)&&sceneMatch(p,b)?p:empty;
 Frame& right=closeTime(rows,i+1)&&sceneMatch(d,b)?d:empty;
 analyze(left,b,right,data[i]);rows[i].zones=regional(left,b,right);
 }}
 catch(...){rows[i].error=true;data[i].clear();}
 p=move(b);b=move(d);progress(++done,n);}
 }};
 for(int j=0;j<workers;j++)pool.emplace_back(run);for(auto &t:pool)t.join();return data;
}


