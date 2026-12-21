struct ExportOptions{
 double before=2,after=2;bool merge=false;int mode=0,res=0,fps=0,quality=0,audio=0,depth=0,container=0;
} options;
struct Segment{P src;double start,end;vector<int> ids;};
atomic<int> planned=0;
wstring secondsLabel(double x){auto s=num(x);while(s.back()=='0')s.pop_back();if(s.back()=='.')s.pop_back();return s;}
double lastFrameEnd(const Event&e){
 double dt=.04;
 for(size_t i=0;i<e.frames.size();++i){
 double t=e.frames[i].t;if(t>e.end+.00001&&t-e.end<.5)return t;
 if(i&&t<=e.end+.00001&&t>e.frames[i-1].t)dt=t-e.frames[i-1].t;
 }
 return e.end+dt;
}
vector<Segment> plan(const ExportOptions&o){
 vector<Segment> v,out;
 for(int i=0;i<(int)events.size();i++){auto&e=events[i];if(e.vote==1)v.push_back({e.path,max(0.,e.start-o.before),lastFrameEnd(e)+o.after,{i}});}
 stable_sort(v.begin(),v.end(),[](auto&a,auto&b){return a.src==b.src?a.start<b.start:a.src<b.src;});
 for(auto&s:v){
 if(o.merge&&!out.empty()&&out.back().src==s.src&&s.start<out.back().end-1e-7){
 auto&b=out.back();b.end=max(b.end,s.end);b.ids.push_back(s.ids.front());
 }else out.push_back(move(s));}
 return out;
}
P segmentName(const Segment&s,int n,const ExportOptions&o){
 wstring ext=o.container?vector<wstring>{L"",L".mp4",L".mov",L".mkv"}[o.container]:(o.mode||o.audio==1||o.audio==2?wstring(L".mp4"):s.src.extension().wstring());
 wstring id=to_wstring(n+1);return wstring(id.size()<4?4-id.size():0,L'0')+id+L"_"+s.src.stem().wstring()+ext;
}
bool renderSegment(const Segment&s,P dest,const ExportOptions&o){
 wstring args=L"-n -loglevel error -ss "+num(s.start)+L" -i "+quote(s.src)+L" -t "+num(s.end-s.start)+L" -map 0:v:0 ";
 args+=o.audio==3?L"-an ":o.audio==2?L"-map 0:a? -c:a aac -b:a 128k ":o.audio==1?L"-map 0:a? -c:a aac -b:a 192k ":L"-map 0:a? -c:a copy ";
 if(!o.mode)args+=L"-c:v copy -map_metadata 0 ";
 else{

 if(o.res){
 wstring side=vector<wstring>{L"",L"3840",L"2560",L"1920",L"1280"}[o.res];
 args+=L"-vf \"scale=w='min(iw,"+side+L")':h='min(ih,"+side+L")':force_original_aspect_ratio=decrease:force_divisible_by=2:flags=lanczos\" ";
 }else args+=L"-vf \"scale=trunc(iw/2)*2:trunc(ih/2)*2\" ";
 if(o.fps)args+=L"-r "+vector<wstring>{L"",L"5",L"10",L"15",L"24",L"25",L"30",L"50",L"60"}[o.fps]+L" ";
 else args+=L"-fps_mode passthrough ";
 args+=L"-c:v libx264 -preset veryfast -crf "+vector<wstring>{L"16",L"14",L"16",L"20",L"24"}[o.quality]+vector<wstring>{L" ",L" -pix_fmt yuv420p ",L" -pix_fmt yuv420p10le "}[o.depth];
 if(o.container!=3)args+=L"-movflags +faststart ";
 }
 auto tmp=dest.parent_path()/(L"writing_"+dest.filename().wstring());
 if(fs::exists(tmp)||fs::exists(dest))return false;
 bool ok=run(args+quote(tmp),[](Mat,double){});
 error_code ec;if(ok&&fs::file_size(tmp,ec)>0&&!ec){fs::rename(tmp,dest,ec);if(!ec)return true;}
 fs::remove(tmp,ec);return false;
}
void exportClips(){
 auto jobs=plan(options);planned=int(jobs.size());
 SYSTEMTIME t;GetLocalTime(&t);wchar_t s[80];swprintf_s(s,L"流星视频精选_%04d%02d%02d_%02d%02d%02d_%03d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
 exported=output/s;if(!fs::create_directory(exported))throw runtime_error("dir");
 ofstream csv(exported/L"判定记录.csv",ios::binary);if(!csv)throw runtime_error("csv");
 csv<<"\xef\xbb\xbf编号,视频路径,候选开始秒,候选结束秒,参考秒,判定,导出状态,输出文件,计划开始秒,计划结束秒,片前秒,片后秒,模式,合并重叠\r\n";
 vector<string> notes(events.size(),"未导出"),names(events.size());vector<pair<double,double>> ranges(events.size());
 for(int n=0;n<int(jobs.size())&&!cancelWork;n++){
 auto&j=jobs[n];auto name=segmentName(j,n,options);currentFile=n+1;
 bool ok=renderSegment(j,exported/name,options);
 if(!ok&&!cancelWork){failed++;if(errorText.size()<160)errorText+=name.wstring()+L" ";}
 for(int i:j.ids){notes[i]=ok?"已导出":cancelWork?"已取消":"失败";if(ok)names[i]=name.u8string();ranges[i]={j.start,j.end};}}
 int i=0;for(auto&e:events){
 csv<<i+1<<",\""<<e.path.u8string()<<"\","<<fixed<<setprecision(3)<<e.start<<","<<e.end<<","<<e.mid<<","<<(e.vote==1?"保留":e.vote==-2?"疑似干扰":e.vote<0?"排除":"待判")<<","<<notes[i]<<",\""<<names[i]<<"\",";
 if(ranges[i].second>0)csv<<ranges[i].first<<","<<ranges[i].second;else csv<<",";
 csv<<","<<options.before<<","<<options.after<<","<<(options.mode?"H.264":options.audio||options.container?"视频直拷":"原画质")<<","<<(options.merge?"是":"否")<<"\r\n";++i;}
 csv.flush();if(!csv)throw runtime_error("write");
}
