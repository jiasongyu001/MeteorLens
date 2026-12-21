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
#include <condition_variable>
#include <memory>
#include <shlguid.h>
#include <shlwapi.h>
#include <commctrl.h>
#include <iomanip>
#ifdef PORTABLE
#include "embedded.h"
#endif
namespace film {
#include "video/interface.cpp"
}
#include "app.cpp"
bool videoMode=false;
void switchMode(bool video){
 if(editing||film::editing)return;
 videoMode=video;
 ShowWindow(searchBox,video?SW_HIDE:SW_SHOWNA);
 ShowWindow(film::searchBox,video?SW_SHOWNA:SW_HIDE);
 if(video){film::lastTime=GetTickCount64();SetTimer(win,1,16,nullptr);SetTimer(win,2,250,nullptr);}
 else{KillTimer(win,1);KillTimer(win,2);}
 SetWindowTextW(win,video?L"星迹  MeteorLens  2.0  ·  视频模式":L"星迹  MeteorLens  2.0  ·  照片模式");
 SetFocus(win);InvalidateRect(win,NULL,FALSE);UpdateWindow(win);
}
LRESULT CALLBACK unified(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_CREATE){win=film::win=h;return 0;}
 if(m==WM_SIZE){proc(h,m,w,l);return film::proc(h,m,w,l);}
 if(m==WM_APP+101)return film::proc(h,m,w,l);
 if(m>=WM_APP+1&&m<=WM_APP+3)return proc(h,m,w,l);
 if(m==WM_TIMER){
 if(w==12||w==13)return proc(h,m,w,l);
 if(!videoMode)return 0;
 }
 if(m==WM_COMMAND&&l){
 if((HWND)l==searchBox)return proc(h,m,w,l);
 if((HWND)l==film::searchBox)return film::proc(h,m,w,l);
 }
 if(m==WM_LBUTTONDOWN&&!editing&&!film::editing){
 int x=int(GET_X_LPARAM(l)/sx),y=int(GET_Y_LPARAM(l)/sy);
 if(y>=16&&y<50&&((x>=14&&x<97)||(x>=101&&x<184))){switchMode(x>=101);return 0;}
 }
 if(m==WM_CLOSE){
 if(editing){maskAction(46);return 0;}
 if(film::editing){film::maskAction(46);return 0;}
 if(busy||film::busy){
 if(ask(L"仍有任务运行，是否停止所有任务？停止后可再次关闭窗口。")){
 restartRequested=film::restartRequested=false;
 if(busy){stopped=true;paused=false;}
 if(film::busy){film::cancelWork=true;film::paused=false;}
 }return 0;}
 if(!film::events.empty()&&!film::history.empty()&&film::exported.empty()&&!ask(L"视频判定仅在本次运行中保留。确定退出吗？"))return 0;
 if(!save()&&!ask(L"照片复核记录保存失败，仍要关闭吗？"))return 0;
 DestroyWindow(h);return 0;}
 return videoMode?film::proc(h,m,w,l):proc(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show){
 HANDLE lock=CreateMutex(nullptr,FALSE,L"Local\\MeteorLensUnified200");
 if(GetLastError()==ERROR_ALREADY_EXISTS){auto old=FindWindow(L"MeteorLensUnified200",nullptr);if(old){if(IsIconic(old))ShowWindow(old,SW_RESTORE);SetForegroundWindow(old);}return 0;}
 SetProcessDPIAware();CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);InitCommonControls();cv::setNumThreads(1);restore();
 wchar_t path[32768];GetModuleFileNameW(NULL,path,32768);film::home=P(path).parent_path();
#ifdef PORTABLE
 try{film::home=embedded::runtime();}catch(...){MessageBoxW(NULL,L"无法准备视频组件，请检查本机用户目录的可用空间和写入权限。",L"MeteorLens",MB_ICONERROR);return 1;}
#endif
 WNDCLASS wc{};wc.style=CS_HREDRAW|CS_VREDRAW;wc.lpfnWndProc=unified;wc.hInstance=instance;wc.hIcon=LoadIcon(instance,MAKEINTRESOURCE(1));wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpszClassName=L"MeteorLensUnified200";RegisterClass(&wc);
#include "size.inc"
 win=CreateWindowExW(WS_EX_ACCEPTFILES,wc.lpszClassName,L"MeteorLens",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,(r.right+r.left-w)/2,(r.bottom+r.top-h)/2,w,h,nullptr,nullptr,instance,nullptr);
 if(!win)return 1;
 auto search=[&](int id,LPCWSTR text){
 HWND box=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|ES_AUTOHSCROLL|WS_BORDER,0,0,1,1,win,(HMENU)(INT_PTR)id,instance,nullptr);
 SendMessageW(box,EM_SETCUEBANNER,TRUE,(LPARAM)text);SendMessageW(box,EM_SETLIMITTEXT,510,0);return box;};
 searchBox=search(9,L"搜索照片文件名");film::searchBox=search(10,L"搜索视频文件名");
 RECT rc;GetClientRect(win,&rc);SendMessage(win,WM_SIZE,0,MAKELPARAM(rc.right,rc.bottom));refresh(current,track);
 switchMode(false);ShowWindow(win,maximize?SW_SHOWMAXIMIZED:show);SetFocus(win);MSG msg;
 while(GetMessage(&msg,nullptr,0,0)>0){
 if(msg.message==WM_KEYDOWN&&GetAncestor(msg.hwnd,GA_ROOT)==win){
 auto k=msg.wParam;HWND f=GetFocus();
 if(f==searchBox||f==film::searchBox){if(k==VK_RETURN||k==VK_ESCAPE){if(k==VK_ESCAPE)SetWindowTextW(f,L"");SetFocus(win);continue;}}
 else if(!videoMode&&!busy){
 if(editing){if(k==VK_ESCAPE)maskAction(46);else if(k==VK_BACK||k==VK_DELETE||(k==90&&GetKeyState(VK_CONTROL)<0))maskAction(41);else if(k==VK_RETURN)maskAction(43);continue;}
 int id=k==VK_UP?11:k==VK_DOWN?15:k=='Y'||k==VK_RETURN||k=='A'?12:k=='N'||k==VK_DELETE||k==VK_BACK?13:k==VK_SPACE?14:undoKey(k,GetKeyState(VK_CONTROL)<0,GetKeyState(VK_SHIFT)<0,GetKeyState(VK_MENU)<0)?16:0;
 if(id){if(!(msg.lParam&(1L<<30))||id==11||id==15)command(id);continue;}}}
 TranslateMessage(&msg);DispatchMessage(&msg);}
 CoUninitialize();CloseHandle(lock);return 0;
}
