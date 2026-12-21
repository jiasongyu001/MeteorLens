void removeIcon(HDC dc,int y){
 static Mat icon;int n=max(11,min(px(17),py(17)));
 if(icon.cols!=n){
 icon.create(n,n,CV_8UC4);
 auto blend=[](double a,double b,double t){return a+(b-a)*clamp(t,0.,1.);};
 for(int j=0;j<n;j++)for(int i=0;i<n;i++){
 double u=abs(2*i+1-n)*.5,v=abs(2*j+1-n)*.5;
 double r=n*.20,edge=n*.5-r;
 double cover=r+.5-hypot(max(0.,u-edge),max(0.,v-edge));
 double cap=n*.208;
 double ink=.5+n*.053-hypot(max(0.,u+v-2*cap),u-v)/sqrt(2.);
 auto ch=[&](int bgc,int red){return uchar(lround(blend(bgc,blend(red,255,ink),cover)));};
 icon.at<cv::Vec4b>(j,i)={ch(GetBValue(card),79),ch(GetGValue(card),70),ch(GetRValue(card),230),255};
 }}
 BITMAPINFO info={};info.bmiHeader={sizeof(BITMAPINFOHEADER),n,-n,1,32,BI_RGB};
 SetDIBitsToDevice(dc,px(127)-n/2,py(y+11)-n/2,n,n,0,0,0,n,icon.data,&info,DIB_RGB_COLORS);
}
void paint(HDC d){
 buttons.clear();SetBkMode(d,TRANSPARENT);rect(d,0,0,W,H,bg,0);if(editing){paintMask(d);return;}
 btn(d,901,14,16,83,L"照片模式",soft,34);btn(d,902,101,16,83,L"视频模式",mint,34);
 auto b=[&](int id,int x,int w,wstring s,COLORREF c=RGB(40,56,77)){btn(d,id,x,16,w,s,c,34);};
 b(1,197,145,L"选择视频/文件夹");b(4,352,96,L"清空目录");b(5,458,96,sensitive?L"灵敏检测  ▾":L"标准检测  ▾");
 b(8,604,104,busy==1&&(paused||resumed)?L"从头开始":L"开始扫描",mint);
 b(27,720,104,busy==2?L"取消导出":paused?L"继续":L"停止");
 b(21,977,110,L"导出设置");b(23,1096,128,L"导出已保留",blue);
 txt(d,16,68,94,32,L"素材  "+to_wstring(inputs.size()),16,mint);
 rect(d,110,66,1114,72,card);
 if(inputs.empty())txt(d,122,72,1066,56,L"选择视频或文件夹，或直接拖入此处",15,sub);
 for(int k=0;k<3&&k+fileTop<inputs.size();k++){
 int y=68+k*22;
 txt(d,145,y,1028,22,inputs[k+fileTop].wstring(),14,fg);
 if(!busy){removeIcon(d,y);buttons.push_back({{114,y,140,y+22},50+k});}}
 if(inputs.size()>3){btn(d,31,1184,69,29,L"↑",soft,31);btn(d,32,1184,102,29,L"↓",soft,31);}
 btn(d,28,16,149,136,filters[filter]+L"   ▾",soft,32);btn(d,29,160,149,64,L"帮助",soft,32);
 rect(d,16,189,208,28,card);txt(d,23,189,193,28,query.empty()?L"搜索文件名":query,14,sub);
 rect(d,16,227,208,453,card);
 for(int k=0;k<10&&first+k<visible.size();k++){
 int i=visible[first+k],y=228+45*k;
 if(showFiles){txt(d,25,y,189,23,inputs[i].filename(),15);txt(d,25,y+21,189,20,inputs[i].parent_path(),12,sub);}
 else{auto&e=events[i];if(i==idx)rect(d,18,y,204,44,RGB(37,69,81));
 txt(d,25,y,134,21,tmstr(e.mid),15);
 txt(d,25,y+20,127,21,e.path.filename(),13,sub);
 txt(d,160,y,58,21,status(e.vote),14,e.vote>0?mint:e.vote<0?coral:sub,true);
 txt(d,145,y+20,76,20,e.vote==-2?e.reason:e.weak?L"待辨别":L"优先复检",12,e.weak?sub:mint,true);}
 buttons.push_back({{16,y,224,y+44},1000+i});}
 if(visible.empty())txt(d,20,235,200,42,busy?L"处理中":L"暂无匹配结果",15,sub,true);
 if(visible.size()>10)rect(d,220,229+int(440.*first/visible.size()),3,int(4400./visible.size()),mint);
 bool active=!busy&&!showFiles&&!events.empty()&&idx>=0&&idx<events.size()&&!visible.empty();
 wstring title=L"视频复核";if(active){auto&e=events[idx];title=e.path.filename().wstring()+L"   ·   "+status(e.vote)+L"   "+to_wstring(lower_bound(visible.begin(),visible.end(),idx)-visible.begin()+1)+L"/"+to_wstring(visible.size())+L"   "+tmstr(e.frames[frame].t);}
 if(active&&events[idx].vote==-2)title+=L"  "+events[idx].reason;txt(d,244,146,580,37,title,16,fg);
 btn(d,30,846,148,125,views[view]+L"  ▾",soft,34);
 btn(d,40,993,148,231,!exclusions.empty()?L"绘制地面蒙版  ·  "+to_wstring(exclusions.size()):wstring(L"绘制地面蒙版"),soft,34);
 const COLORREF black=RGB(6,11,18);
 rect(d,244,189,737,491,black);
 int side=993;
 txt(d,side,186,231,25,view>=2?(enhanced?L"局部增强":L"局部原色"):L"整图定位",15,sub);
 txt(d,side,436,231,25,L"轨迹累积",15,sub);
 rect(d,side,213,231,218,black);rect(d,side,464,231,216,black);
 if(busy){int i=currentFile.load();txt(d,255,303,713,51,cancelWork?L"正在停止":busy==2?L"导出片段中":paused?L"扫描已停止，点击继续或从头开始":L"逐帧扫描中",25,mint,true);
 txt(d,255,365,713,36,to_wstring(i)+L" / "+to_wstring(busy==1?inputs.size():planned.load())+(busy==1?L"    "+tmstr(secondsDone.load()):L""),17,fg,true);
 if(busy==1){txt(d,255,409,713,35,L"已读 "+to_wstring(scanned.load())+L" 帧    候选 "+to_wstring(candidates.load())+L"    "+statsText(),16,sub,true);
 if(i>0)txt(d,255,450,713,32,inputs[i-1].filename(),15,sub,true);}}
 else if(!active)txt(d,255,314,713,164,showFiles&&!events.empty()?L"切换到「全部候选」继续复检":events.empty()?L"选择素材文件夹后开始扫描":L"当前筛选下无事件，可切换至疑似干扰",20,sub,true);
 else{
 auto&e=events[idx];auto&f=e.frames[frame];Mat a=cv::imdecode(*f.jpg,cv::IMREAD_COLOR);
 int size=min({max(288,max(e.box.width,e.box.height)*2),a.cols,a.rows});
 cv::Rect crop(clamp(e.box.x+e.box.width/2-size/2,0,a.cols-size),clamp(e.box.y+e.box.height/2-size/2,0,a.rows-size),size,size);
 Mat local=a(crop).clone(),stack;e.stack(crop).convertTo(stack,CV_8U,3.);
 if(enhanced)local.convertTo(local,CV_8U,1.85,5);
 if(view==3)a.convertTo(a,CV_8U,1.85,5);
 if(rings){
 cv::Point center=(e.box.tl()+e.box.br())*.5;
 int radius=int(hypot(e.box.width,e.box.height)*.58+8);
 cv::circle(a,center,radius,{255,255,255},1,cv::LINE_AA);
 cv::circle(local,center-crop.tl(),radius,{255,255,255},1,cv::LINE_AA);
 }
 image(d,view>=2?a:local,244,189,737,491,3.0);image(d,view>=2?local:a,side,213,231,218);image(d,stack,side,464,231,216);
 rect(d,244,678,737,3,soft);rect(d,244,678,int(737.*(frame+1)/e.frames.size()),3,mint);
 buttons.push_back({{side,213,1224,431},33});}
 if(active&&toastUntil>GetTickCount64()){
 rect(d,488,405,248,59,soft,18);txt(d,488,405,248,59,L"已经是最后一条",20,RGB(255,255,255),true);}
 btn(d,39,846,199,125,rings?L"定位白圈  开":L"定位白圈  关",rings?mint:soft,32);
 if(active){btn(d,13,846,634,125,rateNames[speed]+L"  ▾",soft,34);
 buttons.push_back({{244,189,981,630},11});}
 int x=(W-710)/2,ww[]={110,168,168,112,120},ids[]={14,15,16,18,19};wstring labels[]={L"上一条  ↑",L"是流星  Enter / Y",L"假轨迹  Delete / N",L"下一条  ↓",L"撤销  Ctrl+Z"};
 for(int i=0;i<5;i++){btn(d,ids[i],x,710,ww[i],labels[i],i==1?mint:i==2?coral:soft,44);x+=ww[i]+8;}
 int hidden=int(count_if(events.begin(),events.end(),[](auto&e){return e.vote==-2;}));int yes=kept(),no=int(count_if(events.begin(),events.end(),[](auto&e){return e.vote==-1;}));
 txt(d,16,760,550,37,L"素材 "+to_wstring(inputs.size())+L"    候选 "+to_wstring(events.size()-hidden)+L"    待判 "+to_wstring(events.size()-yes-no-hidden)+L"    保留 "+to_wstring(yes)+L"    排除 "+to_wstring(no)+L"    干扰 "+to_wstring(hidden),15,mint);
 txt(d,568,760,656,37,notice,14,sub);
}
#include "actions.h"




