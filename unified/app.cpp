#include "review.h"
#include "folders.h"
#include <windowsx.h>
#include <shellapi.h>
#include <shlwapi.h>
#pragma comment(lib,"shlwapi.lib")
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#pragma comment(linker,"/SUBSYSTEM:WINDOWS,6.01")
HWND win,searchBox;RECT photo{};
wstring hint=L"选择照片或文件夹，也可直接拖入。",message;
wstring labels[]={L"无候选",L"待判",L"保留",L"排除",L"读取失败"};
vector<wstring> modes={L"精简候选",L"标准检测",L"深度找回",L"全部线索"},filters={L"全部候选",L"待判照片",L"已经保留",L"已经排除",L"全部素材",L"读取失败"},views={L"局部增强",L"局部原色",L"整图定位",L"整图增强"};
vector<int> ids;int counts[5]{},busy=0,percent=0,first=0,fileTop=0;
thread job;Rows fresh;P exported;bool finished=false,restartRequested=false,resumed=false,rings=true;int backI=-1,backJ=-1;
ULONGLONG toastUntil=0;map<int,Mat> cache;Mat pics[3];
wstring str(HWND h){wchar_t s[1024]{};GetWindowText(h,s,1024);return s;}
void update(){InvalidateRect(win,nullptr,FALSE);}
void note(wstring s){hint=s;update();}
void alert(wstring s){MessageBox(win,s.c_str(),L"星迹  ·  MeteorLens",MB_ICONINFORMATION);}
void msg(wstring s){alert(s);}
bool ask(wstring s){return MessageBox(win,s.c_str(),L"星迹",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES;}
void saveSoon(){SetTimer(win,12,450,nullptr);}
void controls(){EnableWindow(searchBox,!busy);SetFocus(win);update();}
bool folder(const P&p){error_code ec;return fs::is_directory(p,ec);}
void appendPhotos(const vector<P>&paths){
 for(auto p:paths){
 error_code ec;if(!folder(p)&&(!supported(p)||!fs::is_regular_file(p,ec)))continue;
 p=p.lexically_normal();
 if(!folder(p)&&any_of(dirs.begin(),dirs.end(),[&](auto&q){return folder(q)?lower(q)==lower(p.parent_path()):stemKey(q)==stemKey(p);}))continue;
 appendFolders(dirs,{p});}
 fileTop=max(0,int(dirs.size())-3);saveSoon();update();}
#include "picker.inc"
#include "drawing.inc"
#include "reviewui.inc"
#include "mask.inc"
void applyMasks(Rows&batch){
 if(exclusions.empty())return;
 map<wstring,Mat> masks;for(auto&[p,polys]:exclusions)masks[folder(p)?lower(p):stemKey(p)]=raster(polys,{1152,768});
 for(auto&r:batch){checkpoint();if(stopped)return;auto f=r.files.front();auto it=masks.find(stemKey(f));if(it==masks.end())it=masks.find(lower(f.parent_path()));if(it==masks.end())continue;
 auto &m=it->second;r.lines.erase(remove_if(r.lines.begin(),r.lines.end(),[&](auto&l){
 int blocked=0;for(int i=0;i<=20;i++)blocked+=m.at<uchar>(clamp((l.y*(20-i)+l.v*i)/20,0,767),clamp((l.x*(20-i)+l.u*i)/20,0,1151))!=0;return blocked>=11;}),r.lines.end());}}
#include "worker.inc"
#include "layout.inc"
#include "actions.inc"
#include "window.inc"
