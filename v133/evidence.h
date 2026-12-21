// A narrow, motion-aligned strip on each of three original half resolution planes.
// Store measurements only. The later time-series pass considers all detections.
struct Evidence{
 double pl=0,pr=0,nl=0,nr=0,center=0,peaks=0,period=0,twin=0,coverage=0,crest=0;
 NLOHMANN_DEFINE_TYPE_INTRUSIVE(Evidence,pl,pr,nl,nr,center,peaks,period,twin,coverage,crest)
};
Evidence samplePath(const Frame&p,const Frame&b,const Frame&d,Line l){
 Evidence out;
 if(b.big.empty()||l.L()<4)return out;
 double length=l.L(),dx=(l.u-l.x)/length,dy=(l.v-l.y)/length;
 double half=max(110.,length*2.25);
 int h=int(180*length/half);
 Mat map(41,720,CV_32FC2);
 for(int j=0;j<41;j++)for(int k=0;k<720;k++){
  double t=half*(2.*k/719-1),normal=(j-20)*.5;
  map.at<cv::Vec2f>(j,k)={float(l.x+l.u+.5+2*(dx*t-dy*normal)),float(l.y+l.v+.5+2*(dy*t+dx*normal))};
 }
 Mat z[3],pixels[3];int id=0;
 for(const Frame* a:{&p,&b,&d}){
  int i=id++;if(a->big.empty())continue;
  Mat chip;cv::remap(a->big,chip,map,Mat(),cv::INTER_LINEAR,cv::BORDER_REPLICATE);
  chip.convertTo(pixels[i],CV_32F);cv::GaussianBlur(pixels[i],pixels[i],{5,3},1.);
  Mat &g=pixels[i];z[i]=g.rowRange(5,36)-(g.rowRange(0,31)+g.rowRange(10,41))*.5;
  z[i]/=max(1.5,pct(z[i],.5,2)*1.48);cv::min(z[i],4,z[i]);cv::max(z[i],-1.5,z[i]);
 }
 Mat background;
 if(!z[0].empty()&&!z[2].empty())
  {Mat bottom=cv::min(z[0],z[1]),top=cv::max(z[0],z[1]);Mat b2=cv::min(top,z[2]);background=cv::max(bottom,b2);}
 else if(!z[0].empty()||!z[2].empty())background=cv::min(z[1],z[0].empty()?z[2]:z[0]);
 for(int i=0;i<3;i++){
  if(z[i].empty())continue;
  if(!background.empty())z[i]-=background*.8;
  if(i==1)continue;
  Mat sm;cv::blur(z[i],sm,{55,1});sm=sm.rowRange(7,24);
  double left,right;cv::minMaxLoc(sm.colRange(35,340-h),nullptr,&left);cv::minMaxLoc(sm.colRange(380+h,685),nullptr,&right);
  if(!i){out.pl=left;out.pr=right;}else{out.nl=left;out.nr=right;}
 }
 if(h<7)return out;
 Mat means;cv::reduce(z[1].colRange(360-h,360+h),means,1,cv::REDUCE_AVG);
 int y=15;for(int i=10;i<=20;i++)if(means.at<float>(i)>means.at<float>(y))y=i;
 out.center=means.at<float>(y);
 for(int i=2;i<=28;i++)if(abs(i-y)>=5&&means.at<float>(i)>means.at<float>(i-1)&&means.at<float>(i)>=means.at<float>(i+1)){
  int count=0;for(int k=360-h;k<360+h;k++)count+=z[1].at<float>(i,k)>1.1&&z[1].at<float>(y,k)>1.1;
  out.twin=max(out.twin,count/(2.*h));
 }
 vector<float> profile;
 for(int k=360-h;k<360+h;k++){
  float value=-255;
  for(int r=y+3;r<=y+7;r++){
   float bg=(pixels[1].at<float>(r-6,k)+pixels[1].at<float>(r+6,k))*.5f;
   value=max(value,pixels[1].at<float>(r,k)-bg);
  }
  profile.push_back(value);out.coverage+=z[1].at<float>(y,k)>.85;
 }
 out.coverage/=2*h;auto tmp=profile;out.crest=percentile(tmp,.95);
 // Repeated, prominent peaks, allowing double flashes and gradual perspective change.
 vector<int> peaks;
 for(int i=3;i<2*h-3;i++){
  float v=profile[i];if(v<max(12.,out.crest*.45)||v<profile[i-1]||v<=profile[i+1])continue;
  float lowL=v,lowR=v;
  for(int j=1;j<=min(11,min(i,2*h-1-i));j++){lowL=min(lowL,profile[i-j]);lowR=min(lowR,profile[i+j]);}
  if(v-max(lowL,lowR)<max(6.,out.crest*.12))continue;
  if(peaks.empty()||i-peaks.back()>=5)peaks.push_back(i);
  else if(v>profile[peaks.back()])peaks.back()=i;
 }
 out.peaks=peaks.size();
 for(int step=1;step<=2;step++){
  int run=0;
  for(int i=step*2;i<int(peaks.size());i++){
   int a=peaks[i]-peaks[i-step],b=peaks[i-step]-peaks[i-step*2];
   if(abs(a-b)<=max(1.,.16*max(a,b)))run++;else run=0;
   if(run)out.period=max(out.period,double(run+2*step));
  }
 }
 return out;
}

