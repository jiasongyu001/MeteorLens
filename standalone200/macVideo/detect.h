using Bytes=vector<uchar>;
P home;atomic<bool> paused=false;atomic<bool> cancelWork=false;atomic<int> currentFile=0,scanned=0,candidates=0;
atomic<double> secondsDone=0;
#include <condition_variable>
#include <memory>
using Preview=shared_ptr<Bytes>;
struct PreviewPool {
 struct Work {Mat image; Preview result;};
 mutex m;condition_variable available,room;deque<Work> todo;
 vector<thread> workers;bool finish=false;atomic<bool> failed{false};int encoded=0;
 void consume(){
  for(;;){
   Work job;
   {unique_lock<mutex> lock(m);available.wait(lock,[&]{return finish||!todo.empty();});
    if(todo.empty())return;
    job=move(todo.front());todo.pop_front();}
   room.notify_one();
   if(cancelWork||failed)continue;
   try{Pool pool;auto b=jpeg(job.image);job.result->assign(b.begin(),b.end());if(b.empty())failed=true;}
   catch(...){failed=true;}
  }
 }
 void close(){
  {lock_guard<mutex> lock(m);finish=true;}available.notify_all();
  for(auto&t:workers)if(t.joinable())t.join();
 }
 ~PreviewPool(){close();}
 Preview request(Mat img){
  if(workers.empty()){
   unsigned n=clamp(thread::hardware_concurrency()/4,1u,4u);
   for(unsigned i=0;i<n;i++)workers.emplace_back([this]{consume();});
  }
  auto result=make_shared<Bytes>();
  {unique_lock<mutex> lock(m);room.wait(lock,[&]{return todo.size()<24;});
   todo.push_back({move(img),result});++encoded;}
  available.notify_one();return result;
 }
};
struct Frame{
 double t; Mat gray; Preview jpg; Mat color;
 Frame snapshot(PreviewPool &pool){
  if(!jpg){jpg=pool.request(color);color.release();}
  return {t,{},jpg,{}};
 }
};

struct Event{P path;double start,end,mid,corr;cv::Rect box;vector<Frame> frames;Mat stack;int vote=0;bool weak=false;string reason;int pointCount=0;double pointSpacing=0;int dotDensity=0;};
double distanceR(cv::Rect a,cv::Rect b){return hypot(max(0,max(a.x-b.br().x,b.x-a.br().x)),max(0,max(a.y-b.br().y,b.y-a.br().y)));}
using Poly=vector<cv::Point2f>;
using Areas=vector<Poly>;
map<P,Areas> exclusions;
vector<cv::Point> polygonPixels(const Poly&p,cv::Size s){
 vector<cv::Point> v;for(auto pt:p)v.emplace_back(cvRound(pt.x*(s.width-1)),cvRound(pt.y*(s.height-1)));return v;
}
Mat raster(const Areas&a,cv::Size s){
 Mat m=Mat::zeros(s,CV_8U);for(auto&p:a)if(p.size()>=3)cv::fillPoly(m,vector<vector<cv::Point>>{polygonPixels(p,s)},cv::Scalar(255));return m;
}

void rejectTracks(vector<Event>&ev,bool sensitive){
 for(auto&e:ev){
 auto b=e.box;double t=e.end-e.start,len=hypot(b.width,b.height),speed=len/max(.04,t);
 bool low=b.y+b.height*.5>e.stack.rows*.61;
 auto area=(b+cv::Size(24,24)-cv::Point(12,12))&cv::Rect(0,0,e.stack.cols,e.stack.rows);
 Mat patch=e.stack(area);double peak;cv::minMaxLoc(patch,nullptr,&peak);
 double clutter=cv::countNonZero(patch>max(10.,peak*.14))/double(patch.total());
 if(t>=.88&&e.corr>.96&&speed<(sensitive?11:16))e.reason="慢速移动";
 else if(e.pointCount&&e.pointCount<=4&&e.frames.size()>=18&&e.pointSpacing>12&&e.dotDensity>20&&!sensitive)e.reason="零散亮点";
 else if(low&&b.y>e.stack.rows*.94&&b.width>5*b.height&&t>.4)e.reason="地面灯光";
 else if(low&&e.weak&&t>.24&&e.corr<.5&&clutter>.07&&!sensitive)e.reason="地景变化";
 else if(low&&e.weak&&clutter>.14&&((len<20&&t>.2)||(t>.65&&e.corr<.8))&&!sensitive)e.reason="地面杂光";
 if(!e.reason.empty())e.vote=-2;
 }
}

struct Flash{cv::Point2f p;double t;};
void checkAircraft(vector<Event>&ev,vector<Flash>&flashes){
 if(flashes.size()<4)return;
 sort(flashes.begin(),flashes.end(),[](auto&a,auto&b){return a.t<b.t;});
 auto at=[&](double t){return lower_bound(flashes.begin(),flashes.end(),t,[](const Flash&f,double x){return f.t<x;});};
 for(auto&e:ev){
 if(e.vote||(!e.weak&&e.end-e.start<1.1))continue;
 auto b=e.box;auto c=cv::Point2f(b.x+b.width*.5f,b.y+b.height*.5f);
 bool plane=false;
 for(auto i=at(e.start-5.5);i!=flashes.end()&&i->t<=e.end+.1&&!plane;++i){
 if(cv::norm(i->p-c)>400)continue;
 int trials=0;
 for(auto j=at(i->t+.38);j!=flashes.end()&&j->t<=i->t+1.85&&!plane&&++trials<=80;++j){
 auto step=j->p-i->p;double dt=j->t-i->t;double d=cv::norm(step);
 if(d<3||d/dt>85||i->t+3*dt<e.start-.12)continue;
 if(cv::norm(i->p+step*((e.mid-i->t)/dt)-c)>max(3.5,hypot(b.width,b.height)*.19))continue;
 if(max(b.width,b.height)>10+1.6*d/dt*(e.end-e.start+.12))continue;
 plane=true;
 for(int k=2;k<=3;k++){bool hit=false;double t=i->t+k*dt;
 for(auto z=at(t-.13);z!=flashes.end()&&z->t<=t+.13;++z)if(cv::norm(z->p-(i->p+step*k))<=max(3.,d*.09)){hit=true;break;}
 if(!hit){plane=false;break;}}
 }}
 if(plane){e.vote=-2;e.reason="周期闪灯";}
 }
}

struct Detector{
 vector<Flash> flashes;Mat blocked;PreviewPool pool;
 P path;vector<Event> events;deque<Frame> buf;double next=0;bool sensitive=false;
 void window(){
 if(buf.size()<3)return;
 Mat lo=buf.front().gray.clone(),hi=lo.clone(),best(lo.size(),CV_16U,cv::Scalar(0)),mask;
 for(int k=1;k<(int)buf.size();k++){auto &a=buf[k].gray;cv::compare(a,hi,mask,cv::CMP_GT);best.setTo(k,mask);cv::max(a,hi,hi);cv::min(a,lo,lo);}
 Mat delta=hi-lo,blur,q,labels,stats,centers;
 if(exclusions.count(path)&&blocked.size()!=delta.size())blocked=raster(exclusions.at(path),delta.size());
 if(!blocked.empty())delta.setTo(0,blocked);cv::blur(delta,blur,{13,13});cv::subtract(delta,blur,q);
 mask=q>=(sensitive?6:9);cv::morphologyEx(mask,mask,cv::MORPH_CLOSE,Mat());
 if(!blocked.empty())mask.setTo(0,blocked);
 int count=cv::connectedComponentsWithStats(mask,labels,stats,centers);
 for(int id=1;id<count;id++){
 int *r=stats.ptr<int>(id);cv::Rect box(r[0],r[1],r[2],r[3]);int len=max(box.width,box.height);
 if(len<(sensitive?7:10)||r[4]<9||r[4]>2400)continue;
 vector<cv::Point> pts;cv::findNonZero(labels(box)==id,pts);
 cv::Vec4f l;cv::fitLine(pts,l,cv::DIST_L2,0,.01,.01);
 double zz=0,ww=0,tt=0,zt=0,sz=0,st=0;vector<double> times;int peak=0;
 for(auto p:pts)peak=max(peak,(int)delta.at<uchar>(p+box.tl()));
 if(peak<(sensitive?10:14))continue;
 for(auto p:pts){auto pos=p+box.tl();if(delta.at<uchar>(pos)<max(6.,peak*.12))continue;
 double z=(p.x-l[2])*l[0]+(p.y-l[3])*l[1],w=(p.x-l[2])*l[1]-(p.y-l[3])*l[0],t=buf[best.at<ushort>(pos)].t-buf.front().t;
 times.push_back(t);sz+=z;st+=t;zz+=z*z;ww+=w*w;tt+=t*t;zt+=z*t;}
 double n=times.size();if(n<6)continue;
 double aspect=sqrt(zz/(ww+.1)),corr=abs(zt-sz*st/n)/sqrt(max(.00001,(zz-sz*sz/n)*(tt-st*st/n)));
 if(aspect<(sensitive?3.2:4.0)||(corr<.62&&len<(sensitive?12:21)))continue;
 sort(times.begin(),times.end());double t0=buf.front().t,mid=t0+times[times.size()/2];
 bool weak=aspect<9||corr<.65||len<16||box.y>q.rows*.93;
 Event a{path,t0+times[size_t(n*.03)],t0+times[size_t(n*.96)],mid,corr,box};a.weak=weak;
 if(!sensitive&&weak&&box.y>q.rows*.93&&box.width>2*box.height&&len<36)continue;
 Event *prev=nullptr;for(auto it=events.rbegin();it!=events.rend();++it){
 if(mid-it->mid>2.2)break;
 if(abs(it->mid-mid)<1.05&&distanceR(it->box,box)<max(6.,max({len,it->box.width,it->box.height})*.48)){prev=&*it;break;}}
 if(prev){
 if(a.end-prev->start>3.5){prev->weak=true;continue;}
 a.start=min(a.start,prev->start);a.end=max(a.end,prev->end);a.mid=(a.start+a.end)*.5;a.box|=prev->box;
 a.weak=(prev->weak&&weak)||a.end-a.start>1.8;
 a.frames=move(prev->frames);a.stack=prev->stack;cv::max(a.stack,delta,a.stack);
 }else a.stack=delta.clone();
 for(auto&f:buf)if(a.frames.empty()||f.t>a.frames.back().t)a.frames.push_back(f.snapshot(pool));
 if(prev)*prev=move(a);else events.push_back(move(a));
 }
  // Link isolated flashes in time order, including separated dots at low FPS.
 struct Dot{cv::Point2f p;double t;int peak;};
 vector<Dot> dots;
 for(int id=1;id<count&&dots.size()<181;id++){
 int *r=stats.ptr<int>(id);if(r[4]<3||r[4]>95||r[2]>12||r[3]>12)continue;
 cv::Rect box(r[0],r[1],r[2],r[3]);cv::Point p;double val;cv::minMaxLoc(q(box),nullptr,&val,nullptr,&p,labels(box)==id);
 if(val<(sensitive?12:19))continue;p+=box.tl();
 vector<int> history;for(auto& fr:buf)history.push_back(fr.gray.at<uchar>(p));
 sort(history.begin(),history.end());int med=history[history.size()/2],excess=history.back()-med;
 if(excess<(sensitive?10:15)||excess<val*.63)continue;
 int contrast=0;for(int dx:{-6,6})for(int dy:{-6,6})contrast+=lo.at<uchar>(clamp(p.y+dy,0,lo.rows-1),clamp(p.x+dx,0,lo.cols-1));
 if(med>contrast/4+max(8,excess/3))continue;
 if(count_if(history.begin(),history.end(),[&](int a){return a>med+excess*.45;})>max(2,int(history.size()*.37)))continue;
 if(excess>=36&&r[4]>=4&&dots.size()<48){
 Flash f{{float(centers.at<double>(id,0)),float(centers.at<double>(id,1))},buf[best.at<ushort>(p)].t};
 bool dup=false;for(auto it=flashes.rbegin();it!=flashes.rend()&&it->t>=buf.front().t-1.2;++it)if(abs(f.t-it->t)<.15&&cv::norm(f.p-it->p)<3){dup=true;break;}
 if(!dup)flashes.push_back(f);}
 dots.push_back({{float(centers.at<double>(id,0)),float(centers.at<double>(id,1))},buf[best.at<ushort>(p)].t,int(val)});
 }
 if(dots.size()>=3&&dots.size()<=180){
 sort(dots.begin(),dots.end(),[](auto&a,auto&b){return a.t<b.t;});
 for(int i=0;i<dots.size();i++)for(int j=i+1;j<dots.size();j++){
 auto p=dots[i],q1=dots[j];double dt=q1.t-p.t;if(dt>.36)break;if(dt<.022)continue;
 auto velocity=(q1.p-p.p)/dt;double speed=cv::norm(velocity);if(speed<28||speed>1000)continue;
 if(cv::norm(p.p-q1.p)<4)continue;
 vector<cv::Point2f> pathPts={p.p,q1.p};double last=q1.t;int peak=max(p.peak,q1.peak);
 for(int k=j+1;k<dots.size();k++){auto a=dots[k];if(a.t==last)continue;if(a.t-last>.42)break;
 auto shift=a.p-p.p;double len=cv::norm(shift);if(len>310)continue;
 double normal=abs(shift.cross(velocity))/speed;
 if(normal>2.3||cv::norm(shift-velocity*(a.t-p.t))>max(3.3,len*.15))continue;
 pathPts.push_back(a.p);last=a.t;peak=max(peak,a.peak);velocity=shift/(last-p.t);}
 if(pathPts.size()==3&&buf.size()>18&&peak<65&&!sensitive)continue;
 if(pathPts.size()<3||cv::norm(pathPts.back()-p.p)<16||(pathPts.size()==3&&peak<32&&!sensitive))continue;
 auto box=cv::boundingRect(pathPts);double mid=(p.t+last)*.5;
 bool found=false;for(auto it=events.rbegin();it!=events.rend();++it){if(mid-it->mid>2.5)break;if(abs(mid-it->mid)<1.05&&distanceR(box,it->box)<10){found=true;break;}}
 if(found)continue;
 Event e{this->path,p.t,last,mid,1,box};e.pointCount=int(pathPts.size());e.pointSpacing=cv::norm(pathPts.back()-p.p)/(pathPts.size()-1);e.dotDensity=int(dots.size());e.weak=pathPts.size()<4||box.y>q.rows*.9;e.stack=delta.clone();
 for(auto&f:buf)e.frames.push_back(f.snapshot(pool));events.push_back(move(e));
 }}


 }
 void feed(Mat img,double t){
 scanned++;secondsDone=t;
 Mat g;cvtColor(img,g,cv::COLOR_BGR2GRAY);
 if(!buf.empty()&&(buf.back().gray.size()!=g.size()||t<buf.back().t||t-buf.back().t>.55||cv::norm(g,buf.back().gray,cv::NORM_L1)/g.total()>6)){
 window();buf.clear();}
 if(buf.empty())next=t+1.04;
 Frame f{t,g,{},img};buf.push_back(move(f));
 if(t>=next||buf.size()>=50){window();next=t+.50;while(buf.size()>2&&buf[1].t<t-.53)buf.pop_front();}
 }
};
