// Run on each GPU before allowing it to filter any photo.
bool checkDevice(accel::Engine& dev){
 Mat a(1536,2304,CV_8U),h,d,output;
 cv::RNG rng(70);rng.fill(a,cv::RNG::UNIFORM,0,256);
 if(!dev.run(a,h,d))return false;
 Mat expected=blur5(a,.85)-box(a,15);
 if(cv::countNonZero(h!=expected)||cv::countNonZero(d!=dil(expected)))return false;
 Mat p(a.size(),a.type()),b(a.size(),a.type()),r(a.size(),a.type());
 rng.fill(p,cv::RNG::UNIFORM,0,256);rng.fill(b,cv::RNG::UNIFORM,0,256);rng.fill(r,cv::RNG::UNIFORM,0,256);
 Mat scaled=cv::max(p,r);scaled.convertTo(scaled,-1,.66);
 Mat ref=b-scaled;
 if(!dev.diff(p,b,r,2,output)||cv::countNonZero(output!=ref))return false;
 p.create(768,1152,CV_32F);b.create(p.size(),p.type());r.create(p.size(),p.type());
 for(Mat m:{p,b,r})rng.fill(m,cv::RNG::UNIFORM,-5.,22.);
 ref=b-cv::max(cv::max(p,r)-2.2,0);
 if(!dev.diff(p,b,r,0,output)||cv::countNonZero(ref!=output))return false;
 ref=b-cv::max(p,r);
 if(!dev.diff(p,b,r,1,output)||cv::countNonZero(ref!=output))return false;
 vector<cv::Point> points;int meta[64][4]{};
 const cv::Size sizes[]={{2304,1536},{416,416},{1152,768}};
 Mat masks[3];
 for(int k=0;k<3;k++){
  Mat& m=masks[k];m=Mat::zeros(sizes[k],CV_8U);
  for(int t=0;t<470;t++)m.at<uchar>(rng.uniform(0,m.rows),rng.uniform(0,m.cols))=255;
  cv::line(m,{1,1},{m.cols-1,m.rows-1},cv::Scalar(255),1);
  cv::line(m,{m.cols-1,15},{m.cols-85,170},cv::Scalar(255),1);
  vector<cv::Point> pts;cv::findNonZero(m,pts);
  meta[k][0]=int(points.size());meta[k][1]=int(pts.size());meta[k][2]=k==1?360:720;
  meta[k][3]=m.cols+m.rows;meta[k+32][0]=m.cols;
  points.insert(points.end(),pts.begin(),pts.end());
 }
 vector<int> peaks;
 if(!dev.project(points,meta,3,peaks))return false;
 for(int k=0;k<3;k++){
  int *j=meta[k];int n=j[2];
  vector<cv::Point> pts(points.begin()+j[0],points.begin()+j[0]+j[1]);
  for(int i=0;i<n;i++){
   int bins[4096]={},maxv=0;
   auto tr=dev.trig+2*i*(720/n);
   for(auto pt:pts){int bin=cvRound(pt.x*tr[0]+pt.y*tr[1])+(tr[0]<0?masks[k].cols:0);
    maxv=max(maxv,++bins[bin]);}
   if(maxv!=peaks[720*k+i])return false;
  }
  vector<cv::Vec4i> x,y;
  traceLines(masks[k],pts,peaks.data()+720*k,n,10,12,4,x,120);
  cv::HoughLinesP(masks[k],y,1,CV_PI/n,10,12,4);if(y.size()>120)y.resize(120);
  if(x!=y||x.empty())return false;
 }
 return true;
}
bool setupGpu(){
 static const bool ready=[](){
  auto& dev=accel::engine;
  try{
   if(!dev.init())return false;
   if(checkDevice(dev))return true;
  }catch(...){}
  dev.live=false;return false;
 }();
 return ready&&accel::engine.live;
}
