wstring rowName(int i){return rows[i].files[0].filename();}
void render(){
 for(auto &p:pics)p.release();
 if(current<0||current>=int(rows.size()))return;
 bool whole=view>=2||track<0;Line l=track<0?Line{570,384,582,384}:rows[current].lines[track];
 for(auto it=cache.begin();it!=cache.end();)if(abs(it->first-current)>1)it=cache.erase(it);else ++it;
 for(int j=0;j<3;j++){int i=current+(j==1?-1:j==2?1:0);
 if(i<0||i>=int(rows.size())||abs(rows[i].ts-rows[current].ts)>=180)continue;
 if(!cache.count(i))cache[i]=readImage(rows[i],!jpg(rows[i].files[0]));
 Mat a=cache[i];if(a.empty())continue;
 int x0=0,y0=0,aw=a.cols,ah=a.rows;
 if(!whole){
 double w=max(zoom?55.:125.,l.L()*(zoom?1.2:1.7));
 int dx=min(a.cols,max(1,int(w*a.cols/1152))),dy=min(a.rows,max(1,int(w*a.rows/768)));
 double len=hypot((l.u-l.x)*a.cols/1152.,(l.v-l.y)*a.rows/768.);
 int side=max({dx,dy,int(len*(zoom?1.2:1.6)+24)});dy=min(a.rows,side);dx=min(a.cols,int(side*1.5));
 int x=clamp(int((l.x+l.u+.0)*a.cols/2304)-dx/2,0,a.cols-dx),y=clamp(int((l.y+l.v+.0)*a.rows/1536)-dy/2,0,a.rows-dy);
 x0=x;y0=y;a=a(cv::Rect(x,y,dx,dy));}
 Mat b;double scale=min(1.,(j?550.:1800.)/max(a.cols,a.rows));cv::resize(a,b,{},scale,scale,cv::INTER_AREA);
 if(view==0||view==3){Mat g;cv::cvtColor(b,g,cv::COLOR_BGR2GRAY);double low=pct(g,.02,3),high=pct(g,.997,3);double gain=clamp(205./max(1.,high-low),1.,6.);
 constexpr double strength=.765; b.convertTo(b,-1,1+strength*(gain-1),strength*(16-low*gain));}
 if(rings&&track>=0&&j==0){
 auto point=[&](int x,int y){return cv::Point(cvRound((x*aw/1152.-x0)*scale),cvRound((y*ah/768.-y0)*scale));};
 auto p=point(l.x,l.y),q=point(l.u,l.v);cv::circle(b,(p+q)*.5,max(14,int(cv::norm(q-p)*.55+7)),{255,255,255},b.cols>1000?2:1,cv::LINE_AA);}
 pics[j]=b;}
}
void selectAt(int i,int j=-1){
 current=i;track=-1;
 if(i>=0){auto &ls=rows[i].lines;
 for(int k=0;k<int(ls.size());k++)if(visible(ls[k])){if(track<0)track=k;if(!ls[k].vote){track=k;break;}}
 if(j>=0&&j<int(ls.size())&&visible(ls[j]))track=j;}
 auto it=find(ids.begin(),ids.end(),i);int pos=int(it-ids.begin());
 first=clamp(pos-4,0,max(0,int(ids.size())-10));toastUntil=0;
 render();InvalidateRect(win,nullptr,FALSE);
}
void refresh(int i=-1,int j=-1){
 auto query=lower(str(searchBox));fill_n(counts,5,0);ids.clear();
 for(int k=0;k<int(rows.size());k++){
 int s=status(rows[k]);counts[s]++;
 if(filter==1&&s==2&&any_of(rows[k].lines.begin(),rows[k].lines.end(),[](auto &l){return visible(l)&&!l.vote;}))s=1;
 if(!(filter==0?(s>=1&&s<=3):filter==4||s==(filter==5?4:filter)))continue;
 auto name=rowName(k);if(!query.empty()&&lower(name).find(query)==wstring::npos)continue;
 ids.push_back(k);}
 stable_sort(ids.begin(),ids.end(),[](int i,int j){int c=StrCmpLogicalW(rowName(i).c_str(),rowName(j).c_str());return c?c<0:rows[i].files[0]<rows[j].files[0];});
 if(find(ids.begin(),ids.end(),i)==ids.end()){i=ids.empty()?-1:ids.front();j=-1;}
 selectAt(i,j);
}
bool syncing=false;
void resetFilter(int f=0){
 filter=f;syncing=true;SetWindowText(searchBox,L"");syncing=false;
}
void jump(int i,int j){
 if(find(ids.begin(),ids.end(),i)==ids.end())resetFilter(status(rows[i])?0:4);
 refresh(i,j);
}
void navigate(int dir){
 if(dir<0&&backI>=0){int i=backI;backI=-1;jump(i,backJ);return;}backI=-1;
 if(current<0)return;
 auto &ls=rows[current].lines;
 for(int k=track+dir;k>=0&&k<int(ls.size());k+=dir)if(visible(ls[k])){selectAt(current,k);return;}
 int n=int(find(ids.begin(),ids.end(),current)-ids.begin())+dir;
 if(n>=0&&n<int(ids.size())){int i=ids[n],j=-1;
 if(dir<0)for(int k=0;k<int(rows[i].lines.size());k++)if(visible(rows[i].lines[k]))j=k;
 selectAt(i,j);}else if(dir>0){toastUntil=GetTickCount64()+1500;SetTimer(win,13,1500,nullptr);update();}
}
void decide(int vote){
 if(current<0||(vote&&track<0))return;
 backI=current;backJ=track;
 if(vote){auto &l=rows[current].lines[track];history.push_back({current,track,l.vote});l.vote=vote;}
 int next=-1,index=-1;auto pos=find(ids.begin(),ids.end(),current)-ids.begin();
 auto pending=[&](int i){
 for(int j=0;j<int(rows[i].lines.size());j++){auto l=rows[i].lines[j];if(visible(l)&&!l.vote){next=i;index=j;return true;}}return false;};
 if(vote)pending(current);
 for(int step=1;next<0&&step<=int(ids.size());step++){
 int i=ids[(pos+step)%ids.size()];
 if(i!=current||vote)pending(i);}
 if(!vote){navigate(1);return;}
 refresh(next<0?current:next,next<0?track:index);
 note(next<0?L"当前列表已复核完。可按 ↑ 返回改判。":L"↑ 返回改判    ·    Ctrl+Z 撤销    ·    点击主图切换放大");
 saveSoon();
}
int pendingChoice(){
 TASKDIALOG_BUTTON options[]={{101,L"跳转照片检查"},{102,L"全部保留"},{103,L"全部删除"}};
 TASKDIALOGCONFIG t{sizeof(t)};t.hwndParent=win;t.dwFlags=TDF_ALLOW_DIALOG_CANCELLATION|TDF_POSITION_RELATIVE_TO_WINDOW;
 t.pszWindowTitle=L"星迹  ·  导出";wstring msg=L"还有 "+to_wstring(counts[1])+L" 张照片未判定";
 t.pszMainInstruction=msg.c_str();t.pszContent=L"批量选择仅对本次导出有效。“全部删除”会跳过待判照片，原始文件和复核记录保持原样。";
 t.cButtons=3;t.pButtons=options;t.nDefaultButton=101;int id=0;TaskDialogIndirect(&t,&id,nullptr,nullptr);return id;
}
