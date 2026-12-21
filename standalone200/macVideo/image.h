struct Point{double x,y;};struct Rect{Point p,size;};
using U=unsigned long;
template<typename R,typename... A> R api(const char*key,A...args){
 auto fn=(R(*)(A...))dlsym(RTLD_DEFAULT,key);
 if(!fn)throw runtime_error(key);
 return fn(args...);
}
template<typename R=void*,typename...A> R send(void*o,const char*sel,A...args){
 return api<R>("objc_msgSend",o,api<void*>("sel_registerName",sel),args...);
}
using Obj=void*;
Obj cls(const char*n){return api<Obj>("objc_getClass",n);}
Obj str(const string&s){return send(cls("NSString"),"stringWithUTF8String:",s.c_str());}
string text(Obj s){auto p=send<const char*>(s,"UTF8String");return p?p:"";}
struct Pool{Obj p=send(send(cls("NSAutoreleasePool"),"alloc"),"init");~Pool(){send<void>(p,"drain");}};
struct Ref{Obj p;~Ref(){if(p)api<void>("CFRelease",p);}};
Obj key(const char*s){auto p=(Obj*)dlsym(RTLD_DEFAULT,s);if(!p)throw runtime_error(s);return *p;}
Mat readImage(const Row&r,bool small,Mat*gray=nullptr){
 Pool pool;
 for(auto &f:r.files){
 Obj url=send(cls("NSURL"),"fileURLWithPath:",str(f.string()));
 Ref src{api<Obj>("CGImageSourceCreateWithURL",url,(Obj)0)};
 if(!src.p)continue;
 auto opt=send(cls("NSMutableDictionary"),"dictionary");
 send<void>(opt,"setObject:forKey:",send(cls("NSNumber"),"numberWithBool:",true),key("kCGImageSourceCreateThumbnailFromImageAlways"));
 send<void>(opt,"setObject:forKey:",send(cls("NSNumber"),"numberWithInt:",small?3072:8192),key("kCGImageSourceThumbnailMaxPixelSize"));
 Ref im{api<Obj>("CGImageSourceCreateThumbnailAtIndex",src.p,U(0),opt)};
 if(!im.p)continue;
 U w=api<U>("CGImageGetWidth",im.p),h=api<U>("CGImageGetHeight",im.p);
 if(w<16||h<16)continue;
 Mat m(int(h),int(w),CV_8UC4);
 Ref cs{api<Obj>("CGColorSpaceCreateDeviceRGB")};
 Ref ctx{api<Obj>("CGBitmapContextCreate",m.data,w,h,U(8),w*4,cs.p,1u)};
 if(!ctx.p)continue;
 api<void>("CGContextDrawImage",ctx.p,Rect{{0,0},{double(w),double(h)}},im.p);
 Mat b;cv::cvtColor(m,b,cv::COLOR_RGBA2BGR);if(gray)cv::cvtColor(b,*gray,cv::COLOR_BGR2GRAY);return b;
 }
 return {};
}
string jpeg(Mat b){
 Mat m;cv::cvtColor(b,m,cv::COLOR_BGR2RGBA);
 Ref cs{api<Obj>("CGColorSpaceCreateDeviceRGB")};
 Ref ctx{api<Obj>("CGBitmapContextCreate",m.data,U(m.cols),U(m.rows),U(8),U(m.cols*4),cs.p,1u)};
 if(!ctx.p)return "";
 Ref im{api<Obj>("CGBitmapContextCreateImage",ctx.p)};
 auto rep=send(send(cls("NSBitmapImageRep"),"alloc"),"initWithCGImage:",im.p);
 auto data=send(rep,"representationUsingType:properties:",U(3),send(cls("NSDictionary"),"dictionary"));
 auto s=text(send(data,"base64EncodedStringWithOptions:",U(0)));
 send<void>(rep,"release");return s;
}
