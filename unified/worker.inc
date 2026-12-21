bool wantGPU=true;
double scanSeconds=0;
chrono::steady_clock::time_point started;
#include "verify.h"
wstring scanSpeed(int count,double sec){
 wchar_t txt[96];swprintf_s(txt,L"  %.1f 张/秒  ·  %.1f 秒",count/max(.001,sec),sec);
 return txt;
}
void start(int type,bool include=false){
 resumed=false;started=chrono::steady_clock::now();busy=type;paused=false;stopped=false;finished=false;message.clear();fresh.clear();exported.clear();percent=0;controls();
 note(type==1?L"正在按拍摄时间整理照片…":L"正在复制已保留的照片…");
 job=thread([type,include]{
 auto progress=[](int i,int n){PostMessage(win,WM_APP+1,i,n);};
 try{
 if(type==1){fresh=inventory(dirs);if(fresh.empty())throw wstring(L"该目录没有可读取的 JPG 或 RAW。仅扫描当前层。");
 accel::enabled=wantGPU&&setupGpu();accel::engine.frames=0;
 auto data=scan(fresh,progress);if(!stopped){PostMessage(win,WM_APP+3,0,0);classify(fresh,data);applyMasks(fresh);if(stopped){PostMessage(win,WM_APP+2,0,0);return;}scanSeconds=chrono::duration<double>(chrono::steady_clock::now()-started).count();finished=true;}}
 else {exported=exportTo(rows,dest,include,progress);finished=true;}
 }catch(const wstring&s){message=s;}catch(const std::exception&e){try{message=L"操作中断，请检查原片、磁盘空间或路径权限。\n"+P(e.what()).wstring();}catch(...){message=L"操作中断，请检查目录权限。";}}
 catch(...){message=L"处理失败，原片保持不变。";}
 PostMessage(win,WM_APP+2,0,0);});
}
void done(){
 job.join();int which=busy;busy=0;paused=false;controls();if(restartRequested){restartRequested=false;start(1);return;}
 if(!finished){fresh.clear();note(stopped?L"已停止，保留上次复核记录。":L"任务未完成。");if(!message.empty()&&!stopped)alert(message);return;}
 if(which==1){rows=move(fresh);history.clear();cache.clear();backI=-1;resetFilter();refresh();saveSoon();
 wstring backend=wantGPU?L"已回退 CPU":L"CPU";
 if(accel::engine.frames>0&&accel::engine.live){backend=L"GPU";try{backend=fs::u8path(accel::engine.name).wstring();}catch(...){}}
 int flagged=0,faintCount=0;for(const auto&r:rows)for(auto &line:r.lines){flagged+=line.plane!=0;faintCount+=line.faint;}
 note(backend+scanSpeed(int(rows.size()),scanSeconds)+L"  ·  疑似飞机 "+to_wstring(flagged)+L" 条  ·  暗线补检 "+to_wstring(faintCount)+L" 条");
 if(counts[4])alert(to_wstring(counts[4])+L" 张读取或处理失败，请在左侧选择“读取失败”检查。");}
 else {note(L"导出完成   "+exported.wstring());ShellExecute(win,L"open",exported.c_str(),nullptr,nullptr,SW_SHOWNORMAL);}
}
