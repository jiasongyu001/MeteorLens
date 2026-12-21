#define wWinMain appMain
#include "photo.cpp"
#undef wWinMain
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int){
 SetProcessDPIAware();cv::setNumThreads(1);win=CreateWindowW(L"STATIC",L"",0,0,0,W,H,NULL,NULL,hi,NULL);searchBox=CreateWindowW(L"EDIT",L"",WS_CHILD,0,0,100,30,win,NULL,hi,NULL);
 auto root=fs::absolute(L"v131/roof5");session=fs::absolute(L"standalone200/test/current.json");fs::create_directories(session.parent_path());
 appendPhotos({root/L"1_DSC5235.jpg",root});wantGPU=false;start(1);command(20);if(!paused)return 10;command(20);job.join();busy=0;if(!finished||fresh.size()!=5)return 1;
 rows=move(fresh);resetFilter();refresh();if(current<0)return 2;
 note(L"复核测试");auto dc=GetDC(NULL);auto mem=CreateCompatibleDC(dc);auto bm=CreateCompatibleBitmap(dc,W,H);auto old=SelectObject(mem,bm);paint(mem);SelectObject(mem,old);Mat screen(H,W,CV_8UC4);BITMAPINFO b={};b.bmiHeader={sizeof(BITMAPINFOHEADER),W,-H,1,32,BI_RGB};GetDIBits(mem,bm,0,H,screen.data,&b,DIB_RGB_COLORS);vector<uchar> data;cv::imencode(".jpg",screen,data);ofstream("standalone200/ui.jpg",ios::binary).write((char*)data.data(),data.size());
 auto i=current,j=track;command(13);command(16);if(current!=i||track!=j||rows[i].lines[j].vote)return 3;
 command(12);if(status(rows[i])!=2)return 4;removeSource(0);if(rows.size()!=5||history.empty())return 5;
 auto result=exportTo(rows,session.parent_path(),false,[](int,int){});if(!fs::exists(result/rows[i].files[0].filename()))return 6;
 command(16);if(status(rows[i])!=1)return 7;command(39);if(rings)return 8;
 return save()?0:9;
}
