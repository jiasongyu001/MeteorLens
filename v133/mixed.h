// Preserve independent trails in frames dominated by several moving sources.
double sidePeak(const Evidence&e){return max({e.pl,e.pr,e.nl,e.nr});}
bool multiplePaths(const Rows&rows,const Data&data,int i){
 Lines tracks;
 for(const auto &z:data[i]){
  const auto&e=z.evidence;
  if(e.center<=2.6||e.coverage<=.8||sidePeak(e)<2.7)continue;
  auto t=follow(rows,data,i,z.l);
  if(t.count<3||t.nearby<1)continue;
  for(auto l:tracks)if(l.dist(z.l)>200&&l.cross(z.l)>.18*l.L()*z.l.L()&&
    (edge(l)<=12||edge(z.l)<=12))return true;
  tracks.push_back(z.l);
 }
 return false;
}
bool sameLocation(Line l,const Lines&lines){
 for(auto a:lines)if(l.same(a)||l.dist(a)<20)return true;
 return false;
}
bool isolated(const Rows&rows,const Data&data,int i,Line l,bool exposure=false){
 if(edge(l)<6)return false;
 auto tracked=follow(rows,data,i,l);
 // A single remote segment across an exposure change does not prove motion.
 if(tracked.count&&!(exposure&&tracked.count==1&&tracked.run<2&&abs(tracked.shift)>6*l.L()))return false;
 for(auto &z:data[i]){
  Line a=z.l;if(a.L()<5||l.same(a))continue;
  if(l.cross(a)<.14*l.L()*a.L()&&l.offset(a)<12*l.L()&&l.dist(a)<180)return false;
 }
 return true;
}
void exposureCheck(const Rows&rows,const Data&data,int i,Lines&lines){
 // A large exposure jump invalidates global noise tests. Require strong local
 // contrast in an otherwise quiet field, and no continuation on either side.
 int strong=0;const Feature* pick=nullptr;
 for(const auto&z:data[i]){
  if(!z.bright||z.f[0]<2.5)continue;
  strong++;
  auto &e=z.evidence;auto &q=z.q;
  if(q[10]>20&&q[3]>3&&e.center>3&&e.coverage>.9&&sidePeak(e)<2&&e.crest<45&&
     max(q[0],q[6])<1&&z.f[3]>2.5&&z.f[5]>=18&&z.f[8]<1&&e.twin<.3)pick=&z;
 }
 if(!pick||strong>1||!isolated(rows,data,i,pick->l,true))return;
 auto l=pick->l;
 for(auto &a:lines)if(l.same(a)){if(!a.plane)a.mode=min(1,a.mode);return;}
 l.mode=1;lines.push_back(l);
}
Mat grayPlane(const Row&r){
 Mat g,a=readImage(r,true,&g);if(g.empty()&&!a.empty())cv::cvtColor(a,g,cv::COLOR_BGR2GRAY);
 if(!g.empty()&&g.size()!=cv::Size(2304,1536))cv::resize(g,g,{2304,1536},0,0,cv::INTER_AREA);
 return g;
}
void searchMixed(const Rows&rows,const Data&data,int i,Lines&found){
 auto p=grayPlane(rows[i-1]),g=grayPlane(rows[i]),d=grayPlane(rows[i+1]);
 if(p.empty()||d.empty()||g.empty())return;
 auto high=[](Mat a)->Mat{return blur5(a,.85)-box(a,15);};
 Mat h=high(g),ref=cv::max(dil(high(p)),dil(high(d)));ref.convertTo(ref,-1,.66);
 Mat t=h-ref;
 // Search away from other detected lines; do not modify the source or render.
 Mat mask=(t>2)&(h>3);
 for(auto &z:data[i])if(z.f[0]>1.1)cv::line(mask,{2*z.l.x,2*z.l.y},{2*z.l.u,2*z.l.v},0,14);
 Lines tests;
 for(int y=0;y<g.rows;y+=192)for(int x=0;x<g.cols;x+=192){
  cv::Rect roi=cv::Rect(x-24,y-24,240,240)&cv::Rect(0,0,g.cols,g.rows);
  Mat region=mask(roi);int n=cv::countNonZero(region);
  if(n<11||n>3600)continue;
  vector<cv::Vec4i> segments;
  cv::HoughLinesP(region,segments,1,CV_PI/180,11,17,6);
  for(auto a:segments){
   Line l{cvRound((a[0]+roi.x)*.5),cvRound((a[1]+roi.y)*.5),cvRound((a[2]+roi.x)*.5),cvRound((a[3]+roi.y)*.5)};
   if(l.L()<10||l.L()>70||!isolated(rows,data,i,l)||sameLocation(l,rows[i].lines))continue;
   auto f=features(g,l);if(f[0]<2.05||f[1]<.8||f[2]<1.1||f[3]<1.4||f[4]<2||f[4]>9||f[7]<1.7)continue;
   double other=max(features(p,l)[0],features(d,l)[0]);
   if(other>1||f[0]-other<1.35)continue;
   auto q=context(p,g,d,l);
   if(q[3]<2||q[10]>12||max(q[0],q[6])>.95||max({q[1],q[2],q[7],q[8]})>2.35||max(q[4],q[5])>2.45)continue;
   l.score=l.raw=round(f[0]*sqrt(f[5])*100)*.01;l.mode=1;
   tests.push_back(l);
  }
 }
 sort(tests.begin(),tests.end(),better);
 for(auto l:tests)if(!sameLocation(l,found)&&found.size()<2)found.push_back(l);
}
void mixedChecks(Rows& rows,const Data&data){
 vector<int> tasks;
 for(int i=1;i+1<int(rows.size());i++){
  if(rows[i].error||rows[i-1].error||rows[i+1].error||rows[i+1].ts-rows[i-1].ts>=180)continue;
  exposureCheck(rows,data,i,rows[i].lines);
  if(multiplePaths(rows,data,i))tasks.push_back(i);
 }
 vector<Lines> extra(tasks.size());atomic<int> next=0;
 auto work=[&](){
  while(!stopped){int k=next++;if(k>=int(tasks.size()))return;checkpoint();if(stopped)return;
   try{searchMixed(rows,data,tasks[k],extra[k]);}catch(...){extra[k].clear();}
  }
 };
 vector<thread> pool;
 for(size_t j=0;j<min<size_t>(4,tasks.size());j++)pool.emplace_back(work);
 for(auto&t:pool)t.join();
#ifdef FLIGHT_REPORT
 cout<<"secondary checks "<<tasks.size()<<endl;
#endif
 for(size_t k=0;k<tasks.size();k++)for(auto l:extra[k])rows[tasks[k]].lines.push_back(l);
}

