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
 session=fs::absolute(L"unified/test/current.json");film::home=fs::absolute(L"unified/dist");
 appendPhotos({fs::absolute(L"v131/roof5")});wantGPU=false;start(1);click(143);
 if(!videoMode)return 1;
 film::add(LR"(fixtures\videos\C0021-1.mp4)");film::start(1);click(50);waitDone();
 ofstream log("unified/check.txt");log<<rows.size()<<" photos "<<film::scanned.load()<<" frames "<<film::events.size()<<" events "<<film::visible.size()<<" visible"<<endl;
 if(videoMode||current<0||rows.size()!=5||film::scanned==0)return 2;
 captureView("unified/photo.jpg");auto i=current;click(465,730);if(status(rows[i])!=2)return 3;
 click(140);captureView("unified/movie.jpg");if(film::visible.empty())return 4;
 auto k=film::idx;click(468,730);if(film::events[k].vote!=1)return 5;
 click(50);captureView("unified/kept.jpg");click(905,730);if(status(rows[i])!=1||film::events[k].vote!=1)return 6;
 click(140);film::action(19);if(film::events[k].vote)return 7;
 click(50);auto sample=rows[i].lines[track];rows[i].lines.push_back(sample);
 int other=(i+1)%int(rows.size());rows[other].lines={sample};refresh(i,0);
 command(12);if(current!=i||track!=int(rows[i].lines.size())-1)return 10;
 command(16);command(13);if(current!=i||track!=int(rows[i].lines.size())-1)return 11;
 command(16);resetFilter(1);refresh(i,0);command(12);if(current!=i||track!=int(rows[i].lines.size())-1)return 12;command(13);if(current!=other||status(rows[i])!=2)return 13;
 log<<"ok";return 0;
}
