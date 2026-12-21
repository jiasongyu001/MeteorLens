void paint(HDC d){
 buttons.clear();photo={};SetBkMode(d,TRANSPARENT);rect(d,0,0,W,H,bg,0);if(editing){paintMask(d);return;}
 btn(d,901,14,16,83,L"照片模式",mint,34);btn(d,902,101,16,83,L"视频模式",softColor,34);
 auto b=[&](int id,int x,int w,wstring s,COLORREF c=softColor){btn(d,id,x,16,w,s,c,34);};
 b(1,197,145,L"选择照片/文件夹");b(2,352,96,L"清空目录");b(7,458,96,modes[mode]+L"  ▾");
 b(3,604,104,busy==1&&(paused||resumed)?L"从头开始":L"开始扫描",mint);
 b(20,720,104,busy==2?L"取消导出":paused?L"继续":L"停止");
 b(5,977,110,L"导出设置");b(6,1096,128,L"导出已保留",blue);
 txt(d,16,68,94,32,L"素材  "+to_wstring(dirs.size()),16,mint);rect(d,110,66,1114,72,card);
 if(dirs.empty())txt(d,122,72,1066,56,L"选择照片或文件夹，或直接拖入此处",15,sub);
 for(int k=0;k<3&&k+fileTop<dirs.size();k++){
 int y=68+k*22;txt(d,145,y,1010,22,dirs[k+fileTop].wstring(),14,fg);
 if(!busy){removeIcon(d,y);buttons.push_back({{114,y,140,y+22},50+k});}}
 if(dirs.size()>3){btn(d,31,1184,69,29,L"↑",softColor,31);btn(d,32,1184,102,29,L"↓",softColor,31);}
 btn(d,8,16,149,136,filters[filter]+L"   ▾",softColor,32);btn(d,21,160,149,64,L"帮助",softColor,32);
 rect(d,16,189,208,28,card);rect(d,16,227,208,453,card);
 for(int k=0;k<10&&first+k<ids.size();k++){
 int i=ids[first+k],y=228+45*k,s=status(rows[i]);if(i==current)rect(d,18,y,204,44,RGB(37,69,81));
 txt(d,25,y,133,22,rowName(i),14);txt(d,157,y,61,22,labels[s],13,s==2?mint:s>=3?coral:sub,true);
 int cnt=count_if(rows[i].lines.begin(),rows[i].lines.end(),[](auto&l){return visible(l);});
 txt(d,25,y+21,188,20,wstring(rows[i].files.size()>1?L"JPG + RAW":jpg(rows[i].files[0])?L"JPG":L"RAW")+L"     "+to_wstring(cnt)+L" 条轨迹",13,sub);
 buttons.push_back({{16,y,224,y+44},1000+i});}
 if(ids.empty())txt(d,20,235,200,42,busy?L"处理中":L"暂无匹配结果",15,sub,true);
 if(ids.size()>10)rect(d,220,229+int(440.*first/ids.size()),3,max(3,int(4400./ids.size())),mint);
 wstring caption=L"照片复核";if(current>=0){auto&r=rows[current];caption=rowName(current)+L"   ·   "+labels[status(r)];
 if(track>=0){int n=0,k=0;for(int j=0;j<r.lines.size();j++)if(visible(r.lines[j])){n++;if(j<=track)k++;}
 auto&l=r.lines[track];caption+=L"   "+to_wstring(k)+L"/"+to_wstring(n)+(l.vote>0?L"   已确认":l.vote<0?L"   已判假":l.plane?L"   疑似飞机":l.faint?L"   暗线补检":L"");}}
 txt(d,244,146,488,37,caption,15);
 btn(d,22,740,148,96,wantGPU?L"GPU · 开":L"GPU · 关",softColor,34);
 btn(d,17,846,148,125,views[view]+L"  ▾",softColor,34);
 btn(d,40,993,148,231,exclusions.empty()?L"绘制地面蒙版":L"绘制地面蒙版  ·  "+to_wstring(exclusions.size()),softColor,34);
 const auto black=RGB(6,11,18);rect(d,244,189,737,491,black);
 for(int i=0;i<2;i++){int y=i?436:186;txt(d,993,y,231,25,i?L"后一帧":L"前一帧",15,sub);y=i?464:213;
 rect(d,993,y,231,216,black);if(!busy&&!pics[i+1].empty())image(d,pics[i+1],993,y,231,216);
 else txt(d,993,y,231,216,L"无相邻帧",15,sub,true);}
 if(busy){txt(d,255,333,713,51,stopped?L"正在结束":busy==2?L"导出照片中":paused?L"扫描已停止，点击继续或从头开始":L"正在扫描照片",24,mint,true);txt(d,260,402,704,36,hint,17,fg,true);}
 else if(current<0||pics[0].empty())txt(d,255,314,713,164,current>=0?L"无法读取照片，请检查原片路径":rows.empty()?L"选择照片或文件夹后开始扫描":L"当前筛选下无照片",20,sub,true);
 else image(d,pics[0],244,189,737,491,zoom?8.:3.);
 btn(d,39,846,199,125,rings?L"定位白圈  开":L"定位白圈  关",rings?mint:softColor,32);
 int total=counts[1]+counts[2]+counts[3];int progress=busy?percent:total?100*(total-counts[1])/total:0;
 rect(d,244,678,737,3,softColor);if(progress)rect(d,244,678,737*progress/100,3,mint);
 if(toastUntil>GetTickCount64()){rect(d,488,405,248,59,softColor,18);txt(d,488,405,248,59,L"已经是最后一条",20,fg,true);}
 int x=(W-710)/2,ww[]={110,168,168,112,120},commands[]={11,12,13,15,16};wstring words[]={L"上一条  ↑",L"是流星  Enter / Y",L"假轨迹  Delete / N",L"下一条  ↓",L"撤销  Ctrl+Z"};
 for(int i=0;i<5;i++){btn(d,commands[i],x,710,ww[i],words[i],i==1?mint:i==2?coral:softColor,44);x+=ww[i]+8;}
 txt(d,16,760,550,37,L"素材 "+to_wstring(rows.size())+L"    候选 "+to_wstring(total)+L"    待判 "+to_wstring(counts[1])+L"    保留 "+to_wstring(counts[2])+L"    排除 "+to_wstring(counts[3])+L"    失败 "+to_wstring(counts[4]),15,mint);txt(d,568,760,656,37,hint,14,sub);
}
