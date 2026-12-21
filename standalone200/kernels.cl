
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
