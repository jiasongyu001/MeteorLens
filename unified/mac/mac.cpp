#include <unistd.h>
#include <dlfcn.h>
#include <mutex>
#include <mach-o/dyld.h>
#include "port.h"
#include "folders.h"
Obj app,web,window;
Rows rows;
vector<P> dirs;
P dest;
atomic<int> done{0},total{0},state{0};
string problem;
thread job;
void js(string s){send<void>(web,"evaluateJavaScript:completionHandler:",str(s),(Obj)0);}
void alertMsg(string s){js("notice("+J(s).dump()+")");}
#include "movie.h"
bool inVideo=false,isExport=false;
vector<P> pick(bool many){
 Obj p=send(cls("NSOpenPanel"),"openPanel");
 send<void>(p,"setCanChooseDirectories:",true);send<void>(p,"setCanChooseFiles:",many&&inVideo);send<void>(p,"setAllowsMultipleSelection:",many);
 vector<P> result;
 if(send<long>(p,"runModal")==1){Obj urls=send(p,"URLs");for(U i=0;i<send<U>(urls,"count");i++)result.push_back(text(send(send(urls,"objectAtIndex:",i),"path")));}
 return result;
}
void update(){
 J a=J::array();int errors=0;
 for(int i=0;i<rows.size();i++){
 auto&r=rows[i];errors+=r.error;
 for(int j=0;j<r.lines.size();j++){
 auto &l=r.lines[j];a.push_back(J::array({i,j,l.mode,l.vote,r.files[0].filename().string(),l.faint,l.plane}));
 }}
 js("results("+a.dump()+","+to_string(rows.size())+","+to_string(errors)+")");
}
void preview(int i,int j){
 static int last=-1;static Mat m;
 if(i<0){last=-1;m.release();return;}
 auto&r=rows.at(i);auto l=r.lines.at(j);
 if(last!=i){m=readImage(r,false);last=i;}
 string a,b;
 if(!m.empty()){
 double x=m.cols/1152.,y=m.rows/768.;
 int w=min(m.cols,max(650,int((abs(l.x-l.u)+70)*x))),h=min(m.rows,max(410,int((abs(l.y-l.v)+60)*y)));
 int u=clamp(int((l.x+l.u)*x/2)-w/2,0,m.cols-w),v=clamp(int((l.y+l.v)*y/2)-h/2,0,m.rows-h);
 Mat c=m(cv::Rect(u,v,w,h)),t;double scale=min(1.,1500./max(w,h));
 cv::resize(c,t,{},scale,scale,cv::INTER_AREA);a=jpeg(t);
 cv::resize(m,t,{1152,768},0,0,cv::INTER_AREA);b=jpeg(t);
 }
 js("show("+to_string(i)+","+to_string(j)+",'"+a+"','"+b+"')");
}
void exportFiles(int mode,int policy){
 if(dest.empty()){alertMsg("请先选择输出位置");return;}
 vector<const Row*> chosen;
 for(auto &r:rows){
 bool yes=false;
 bool seen=false,pending=false;for(auto&l:r.lines)if(l.mode<=mode){seen=true;yes|=l.vote==1;pending|=!l.vote;}yes|=seen&&pending&&policy==1;
 if(yes)chosen.push_back(&r);}
 if(chosen.empty()){alertMsg("没有需要导出的照片");return;}
 P out;for(int n=1;;n++){out=dest/("MeteorLens_结果_"+to_string(n));if(fs::create_directory(out))break;}
 int count=0;
 try{
 for(auto r:chosen){
 string base=r->files.front().stem().string(),s=base;
 for(int n=2;any_of(r->files.begin(),r->files.end(),[&](auto f){return fs::exists(out/(s+f.extension().string()));});n++)s=base+"_"+to_string(n);
 for(auto &f:r->files){fs::copy_file(f,out/(s+f.extension().string()));count++;}
 }
 alertMsg("已复制 "+to_string(chosen.size())+" 组，共 "+to_string(count)+" 个文件到 "+out.string());
 }catch(...){alertMsg("复制中断，已复制 "+to_string(count)+" 个文件。请检查磁盘和权限。");}
}
void message(Obj,Obj,Obj,Obj msg){
 try{
 J q=J::parse(text(send(msg,"body")));string op=q.at(0);
 if(op=="stop"){stopped=true;paused=false;return;}
 if(op=="pause"){paused=!paused;return;}
 if(state)return;
 if(op=="mode"){inVideo=q[1].get<bool>();return;}
 if(inVideo){
 if(op=="source"){
 auto paths=pick(true);auto addFile=[](P f){static set<string> ext={".mov",".mp4",".m4v",".mkv",".avi",".mts",".m2ts",".mpg",".mpeg",".webm"};if(fs::is_regular_file(f)&&ext.count(lower(f.extension())))appendFolders(movie::sources,{f});};
 for(auto&p:paths)if(fs::is_directory(p)){for(auto&f:fs::directory_iterator(p))addFile(f.path());}else addFile(p);
 js("pathChanged('source',"+J(movie::sources).dump()+")");
 }else if(op=="dest"){auto paths=pick(false);if(!paths.empty()){movie::dest=paths[0];js("pathChanged('dest',"+J(paths).dump()+")");}}
 else if(op=="clear"){movie::sources.clear();movie::events.clear();movie::results();js("pathChanged('source',[])");}
 else if(op=="preview")movie::show(q.at(1).get<int>());
 else if(op=="vote")movie::events.at(q.at(1).get<int>()).vote=q.at(3).get<int>();
 else if(op=="scan"||op=="export"){
 stopped=false;paused=false;done=0;total=int(movie::sources.size());problem.clear();state=1;isExport=op=="export";
 job=thread([q]{try{if(isExport)movie::exportClips(q[3],q[4],q[5],q[2].get<int>()==1);else movie::scanAll(q[1].get<int>()>=2);}catch(...){problem="视频操作失败，请检查格式、空间和权限。";}state=2;});}
 return;}
 if(op=="source"||op=="dest"){
 auto v=pick(op=="source");if(v.empty())return;
 if(op=="source"){if(!appendFolders(dirs,v)){alertMsg("所选文件夹已在列表中。");return;}v=dirs;}else dest=v[0];
 js("pathChanged("+q[0].dump()+","+J(v).dump()+")");
 }else if(op=="clear"){
 dirs.clear();rows.clear();preview(-1,0);update();js("pathChanged('source',[])");
 }else if(op=="scan"){
 if(dirs.empty()){alertMsg("请选择素材文件夹");return;}
 stopped=false;paused=false;done=0;total=0;problem.clear();preview(-1,0);state=1;
 job=thread([]{try{auto r=inventory(dirs);total=int(r.size());auto data=scan(r,[](int i,int){done=i;});
 if(!stopped){classify(r,data);rows=move(r);}}catch(...){problem="读取素材失败，请检查文件夹权限和可用内存。";}state=2;});
 }else if(op=="preview"){preview(q[1],q[2]);}
 else if(op=="vote"){rows.at(q.at(1).get<int>()).lines.at(q.at(2).get<int>()).vote=q.at(3);}
 else if(op=="export"){exportFiles(q[1],q[2]);}
 }catch(...){alertMsg("操作未完成，请检查素材和可用空间。");}
}
void tick(Obj,Obj,Obj){
 int s=state;if(!s)return;
 if(s==1){js("progress("+to_string(done.load())+","+to_string(total.load())+")");return;}
 job.join();state=0;if(inVideo){if(isExport||stopped)js("endWait()");else movie::results();if(stopped)alertMsg("操作已停止");else if(!problem.empty())alertMsg(problem);return;}update();if(!problem.empty())alertMsg(problem);else if(stopped)alertMsg("检测已取消");else if(rows.empty())alertMsg("所选文件夹内没有受支持的照片");
}
void quitting(Obj,Obj,Obj){stopped=true;paused=false;if(job.joinable())job.join();}
void closeWin(Obj,Obj,Obj){stopped=true;paused=false;if(job.joinable())job.join();send<void>(app,"terminate:",(Obj)0);}
void add(Obj c,const char*n,void(*fn)(),const char*sig){
 api<bool>("class_addMethod",c,api<Obj>("sel_registerName",n),fn,sig);
}
int main(){
 for(auto n:{"AppKit","WebKit","ImageIO","CoreGraphics","AVFoundation","CoreVideo","CoreMedia"})if(!dlopen((string("/System/Library/Frameworks/")+n+".framework/"+n).c_str(),RTLD_NOW|RTLD_GLOBAL))return 2;
 Pool pool;cv::setNumThreads(1);
 app=send(cls("NSApplication"),"sharedApplication");send<bool>(app,"setActivationPolicy:",0L);
 Obj bar=send(cls("NSMenu"),"new"),root=send(cls("NSMenuItem"),"new"),menu=send(cls("NSMenu"),"new");
 send<void>(bar,"addItem:",root);
 send(menu,"addItemWithTitle:action:keyEquivalent:",str("退出星迹"),api<Obj>("sel_registerName","terminate:"),str("q"));
 send<void>(root,"setSubmenu:",menu);send<void>(app,"setMainMenu:",bar);
 auto c=api<Obj>("objc_allocateClassPair",cls("NSObject"),"MeteorHandler",U(0));
 add(c,"userContentController:didReceiveScriptMessage:",(void(*)())message,"v@:@@");
 add(c,"tick:",(void(*)())tick,"v@:@");add(c,"windowWillClose:",(void(*)())closeWin,"v@:@");add(c,"applicationWillTerminate:",(void(*)())quitting,"v@:@");api<void>("objc_registerClassPair",c);

 auto obj=send(c,"new");send<void>(app,"setDelegate:",obj);
 Rect frame{{0,0},{1180,750}};
 window=send(send(cls("NSWindow"),"alloc"),"initWithContentRect:styleMask:backing:defer:",frame,U(15),U(2),false);
 send<void>(window,"setDelegate:",obj);send<void>(window,"setTitle:",str("星迹    MeteorLens   2.0.0   ·   Mac CPU"));
 Obj config=send(cls("WKWebViewConfiguration"),"new");
 send<void>(send(config,"userContentController"),"addScriptMessageHandler:name:",obj,str("meteor"));
 web=send(send(cls("WKWebView"),"alloc"),"initWithFrame:configuration:",frame,config);
 send<void>(window,"setContentView:",web);
 string html=
#include "page.inc"
 ;
 send(web,"loadHTMLString:baseURL:",str(html),(Obj)0);
 send<void>(window,"center");send<void>(window,"makeKeyAndOrderFront:",(Obj)0);
 send<void>(app,"activateIgnoringOtherApps:",true);
 send(cls("NSTimer"),"scheduledTimerWithTimeInterval:target:selector:userInfo:repeats:",.25,obj,api<Obj>("sel_registerName","tick:"),(Obj)0,true);
 send<void>(app,"run");return 0;
}
