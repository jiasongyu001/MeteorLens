// Local counterfactual: suppress negative excursions in the signed difference.
// A flank of a negative trough can have strong positive high-pass response.
struct Ghost {
 double flank=0, support=0, contrast=0, peak=0;
 NLOHMANN_DEFINE_TYPE_INTRUSIVE(Ghost,flank,support,contrast,peak)
};
Ghost probe(const Frame&p,const Frame&b,const Frame&d,Line l){
 Ghost g;
 if(p.g.empty()||d.g.empty()||l.L()<7)return g;
 auto roi=cv::Rect(min(l.x,l.u)-12,min(l.y,l.v)-12,abs(l.x-l.u)+25,abs(l.y-l.v)+25)&cv::Rect(0,0,b.g.cols,b.g.rows);
 Mat ref=cv::max(p.g(roi),d.g(roi)),delta=b.g(roi)-ref;
 double neg;cv::minMaxLoc(delta,&neg);if(neg>-14)return g;
 Mat low=cv::min(delta+5,0),halo=blur5(low-box(low));
 int n=int(l.L())+1;
 vector<float> vals;
 for(int k=0;k<n;k++){
  int x=cvRound(l.x+(l.u-l.x)*k/l.L())-roi.x,y=cvRound(l.y+(l.v-l.y)*k/l.L())-roi.y;
  vals.push_back(halo.at<float>(y,x));
 }
 sort(vals.begin(),vals.end());g.flank=vals[n/2];if(g.flank<1)return g;
 Mat other=cv::min(p.g(roi),d.g(roi)),clean=b.g(roi)-other;
 Mat signal=blur5(clean-box(clean));
 for(int j=-3;j<=3;j++){
  vals.clear();int positive=0;
  for(int k=0;k<n;k++){
   int x=cvRound(l.x+((l.u-l.x)*k-(l.v-l.y)*j*.5)/l.L())-roi.x;
   int y=cvRound(l.y+((l.v-l.y)*k+(l.u-l.x)*j*.5)/l.L())-roi.y;
   if(x<0||y<0||x>=roi.width||y>=roi.height)continue;
   float v=signal.at<float>(y,x);vals.push_back(v);positive+=v>1.5;
  }
  if(vals.size()*2<n)continue;
  sort(vals.begin(),vals.end());
  g.support=max(g.support,double(positive)/n);
  g.contrast=max(g.contrast,double(vals[vals.size()/2]));
  g.peak=max(g.peak,double(vals[vals.size()*3/4]));
 }
 return g;
}

// Apply after the existing classifier, so a veto cannot change the ranks of
// unrelated trails, aircraft links or the budget for faint recovery.
bool haloOnly(const Ghost& g){
 return g.flank>=2.5 && g.support<.32 && g.contrast<.9 && g.peak<2.5;
}
