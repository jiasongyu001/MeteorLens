#include "video/interface.cpp"
#include "embedded.h"
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int){
 SetProcessDPIAware();CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);cv::setNumThreads(2);
 try{home=embedded::runtime();}catch(...){MessageBoxW(NULL,L"无法准备视频组件，请检查用户目录可用空间和写入权限。",L"MeteorLens Video",MB_ICONERROR);return 1;}
 int n=0;auto args=CommandLineToArgvW(GetCommandLineW(),&n);for(int j=1;j<n;j++){
 wstring x=args[j];if(x==L"--scan")launch=true;else if(x==L"--snapshot"&&j+1<n)snapshot=args[++j];else add(x);}
 LocalFree(args);
 WNDCLASSW wc={};wc.style=CS_HREDRAW|CS_VREDRAW;wc.lpfnWndProc=proc;wc.hInstance=hi;wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hIcon=LoadIcon(hi,MAKEINTRESOURCE(1));wc.lpszClassName=L"MeteorLensVideo200";RegisterClassW(&wc);
#include "size.inc"
 win=CreateWindowExW(WS_EX_ACCEPTFILES,wc.lpszClassName,L"星迹  MeteorLens Video 2.0.0  ·  视频侦测",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,(r.right+r.left-w)/2,(r.bottom+r.top-h)/2,w,h,NULL,NULL,hi,NULL);
 searchBox=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL|WS_BORDER,16,189,208,28,win,NULL,hi,NULL);
 SendMessageW(searchBox,EM_SETCUEBANNER,TRUE,(LPARAM)L"搜索视频文件名");SendMessageW(searchBox,EM_SETLIMITTEXT,510,0);
 RECT rc;GetClientRect(win,&rc);SendMessageW(win,WM_SIZE,0,MAKELPARAM(rc.right,rc.bottom));
 if(!inputs.empty())refreshList(4);
 SetTimer(win,1,16,NULL);SetTimer(win,2,250,NULL);ShowWindow(win,maximize?SW_SHOWMAXIMIZED:SW_SHOW);if(launch&&!inputs.empty())start(1);
 MSG m;while(GetMessageW(&m,NULL,0,0)>0){if(m.hwnd==searchBox&&m.message==WM_KEYDOWN&&(m.wParam==VK_ESCAPE||m.wParam==VK_RETURN)){if(m.wParam==VK_ESCAPE)SetWindowTextW(searchBox,L"");SetFocus(win);continue;}TranslateMessage(&m);DispatchMessageW(&m);}CoUninitialize();return 0;
}




