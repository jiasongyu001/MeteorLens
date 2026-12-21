struct Flash{cv::Point2f p;double t;};
void checkAircraft(vector<Event>&ev,vector<Flash>&flashes){
 if(flashes.size()<4)return;
 sort(flashes.begin(),flashes.end(),[](auto&a,auto&b){return a.t<b.t;});
 auto at=[&](double t){return lower_bound(flashes.begin(),flashes.end(),t,[](const Flash&f,double x){return f.t<x;});};
 for(auto&e:ev){
 if(e.vote||(!e.weak&&e.end-e.start<1.1))continue;
 auto b=e.box;auto c=cv::Point2f(b.x+b.width*.5f,b.y+b.height*.5f);
 bool plane=false;
 for(auto i=at(e.start-5.5);i!=flashes.end()&&i->t<=e.end+.1&&!plane;++i){
 if(cv::norm(i->p-c)>400)continue;
 int trials=0;
 for(auto j=at(i->t+.38);j!=flashes.end()&&j->t<=i->t+1.85&&!plane&&++trials<=80;++j){
 auto step=j->p-i->p;double dt=j->t-i->t;double d=cv::norm(step);
 if(d<3||d/dt>85||i->t+3*dt<e.start-.12)continue;
 if(cv::norm(i->p+step*((e.mid-i->t)/dt)-c)>max(3.5,hypot(b.width,b.height)*.19))continue;
 if(max(b.width,b.height)>10+1.6*d/dt*(e.end-e.start+.12))continue;
 plane=true;
 for(int k=2;k<=3;k++){bool hit=false;double t=i->t+k*dt;
 for(auto z=at(t-.13);z!=flashes.end()&&z->t<=t+.13;++z)if(cv::norm(z->p-(i->p+step*k))<=max(3.,d*.09)){hit=true;break;}
 if(!hit){plane=false;break;}}
 }}
 if(plane){e.vote=-2;e.reason=L"周期闪灯";}
 }
}
