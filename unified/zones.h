// Reserve an independent search budget for quiet tiles in a textured scene.
bool sceneMatch(const Frame&a,const Frame&b){
 if(a.g.empty()||b.g.empty())return false;
 if(abs(double(a.gray.cols)*b.gray.rows/(a.gray.rows*double(b.gray.cols))-1)>.03)return false;
 double bias=pct(a.gray,.5,64)-pct(b.gray,.5,64);int different=0;
 for(int y=12;y<768;y+=24)for(int x=12;x<1152;x+=24)
  different+=abs(a.g.at<float>(y,x)-b.g.at<float>(y,x)-bias)>45;
 return different<1000;
}
bool closeTime(const Rows&r,int i){
 if(i<=0||i>=int(r.size()))return false;
 auto delta=r[i].ts-r[i-1].ts;
 if(delta<0||delta>=180)return false;
 if(delta<=45)return true;
 vector<long long> steps;
 for(int j=max(1,i-4);j<=min(i+4,int(r.size())-1);j++){
  auto t=r[j].ts-r[j-1].ts;if(t>0&&j!=i)steps.push_back(t);
 }
 if(steps.size()<2)return true;
 sort(steps.begin(),steps.end());return delta<=4*steps[(steps.size()-1)/2];
}
bool quietSides(const Mat& gray,Line l){
 int x=cvRound((l.x+l.u)*gray.cols/2304.),y=cvRound((l.y+l.v)*gray.rows/1536.);
 int span=max(18,min(gray.cols,gray.rows)/60);
 Mat around=gray(cv::Rect(x-span,y-span,span*2,span*2)&cv::Rect(0,0,gray.cols,gray.rows));
 if(pct(around,.91,2)-pct(around,.09,2)>36)return false;
 double length;Mat patch=strip(gray,l,false,length);
 auto a=patch.rowRange(0,11),b=patch.rowRange(26,37);
 // A bright sky trace should have similar, locally smooth backgrounds on both sides.
 if(abs(pct(a,.5,1)-pct(b,.5,1))>18)return false;
 for(Mat side:{a,b})if(pct(side,.95,1)-pct(side,.05,1)>30)return false;
 return true;
}
// For new regional candidates only, look for a bright middle fading into the sky.
// Flat or interrupted tracks remain available for deep review.
int zoneGrade(const Mat& gray,Line l){
 double sx=gray.cols/1152.,sy=gray.rows/768.,x=l.x*sx,y=l.y*sy;
 double dx=(l.u-l.x)*sx,dy=(l.v-l.y)*sy,len=hypot(dx,dy);
 Mat map(25,140,CV_32FC2),samples;
 for(int i=0;i<25;i++)for(int j=0;j<140;j++){
  double a=-.2+1.4*j/139.,w=(i-12)/len;
  map.at<cv::Vec2f>(i,j)={float(x+a*dx-w*dy),float(y+a*dy+w*dx)};
 }
 cv::remap(gray,samples,map,Mat(),cv::INTER_LINEAR,cv::BORDER_REPLICATE);
 double band[7];
 for(int i=0;i<7;i++){
  vector<float> levels;
  for(int j=i*20;j<i*20+20;j++){
   Mat col=samples.col(j);levels.push_back(float(peak(col.rowRange(9,16))-pct(col,.5,1)));
  }
  band[i]=percentile(levels);
 }
 double mid=max({band[2],band[3],band[4]});
 return mid>=8 && max(band[0],band[6])<mid*.67 && min({band[2],band[3],band[4]})>=4 ? 1:2;
}
Lines regional(const Frame&p,const Frame&b,const Frame&d){
 Lines add;
 if(cv::countNonZero(b.h>2.05)<=22000)return add;
 if(!p.g.empty()||!d.g.empty()){
  Mat ref=p.g.empty()?d.d:d.g.empty()?p.d:Mat(cv::max(p.d,d.d));
  Mat temporal=b.h-cv::max(ref-2.2,0);
  if(cv::countNonZero(temporal>2.05)<=22000)return add;
 }
 Mat g;double scale=1536./max(b.gray.cols,b.gray.rows);
 cv::resize(b.gray,g,{},scale,scale,cv::INTER_AREA);g.convertTo(g,CV_32F);
 Mat signal=blur5(g)-box(g);
 double sx=1152./g.cols,sy=768./g.rows;
 for(int y=0;y<g.rows;y+=192)for(int x=0;x<g.cols;x+=192){
  auto roi=cv::Rect(x-40,y-40,272,272)&cv::Rect(0,0,g.cols,g.rows);
  Mat tile=signal(roi);double sigma=max(.6,pct(tile,.5,3)*1.48);
  Mat mask=tile>max(2.5,3.2*sigma);
  int active=cv::countNonZero(mask);
  if(active<14||active>.042*tile.total())continue;
  vector<cv::Vec4i> paths;cv::HoughLinesP(mask,paths,1,CV_PI/720,13,18,4);
  int tested=0;
  for(auto v:paths){
   if(++tested>24)break;
   Line l{cvRound((v[0]+roi.x+.5)*sx-.5),cvRound((v[1]+roi.y+.5)*sy-.5),cvRound((v[2]+roi.x+.5)*sx-.5),cvRound((v[3]+roi.y+.5)*sy-.5)};
   if(l.L()<12||any_of(add.begin(),add.end(),[&](Line a){return a.same(l);}))continue;
   auto f=features(b.gray,l);
   if(f[0]<2.4||f[1]<.73||f[2]<1.45||f[3]<1.25||f[5]<32||f[4]>10)continue;
   if((!p.gray.empty()&&features(p.gray,l)[0]>f[0]*.5)||(!d.gray.empty()&&features(d.gray,l)[0]>f[0]*.5))continue;
   if(p.g.empty()&&d.g.empty()&&(f[1]<.81||f[0]<3||f[5]<52))continue;
   if(!quietSides(b.gray,l)||haloOnly(probe(p,b,d,l)))continue;
   l.raw=f[0]*sqrt(f[5]);l.score=l.raw;l.mode=zoneGrade(b.gray,l);add.push_back(l);
  }
 }
 return add;
}
