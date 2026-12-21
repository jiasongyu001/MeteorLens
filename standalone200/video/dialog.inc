struct ExportDialog{
 bool exporting,ready=false;
 HFONT font=nullptr;HBRUSH brush=CreateSolidBrush(card);
 ~ExportDialog(){if(font)DeleteObject(font);DeleteObject(brush);}
 bool read(HWND h,ExportOptions& o){
 for(int i=0;i<2;i++){
 wchar_t buf[40]={};GetDlgItemTextW(h,101+i,buf,40);wstring t=buf;
 if(t.empty()||t.find_first_not_of(L"0123456789.")!=wstring::npos)return false;
 auto dot=t.find(L'.');if(dot!=wstring::npos&&t.size()-dot>4)return false;
 wchar_t*end;double v=wcstod(buf,&end);if(end==buf||*end||v>3600)return false;
 (i?o.after:o.before)=v;}
 o.merge=IsDlgButtonChecked(h,103)==BST_CHECKED;
 int *fields[]={&o.res,&o.fps,&o.quality,&o.audio,&o.depth,&o.container};
 for(int i=0;i<6;i++)*fields[i]=(int)SendDlgItemMessageW(h,111+i,CB_GETCURSEL,0,0);
 o.mode=o.res||o.fps||o.depth||o.quality;
 return true;
 }
 void refresh(HWND h){
 if(!ready)return;
 auto value=[&](int id){return SendDlgItemMessageW(h,id,CB_GETCURSEL,0,0);};
 bool enc=value(111)||value(112)||value(113)||value(115);
 SetDlgItemTextW(h,120,enc?L"视频重新编码为 H.264，自动画质为 CRF 16。自动封装为 MP4，长边限制不放大。":value(114)||value(116)?L"视频不转码，按所选音频和封装输出。片头可能提前到关键帧。":L"沿用各原片的格式，视频和音频不转码。片头可能提前到关键帧。");
 ExportOptions tmp;bool valid=read(h,tmp);EnableWindow(GetDlgItem(h,IDOK),valid);
 wstring tip=valid?L"已保留 "+to_wstring(kept())+L" 个事件    →    输出 "+to_wstring(plan(tmp).size())+L" 个视频":L"请输入 0 至 3600 秒，最多三位小数";
 SetDlgItemTextW(h,121,tip.c_str());
 }
 void init(HWND h){
 RECT r;GetWindowRect(win,&r);MONITORINFO mi={sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
 auto a=mi.rcWork;double scale=min({max(1.,min(sx,sy)*.87),(a.bottom-a.top-70)/510.,(a.right-a.left-30)/660.});
 auto u=[&](int x){return int(lround(x*scale));};
 RECT sz{0,0,u(660),u(510)};AdjustWindowRectEx(&sz,GetWindowLongW(h,GWL_STYLE),FALSE,GetWindowLongW(h,GWL_EXSTYLE));
 int w=sz.right-sz.left,b=sz.bottom-sz.top;
 SetWindowPos(h,0,clamp(int((r.left+r.right-w)/2),int(a.left),max(int(a.left),int(a.right-w))),clamp(int((r.top+r.bottom-b)/2),int(a.top),max(int(a.top),int(a.bottom-b))),w,b,SWP_NOZORDER);
 SetWindowTextW(h,L"MeteorLens Video   ·   导出设置");
 font=CreateFontW(-u(15),0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
 auto add=[&](LPCWSTR cl,wstring t,int id,int x,int y,int w,int ht,DWORD style=0){
 HWND q=CreateWindowExW(0,cl,t.c_str(),WS_CHILD|WS_VISIBLE|style,u(x),u(y),u(w),u(ht),h,(HMENU)(INT_PTR)id,GetModuleHandleW(0),0);
 SendMessageW(q,WM_SETFONT,(WPARAM)font,FALSE);return q;};
 auto label=[&](wstring t,int x,int y,int wd=110){add(L"STATIC",t,-1,x,y,wd,27,SS_CENTERIMAGE);};
 auto combo=[&](int id,int x,int y,int wd,vector<wstring> items,int sel){
 HWND c=add(L"COMBOBOX",L"",id,x,y,wd,260,CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP);
 for(auto&t:items)SendMessageW(c,CB_ADDSTRING,0,(LPARAM)t.c_str());SendMessageW(c,CB_SETCURSEL,sel,0);};
 add(L"BUTTON",L"原画质",126,506,117,128,36,WS_TABSTOP|BS_OWNERDRAW);
 add(L"STATIC",L"",120,24,114,466,58);
 label(L"流星前（秒）",24,24);label(L"流星后（秒）",346,24);
 for(int i=0;i<2;i++){auto q=add(L"EDIT",secondsLabel(i?options.after:options.before),101+i,132+i*322,24,180,28,WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL);SendMessageW(q,EM_SETLIMITTEXT,12,0);}
 add(L"BUTTON",L"",103,24,67,23,28,BS_AUTOCHECKBOX|WS_TABSTOP);
 add(L"STATIC",L"合并同一视频中时间重叠的片段",104,49,67,550,28,SS_CENTERIMAGE|SS_NOTIFY);
 CheckDlgButton(h,103,options.merge?BST_CHECKED:BST_UNCHECKED);
 label(L"分辨率",24,201);combo(111,132,201,180,{L"原分辨率",L"长边 3840",L"长边 2560",L"长边 1920",L"长边 1280"},options.res);
 label(L"帧率",346,201);combo(112,454,201,180,{L"原帧率",L"5 fps",L"10 fps",L"15 fps",L"24 fps",L"25 fps",L"30 fps",L"50 fps",L"60 fps"},options.fps);
 label(L"画质",24,250);combo(113,132,250,180,{L"自动",L"极高  CRF 14",L"高  CRF 16",L"标准  CRF 20",L"小体积  CRF 24"},options.quality);
 label(L"位深",346,250);combo(115,454,250,180,{L"自动匹配",L"8 bit",L"10 bit"},options.depth);
 label(L"封装格式",24,299);combo(116,132,299,180,{L"自动",L"MP4",L"MOV",L"MKV"},options.container);
 label(L"音频",346,299);combo(114,454,299,180,{L"原音频",L"AAC 192 kbps",L"AAC 128 kbps",L"无音频"},options.audio);
 add(L"STATIC",L"",121,24,353,612,32,SS_CENTERIMAGE);
 add(L"STATIC",L"输出位置    "+(output.empty()?wstring(L"尚未选择"):output.wstring()),122,24,394,474,30,SS_PATHELLIPSIS|SS_NOPREFIX);
 add(L"BUTTON",L"更改位置",125,506,391,128,34,WS_TABSTOP|BS_OWNERDRAW);
 add(L"BUTTON",L"取消",IDCANCEL,352,448,122,40,WS_TABSTOP|BS_OWNERDRAW);
 add(L"BUTTON",exporting?L"开始导出":L"保存设置",IDOK,486,448,148,40,WS_TABSTOP|BS_OWNERDRAW);
 ready=true;refresh(h);
 }
};
INT_PTR CALLBACK exportProc(HWND h,UINT m,WPARAM w,LPARAM l){
 auto p=(ExportDialog*)GetWindowLongPtrW(h,DWLP_USER);
 if(m==WM_INITDIALOG){p=(ExportDialog*)l;SetWindowLongPtrW(h,DWLP_USER,l);p->init(h);SetFocus(GetDlgItem(h,101));return FALSE;}
 if(!p)return FALSE;
 if(m==WM_CTLCOLORDLG||m==WM_CTLCOLORSTATIC||m==WM_CTLCOLORBTN){
 auto dc=(HDC)w;int id=GetDlgCtrlID((HWND)l);SetBkColor(dc,card);SetTextColor(dc,id==121?mint:id==120||id==122?sub:fg);return (INT_PTR)p->brush;}
 if(m==WM_DRAWITEM){auto q=(DRAWITEMSTRUCT*)l;if(q->CtlType!=ODT_BUTTON)return FALSE;
 bool ok=(q->CtlID==IDOK||q->CtlID==126)&&!(q->itemState&ODS_DISABLED);auto dc=q->hDC;RECT r=q->rcItem;
 auto br=CreateSolidBrush(ok?mint:soft);FillRect(dc,&r,br);DeleteObject(br);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,ok?bg:fg);
 wchar_t title[40];GetWindowTextW(q->hwndItem,title,40);DrawTextW(dc,title,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);if(q->itemState&ODS_FOCUS)DrawFocusRect(dc,&r);return TRUE;}
 if(m==WM_CLOSE){EndDialog(h,IDCANCEL);return TRUE;}
 if(m==WM_COMMAND){
 if(LOWORD(w)==126){
 for(int i=111;i<=116;++i)SendDlgItemMessageW(h,i,CB_SETCURSEL,0,0);p->refresh(h);return TRUE;}
 if(HIWORD(w)==CBN_SELCHANGE&&p->ready){
 auto get=[&](int i){return SendDlgItemMessageW(h,i,CB_GETCURSEL,0,0);};
 if(LOWORD(w)!=113&&(get(111)||get(112)||get(115))&&!get(113))SendDlgItemMessageW(h,113,CB_SETCURSEL,2,0);
 }
 if(LOWORD(w)==125){choose(3,h);SetDlgItemTextW(h,122,(L"输出位置    "+output.wstring()).c_str());return TRUE;}
 if(LOWORD(w)==104){SendDlgItemMessageW(h,103,BM_CLICK,0,0);return TRUE;}
 if(LOWORD(w)==IDCANCEL){EndDialog(h,IDCANCEL);return TRUE;}
 if(LOWORD(w)==IDOK){ExportOptions tmp;if(p->read(h,tmp)){options=tmp;EndDialog(h,IDOK);}return TRUE;}
 if(HIWORD(w)==CBN_SELCHANGE||HIWORD(w)==EN_CHANGE||LOWORD(w)==103)p->refresh(h);}
 return FALSE;
}
bool editExport(bool exporting){
 struct alignas(4) Blank{DLGTEMPLATE d;WORD menu,cls,title;} b{};
 b.d.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;b.d.cx=320;b.d.cy=260;
 ExportDialog state{exporting};bool prev=playing;playing=false;
 auto ret=DialogBoxIndirectParamW(GetModuleHandleW(NULL),&b.d,win,exportProc,(LPARAM)&state);
 playing=prev;lastTime=GetTickCount64();if(ret<0)msg(L"无法打开导出设置。");return ret==IDOK;
}
