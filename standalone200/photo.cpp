#include "app.cpp"
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show){
 HANDLE lock=CreateMutex(nullptr,FALSE,L"Local\\MeteorLensPhoto200ReviewV1");
 if(GetLastError()==ERROR_ALREADY_EXISTS){auto old=FindWindow(L"MeteorLensPhoto200Window",nullptr);if(old){ShowWindow(old,SW_RESTORE);SetForegroundWindow(old);}return 0;}
 SetProcessDPIAware();CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);InitCommonControls();cv::setNumThreads(1);restore();
 WNDCLASS wc{};wc.style=CS_HREDRAW|CS_VREDRAW;wc.lpfnWndProc=proc;wc.hInstance=instance;wc.hIcon=LoadIcon(instance,MAKEINTRESOURCE(1));wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpszClassName=L"MeteorLensPhoto200Window";RegisterClass(&wc);
#include "size.inc"
 win=CreateWindow(wc.lpszClassName,L"星迹  MeteorLens Photo 2.0.0  ·  照片侦测",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,(r.right+r.left-w)/2,(r.bottom+r.top-h)/2,w,h,nullptr,nullptr,instance,nullptr);
 if(!win)return 1;
 searchBox=CreateWindowEx(0,L"EDIT",L"",WS_VISIBLE|WS_CHILD|WS_BORDER|ES_AUTOHSCROLL,0,0,1,1,win,(HMENU)9,instance,nullptr);
 SendMessage(searchBox,EM_SETCUEBANNER,TRUE,(LPARAM)L"搜索照片文件名");DragAcceptFiles(win,TRUE);
 RECT rc;GetClientRect(win,&rc);SendMessage(win,WM_SIZE,0,MAKELPARAM(rc.right,rc.bottom));refresh(current,track);ShowWindow(win,maximize?SW_SHOWMAXIMIZED:show);SetFocus(win);MSG msg;
 while(GetMessage(&msg,nullptr,0,0)>0){
 if(msg.message==WM_KEYDOWN&&!busy&&GetAncestor(msg.hwnd,GA_ROOT)==win){
 auto k=msg.wParam;HWND f=GetFocus();
 if(editing){if(k==VK_ESCAPE)maskAction(46);else if(k==VK_BACK||k==VK_DELETE||(k==90&&GetKeyState(VK_CONTROL)<0))maskAction(41);else if(k==VK_RETURN)maskAction(43);continue;}if(f==searchBox){if(k==VK_RETURN||k==VK_ESCAPE){if(k==VK_ESCAPE)SetWindowTextW(searchBox,L"");SetFocus(win);continue;}}
 else{
 int id=k==VK_UP?11:k==VK_DOWN?15:k=='Y'||k==VK_RETURN||k=='A'?12:k=='N'||k==VK_DELETE||k==VK_BACK?13:k==VK_SPACE?14:undoKey(k,GetKeyState(VK_CONTROL)<0,GetKeyState(VK_SHIFT)<0,GetKeyState(VK_MENU)<0)?16:0;
 if(id){if(!(msg.lParam&(1L<<30))||id==11||id==15)command(id);continue;}}}
 TranslateMessage(&msg);DispatchMessage(&msg);}
 CoUninitialize();CloseHandle(lock);return 0;
}



