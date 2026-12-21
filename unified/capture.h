#pragma once
#include <ctime>
#include <cstring>
namespace capture{
struct Clock{long long sec=0;int sub=0;};
Clock read(const P& path){
 thread_local vector<unsigned char> bytes(128*1024);
 ifstream f(path,ios::binary);if(!f)return {};
 f.read((char*)bytes.data(),bytes.size());size_t n=f.gcount(),start=0;
 auto b=bytes.data();
 if(n<8)return {};
 if(b[0]==255&&b[1]==216){
  size_t j=2;
  while(j+4<=n&&b[j]==255){
   int len=b[j+2]*256+b[j+3];if(len<2||j+2+len>n||b[j+1]==218)break;
   if(b[j+1]==225&&len>=16&&!memcmp(b+j+4,"Exif\0\0",6)){start=j+10;n=j+2+len;break;}
   j+=2+len;
  }
  if(!start)return {};
 }
 b+=start;n-=start;
 bool le=b[0]=='I'&&b[1]=='I';if(!le&&!(b[0]=='M'&&b[1]=='M'))return {};
 auto u16=[&](size_t p)->unsigned{return p+2>n?0:le?b[p]+256*b[p+1]:256*b[p]+b[p+1];};
 auto u32=[&](size_t p)->size_t{return le?u16(p)+(u16(p+2)<<16):(u16(p)<<16)+u16(p+2);};
 if(u16(2)!=42)return {};
 size_t dir=u32(4);string orig,sub;
 for(int pass=0;pass<2&&dir;pass++){
  size_t child=0,count=u16(dir);if(dir+2+12*count>n)break;
  for(size_t k=0;k<count;k++){
   size_t p=dir+2+k*12,tag=u16(p);
   if(tag==0x8769&&u16(p+2)==4){child=u32(p+8);continue;}
   if((tag!=0x9003&&tag!=0x9291)||u16(p+2)!=2)continue;
   size_t len=u32(p+4),off=len<=4?p+8:u32(p+8);
   if(!len||len>64||off+len>n)continue;
   (tag==0x9003?orig:sub).assign((char*)b+off,len);
  }
  dir=child;
 }
 tm t{};
 if(orig.size()<19||sscanf(orig.c_str(),"%4d:%2d:%2d %2d:%2d:%2d",&t.tm_year,&t.tm_mon,&t.tm_mday,&t.tm_hour,&t.tm_min,&t.tm_sec)!=6||t.tm_year<1970||t.tm_year>2999)return {};
 t.tm_year-=1900;--t.tm_mon;t.tm_isdst=-1;auto v=t;auto sec=mktime(&v);
 if(sec<0||v.tm_mon!=t.tm_mon||v.tm_mday!=t.tm_mday||v.tm_hour!=t.tm_hour||v.tm_min!=t.tm_min||v.tm_sec!=t.tm_sec)return {};
 int frac=0,place=100000000;for(char c:sub){if(!place||c<'0'||c>'9')break;frac+=(c-'0')*place;place/=10;}
 return {sec,frac};
}
string natural(P f){
 auto name=f.stem().u8string();string key;
 for(size_t i=0;i<name.size();){
  if(name[i]<'0'||name[i]>'9'){key+=name[i++];continue;}
  size_t j=i;while(j<name.size()&&name[j]>='0'&&name[j]<='9')++j;
  while(i+1<j&&name[i]=='0')++i;
  key+=to_string(10000+j-i)+name.substr(i,j-i);i=j;
 }
 return key;
}
void order(Rows&rows){
 struct Item{Clock time;string key;size_t i;};
 vector<Item>a;for(size_t i=0;i<rows.size();i++){
  Clock c;for(auto&f:rows[i].files)if((c=read(f)).sec)break;
  a.push_back({c,natural(rows[i].files.front()),i});
 }
 auto path=[&](const Item&x){return rows[x.i].files[0].parent_path();};
 sort(a.begin(),a.end(),[&](auto&x,auto&y){return make_tuple(path(x),x.key,x.i)<make_tuple(path(y),y.key,y.i);});
 // Keep derived exports separate from the shutter sequence when the original exists.
 map<P,Clock> originals;for(auto& it:a)originals[P(rows[it.i].files[0]).replace_extension()]=it.time;
 vector<Item> copies;
 a.erase(remove_if(a.begin(),a.end(),[&](const Item& it){
  auto f=rows[it.i].files[0];auto stem=f.stem().u8string();
  for(size_t j=1;j<stem.size();j++)if((stem[j]=='-'||stem[j]=='_'||stem[j]==' ')&&originals.count(f.parent_path()/fs::u8path(stem.substr(0,j)))){
   auto t=originals.at(f.parent_path()/fs::u8path(stem.substr(0,j)));
   if(!it.time.sec||(t.sec==it.time.sec&&t.sub==it.time.sub)){copies.push_back(it);return true;}
  }
  return false;
 }),a.end());
 // Interpolate missing times only inside one camera folder. Never use edit dates as capture times.
 for(size_t i=0;i<a.size();){
  if(a[i].time.sec){i++;continue;}
  size_t j=i+1;while(j<a.size()&&!a[j].time.sec&&path(a[j])==path(a[i]))++j;
  bool prev=i&&path(a[i-1])==path(a[i]),next=j<a.size()&&path(a[j])==path(a[i]);
  auto lo=prev?a[i-1].time.sec:next?a[j].time.sec-(long long)(j-i+1):0LL;
  auto hi=next?a[j].time.sec:lo+j-i+1;
  for(size_t k=i;k<j;k++)a[k].time.sec=lo+max(0LL,(long long)hi-lo)*(k-i+1)/(j-i+1);
  i=j;
 }
 sort(a.begin(),a.end(),[&](auto&x,auto&y){return make_tuple(x.time.sec,x.time.sub,path(x),x.key,x.i)<make_tuple(y.time.sec,y.time.sub,path(y),y.key,y.i);});
 // Use a separated synthetic timeline for undated or same-exposure derivatives.
 long long end=a.empty()?0:a.back().time.sec;
 for(auto c:copies){end+=181;c.time.sec=end;a.push_back(c);}
 Rows out;for(auto&v:a){rows[v.i].ts=v.time.sec;out.push_back(move(rows[v.i]));}rows.swap(out);
}
}
