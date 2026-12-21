#define wWinMain normalMain
#include "main.cpp"
#undef wWinMain
void captureView(const char* name){
 auto dc=GetDC(NULL);auto mem=CreateCompatibleDC(dc);auto bm=CreateCompatibleBitmap(dc,W,H);auto old=SelectObject(mem,bm);
 if(videoMode)film::paint(mem);else paint(mem);
 SelectObject(mem,old);Mat screen(H,W,CV_8UC4);BITMAPINFO b={};b.bmiHeader={sizeof(BITMAPINFOHEADER),W,-H,1,32,BI_RGB};GetDIBits(mem,bm,0,H,screen.data,&b,DIB_RGB_COLORS);vector<uchar> data;cv::imencode(".jpg",screen,data);ofstream(name,ios::binary).write((char*)data.data(),data.size());DeleteObject(bm);DeleteDC(mem);ReleaseDC(NULL,dc);
}
void click(int x,int y=32){SendMessageW(win,WM_LBUTTONDOWN,0,MAKELPARAM(x,y));}
void waitDone(){MSG m;while(busy||film::busy){if(GetMessage(&m,NULL,0,0)<=0)exit(8);DispatchMessage(&m);}}
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int){
 SetProcessDPIAware();CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);InitCommonControls();cv::setNumThreads(1);
 WNDCLASS wc{};wc.lpfnWndProc=unified;wc.hInstance=hi;wc.lpszClassName=L"TestLens";RegisterClass(&wc);
 win=CreateWindow(wc.lpszClassName,L"test",WS_POPUP,0,0,W,H,NULL,NULL,hi,NULL);
 searchBox=CreateWindowW(L"EDIT",L"",WS_CHILD,0,0,100,30,win,NULL,hi,NULL);
 film::searchBox=CreateWindowW(L"EDIT",L"",WS_CHILD,0,0,100,30,win,NULL,hi,NULL);
 SendMessage(win,WM_SIZE,0,MAKELPARAM(W,H));

 film::home=embedded::runtime();
 auto root=fs::absolute(L"unified/test")/to_wstring(GetTickCount64());fs::create_directories(root);
 ofstream log("unified/litecheck.txt");
 for(auto name:{L"C0002.mp4",L"C0021-1.mp4",L"C0023-1.mp4"}){
 auto p=P(LR"(fixtures\videos)")/name;
 for(auto dir:{fs::absolute(L"unified/dist"),embedded::runtime()}){
 film::home=dir;film::scanned=0;vector<film::Event> events;
 if(!film::scanFile(p,events,false))return 1;
 log<<p.filename().string()<<" "<<dir.filename().string()<<" frames="<<film::scanned.load()<<" events="<<events.size()<<" visible="<<count_if(events.begin(),events.end(),[](auto&e){return e.vote!=-2;})<<endl;
 ofstream out(root/(dir.filename().wstring()+name+L".csv"));for(auto&e:events)out<<e.start<<","<<e.end<<","<<e.mid<<","<<e.box<<","<<e.vote<<","<<e.weak<<endl;
 if(dir.filename()==L"dist")continue;
 double begin=0;for(auto&e:events)if(e.vote!=-2){begin=max(0.,e.start-.5);break;}
 film::Segment seg{p,begin,begin+1.5,{}};
 for(int j:{0,1}){film::ExportOptions o;o.mode=j;if(j){o.res=4;o.depth=1;}
 auto dest=root/(to_wstring(j)+name);if(!film::renderSegment(seg,dest,o)||!fs::file_size(dest))return 2;}
 log<<"exports ok"<<endl;
 }}
 log<<root.string()<<endl;return 0;}
