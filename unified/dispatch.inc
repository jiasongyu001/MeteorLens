
 atomic<int> differences=0,votes=0;
 cl_kernel temporal{},hist{};
 bool attach(cl_kernel kernel){
 for(int i=0;i<4;i++)if(clSetKernelArg(kernel,i,sizeof(cl_mem),&buf[i]))return false;
 return true;
 }
 bool diff(const Mat& p,const Mat& b,const Mat& d,int mode,Mat& result){
 if(!live||p.empty()||d.empty()||p.size()!=b.size()||d.size()!=b.size()||!p.isContinuous()||!b.isContinuous()||!d.isContinuous()||b.total()*b.elemSize()!=N)return false;
 Mat out(b.size(),b.type());size_t size=b.total();lock_guard<mutex> guard(lock);
 if(!live)return false;
 if(clSetKernelArg(temporal,4,sizeof(mode),&mode))return live=false;
 int j=0;for(auto ptr:{p.data,b.data,d.data})if(clEnqueueWriteBuffer(q,buf[j++],CL_TRUE,0,N,ptr,0,nullptr,nullptr))return live=false;
 if(clEnqueueNDRangeKernel(q,temporal,1,nullptr,&size,nullptr,0,nullptr,nullptr)||
 clEnqueueReadBuffer(q,buf[3],CL_TRUE,0,N,out.data,0,nullptr,nullptr))return live=false;
 result=out;differences++;return true;
 }
 bool project(const vector<cv::Point>& points,const int (&meta)[64][4],int jobs,vector<int>&out){
 if(!live||!jobs||jobs>32||points.empty()||points.size()>N/sizeof(cv::Point))return false;
 out.resize(jobs*720);
 lock_guard<mutex> guard(lock);if(!live)return false;
 size_t local[]={128,1},global[]={720*128,(size_t)jobs};
 if(clEnqueueWriteBuffer(q,buf[0],CL_TRUE,0,points.size()*sizeof(cv::Point),points.data(),0,nullptr,nullptr)||
 clEnqueueWriteBuffer(q,buf[1],CL_TRUE,0,sizeof(meta),meta,0,nullptr,nullptr)||
 clEnqueueWriteBuffer(q,buf[2],CL_TRUE,0,sizeof(trig),trig,0,nullptr,nullptr)||
 clEnqueueNDRangeKernel(q,hist,2,nullptr,global,local,0,nullptr,nullptr)||
 clEnqueueReadBuffer(q,buf[3],CL_TRUE,0,out.size()*sizeof(int),out.data(),0,nullptr,nullptr))return live=false;
 votes+=jobs;return true;
 }
 float trig[1440]{};
 bool initializeKernels(){
 temporal=clCreateKernel(program,"temporal",nullptr);hist=clCreateKernel(program,"houghVotes",nullptr);
 if(!temporal||!hist||!attach(hist)||!attach(temporal))return false;
 float theta=float(CV_PI/720);
 for(int i=0;i<720;i++){trig[2*i]=float(cos(double(i)*theta));trig[2*i+1]=float(sin(double(i)*theta));}
 return true;
 }
