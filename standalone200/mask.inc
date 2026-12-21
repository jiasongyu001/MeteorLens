using Poly=vector<cv::Point2f>;
using Areas=vector<Poly>;
map<P,Areas> exclusions;
vector<cv::Point> polygonPixels(const Poly&p,cv::Size s){
 vector<cv::Point> v;for(auto pt:p)v.emplace_back(cvRound(pt.x*(s.width-1)),cvRound(pt.y*(s.height-1)));return v;
}
Mat raster(const Areas&a,cv::Size s){
 Mat m=Mat::zeros(s,CV_8U);for(auto&p:a)if(p.size()>=3)cv::fillPoly(m,vector<vector<cv::Point>>{polygonPixels(p,s)},cv::Scalar(255));return m;
}
bool editing=false,oldPlaying=false;P target;Mat maskFrame;Areas draft;Poly stroke;cv::Rect canvas;
void editMask(){
 if(dirs.empty()){msg(L"请先添加素材。");return;}
 int k=0;
 if(dirs.size()>1){vector<wstring> names;for(auto&p:dirs)names.push_back(p.wstring());
 k=menuOf(names,0,970,140);if(k<0)return;}
 target=dirs[k];maskFrame.release();stopped=false;
 try{auto items=inventory({target});for(auto&r:items){maskFrame=readImage(r,true);if(!maskFrame.empty())break;}}catch(...){}
 if(!maskFrame.empty()&&max(maskFrame.cols,maskFrame.rows)>1280){double f=1280./max(maskFrame.cols,maskFrame.rows);cv::resize(maskFrame,maskFrame,{},f,f,cv::INTER_AREA);}
 if(maskFrame.empty()){msg(L"无法读取蒙版参考帧。");return;}
 draft=exclusions.count(target)?exclusions.at(target):Areas{};stroke.clear();editing=true;ShowWindow(searchBox,SW_HIDE);SetFocus(win);update();
}
void maskAction(int id){
 if(id==41){if(!stroke.empty())stroke.pop_back();else if(!draft.empty())draft.pop_back();}
 if(id==42){stroke.clear();draft.clear();}
 if(id==43||id==44||id==45){
 if(stroke.size()&&stroke.size()<3){msg(L"请至少点三个顶点，或撤销未完成的点。");return;}
 if(id==43&&stroke.empty())return;
 if(id==45&&!ask(L"将当前蒙版按比例应用到所有已导入素材，覆盖它们的蒙版？仅建议用于相同机位和构图。"))return;
 if(!stroke.empty()){draft.push_back(stroke);stroke.clear();}
 if(id!=43){
 for(auto&p:dirs)if(id==45||p==target){if(draft.empty())exclusions.erase(p);else exclusions[p]=draft;}
 hint=L"蒙版已更新，点击开始扫描生效。";}}
 if(id>=44&&id<=46){editing=false;maskFrame.release();ShowWindow(searchBox,SW_SHOW);}
 update();
}
void maskClick(int x,int y){
 if(canvas.contains({x,y})){
 cv::Point2f t(float(x-canvas.x)/max(1,canvas.width-1),float(y-canvas.y)/max(1,canvas.height-1));
 if(stroke.size()>=3&&hypot((t.x-stroke.front().x)*canvas.width,(t.y-stroke.front().y)*canvas.height)<12){maskAction(43);return;}
 stroke.push_back(t);update();return;}
 for(auto b:buttons)if(PtInRect(&b.r,{int(x/sx),int(y/sy)})){maskAction(b.id);return;}
}
void paintMask(HDC d){
 txt(d,24,10,1190,35,L"地面蒙版    "+target.filename().wstring(),20,mint);
 txt(d,24,48,1190,30,L"沿边界逐点单击，含画面底角。点回起点或按 Enter 闭合，可画多个区域。红色区域不检测。右键撤销，Esc 取消。",16,fg);
 int w=px(1200),h=py(630);double z=min(double(w)/maskFrame.cols,double(h)/maskFrame.rows);
 int a=max(1,int(maskFrame.cols*z)),b=max(1,int(maskFrame.rows*z));canvas={px(20)+(w-a)/2,py(82)+(h-b)/2,a,b};
 Mat m;maskFrame.convertTo(m,CV_8U,1.7,5);auto all=draft;if(stroke.size()>=3)all.push_back(stroke);
 Mat red=m.clone();red.setTo(cv::Scalar(35,50,245),raster(all,m.size()));cv::addWeighted(m,.62,red,.38,0,m);
 for(auto&p:draft)cv::polylines(m,polygonPixels(p,m.size()),true,{110,140,255},1,cv::LINE_AA);
 auto v=polygonPixels(stroke,m.size());if(v.size()>1)cv::polylines(m,v,false,{180,240,100},2,cv::LINE_AA);
 for(auto pt:v)cv::circle(m,pt,3,{250,250,250},-1);
 image(d,m,20,82,1200,630,20.);
 btn(d,41,22,735,118,L"撤销");btn(d,42,150,735,118,L"清空");btn(d,43,278,735,152,L"闭合区域");
 btn(d,46,744,735,100,L"取消");btn(d,45,854,735,174,L"应用到全部素材");btn(d,44,1038,735,180,L"保存当前蒙版",mint);
}

