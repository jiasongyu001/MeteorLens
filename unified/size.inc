 RECT r{};SystemParametersInfoW(SPI_GETWORKAREA,0,&r,0);
 int aw=r.right-r.left,ah=r.bottom-r.top;
 constexpr auto initialSize=[](int x,int y){
   bool full=x<1920||y<1080;
   bool grow=x*4/5>1920&&y*4/5>1080;
   return POINT{full?x:grow?x*4/5:1920,full?y:grow?y*4/5:1080};
 };
 static_assert(initialSize(1366,728).x==1366&&initialSize(1366,728).y==728);
 static_assert(initialSize(2400,1350).x==1920&&initialSize(2560,1320).y==1080);
 static_assert(initialSize(3840,2088).x==3072&&initialSize(3840,2088).y==1670);
 auto size0=initialSize(aw,ah);
 int w=size0.x,h=size0.y;
 bool maximize=aw<1920||ah<1080;
