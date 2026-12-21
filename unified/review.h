#include "rank.h"
int mode=1;
bool visible(Line l){return l.mode<=mode||l.vote;}
int status(const Row&r){
 if(r.error)return 4;int s=0;
 for(auto l:r.lines)if(visible(l)){if(l.vote>0)return 2;if(!l.vote)s=1;else if(!s)s=3;}
 return s;
}
P exportTo(const Rows&rows,P dir,bool pending,function<void(int,int)> progress){
 int count=0;uintmax_t size=0;
 for(auto &r:rows)if(status(r)==2||(pending&&status(r)==1)){count++;for(auto &f:r.files)size+=fs::file_size(f);}
 if(!count)throw wstring(L"还没有可导出的照片。");
 if(fs::space(dir).available<size)throw wstring(L"输出位置的剩余空间不足。");
 SYSTEMTIME t;GetLocalTime(&t);wchar_t name[96];swprintf_s(name,L"流星精选_%04d%02d%02d_%02d%02d%02d_%03d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
 P dest=dir/name,stage=dest.wstring()+L".未完成";if(fs::exists(dest)||!fs::create_directory(stage))throw wstring(L"请稍后重新导出，目录重名。");
 set<wstring> used;int done=0;
 for(auto &r:rows)if(status(r)==2||(pending&&status(r)==1)){
 if(stopped)throw wstring(L"已停止，部分副本留在未完成目录。");
 wstring base=r.files[0].stem(),s=base;int index=1;
 while(!used.insert(lower(s)).second)s=base+L"_"+to_wstring(++index);
 for(auto &f:r.files){P target=stage/(s+f.extension().wstring());
 if(!CopyFileW(f.c_str(),target.c_str(),TRUE)||fs::file_size(target)!=fs::file_size(f))throw wstring(L"复制失败，已停止。请检查空间与权限。\n")+f.wstring();}
 if(!jpg(r.files[0])){
 Mat a=readImage(r,false);vector<uchar> buf;
 if(a.empty()||!cv::imencode(".jpg",a,buf,{1,96}))throw wstring(L"无法转换 RAW 文件\n")+r.files[0].wstring();
 P path=stage/(s+L".JPG");HANDLE file=CreateFile(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,0,nullptr);
 if(file==INVALID_HANDLE_VALUE)throw wstring(L"无法创建 JPG 副本。");
 DWORD bytes=0;bool ok=WriteFile(file,buf.data(),DWORD(buf.size()),&bytes,nullptr);CloseHandle(file);
 if(!ok||bytes!=buf.size())throw wstring(L"写入 JPG 失败。");}
 progress(++done,count);}
 if(!MoveFile(stage.c_str(),dest.c_str()))throw wstring(L"副本已写入，请检查未完成目录。\n")+stage.wstring();return dest;
}
Rows rows;vector<P> dirs;P dest,session;
int current=-1,track=-1,filter=0,view=0;
bool zoom=false;
struct Step{int i,j,v;};vector<Step> history;
bool save(){
 try{P temp=session.wstring()+L".tmp";fs::create_directories(session.parent_path());
 ofstream out(temp,ios::binary);out<<J{dirs,dest,rows,mode,current,track};out.close();
 return out&&MoveFileEx(temp.c_str(),session.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
 }catch(...){return false;}
}
void restore(){
 wchar_t path[32768];GetEnvironmentVariable(L"LOCALAPPDATA",path,32768);session=P(path)/L"MeteorLensUnified200"/L"current.json";
 ifstream in(session);if(!in){in.clear();in.open(P(path)/L"MeteorLensFlight140"/L"current.json");}if(!in)return;
 try{J a;in>>a;dirs=a.at(0).get<vector<P>>();dest=a.at(1).get<P>();rows=a.at(2).get<Rows>();mode=a.at(3);current=a.at(4);track=a.at(5);
 for(auto&r:rows)if(r.files.empty())throw 0;
 if(mode<0||mode>3)throw 0;
 if(current<0||current>=int(rows.size()))current=rows.empty()?-1:0;
 if(current>=0&&(status(rows[current])==0||status(rows[current])==4))filter=4;
 }catch(...){rows.clear();dirs.clear();current=track=-1;mode=1;MessageBox(nullptr,L"上次的复核记录无法读取。",L"星迹",MB_ICONWARNING);}
}


