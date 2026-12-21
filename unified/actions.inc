vector<P> choose(bool input){
 IFileOpenDialog *dlg=nullptr;vector<P> paths;
 if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg))))return paths;
 dlg->SetOptions(FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_NOCHANGEDIR|(input?FOS_ALLOWMULTISELECT:0));
 dlg->SetTitle(input?L"选择素材文件夹（按 Ctrl 或 Shift 多选，可重复添加）":L"选择输出位置");
 IShellItemArray *items=nullptr;
 if(SUCCEEDED(dlg->Show(win))&&SUCCEEDED(dlg->GetResults(&items))){
  DWORD n=0;items->GetCount(&n);
  for(DWORD i=0;i<n;++i){
   IShellItem *item=nullptr;if(FAILED(items->GetItemAt(i,&item)))continue;
   PWSTR name=nullptr;
   if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&name))){paths.emplace_back(name);CoTaskMemFree(name);}
   item->Release();
  }
  items->Release();
 }
 dlg->Release();return paths;
}

void removeSource(int k){
 if(k<0||k>=dirs.size())return;
 exclusions.erase(dirs[k]);dirs.erase(dirs.begin()+k);fileTop=min(fileTop,max(0,int(dirs.size())-3));
 vector<int> idx(rows.size(),-1);Rows kept;
 set<wstring> folders,files;for(auto&p:dirs)if(folder(p))folders.insert(lower(p));else files.insert(stemKey(p));
 for(int i=0;i<rows.size();i++){auto p=rows[i].files.front();if(folders.count(lower(p.parent_path()))||files.count(stemKey(p))){idx[i]=int(kept.size());kept.push_back(move(rows[i]));}}
 vector<Step> steps;for(auto a:history)if(idx[a.i]>=0){a.i=idx[a.i];steps.push_back(a);}history.swap(steps);
 rows.swap(kept);cache.clear();backI=-1;refresh(current<0?-1:idx[current],track);saveSoon();note(L"已从列表移除，原片未改动。");
}
void command(int id){
 if(id==31||id==32){fileTop=clamp(fileTop+(id==31?-1:1),0,max(0,int(dirs.size())-3));update();return;}
 if(busy){
 if(stopped)return;
 if(id==20){if(busy==2)stopped=true;else{paused=!paused;if(!paused)resumed=true;}note(stopped?L"正在停止导出":paused?L"已保留扫描进度":L"正在继续扫描");}
 if(id==3&&busy==1&&(resumed||paused)){restartRequested=true;stopped=true;paused=false;update();}return;}
 if(id>=1000){backI=-1;if(id-1000<rows.size())selectAt(id-1000);return;}
 if(id>=50&&id<=52){removeSource(fileTop+id-50);return;}
 switch(id){
 case 1:if(mixedImport())note(L"已更新素材列表，开始扫描后更新候选。");break;
 case 2:if(ask(L"清空素材和复核记录？原片和已导出文件保留。")){dirs.clear();exclusions.clear();fileTop=0;rows.clear();history.clear();cache.clear();backI=-1;resetFilter();refresh();saveSoon();note(L"已清空。");}break;
 case 3:if(dirs.empty()){command(1);if(dirs.empty())return;}
 if(!rows.empty()&&!ask(L"重新扫描成功后将替换当前复核记录。继续吗？"))return;start(1);break;
 case 5:{auto p=choose(false);if(!p.empty()){dest=p.front();saveSoon();note(L"将在所选位置新建独立的结果文件夹。");}break;}
 case 6:{int answer=counts[1]?pendingChoice():103;if(answer==101){resetFilter(1);refresh();backI=-1;return;}
 if(answer!=102&&answer!=103)return;
 if(!counts[2]&&answer!=102){alert(L"没有需要导出的照片。");return;}
 if(dest.empty())command(5);if(!dest.empty())start(2,answer==102);break;}
 
 case 7:{int k=menuOf(modes,mode,458,51);if(k>=0){mode=k;backI=-1;refresh(current,track);saveSoon();}break;}
 case 8:{int k=menuOf(filters,filter,16,182);if(k>=0){resetFilter(k);backI=-1;refresh();}break;}
 case 11:navigate(-1);break;case 12:decide(1);break;case 13:decide(-1);break;case 14:decide(0);break;case 15:navigate(1);break;
 case 16:if(!history.empty()){auto [i,j,v]=history.back();history.pop_back();backI=-1;
 rows[i].lines[j].vote=v;
 jump(i,j);saveSoon();note(L"已撤销上一次操作。");}break;
 
 case 17:{int k=menuOf(views,view,846,183);if(k>=0){view=k;selectAt(current,track);}break;}
 case 21:alert(L"选择照片或文件夹后开始扫描，仅扫描当前目录。地面蒙版本次运行有效，重新扫描后过滤大半落在蒙版内的轨迹。\n\n点击主图切换放大。↑ ↓ 浏览，Enter / Y 保留，Delete / Backspace / N 排除。Ctrl+Z 撤销判定。\n\n同一照片的候选轨迹逐条复核，确认一条即可保留整张。导出会复制同名 JPG 和 RAW，只有 RAW 时另生成 JPG。");break;
 case 22:wantGPU=!wantGPU;note(L"加速选项将在下次扫描生效。");break;
 case 39:rings=!rings;render();update();break;
 case 40:editMask();break;
 }}
