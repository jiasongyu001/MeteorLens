#define wWinMain videoMain
#include "video.cpp"
#undef wWinMain
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int){
 cv::setNumThreads(2);home=embedded::runtime();
 win=CreateWindowW(L"STATIC",L"",0,0,0,W,H,NULL,NULL,hi,NULL);
 searchBox=CreateWindowW(L"EDIT",L"",WS_CHILD,0,0,100,30,win,NULL,hi,NULL);
 P p=LR"(fixtures\videos\C0021-1.mp4)";
 add(p);if(!scanFile(p,events,false)||scanned!=210)return 1;
 stable_sort(events.begin(),events.end(),reviewOrder);refreshList(0);
 if(visible.size()!=1)return 2;
 int k=idx;action(15);if(events[k].vote!=1)return 3;
 auto cuts=plan(options);if(cuts.size()!=1)return 4;
 action(19);if(events[k].vote)return 5;
 action(16);if(events[k].vote!=-1)return 6;
 auto root=fs::absolute(L"standalone200/test")/to_wstring(GetTickCount64());fs::create_directories(root);
 for(int m:{0,1}){options.mode=m;if(m)options.res=4;auto f=root/(to_wstring(m)+L".mp4");if(!renderSegment(cuts.front(),f,options)||!fs::file_size(f))return 7;}
 return 0;}
