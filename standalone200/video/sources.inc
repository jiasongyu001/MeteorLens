bool matchesSource(const P&p,const P&targetPath,bool folder){
 return folder?!_wcsicmp(p.parent_path().c_str(),targetPath.parent_path().c_str()):!_wcsicmp(p.c_str(),targetPath.c_str());
}
void removeSource(P targetPath,bool folder){
 if(busy)return;
 auto matches=[&](const P&p){return matchesSource(p,targetPath,folder);};
 int total=int(inputs.size());P oldBase=inputs.empty()?P():inputs.front().parent_path();
 for(auto&p:inputs)if(matches(p))exclusions.erase(p);
 inputs.erase(remove_if(inputs.begin(),inputs.end(),matches),inputs.end());
 if(total==inputs.size())return;
 vector<int> mapping(events.size(),-1);int n=0;
 for(int i=0;i<int(events.size());++i)if(!matches(events[i].path))mapping[i]=n++;
 int next=idx<int(mapping.size())?mapping[idx]:-1;
 vector<pair<int,int>> revised;
 for(auto a:history)if(a.first>=0&&a.first<int(mapping.size())&&mapping[a.first]>=0)revised.emplace_back(mapping[a.first],a.second);
 history.swap(revised);
 events.erase(remove_if(events.begin(),events.end(),[&](const Event&e){return matches(e.path);}),events.end());
 if(output==oldBase)output=inputs.empty()?P():inputs.front().parent_path();
 fileTop=clamp(fileTop,0,max(0,int(inputs.size())-3));
 idx=max(0,next);frame=0;toastUntil=0;
 refreshList(inputs.empty()?0:events.empty()?4:filter);
 if(!showFiles&&next>=0&&binary_search(visible.begin(),visible.end(),next))go(next);
 notice=L"已移除 "+to_wstring(total-inputs.size())+L" 个视频，原文件未改动。";update();
}
void sourceMenu(int i,int x,int y){
 if(busy||i<0||i>=int(inputs.size()))return;
 P p=inputs[i];int count=int(count_if(inputs.begin(),inputs.end(),[&](auto&q){return matchesSource(q,p,true);}));
 int k=menuOf({L"移除此视频",L"移除此目录下已导入的 "+to_wstring(count)+L" 个视频",L"查看完整路径"},-1,x,y);
 if(k==2){msg(p.wstring());return;}
 if(k<0||k>1)return;
 bool folder=k==1;
 if((folder||any_of(events.begin(),events.end(),[&](auto&e){return matchesSource(e.path,p,folder)&&abs(e.vote)==1;}))&&
 !ask(L"从列表移除以下"+wstring(folder?L"目录中的所有已导入视频":L"视频")+L"及其复检记录？原文件和导出文件不受影响。\n\n"+(folder?p.parent_path():p).wstring()))return;
 removeSource(p,folder);
}
