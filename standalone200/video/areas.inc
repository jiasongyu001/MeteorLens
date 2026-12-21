using Poly=vector<cv::Point2f>;
using Areas=vector<Poly>;
map<P,Areas> exclusions;
vector<cv::Point> polygonPixels(const Poly&p,cv::Size s){
 vector<cv::Point> v;for(auto pt:p)v.emplace_back(cvRound(pt.x*(s.width-1)),cvRound(pt.y*(s.height-1)));return v;
}
Mat raster(const Areas&a,cv::Size s){
 Mat m=Mat::zeros(s,CV_8U);for(auto&p:a)if(p.size()>=3)cv::fillPoly(m,vector<vector<cv::Point>>{polygonPixels(p,s)},cv::Scalar(255));return m;
}
