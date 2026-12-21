#include "engine.h"
#include <map>
#include <shlwapi.h>
#include <commctrl.h>
#pragma comment(lib,"shlwapi.lib")
#include <iomanip>

#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
HWND win;vector<P> inputs;P output,exported;vector<Event> events,pending;vector<pair<int,int>> history;
thread worker;int busy=0,idx=0,frame=0,speed=2,first=0,failed=0;bool enhanced=true,playing=true,sensitive=false,showFiles=false;
wstring notice=L"选择视频或文件夹，也可以把视频拖到窗口里。",errorText;
bool rings=true,restartRequested=false,resumed=false;ULONGLONG stoppedAt=0;ULONGLONG toastUntil=0;ULONGLONG lastTime,scanStart;
wstring statsText(){
 double elapsed=max(.001,((paused?stoppedAt:GetTickCount64())-scanStart)*.001);
 wchar_t text[96];swprintf_s(text,L"%.1f 秒    %.0f 帧/秒",elapsed,scanned.load()/elapsed);return text;
}const double rates[]={.5,.75,1,1.25,1.5,2};
vector<wstring> rateNames={L"0.5 ×",L"0.75 ×",L"1 ×",L"1.25 ×",L"1.5 ×",L"2 ×"};
const COLORREF bg=RGB(13,19,29),card=RGB(23,33,47),sub=RGB(155,176,199),fg=RGB(234,241,250),mint=RGB(91,223,190),coral=RGB(255,161,145),soft=RGB(40,56,77);
int W=1240,H=800;double sx=1,sy=1;
struct Button{RECT r;int id;};vector<Button> buttons;
wstring tmstr(double t){wchar_t s[64];int n=int(t*100+.5);swprintf_s(s,L"%02d:%02d:%02d.%02d",n/360000,(n/6000)%60,(n/100)%60,n%100);return s;}
wstring status(int vote){return vote==-2?L"干扰":vote==1?L"保留":vote==-1?L"排除":L"待判";}
void update(){InvalidateRect(win,NULL,FALSE);}
void msg(wstring s){MessageBoxW(win,s.c_str(),L"MeteorLens Video",MB_ICONINFORMATION);}
bool ask(wstring s){return MessageBoxW(win,s.c_str(),L"MeteorLens Video",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES;}
bool supported(P p){wstring e=p.extension();CharLowerBuffW(e.data(),(DWORD)e.size());static set<wstring> exts={L".mp4",L".mov",L".mkv",L".avi",L".mts",L".m2ts",L".webm",L".m4v",L".ts",L".mpg",L".mpeg"};return exts.count(e);}
void add(P p){
 error_code ec;if(fs::is_directory(p,ec)){vector<P> paths;for(fs::directory_iterator it(p,ec),end;!ec&&it!=end;it.increment(ec))if(it->is_regular_file(ec)&&supported(it->path()))paths.push_back(it->path());sort(paths.begin(),paths.end());for(auto &x:paths)add(x);return;}
 if(!supported(p)||!fs::is_regular_file(p,ec))return;
 for(auto &q:inputs)if(!_wcsicmp(p.c_str(),q.c_str()))return;
 inputs.push_back(p);if(output.empty())output=p.parent_path();
}
#include "mixed.inc"
void choose(int,HWND owner=0){
 IFileOpenDialog*d=nullptr;if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&d))))return;
 d->SetOptions(FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_NOCHANGEDIR|FOS_PICKFOLDERS);
 d->SetTitle(L"选择输出文件夹");IShellItem* item=nullptr;
 if(SUCCEEDED(d->Show(owner?owner:win))&&SUCCEEDED(d->GetResult(&item))){
 PWSTR s=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&s))){output=s;exported.clear();CoTaskMemFree(s);}item->Release();}
 d->Release();
}
int kept(){return (int)count_if(events.begin(),events.end(),[](auto&e){return e.vote==1;});}
#include "navigation.inc"
#include "export.inc"
#include "dialog.inc"
bool reviewOrder(const Event&a,const Event&b){
 int cmp=StrCmpLogicalW(a.path.filename().c_str(),b.path.filename().c_str());
 if(cmp)return cmp<0;
 if(a.path!=b.path)return a.path<b.path;
 return a.mid<b.mid;
}
void start(int mode){
 if(inputs.empty()){msg(L"请先选择视频。");return;}
 if(mode==1&&!restartRequested&&!events.empty()&&!ask(L"重新检测会替换当前复检列表和判定，继续吗？"))return;
 if(mode==2){
 if(kept()&&any_of(events.begin(),events.end(),[](auto&e){return !e.vote;})&&!ask(L"还有未判定事件，是否仅导出已保留的片段？"))return;
 if(!kept()&&!ask(L"没有保留事件，是否仅保存判定记录？"))return;
 if(kept()&&!editExport(true))return;
 planned=(int)plan(options).size();}
 if(!fs::exists(home/L"ffmpeg.exe")){msg(L"请将 ffmpeg.exe 与软件放在同一目录。");return;}
 restartRequested=false;resumed=false;paused=false;EnableWindow(searchBox,FALSE);scanStart=GetTickCount64();playing=false;busy=mode;cancelWork=false;currentFile=0;scanned=0;secondsDone=0;candidates=0;failed=0;errorText.clear();pending.clear();exported.clear();update();
 worker=thread([mode]{try{if(mode==1){for(auto&p:inputs){if(cancelWork)break;currentFile++;secondsDone=0;
 if(!scanFile(p,pending,sensitive)&&!cancelWork){failed++;errorText+=p.filename().wstring()+L" ";}}
 stable_sort(pending.begin(),pending.end(),reviewOrder);}
 else exportClips();}catch(...){errorText=L"处理未完成，请检查磁盘空间、路径和视频格式。";failed++;}
 PostMessageW(win,WM_APP+101,0,0);});
}
map<int,HFONT> fonts;
int px(int x){return int(lround(x*sx));}
int py(int y){return int(lround(y*sy));}
HFONT uiFont(int size){
 int height=max(9,int(lround(size*min(sx,sy))));
 auto& f=fonts[height*2+(size>18)];
 if(!f) f=CreateFontW(-height,0,0,0,size>18?600:400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
 return f;
}
void rect(HDC dc,int x,int y,int w,int h,COLORREF col,int r=9){
 HBRUSH b=CreateSolidBrush(col);auto ob=SelectObject(dc,b),op=SelectObject(dc,GetStockObject(NULL_PEN));RoundRect(dc,px(x),py(y),px(x+w)+1,py(y+h)+1,px(r),py(r));SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(b);}
void txt(HDC dc,int x,int y,int w,int h,wstring s,int size=16,COLORREF col=fg,bool center=false){
 RECT r{px(x),py(y),px(x+w),py(y+h)};auto old=SelectObject(dc,uiFont(size));SetTextColor(dc,col);DrawTextW(dc,s.c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX|(center?DT_CENTER:0));SelectObject(dc,old);}
void btn(HDC dc,int id,int x,int y,int w,wstring s,COLORREF c=soft,int height=38){rect(dc,x,y,w,height,c,12);txt(dc,x+2,y,w-4,height,s,15,(c==mint||c==blue||c==coral)?bg:fg,true);buttons.push_back({{x,y,x+w,y+height},id});}
void image(HDC dc,Mat m,int x,int y,int w,int h,double cap=2.0){
 if(m.empty())return;w=px(x+w)-px(x);h=py(y+h)-py(y);x=px(x);y=py(y);double scale=min({cap,double(w)/m.cols,double(h)/m.rows});int a=max(1,int(m.cols*scale)),b=max(1,int(m.rows*scale));Mat t;
 cv::resize(m,t,{a,b},0,0,scale<1?cv::INTER_AREA:cv::INTER_LINEAR);cv::cvtColor(t,t,t.channels()==1?cv::COLOR_GRAY2BGRA:cv::COLOR_BGR2BGRA);
 BITMAPINFO info={};info.bmiHeader={sizeof(BITMAPINFOHEADER),a,-b,1,32,BI_RGB};
 SetDIBitsToDevice(dc,x+(w-a)/2,y+(h-b)/2,a,b,0,0,0,b,t.data,&info,DIB_RGB_COLORS);}

#include "sources.inc"
#include "mask.inc"
#include "layout.inc"

