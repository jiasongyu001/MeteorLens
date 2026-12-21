#include <CL/cl.h>
#include <mutex>
namespace accel {
constexpr size_t N=2304*1536;
const char *source=R"CLC(
int reflect(int x,int n){return min(abs(x),abs(2*n-2-x));}
kernel void horizontal(global const uchar* src,global ushort2* tmp){
 int x=get_global_id(0),y=get_global_id(1),i=y*2304+x;
 int s=0,b=0;
 #pragma unroll
 for(int a=-7;a<=7;a++){
 int v=src[y*2304+reflect(x+a,2304)];
 b+=v;s+=v*(a==0?120:abs(a)==1?60:abs(a)==2?8:0);
 }
 tmp[i]=(ushort2)(s,b);
}
kernel void vertical(global const ushort2* tmp,global uchar* highpass){
 int x=get_global_id(0),y=get_global_id(1),i=y*2304+x;
 int s=0,b=0;
 #pragma unroll
 for(int a=-7;a<=7;a++){
 ushort2 v=tmp[reflect(y+a,1536)*2304+x];
 b+=v.y;s+=v.x*(a==0?120:abs(a)==1?60:abs(a)==2?8:0);
 }
 highpass[i]=max(0,((s+32768)>>16)-(b+112)/225);
}
kernel void expand5(global const uchar* src,global uchar* dst){
 int x=get_global_id(0),y=get_global_id(1);uchar v=0;
 #pragma unroll
 for(int a=-2;a<=2;a++){
 int row=clamp(y+a,0,1535)*2304;
 #pragma unroll
 for(int b=-2;b<=2;b++)v=max(v,src[row+clamp(x+b,0,2303)]);
 }
 dst[y*2304+x]=v;
}

#pragma OPENCL FP_CONTRACT OFF
// Layout is row-major; use host trigonometric constants and nearest-even rounding.
kernel void houghVotes(global const int2* points,global const int4* jobs,
 global const float2* trig,global int* peaks){
 int task=get_group_id(1),angle=get_group_id(0),lane=get_local_id(0);
 int4 j=jobs[task];
 if(angle>=j.z)return;
 float2 t=trig[angle*(720/j.z)];
 local int bins[4096];
 for(int r=lane;r<j.w+2;r+=get_local_size(0))bins[r]=0;
 barrier(CLK_LOCAL_MEM_FENCE);
 int peak=0;
 for(int i=lane;i<j.y;i+=get_local_size(0)){
  int2 p=points[j.x+i];
  int r=convert_int_rte((float)p.x*t.x+(float)p.y*t.y);
  // negative slope: shift using width stored separately in metadata
  if(t.x<0)r+=jobs[task+32].x;
  peak=max(peak,1+atomic_inc(&bins[r]));
 }
 barrier(CLK_LOCAL_MEM_FENCE);
 bins[lane]=peak;
 barrier(CLK_LOCAL_MEM_FENCE);
 for(int s=get_local_size(0)/2;s;s>>=1){
  if(lane<s)bins[lane]=max(bins[lane],bins[lane+s]);
  barrier(CLK_LOCAL_MEM_FENCE);
 }
 if(!lane)peaks[task*720+angle]=bins[0];
}
kernel void temporal(global const float* prev,global const float* cur,global const float* next,global float* dest,int mode){
 int i=get_global_id(0);
 if(mode==2){
  global const uchar *p=(global const uchar*)prev,*b=(global const uchar*)cur,*d=(global const uchar*)next;
  global uchar *out=(global uchar*)dest;
  out[i]=sub_sat(b[i],convert_uchar_sat_rte((float)max(p[i],d[i])*0.66f));
 }else{
  float r=fmax(prev[i],next[i]);
  dest[i]=cur[i]-(mode==0?fmax(r-2.2f,0.0f):r);
 }
}

)CLC";
#define APIS(X) X(clGetPlatformIDs) X(clGetDeviceIDs) X(clGetDeviceInfo) X(clCreateContext) X(clCreateCommandQueue) X(clCreateProgramWithSource) X(clBuildProgram) X(clCreateKernel) X(clCreateBuffer) X(clSetKernelArg) X(clEnqueueWriteBuffer) X(clEnqueueReadBuffer) X(clEnqueueNDRangeKernel) X(clReleaseMemObject) X(clReleaseKernel) X(clReleaseProgram) X(clReleaseCommandQueue) X(clReleaseContext) X(clGetProgramBuildInfo)
struct Engine {
#define DECL(F) decltype(&::F) F=nullptr;
 APIS(DECL)
#undef DECL
 mutex lock;atomic<bool> live=false;atomic<int> frames=0;
 HMODULE dll{};cl_context ctx{};cl_command_queue q{};cl_program program{};cl_kernel k[3]{};cl_mem buf[4]{};
 char name[256]{},log[4096]{};
 #include "dispatch.inc"
 ~Engine(){
 if(hist)clReleaseKernel(hist);if(temporal)clReleaseKernel(temporal);
 for(auto b:buf)if(b)clReleaseMemObject(b);
 for(auto a:k)if(a)clReleaseKernel(a);
 if(program)clReleaseProgram(program);if(q)clReleaseCommandQueue(q);if(ctx)clReleaseContext(ctx);if(dll)FreeLibrary(dll);}
 bool init(){
 wchar_t sys[MAX_PATH];if(!GetSystemDirectory(sys,MAX_PATH))return false;
 dll=LoadLibraryW((wstring(sys)+L"\\OpenCL.dll").c_str());if(!dll)return false;
#define LOAD(F) F=reinterpret_cast<decltype(F)>(GetProcAddress(dll,#F));if(!F)return false;
 APIS(LOAD)
#undef LOAD
 cl_platform_id platforms[16];cl_uint count=0;if(clGetPlatformIDs(16,platforms,&count))return false;
 cl_device_id device=nullptr;uint64_t best=0;
 for(unsigned i=0;i<min(16u,count);i++){
 cl_device_id devices[16]{};cl_uint n=0;if(clGetDeviceIDs(platforms[i],CL_DEVICE_TYPE_GPU,16,devices,&n))continue;
 for(unsigned j=0;j<min(16u,n);j++){
 auto d=devices[j];cl_uint units=0,clock=0;cl_bool available=0,compiler=0,shared=1;cl_ulong local=0;size_t group=0;
 auto info=[&](cl_device_info key,auto &out){clGetDeviceInfo(d,key,sizeof(out),&out,nullptr);};
 info(CL_DEVICE_AVAILABLE,available);info(CL_DEVICE_COMPILER_AVAILABLE,compiler);info(CL_DEVICE_LOCAL_MEM_SIZE,local);info(CL_DEVICE_MAX_WORK_GROUP_SIZE,group);
 info(CL_DEVICE_MAX_COMPUTE_UNITS,units);info(CL_DEVICE_MAX_CLOCK_FREQUENCY,clock);info(CL_DEVICE_HOST_UNIFIED_MEMORY,shared);
 if(!available||!compiler||local<16384||group<128)continue;
 uint64_t score=1+uint64_t(units)*clock+(!shared?(1ull<<40):0);if(score>best){best=score;device=d;}
 }}
 if(!device)return false;
 clGetDeviceInfo(device,CL_DEVICE_NAME,sizeof(name),name,nullptr);
 ctx=clCreateContext(nullptr,1,&device,nullptr,nullptr,nullptr);if(!ctx)return false;
 q=clCreateCommandQueue(ctx,device,0,nullptr);if(!q)return false;
 program=clCreateProgramWithSource(ctx,1,&source,nullptr,nullptr);if(!program)return false;
 if(clBuildProgram(program,1,&device,nullptr,nullptr,nullptr)){clGetProgramBuildInfo(program,device,CL_PROGRAM_BUILD_LOG,sizeof(log),log,nullptr);return false;}
 for(int i=0;i<4;i++){buf[i]=clCreateBuffer(ctx,CL_MEM_READ_WRITE,i==1?4*N:N,nullptr,nullptr);if(!buf[i])return false;}
 const char* names[]={"horizontal","vertical","expand5"};
 for(int i=0;i<3;i++){k[i]=clCreateKernel(program,names[i],nullptr);if(!k[i]||clSetKernelArg(k[i],0,sizeof(cl_mem),&buf[i])||clSetKernelArg(k[i],1,sizeof(cl_mem),&buf[i+1]))return false;}
 if(!initializeKernels())return false;
 live=true;return true;
 }
 bool run(const Mat& src,Mat& h,Mat& d){
 if(!live||!src.isContinuous()||src.type()!=CV_8UC1||src.total()!=N)return false;
 h.create(src.size(),CV_8U);d.create(src.size(),CV_8U);
 lock_guard<mutex> guard(lock);
 if(!live)return false;
 size_t sz[]={2304,1536};
 if(clEnqueueWriteBuffer(q,buf[0],CL_TRUE,0,N,src.data,0,nullptr,nullptr))return live=false;
 for(auto a:k)if(clEnqueueNDRangeKernel(q,a,2,nullptr,sz,nullptr,0,nullptr,nullptr))return live=false;
 if(clEnqueueReadBuffer(q,buf[2],CL_TRUE,0,N,h.data,0,nullptr,nullptr)||clEnqueueReadBuffer(q,buf[3],CL_TRUE,0,N,d.data,0,nullptr,nullptr))return live=false;
 frames++;return true;
 }
} engine;
atomic<bool> enabled=false;
}
#undef APIS
