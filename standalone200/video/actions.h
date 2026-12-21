void action(int id){
 if(busy){
 if(!cancelWork&&id==27){
 if(busy==2)cancelWork=true;
 else if(paused){scanStart+=GetTickCount64()-stoppedAt;paused=false;resumed=true;}
 else{stoppedAt=GetTickCount64();paused=true;}}
 else if(!cancelWork&&busy==1&&id==8&&(paused||resumed)){
 restartRequested=true;cancelWork=true;paused=false;}
 update();return;}
 if(id>=50&&id<=52){sourceMenu(fileTop+id-50,116,90+22*(id-50));return;}
 if(id>=1000){if(!showFiles)go(id-1000);else if(id-1000<inputs.size())msg(inputs[id-1000]);return;}
 if(id>=10&&id<=18&&(showFiles||visible.empty()||events.empty()))return;
 switch(id){
 case 1:if(mixedImport()){fileTop=max(0,int(inputs.size())-3);resetQuery(4);}break;
 case 4:if(ask(L"清空导入列表和本次判定？原视频及已导出文件不受影响。")){events.clear();inputs.clear();exclusions.clear();history.clear();first=0;showFiles=false;fileTop=0;resetQuery(0);notice=L"列表已清空";}break;
 case 5:{int k=menuOf({L"标准检测",L"灵敏检测"},sensitive,458,51);if(k>=0)sensitive=k;break;}
 case 27:break;
 case 28:{int k=menuOf(filters,filter,16,182);if(k>=0)refreshList(k);break;}
 case 29:msg(L"星迹  MeteorLens Video 2.0.0\n\n点击选择视频/文件夹，或者拖入素材。按住 Ctrl 混选后点「导入选中项」。每行左侧红色 × 或右键可移除视频或目录，不会删除原文件。\n扫描时点停止保留进度，继续接着扫描，从头开始会重新检测全部素材。\n复检按视频文件名和事件时间排序，优先复检和待辨别仅作标签与筛选。\n搜索框输入文件名，按 Enter 返回复核，Esc 清空搜索。\n\n↑ ↓ 切换事件，Enter / Y 保留，N / Delete / Backspace 排除。\n空格跳过，Ctrl+Z 撤销。P 播放或暂停，← → 逐帧，E 切换增强。\n点击中央画面暂停或播放，右下角调速。点击右侧预览切换整图与局部。\n疑似干扰可从左上筛选菜单复查。地面蒙版在扫描前绘制。\n\n全画面检测，蒙版和灵敏度在下次扫描生效。整图增强只影响预览。\n判定保留到本次关闭前，导出时另存 CSV。");break;
 case 30:{int k=menuOf(views,view,846,183);if(k>=0){view=k;if(k<2)enhanced=!k;}break;}
 case 31:fileTop=max(0,fileTop-1);break;
 case 32:fileTop=min(max(0,int(inputs.size())-3),fileTop+1);break;
 case 33:view=view>=2?(enhanced?0:1):2;break;
 case 8:start(1);break;
 case 9:showFiles=!showFiles;first=0;if(!showFiles)go(idx);break;
 case 10:case 12:playing=false;frame=clamp(frame+(id==10?-1:1),0,int(events[idx].frames.size())-1);break;
 case 11:playing=!playing;lastTime=GetTickCount64();break;
 case 13:{int k=menuOf(rateNames,speed,846,668);if(k>=0)speed=k;lastTime=GetTickCount64();break;}
 case 40:editMask();break;
 case 14:moveBy(-1);break;case 15:vote(1);break;case 16:vote(-1);break;case 17:moveBy(1);break;
 case 18:if(idx==visible.back()){toastUntil=GetTickCount64()+1500;update();}else moveBy(1);break;
 case 39:rings=!rings;break;
 case 19:if(!history.empty()){auto a=history.back();history.pop_back();exported.clear();events[a.first].vote=a.second;rebuild();exact(a.first);}break;
 case 25:if(view>=2)view=view==2?3:2;else{enhanced=!enhanced;view=enhanced?0:1;}break;case 21:editExport(false);break;
 case 23:start(2);break;
 }update();
}
HDC back;HBITMAP bitmap;bool launch=false;wstring snapshot;
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){
 if(editing){
 if(m==WM_LBUTTONDOWN){maskClick(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;}
 if(m==WM_RBUTTONDOWN){maskAction(41);return 0;}
 if(m==WM_KEYDOWN){if(wp==VK_ESCAPE)maskAction(46);else if(wp==VK_RETURN)maskAction(43);else if(wp==VK_BACK||wp==VK_DELETE||(wp=='Z'&&GetKeyState(VK_CONTROL)<0))maskAction(41);return 0;}
 if(m==WM_CLOSE){maskAction(46);return 0;}
 if(m==WM_DROPFILES){DragFinish((HDROP)wp);return 0;}
 if(m==WM_MOUSEWHEEL||m==WM_TIMER)return 0;}
 switch(m){
 case WM_ERASEBKGND:return 1;
 case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize={960,640};return 0;
 case WM_CLOSE:if(busy){restartRequested=false;cancelWork=true;paused=false;return 0;}
 if(!events.empty()&&exported.empty()&&!history.empty()&&!ask(L"本次判定仅在当前窗口保留。确定退出吗？"))return 0;
 DestroyWindow(h);return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 case WM_DROPFILES:{HDROP dr=(HDROP)wp;if(!busy){auto n=DragQueryFileW(dr,0xffffffff,NULL,0);for(UINT k=0;k<n;k++){wchar_t s[32768];DragQueryFileW(dr,k,s,32768);add(s);}fileTop=max(0,int(inputs.size())-3);resetQuery(4);}DragFinish(dr);return 0;}
 case WM_SIZE:if(wp!=SIZE_MINIMIZED&&LOWORD(lp)&&HIWORD(lp)){
 sx=double(LOWORD(lp))/W;sy=double(HIWORD(lp))/H;
 if(searchBox){SendMessageW(searchBox,WM_SETFONT,(WPARAM)uiFont(16),FALSE);
 MoveWindow(searchBox,px(16),py(189),px(224)-px(16),py(217)-py(189),TRUE);}
 InvalidateRect(h,NULL,FALSE);}return 0;
 case WM_COMMAND:if((HWND)lp==searchBox&&HIWORD(wp)==EN_CHANGE&&!busy){wchar_t s[512]={};GetWindowTextW(searchBox,s,512);query=s;refreshList(filter);}return 0;
 case WM_RBUTTONUP:if(!busy&&!editing){int x=int(GET_X_LPARAM(lp)/sx),y=int(GET_Y_LPARAM(lp)/sy);
 if(x>=110&&x<1175&&y>=68&&y<134)sourceMenu(fileTop+(y-68)/22,x,y);
 else if(showFiles&&x>=16&&x<224&&y>=228&&y<678){int k=first+(y-228)/45;if(k<visible.size())sourceMenu(visible[k],x,y);}}return 0;
 case WM_LBUTTONDOWN:{SetFocus(h);int x=int(GET_X_LPARAM(lp)/sx),y=int(GET_Y_LPARAM(lp)/sy);for(auto b:buttons)if(PtInRect(&b.r,{x,y})){action(b.id);break;}return 0;}
 case WM_MOUSEWHEEL:if(!busy){POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(h,&p);int diff=GET_WHEEL_DELTA_WPARAM(wp)/120;if(p.y/sy<142)fileTop=clamp(fileTop-diff,0,max(0,int(inputs.size())-3));else first=clamp(first-diff*3,0,max(0,int(visible.size())-10));update();}return 0;
 case WM_KEYDOWN:if(busy){if(wp==VK_ESCAPE&&!(lp&(1<<30))&&!paused)action(27);return 0;}
 if((lp&(1<<30))&&wp!=VK_LEFT&&wp!=VK_RIGHT)return 0;
 switch(wp){case 'E':action(25);break;case VK_UP:action(14);break;case VK_DOWN:action(18);break;case VK_RETURN:case 'Y':action(15);break;case VK_DELETE:case VK_BACK:case 'N':action(16);break;case 'Z':if(GetKeyState(VK_CONTROL)&0x8000)action(19);break;case VK_SPACE:action(17);break;case 'P':action(11);break;case VK_LEFT:action(10);break;case VK_RIGHT:action(12);break;}return 0;
 case WM_TIMER:{
 if(toastUntil&&GetTickCount64()>=toastUntil){toastUntil=0;update();}
 if(busy){if(wp==2)update();return 0;}
 if(wp==1&&playing&&!visible.empty()&&!showFiles&&!events.empty()){
 auto&v=events[idx].frames;auto now=GetTickCount64();
 for(int step=0;step<8;step++){
 double dt=frame+1<v.size()?v[frame+1].t-v[frame].t:.24;
 auto interval=ULONGLONG(max(1.,round(max(.01,dt)*1000/rates[speed])));
 if(now-lastTime<interval)break;lastTime+=interval;frame=(frame+1)%v.size();update();}
 if(now-lastTime>1500)lastTime=now;}return 0;}
 case WM_APP+101:{
 worker.join();paused=false;EnableWindow(searchBox,TRUE);int task=busy;busy=0;
 if(restartRequested){pending.clear();start(1);return 0;}
 if(task==1&&!cancelWork){events.swap(pending);pending.clear();idx=frame=first=0;showFiles=false;history.clear();resetQuery(0);
 int strong=(int)count_if(events.begin(),events.end(),[](auto&e){return !e.weak&&e.vote!=-2;});
 notice=L"检测完成    优先复检 "+to_wstring(strong)+L"    待辨别 "+to_wstring(visible.size()-strong)+L"    共 "+to_wstring(scanned.load())+L" 帧    "+statsText();}
 if(task==2)notice=L"导出 "+to_wstring(max(0,planned.load()-failed))+L" 段    "+exported.wstring();
 if(task==2&&(failed||cancelWork))exported.clear();if(cancelWork)notice=task==2?L"已停止导出，请检查已输出的文件。":L"已取消扫描";
 if(failed)msg(L"未完成 "+to_wstring(failed)+L" 项。"+errorText+L"\n若为片段导出，请检查输出目录的判定记录。");
 update();return 0;}
 case WM_PAINT:{
 PAINTSTRUCT p;auto dc=BeginPaint(h,&p);RECT r;GetClientRect(h,&r);
 int rw=r.right,rh=r.bottom;
 if(!rw||!rh){EndPaint(h,&p);return 0;}
 static int bw=0,bh=0;
 if(!back)back=CreateCompatibleDC(dc);
 if(bw!=rw||bh!=rh){
 HBITMAP next=CreateCompatibleBitmap(dc,rw,rh);
 if(!next){EndPaint(h,&p);return 0;}
 SelectObject(back,next);if(bitmap)DeleteObject(bitmap);bitmap=next;bw=rw;bh=rh;}
 sx=double(rw)/W;sy=double(rh)/H;paint(back);
 BitBlt(dc,0,0,rw,rh,back,0,0,SRCCOPY);
 if(!editing&&!snapshot.empty()&&!busy&&!events.empty()){ofstream audit(P(snapshot+L".csv"));for(auto&e:events)audit<<e.path.filename().u8string()<<","<<e.mid<<","<<e.weak<<","<<e.frames.size()<<"\n";
 Mat screen(rh,rw,CV_8UC4);BITMAPINFO b={};b.bmiHeader={sizeof(BITMAPINFOHEADER),rw,-rh,1,32,BI_RGB};GetDIBits(back,bitmap,0,rh,screen.data,&b,DIB_RGB_COLORS);Bytes data;cv::imencode(".jpg",screen,data);ofstream(P(snapshot),ios::binary).write((char*)data.data(),data.size());snapshot.clear();}
 EndPaint(h,&p);return 0;}
 }return DefWindowProcW(h,m,wp,lp);
}
