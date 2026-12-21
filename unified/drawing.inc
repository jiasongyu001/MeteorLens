const COLORREF bg=RGB(13,19,29),card=RGB(23,33,47),sub=RGB(155,176,199),fg=RGB(234,241,250),mint=RGB(91,223,190),coral=RGB(255,161,145),softColor=RGB(40,56,77);
int W=1240,H=800;double sx=1,sy=1;
struct Button{RECT r;int id;};vector<Button> buttons;

const COLORREF blue=RGB(137,190,250);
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
void btn(HDC dc,int id,int x,int y,int w,wstring s,COLORREF c=softColor,int height=38){rect(dc,x,y,w,height,c,12);txt(dc,x+2,y,w-4,height,s,15,(c==mint||c==blue||c==coral)?bg:fg,true);buttons.push_back({{x,y,x+w,y+height},id});}
void image(HDC dc,Mat m,int x,int y,int w,int h,double cap=3.0){
 if(m.empty())return;w=px(x+w)-px(x);h=py(y+h)-py(y);x=px(x);y=py(y);double scale=min({cap,double(w)/m.cols,double(h)/m.rows});int a=max(1,int(m.cols*scale)),b=max(1,int(m.rows*scale));Mat t;
 cv::resize(m,t,{a,b},0,0,scale<1?cv::INTER_AREA:cv::INTER_LINEAR);cv::cvtColor(t,t,t.channels()==1?cv::COLOR_GRAY2BGRA:cv::COLOR_BGR2BGRA);
 if(x==px(244)&&y==py(189))photo={x+(w-a)/2,y+(h-b)/2,x+(w-a)/2+a,y+(h-b)/2+b};
 BITMAPINFO info={};info.bmiHeader={sizeof(BITMAPINFOHEADER),a,-b,1,32,BI_RGB};
 SetDIBitsToDevice(dc,x+(w-a)/2,y+(h-b)/2,a,b,0,0,0,b,t.data,&info,DIB_RGB_COLORS);}

int menuOf(vector<wstring> names,int selected,int x,int y){
 HMENU menu=CreatePopupMenu();for(int i=0;i<names.size();i++)AppendMenuW(menu,MF_STRING|(selected==i?MF_CHECKED:0),i+1,names[i].c_str());
 POINT p{LONG(x*sx),LONG(y*sy)};ClientToScreen(win,&p);
 int n=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,win,NULL);DestroyMenu(menu);return n-1;
}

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
