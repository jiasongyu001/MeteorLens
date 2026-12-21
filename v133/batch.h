#include "ppht.h"
struct Batch{
 struct Job{Mat mask;int votes,len,gap,limit,x,y,angles;Mat z;Lines result;vector<cv::Point> pts;};
 vector<Job> jobs;
 void add(Mat mask,int votes,int len,int gap,int limit,int x=0,int y=0,bool tile=false,Mat z={}){
  jobs.push_back({mask,votes,len,gap,limit,x,y,tile?360:720,z});
 }
 void run(){
  int meta[64][4]{};vector<int> peaks;vector<cv::Point> points;
  bool use=accel::enabled&&accel::engine.live;
  if(use){
   int i=0;for(auto &j:jobs){
    cv::findNonZero(j.mask,j.pts);
    if(j.pts.size()<j.votes)continue;
    meta[i][0]=int(points.size());meta[i][1]=int(j.pts.size());meta[i][2]=j.angles;meta[i][3]=j.mask.cols+j.mask.rows;meta[i+32][0]=j.mask.cols;
    points.insert(points.end(),j.pts.begin(),j.pts.end());i++;
   }
   if(!i)return;
   use=accel::engine.project(points,meta,i,peaks);
  }
  int i=0;
  for(auto &j:jobs){
   vector<cv::Vec4i> a;
   if(use){
    if(j.pts.size()<j.votes)continue;
    traceLines(j.mask,move(j.pts),peaks.data()+720*i++,j.angles,j.votes,j.len,j.gap,a,j.limit);
   }else cv::HoughLinesP(j.mask,a,1,CV_PI/j.angles,j.votes,j.len,j.gap);
   for(auto l:a){if(int(j.result.size())>=j.limit)break;j.result.push_back({l[0]+j.x,l[1]+j.y,l[2]+j.x,l[3]+j.y});}
  }
 }
};
