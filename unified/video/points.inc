 // Link isolated flashes in time order, including separated dots at low FPS.
 struct Dot{cv::Point2f p;double t;int peak;};
 vector<Dot> dots;
 for(int id=1;id<count&&dots.size()<181;id++){
 int *r=stats.ptr<int>(id);if(r[4]<3||r[4]>95||r[2]>12||r[3]>12)continue;
 cv::Rect box(r[0],r[1],r[2],r[3]);cv::Point p;double val;cv::minMaxLoc(q(box),nullptr,&val,nullptr,&p,labels(box)==id);
 if(val<(sensitive?12:19))continue;p+=box.tl();
 vector<int> history;for(auto& fr:buf)history.push_back(fr.gray.at<uchar>(p));
 sort(history.begin(),history.end());int med=history[history.size()/2],excess=history.back()-med;
 if(excess<(sensitive?10:15)||excess<val*.63)continue;
 int contrast=0;for(int dx:{-6,6})for(int dy:{-6,6})contrast+=lo.at<uchar>(clamp(p.y+dy,0,lo.rows-1),clamp(p.x+dx,0,lo.cols-1));
 if(med>contrast/4+max(8,excess/3))continue;
 if(count_if(history.begin(),history.end(),[&](int a){return a>med+excess*.45;})>max(2,int(history.size()*.37)))continue;
 if(excess>=36&&r[4]>=4&&dots.size()<48){
 Flash f{{float(centers.at<double>(id,0)),float(centers.at<double>(id,1))},buf[best.at<ushort>(p)].t};
 bool dup=false;for(auto it=flashes.rbegin();it!=flashes.rend()&&it->t>=buf.front().t-1.2;++it)if(abs(f.t-it->t)<.15&&cv::norm(f.p-it->p)<3){dup=true;break;}
 if(!dup)flashes.push_back(f);}
 dots.push_back({{float(centers.at<double>(id,0)),float(centers.at<double>(id,1))},buf[best.at<ushort>(p)].t,int(val)});
 }
 if(dots.size()>=3&&dots.size()<=180){
 sort(dots.begin(),dots.end(),[](auto&a,auto&b){return a.t<b.t;});
 for(int i=0;i<dots.size();i++)for(int j=i+1;j<dots.size();j++){
 auto p=dots[i],q1=dots[j];double dt=q1.t-p.t;if(dt>.36)break;if(dt<.022)continue;
 auto velocity=(q1.p-p.p)/dt;double speed=cv::norm(velocity);if(speed<28||speed>1000)continue;
 if(cv::norm(p.p-q1.p)<4)continue;
 vector<cv::Point2f> pathPts={p.p,q1.p};double last=q1.t;int peak=max(p.peak,q1.peak);
 for(int k=j+1;k<dots.size();k++){auto a=dots[k];if(a.t==last)continue;if(a.t-last>.42)break;
 auto shift=a.p-p.p;double len=cv::norm(shift);if(len>310)continue;
 double normal=abs(shift.cross(velocity))/speed;
 if(normal>2.3||cv::norm(shift-velocity*(a.t-p.t))>max(3.3,len*.15))continue;
 pathPts.push_back(a.p);last=a.t;peak=max(peak,a.peak);velocity=shift/(last-p.t);}
 if(pathPts.size()==3&&buf.size()>18&&peak<65&&!sensitive)continue;
 if(pathPts.size()<3||cv::norm(pathPts.back()-p.p)<16||(pathPts.size()==3&&peak<32&&!sensitive))continue;
 auto box=cv::boundingRect(pathPts);double mid=(p.t+last)*.5;
 bool found=false;for(auto it=events.rbegin();it!=events.rend();++it){if(mid-it->mid>2.5)break;if(abs(mid-it->mid)<1.05&&distanceR(box,it->box)<10){found=true;break;}}
 if(found)continue;
 Event e{this->path,p.t,last,mid,1,box};e.pointCount=int(pathPts.size());e.pointSpacing=cv::norm(pathPts.back()-p.p)/(pathPts.size()-1);e.dotDensity=int(dots.size());e.weak=pathPts.size()<4||box.y>q.rows*.9;e.stack=delta.clone();
 for(auto&f:buf)e.frames.push_back(f.snapshot(pool));events.push_back(move(e));
 }}

