#include <setjmp.h>
extern "C" {
#include <jpeglib.h>
#include <jpegint.h>
}
namespace onepass{
struct State{
 jpeg_decompress_struct c{};
 jpeg_error_mgr err{};
 jmp_buf fail;
 decltype(jpeg_color_deconverter::color_convert) convert=nullptr;
 uchar *plane=nullptr;
 size_t lines=0;
 ~State(){if(c.mem)jpeg_destroy_decompress(&c);}
};
inline void error(j_common_ptr c){longjmp(static_cast<State*>(c->client_data)->fail,1);}
inline void capture(j_decompress_ptr c,JSAMPIMAGE input,JDIMENSION start,JSAMPARRAY output,int n){
 auto &s=*static_cast<State*>(c->client_data);
 for(int i=0;i<n&&s.lines<c->output_height;i++,s.lines++)memcpy(s.plane+s.lines*c->output_width,input[0][start+i],c->output_width);
 s.convert(c,input,start,output,n);
}
inline atomic<int> calls=0;
bool decode(const vector<uchar>&bytes,Mat&rgb,Mat&gray){
 auto owner=make_unique<State>();auto &s=*owner;auto &c=s.c;
 c.err=jpeg_std_error(&s.err);s.err.error_exit=error;c.client_data=&s;
 if(setjmp(s.fail))return false;
 jpeg_create_decompress(&c);jpeg_mem_src(&c,bytes.data(),static_cast<unsigned long>(bytes.size()));
 if(jpeg_read_header(&c,TRUE)!=JPEG_HEADER_OK||c.jpeg_color_space!=JCS_YCbCr||c.data_precision!=8||c.image_width*uint64_t(c.image_height)>400000000)return false;
 c.scale_num=1;c.scale_denom=2;c.out_color_space=JCS_EXT_BGR;
 if(!jpeg_start_decompress(&c)||!c.cconvert||!c.cconvert->color_convert)return false;
 rgb.create(c.output_height,c.output_width,CV_8UC3);gray.create(rgb.size(),CV_8U);
 s.convert=c.cconvert->color_convert;s.plane=gray.data;c.cconvert->color_convert=capture;
 while(c.output_scanline<c.output_height){JSAMPROW ptr=rgb.ptr(c.output_scanline);if(!jpeg_read_scanlines(&c,&ptr,1))return false;}
 if(!jpeg_finish_decompress(&c)||s.lines!=size_t(gray.rows)||s.err.num_warnings)return false;
 calls++;return true;
}
}
