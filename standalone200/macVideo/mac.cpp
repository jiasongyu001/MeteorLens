#include <unistd.h>
#include <dlfcn.h>
#include <mutex>
#include <mach-o/dyld.h>
#include "port.h"
#include "folders.h"
Obj app,web,window;
atomic<int> done{0},total{0},state{0};
string problem;
thread job;
void js(string s){send<void>(web,"evaluateJavaScript:completionHandler:",str(s),(Obj)0);}
void alertMsg(string s){js("notice("+J(s).dump()+")");}
#include "movie.h"
bool isExport=false;
vector<P> pick(bool many){
 Obj p=send(cls("NSOpenPanel"),"openPanel");
 send<void>(p,"setCanChooseDirectories:",true);send<void>(p,"setCanChooseFiles:",many);send<void>(p,"setAllowsMultipleSelection:",many);
 vector<P> result;
 if(send<long>(p,"runModal")==1){Obj urls=send(p,"URLs");for(U i=0;i<send<U>(urls,"count");i++)result.push_back(text(send(send(urls,"objectAtIndex:",i),"path")));}
 return result;
}
void message(Obj,Obj,Obj,Obj msg){
 try{
 J q=J::parse(text(send(msg,"body")));string op=q.at(0);
 if(op=="stop"){stopped=true;paused=false;return;}
 if(op=="pause"){paused=!paused;return;}
 if(state)return;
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
 }catch(...){alertMsg("操作未完成，请检查素材和可用空间。");}
}
void tick(Obj,Obj,Obj){
 int s=state;if(!s)return;
 if(s==1){js("progress("+to_string(done.load())+","+to_string(total.load())+")");return;}
 job.join();state=0;if(isExport||stopped)js("endWait()");else movie::results();if(stopped)alertMsg("操作已停止");else if(!problem.empty())alertMsg(problem);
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
 send<void>(window,"setDelegate:",obj);send<void>(window,"setTitle:",str("星迹  MeteorLens Video  2.0.0  ·  视频侦测"));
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
