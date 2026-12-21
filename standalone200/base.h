#include <windows.h>
#include <shobjidl.h>
#include <commctrl.h>
#include <filesystem>
#include <fstream>
#include <thread>
#include <atomic>
#include <set>
#include <map>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <libraw/libraw.h>
#include "../json.hpp"
using namespace std;
using cv::Mat;
namespace fs=std::filesystem;
using J=nlohmann::json;
using P=fs::path;
namespace nlohmann {template<>struct adl_serializer<P>{static void to_json(J&j,const P&p){j=p.u8string();} static void from_json(const J&j,P&p){p=fs::u8path(j.get<string>());}};}
wstring lower(wstring a){CharLowerBuffW(a.data(),DWORD(a.size()));return a;}
bool jpg(P p){auto e=lower(p.extension());return e==L".jpg"||e==L".jpeg";}
struct Line{
 int x,y,u,v;
 double raw=0,score=0;int hits=0,mode=3,vote=0,plane=0;bool faint=false;
 double L()const{return hypot(x-u,y-v);}
 double dist(Line b)const{return hypot(x+u-b.x-b.u,y+v-b.y-b.v);}
 double cross(Line b)const{return abs((u-x)*(b.v-b.y)-(v-y)*(b.u-b.x));}
 double offset(Line b)const{return abs((x+u-b.x-b.u)*(v-y)-(y+v-b.y-b.v)*(u-x));}
 bool same(Line b)const{return L()<b.L()?b.same(*this):cross(b)<=.25*L()*b.L()&&offset(b)<9*L()&&dist(b)<L()+b.L()+6;}
 NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Line,x,y,u,v,raw,score,hits,mode,vote,plane,faint)
};
struct Row{
 vector<P> files;long long ts=0;vector<Line> lines;bool error=false;vector<Line> zones;
 NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Row,files,ts,lines,error,zones)
};
using Rows=vector<Row>;
atomic<bool> stopped=false,paused=false;
void checkpoint(){while(paused&&!stopped)Sleep(80);}
#include "capture.h"
bool supported(P f){
 static set<wstring> raw={L".arw",L".sr2",L".srf",L".cr2",L".cr3",L".crw",L".nef",L".nrw",L".dng",L".raf",L".orf",L".rw2",L".pef",L".srw",L".rwl",L".3fr",L".iiq",L".mos",L".mrw",L".erf",L".x3f",L".raw"};
 return jpg(f)||raw.count(lower(f.extension()));
}
wstring stemKey(P f){return lower(f.replace_extension());}
Rows inventory(vector<P> dirs){
 map<wstring,vector<P>> groups;Rows rows;map<P,set<wstring>> requested;set<P> all;
 for(auto&p:dirs){
  if(fs::is_directory(p))all.insert(p);
  else if(supported(p)&&fs::is_regular_file(p))requested[p.parent_path()].insert(stemKey(p));
  else throw wstring(L"素材已移动或无法访问：")+p.wstring();
 }
 for(auto&p:all)requested[p].clear();

 for(auto& [dir,keys]:requested)for(auto &e:fs::directory_iterator(dir)){
 checkpoint();if(stopped)return {};
 P f=e.path();if(!supported(f)||!e.is_regular_file())continue;
 auto key=stemKey(f);if(keys.empty()||keys.count(key))groups[key].push_back(f);}
 for(auto &[key,files]:groups){if(stopped)break;sort(files.begin(),files.end(),[](P a,P b){return jpg(a)!=jpg(b)?jpg(a):a<b;});rows.push_back({files,0});}
 capture::order(rows);return rows;
}
#include "jpeg.h"
Mat readImage(const Row&r,bool small,Mat* gray=nullptr){
 for(auto &f:r.files)try{
 ifstream in(f,ios::binary|ios::ate);auto n=in.tellg();if(n<=0||n>INT_MAX)continue;
 vector<uchar> data((size_t)n);in.seekg(0);if(!in.read((char*)data.data(),n))continue;
 if(jpg(f)){Mat a;if(small&&gray&&onepass::decode(data,a,*gray))return a;a=cv::imdecode(data,(small?17:1)|128);if(a.empty())continue;if(gray)*gray=cv::imdecode(data,16|128);return a;}
 auto raw=make_unique<LibRaw>();if(raw->open_buffer(data.data(),data.size()))continue;
 auto &p=raw->imgdata.params;p.half_size=small;p.use_camera_wb=1;p.user_flip=0;p.output_bps=8;
 if(raw->unpack()||raw->dcraw_process())continue;
 unique_ptr<libraw_processed_image_t,decltype(&LibRaw::dcraw_clear_mem)> m(raw->dcraw_make_mem_image(),LibRaw::dcraw_clear_mem);
 if(!m||m->bits!=8||m->type!=LIBRAW_IMAGE_BITMAP)continue;
 Mat a;cv::cvtColor(Mat(m->height,m->width,CV_8UC(m->colors),m->data),a,m->colors==1?cv::COLOR_GRAY2BGR:cv::COLOR_RGB2BGR);return a;
 }catch(...){}
 return {};
}
double percentile(vector<float>&a,double q=.5){
 if(a.empty())return 0;double pos=q*(a.size()-1);int k=int(pos);nth_element(a.begin(),a.begin()+k,a.end());double x=a[k];return pos==k?x:x+(pos-k)*(*min_element(a.begin()+k+1,a.end())-x);
}
double pct(const Mat&m,double q=.5,int step=1){
 vector<float>a;a.reserve((m.rows/step+1)*(m.cols/step+1));
 for(int y=0;y<m.rows;y+=step)for(int x=0;x<m.cols;x+=step)a.push_back(m.depth()==CV_8U?m.at<uchar>(y,x):abs(m.at<float>(y,x)));
 return percentile(a,q);
}
Mat blur5(Mat g,double s=.78){Mat a;cv::GaussianBlur(g,a,{5,5},s);return a;}
Mat box(Mat g,int n=13){Mat a;cv::blur(g,a,{n,n});return a;}
Mat dil(Mat g){Mat a;cv::dilate(g,a,Mat::ones(5,5,CV_8U));return a;}
Mat high(Mat g,bool alt=false){Mat h=blur5(g)-box(g);h/=max(.32,pct(alt?h.rowRange(20,410):h,.5,4)*1.48);return h;}
#include "device.h"
struct Frame{Mat gray,g,h,d,a,ad,big,bh,bd;};
Frame prep(const Row&r){
 Frame f;Mat a=readImage(r,true,&f.big);if(a.empty())return {};
 cv::cvtColor(a,f.gray,cv::COLOR_BGR2GRAY);if(f.big.empty())f.big=f.gray.clone();
 cv::resize(f.big,f.big,{2304,1536},0,0,cv::INTER_AREA);
 if(!accel::enabled||!accel::engine.run(f.big,f.bh,f.bd)){f.bh=blur5(f.big,.85)-box(f.big,15);f.bd=dil(f.bh);}
 Mat b;cv::resize(a,b,{2304,1536},0,0,cv::INTER_AREA);vector<uchar> buf;
 cv::imencode(".jpg",b,buf,{1,96});cv::imdecode(buf,16).convertTo(f.a,CV_32F);f.a=high(f.a,true);f.ad=dil(f.a);
 cv::resize(a,b,{1152,768},0,0,cv::INTER_AREA);cv::cvtColor(b,b,cv::COLOR_BGR2GRAY);b.convertTo(f.g,CV_32F);f.h=high(f.g);f.d=dil(f.h);return f;
}
using Lines=vector<Line>;
#include "batch.h"
void extract(Batch&batch,Mat z,double thr,int len,int gap){
 Mat m=z>thr;if(cv::countNonZero(m)>22000){Mat pos;cv::max(z,0,pos);m=z>max(4.,pct(pos,.988));}
 batch.add(m,len+1,len,gap,90,0,0,false,z);
}
void scoreLines(Mat z,const Lines&ls,Lines&out){
 for(auto l:ls){double L=l.L(),s=0;int hits=0,n=int(L)+1;
 for(int i=0;i<n;i++){double t=i/L;float a=z.at<float>(cvRound(l.y+t*(l.v-l.y)),cvRound(l.x+t*(l.u-l.x)));s+=min(a,12.f);hits+=a>1.55;}
 s=s/n*sqrt(L);if(s>=7.3&&hits>=.58*n){l.raw=round(s*100)/100;out.push_back(l);}}
}
void edge(Mat z,int n){z.rowRange(0,n)=0;z.rowRange(z.rows-n,z.rows)=0;z.colRange(0,n)=0;z.colRange(z.cols-n,z.cols)=0;}
Lines detect(Frame&p,Frame&b,Frame&d){
 Lines all,out;Batch batch;Mat z;
 if(p.g.empty())z=b.h.clone();else if(!accel::enabled||!accel::engine.diff(p.d,b.h,d.d,0,z))z=b.h-cv::max(cv::max(p.d,d.d)-2.2,0);edge(z,4);
 extract(batch,z,2.05,7,3);extract(batch,z,2.65,12,6);
 if(!p.g.empty()){Mat a;if(!accel::enabled||!accel::engine.diff(p.ad,b.a,d.ad,0,a))a=b.a-cv::max(cv::max(p.ad,d.ad)-2.2,0);edge(a,3);
 extract(batch,a,2.05,7,3);extract(batch,a,2.2,10,4);
 Mat w;if(!accel::enabled||!accel::engine.diff(p.g,b.g,d.g,1,w))w=b.g-cv::max(p.g,d.g);w=blur5(w-box(w));w/=max(1.1,pct(w,.5,4)*1.48);extract(batch,w,3,11,5);}
 batch.run();for(auto &job:batch.jobs)scoreLines(job.z,job.result,all);
 sort(all.begin(),all.end(),[](Line a,Line b){return tie(a.raw,a.x,a.y,a.u,a.v)>tie(b.raw,b.x,b.y,b.u,b.v);});
 for(auto l:all){if(any_of(out.begin(),out.end(),[&](Line a){return l.dist(a)<max(24.,a.L()+l.L());}))continue;
 if(!p.g.empty()){Mat t=p.h(cv::Rect((l.x+l.u)/2-15,(l.y+l.v)/2-15,31,31)&cv::Rect(0,0,1152,768));if(cv::countNonZero(cv::abs(t)>3)>.17*t.total())l.raw=round(l.raw*35)/100;}
 out.push_back(l);if(out.size()==20)break;}return out;
}
#include "core.h"




