#include <condition_variable>
#include <deque>
#include <memory>
namespace movie {
#include "detect.h"
struct Time{int64_t value;int32_t scale;uint32_t flags;int64_t epoch;};
struct Span{Time start,length;};
struct Transform{double a,b,c,d,x,y;};
template<class T> T geometry(Obj o,const char*sel){
#if defined(__x86_64__)
 T t;api<void>("objc_msgSend_stret",&t,o,api<Obj>("sel_registerName",sel));return t;
#else
 return send<T>(o,sel);
#endif
}
Obj asset(P p){return send(cls("AVURLAsset"),"URLAssetWithURL:options:",send(cls("NSURL"),"fileURLWithPath:",str(p.string())),(Obj)0);}
vector<P> sources;P dest;vector<Event> events;
bool scanClip(P p,vector<Event>&out,bool sensitive){
 Pool pool;auto a=asset(p);auto tracks=send(a,"tracksWithMediaType:",key("AVMediaTypeVideo"));
 if(!send<U>(tracks,"count"))return false;
 auto track=send(tracks,"objectAtIndex:",U(0));auto tr=geometry<Transform>(track,"preferredTransform");
 Obj err=nullptr;auto reader=send(cls("AVAssetReader"),"assetReaderWithAsset:error:",a,&err);
 auto fmt=send(cls("NSDictionary"),"dictionaryWithObject:forKey:",send(cls("NSNumber"),"numberWithInt:",int(0x42475241)),key("kCVPixelBufferPixelFormatTypeKey"));
 auto output=send(cls("AVAssetReaderTrackOutput"),"assetReaderTrackOutputWithTrack:outputSettings:",track,fmt);
 if(!reader||!output||!send<bool>(reader,"canAddOutput:",output))return false;
 send<void>(reader,"addOutput:",output);if(!send<bool>(reader,"startReading"))return false;
 Detector d;d.path=p;d.sensitive=sensitive;int count=0;
 while(!stopped){
 while(::paused&&!stopped)usleep(40000);
 Pool pp;Ref sample{send(output,"copyNextSampleBuffer")};if(!sample.p)break;
 auto im=api<Obj>("CMSampleBufferGetImageBuffer",sample.p);if(!im)continue;
 auto tm=api<Time>("CMSampleBufferGetPresentationTimeStamp",sample.p);
 double t=api<double>("CMTimeGetSeconds",tm);if(!isfinite(t))continue;
 if(api<int>("CVPixelBufferLockBaseAddress",im,U(1)))continue;
 Mat b;
 try{
 int w=api<U>("CVPixelBufferGetWidth",im),h=api<U>("CVPixelBufferGetHeight",im);
 Mat bgra(h,w,CV_8UC4,api<Obj>("CVPixelBufferGetBaseAddress",im),api<U>("CVPixelBufferGetBytesPerRow",im));
 Mat small;double f=768./max(w,h);cv::resize(bgra,small,{},f,f,cv::INTER_AREA);cv::cvtColor(small,b,cv::COLOR_BGRA2BGR);
 }catch(...){api<int>("CVPixelBufferUnlockBaseAddress",im,U(1));throw;}
 api<int>("CVPixelBufferUnlockBaseAddress",im,U(1));
 if(abs(tr.b)>.5)cv::rotate(b,b,tr.b>0?cv::ROTATE_90_CLOCKWISE:cv::ROTATE_90_COUNTERCLOCKWISE);
 else if(tr.a<0)cv::rotate(b,b,cv::ROTATE_180);
 if(tr.a*tr.d-tr.b*tr.c<0)cv::flip(b,b,1);
 d.feed(b,t);count++;
 }
 if(stopped||!count||send<long>(reader,"status")!=2)return false;
 d.window();d.pool.close();if(d.pool.failed)return false;
 rejectTracks(d.events,sensitive);checkAircraft(d.events,d.flashes);
 for(auto&e:d.events)out.push_back(move(e));return true;
}
void scanAll(bool deep){
 vector<Event> batch;int bad=0;
 for(auto&p:sources){if(stopped)break;try{if(!scanClip(p,batch,deep))bad++;}catch(...){bad++;}done++;}
 if(stopped)return;
 stable_sort(batch.begin(),batch.end(),[](auto&a,auto&b){if(a.path.filename()!=b.path.filename())return a.path.filename()<b.path.filename();return a.mid<b.mid;});
 events.swap(batch);if(bad)problem=to_string(bad)+" 个视频无法解码，请检查 macOS 格式支持。";
}
void clip(P file,P to,double begin,double end){
 Pool pool;auto a=asset(file);double duration=api<double>("CMTimeGetSeconds",geometry<Time>(a,"duration"));
 end=min(end,duration);begin=max(0.,begin);if(end<=begin)throw 1;
 auto session=send(cls("AVAssetExportSession"),"exportSessionWithAsset:presetName:",a,key("AVAssetExportPresetPassthrough"));
 if(!session)throw 1;
 send<void>(session,"setOutputURL:",send(cls("NSURL"),"fileURLWithPath:",str(to.string())));
 send<void>(session,"setOutputFileType:",key("AVFileTypeQuickTimeMovie"));
 auto ct=[](double t){return api<Time>("CMTimeMakeWithSeconds",t,60000);};
 send<void>(session,"setTimeRange:",Span{ct(begin),ct(end-begin)});
 atomic<bool> complete=false;auto flag=&complete;
 send<void>(session,"exportAsynchronouslyWithCompletionHandler:",^{flag->store(true);});
 while(!complete){if(stopped)send<void>(session,"cancelExport");usleep(50000);}
 if(send<long>(session,"status")!=3)throw 1;
}
void exportClips(double pre,double post,bool merge,bool undecided){
 struct Range{P p;double a,b;};vector<Range> cuts;
 for(auto&e:events)if(e.vote==1||(undecided&&e.vote==0)){
 double a=max(0.,e.start-pre),b=e.end+post;
 if(merge&&!cuts.empty()&&cuts.back().p==e.path&&a<=cuts.back().b)cuts.back().b=max(b,cuts.back().b);
 else cuts.push_back({e.path,a,b});}
 if(cuts.empty()){problem="没有可导出的片段";return;}
 total=int(cuts.size());P out;for(int n=1;;n++){out=dest/("MeteorLens_视频_"+to_string(n));if(fs::create_directory(out))break;}
 for(auto&c:cuts){if(stopped)return;clip(c.p,out/(c.p.stem().string()+"_"+to_string(done.load()+1)+".mov"),c.a,c.b);done++;}
 problem="已导出 "+to_string(done.load())+" 段到 "+out.string();
}
void results(){
 J a=J::array();for(int i=0;i<events.size();i++){auto&e=events[i];a.push_back(J::array({i,0,e.vote==-2?3:1,e.vote,e.path.filename().string()+" · "+to_string(int(e.mid*100)/100.) .substr(0,to_string(int(e.mid*100)/100.).find('.')+3)+" s",false,false}));}
 js("results("+a.dump()+","+to_string(sources.size())+",0)");
}
void show(int i){
 auto&e=events.at(i);J frames=J::array();
 for(auto&f:e.frames)if(f.jpg)frames.push_back(J::array({f.t,string(f.jpg->begin(),f.jpg->end())}));
 js("playClip("+to_string(i)+","+frames.dump()+","+J::array({e.box.x,e.box.y,e.box.width,e.box.height}).dump()+")");
}
}
