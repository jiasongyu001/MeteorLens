HWND searchBox;int fileTop=0,filter=0,view=0;
const COLORREF blue=RGB(137,190,250);
vector<wstring> filters={L"全部候选",L"待判事件",L"已经保留",L"已经排除",L"全部素材",L"优先复检",L"待辨别",L"疑似干扰"},views={L"局部增强",L"局部原色",L"整图定位",L"整图增强"};
vector<int> visible;wstring query;
void rebuild(){
 visible.clear();int count=showFiles?int(inputs.size()):int(events.size());
 for(int n=0;n<count;n++){
 if(!showFiles){auto&e=events[n];if((filter==7)!=(e.vote==-2)||(filter==1&&e.vote)||(filter==2&&e.vote!=1)||(filter==3&&e.vote!=-1)||(filter==5&&e.weak)||(filter==6&&!e.weak))continue;}
 if(query.size()&&!StrStrIW((showFiles?inputs[n]:events[n].path).filename().c_str(),query.c_str()))continue;visible.push_back(n);}
 first=clamp(first,0,max(0,int(visible.size())-10));
}
void go(int n){
 if(events.empty())return;
 if(showFiles){filter=0;showFiles=false;rebuild();}
 if(visible.empty())return;
 auto it=lower_bound(visible.begin(),visible.end(),n);if(it==visible.end())--it;
 toastUntil=0;idx=*it;frame=0;lastTime=GetTickCount64();playing=true;first=clamp(int(it-visible.begin())-4,0,max(0,int(visible.size())-10));update();
}
void refreshList(int f){
 filter=f;showFiles=f==4;first=0;rebuild();if(!showFiles&&!visible.empty())go(visible.front());update();
}
void resetQuery(int f){query.clear();if(searchBox)SetWindowTextW(searchBox,L"");refreshList(f);}
void exact(int n){if(events[n].vote==-2){resetQuery(7);go(n);return;}if(showFiles||!binary_search(visible.begin(),visible.end(),n))resetQuery(0);go(n);}
void moveBy(int step){if(visible.empty())return;int pos=int(lower_bound(visible.begin(),visible.end(),idx)-visible.begin());go(visible[clamp(pos+step,0,int(visible.size())-1)]);}
void vote(int v){if(events.empty()||visible.empty())return;history.push_back({idx,events[idx].vote});events[idx].vote=v;exported.clear();int next=idx+1;rebuild();go(next);update();}
int menuOf(vector<wstring> names,int selected,int x,int y){
 HMENU menu=CreatePopupMenu();for(int i=0;i<names.size();i++)AppendMenuW(menu,MF_STRING|(selected==i?MF_CHECKED:0),i+1,names[i].c_str());
 POINT p{LONG(x*sx),LONG(y*sy)};ClientToScreen(win,&p);
 int n=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,win,NULL);DestroyMenu(menu);return n-1;
}
