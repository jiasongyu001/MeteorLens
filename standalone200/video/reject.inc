void rejectTracks(vector<Event>&ev,bool sensitive){
 for(auto&e:ev){
 auto b=e.box;double t=e.end-e.start,len=hypot(b.width,b.height),speed=len/max(.04,t);
 bool low=b.y+b.height*.5>e.stack.rows*.61;
 auto area=(b+cv::Size(24,24)-cv::Point(12,12))&cv::Rect(0,0,e.stack.cols,e.stack.rows);
 Mat patch=e.stack(area);double peak;cv::minMaxLoc(patch,nullptr,&peak);
 double clutter=cv::countNonZero(patch>max(10.,peak*.14))/double(patch.total());
 if(t>=.88&&e.corr>.96&&speed<(sensitive?11:16))e.reason=L"慢速移动";
 else if(e.pointCount&&e.pointCount<=4&&e.frames.size()>=18&&e.pointSpacing>12&&e.dotDensity>20&&!sensitive)e.reason=L"零散亮点";
 else if(low&&b.y>e.stack.rows*.94&&b.width>5*b.height&&t>.4)e.reason=L"地面灯光";
 else if(low&&e.weak&&t>.24&&e.corr<.5&&clutter>.07&&!sensitive)e.reason=L"地景变化";
 else if(low&&e.weak&&clutter>.14&&((len<20&&t>.2)||(t>.65&&e.corr<.8))&&!sensitive)e.reason=L"地面杂光";
 if(!e.reason.empty())e.vote=-2;
 }
}
