#include <windows.h>
#include <windowsx.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <thread>
#include <mutex>
#include <atomic>
#include <deque>
#include <set>
#include <map>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
using namespace std;using cv::Mat;namespace fs=std::filesystem;using P=fs::path;
using Bytes=vector<uchar>;
P home;atomic<bool> paused=false;atomic<bool> cancelWork=false;atomic<int> currentFile=0,scanned=0,candidates=0;
atomic<double> secondsDone=0;
#include "preview.h"
struct Event{P path;double start,end,mid,corr;cv::Rect box;vector<Frame> frames;Mat stack;int vote=0;bool weak=false;wstring reason;int pointCount=0;double pointSpacing=0;int dotDensity=0;};
wstring quote(P p){return L"\""+p.wstring()+L"\"";}
wstring num(double d){wchar_t s[60];swprintf_s(s,L"%.3f",d);return s;}
struct Stamp{double t;int w,h;};
bool readN(HANDLE h,void* data,size_t n){DWORD k;while(n){if(!ReadFile(h,data,(DWORD)n,&k,NULL)||!k)return false;n-=k;data=(char*)data+k;}return true;}
template<class CB>bool run(wstring args,CB cb){
 SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};HANDLE rd,wr,er,ew;
 if(!CreatePipe(&rd,&wr,&sa,1<<20))return false;
 if(!CreatePipe(&er,&ew,&sa,65536)){CloseHandle(rd);CloseHandle(wr);return false;}
 SetHandleInformation(rd,HANDLE_FLAG_INHERIT,0);SetHandleInformation(er,HANDLE_FLAG_INHERIT,0);
 STARTUPINFOW si={sizeof(si)};si.dwFlags=STARTF_USESTDHANDLES;si.hStdOutput=wr;si.hStdError=ew;
 PROCESS_INFORMATION pi={};auto exe=home/L"ffmpeg.exe";wstring cmd=quote(exe)+L" -nostdin -hide_banner -nostats "+args;
 bool ok=CreateProcessW(exe.c_str(),cmd.data(),NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi);
 CloseHandle(wr);CloseHandle(ew);if(!ok){CloseHandle(rd);CloseHandle(er);return false;}CloseHandle(pi.hThread);
 condition_variable ready;mutex lock;deque<Stamp> stamps;atomic<bool> done=false;
 thread logger([&]{string buf;char raw[8192];DWORD count;
 while(ReadFile(er,raw,sizeof(raw),&count,NULL)&&count){buf.append(raw,count);size_t e;
 while((e=buf.find('\n'))!=string::npos){auto line=buf.substr(0,e);buf.erase(0,e+1);auto t=line.find("pts_time:"),z=line.find(" s:");
 if(t!=string::npos&&z!=string::npos&&line.find("showinfo")!=string::npos){Stamp a{};a.t=atof(line.c_str()+t+9);
 if(sscanf(line.c_str()+z," s:%dx%d",&a.w,&a.h)==2&&a.w>0&&a.h>0&&a.w<=768&&a.h<=768){lock_guard<mutex> g(lock);stamps.push_back(a);ready.notify_one();}}}}
 {lock_guard<mutex> g(lock);done=true;}ready.notify_all();});
 thread monitor([&]{while(WaitForSingleObject(pi.hProcess,80)==WAIT_TIMEOUT)if(cancelWork){TerminateProcess(pi.hProcess,2);break;}});
 try{for(;;){Stamp a{};{unique_lock<mutex> g(lock);ready.wait(g,[&]{return done||!stamps.empty();});if(!stamps.empty()){a=stamps.front();stamps.pop_front();}}
 if(!a.w)break;Mat img(a.h,a.w,CV_8UC3);
 if(!readN(rd,img.data,img.total()*3)){ok=false;break;}cb(img,a.t);}}
 catch(...){ok=false;}
 if(!ok)TerminateProcess(pi.hProcess,3);
 CloseHandle(rd);logger.join();monitor.join();DWORD code=1;GetExitCodeProcess(pi.hProcess,&code);
 CloseHandle(er);CloseHandle(pi.hProcess);return ok&&!code&&!cancelWork;
}
double distanceR(cv::Rect a,cv::Rect b){return hypot(max(0,max(a.x-b.br().x,b.x-a.br().x)),max(0,max(a.y-b.br().y,b.y-a.br().y)));}
#include "areas.inc"
#include "reject.inc"
#include "plane.inc"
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
 #include "points.inc"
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
bool scanFile(P p,vector<Event>&out,bool sensitive){
 Detector d;d.path=p;d.sensitive=sensitive;
 bool ok=run(L"-i "+quote(p)+L" -map 0:v:0 -an -sn -vf \"scale=768:768:force_original_aspect_ratio=decrease:flags=area,format=bgr24,showinfo=checksum=0\" -fps_mode passthrough -pix_fmt bgr24 -f rawvideo pipe:1",[&](Mat a,double t){while(paused&&!cancelWork)Sleep(40);if(cancelWork)return;d.feed(a,t);candidates=int(out.size()+d.events.size());});
 if(cancelWork)return false;

 if(ok&&!d.buf.empty()){d.window();d.pool.close();if(d.pool.failed||cancelWork)return false;rejectTracks(d.events,sensitive);checkAircraft(d.events,d.flashes);for(auto&e:d.events)out.push_back(move(e));return true;}
 return false;
}
