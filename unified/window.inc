LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize={960,640};return 0;
 case WM_CREATE:win=h;return 0;
 case WM_SIZE:if(LOWORD(l)&&HIWORD(l)){sx=double(LOWORD(l))/W;sy=double(HIWORD(l))/H;if(searchBox){MoveWindow(searchBox,px(16),py(189),px(208),py(28),TRUE);SendMessage(searchBox,WM_SETFONT,(WPARAM)uiFont(16),TRUE);}update();}return 0;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{RECT rc;GetClientRect(h,&rc);int W=rc.right,Ht=rc.bottom;PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);auto buf=CreateCompatibleDC(dc);auto bmp=CreateCompatibleBitmap(dc,W,Ht);auto old=SelectObject(buf,bmp);paint(buf);BitBlt(dc,0,0,W,Ht,buf,0,0,SRCCOPY);SelectObject(buf,old);DeleteObject(bmp);DeleteDC(buf);EndPaint(h,&ps);return 0;}

 case WM_COMMAND:if((HWND)l==searchBox&&HIWORD(w)==EN_CHANGE&&!syncing&&!busy){backI=-1;refresh();}return 0;
 case WM_RBUTTONDOWN:if(editing)maskAction(41);return 0;
 case WM_MOUSEWHEEL:if(!editing){POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&p);int n=GET_WHEEL_DELTA_WPARAM(w)>0?-1:1;if(p.y<py(140))command(n<0?31:32);else{first=clamp(first+3*n,0,max(0,int(ids.size())-10));update();}}return 0;
 case WM_DROPFILES:{HDROP drop=(HDROP)w;vector<P> paths;for(UINT i=0;i<DragQueryFile(drop,UINT(-1),nullptr,0);i++){wchar_t path[32768];DragQueryFile(drop,i,path,32768);paths.emplace_back(path);}DragFinish(drop);if(!busy&&!editing)appendPhotos(paths);return 0;}
 case WM_LBUTTONDOWN:{SetFocus(h);POINT pt={GET_X_LPARAM(l),GET_Y_LPARAM(l)};
 if(editing){maskClick(pt.x,pt.y);return 0;}
 for(auto b:buttons)if(PtInRect(&b.r,{int(pt.x/sx),int(pt.y/sy)})){command(b.id);return 0;}
 if(busy||current<0||!PtInRect(&photo,pt))return 0;
 if(track>=0){if(view>=2){view=0;}else zoom=!zoom;render();InvalidateRect(win,nullptr,FALSE);}return 0;}

 case WM_TIMER:if(w==13){KillTimer(h,13);toastUntil=0;update();return 0;}if(w==12){KillTimer(h,12);if(!save())note(L"复核记录保存失败，请检查磁盘空间或权限。");}return 0;
 case WM_APP+1:percent=int(w*100/l);if(!paused&&!stopped)note((busy==1?wstring(accel::engine.frames>0&&accel::engine.live?L"GPU 扫描  ":L"CPU 扫描  "):wstring(L"导出  "))+to_wstring(w)+L" / "+to_wstring(l)+L"    "+to_wstring(percent)+L"%"+scanSpeed(int(w),chrono::duration<double>(chrono::steady_clock::now()-started).count()));return 0;
 case WM_APP+3:if(!paused&&!stopped)note(L"正在排查连续灯轨，补检同框流星…");return 0;
 case WM_APP+2:done();return 0;
 case WM_CLOSE:if(busy){if(ask(L"要停止当前任务吗？停止后可以关闭软件。")){stopped=true;paused=false;}return 0;}
 if(!save()&&!ask(L"无法保存复核进度，仍然关闭吗？"))return 0;DestroyWindow(h);return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProc(h,m,w,l);
}
constexpr bool undoKey(WPARAM key,bool ctrl,bool shift,bool alt){return key=='Z' && ctrl && !shift && !alt;}
static_assert(undoKey('Z',true,false,false) && !undoKey('Z',false,false,false) && !undoKey('Z',true,true,false));
