#include <condition_variable>
#include <memory>
using Preview=shared_ptr<Bytes>;
struct PreviewPool {
 struct Work {Mat image; Preview result;};
 mutex m;condition_variable available,room;deque<Work> todo;
 vector<thread> workers;bool finish=false;atomic<bool> failed{false};int encoded=0;
 void consume(){
  for(;;){
   Work job;
   {unique_lock<mutex> lock(m);available.wait(lock,[&]{return finish||!todo.empty();});
    if(todo.empty())return;
    job=move(todo.front());todo.pop_front();}
   room.notify_one();
   if(cancelWork||failed)continue;
   try{if(!cv::imencode(".jpg",job.image,*job.result,{cv::IMWRITE_JPEG_QUALITY,88}))failed=true;}
   catch(...){failed=true;}
  }
 }
 void close(){
  {lock_guard<mutex> lock(m);finish=true;}available.notify_all();
  for(auto&t:workers)if(t.joinable())t.join();
 }
 ~PreviewPool(){close();}
 Preview request(Mat img){
  if(workers.empty()){
   unsigned n=clamp(thread::hardware_concurrency()/4,1u,4u);
   for(unsigned i=0;i<n;i++)workers.emplace_back([this]{consume();});
  }
  auto result=make_shared<Bytes>();
  {unique_lock<mutex> lock(m);room.wait(lock,[&]{return todo.size()<24;});
   todo.push_back({move(img),result});++encoded;}
  available.notify_one();return result;
 }
};
struct Frame{
 double t; Mat gray; Preview jpg; Mat color;
 Frame snapshot(PreviewPool &pool){
  if(!jpg){jpg=pool.request(color);color.release();}
  return {t,{},jpg,{}};
 }
};
