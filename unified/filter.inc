 for(int i=1;i+1<size;i++){
  auto &ls=rows[i].lines;
  ls.erase(remove_if(ls.begin(),ls.end(),[&](const Line& l){
   if(l.plane)return false;
   for(const auto& z:data[i]){
    const auto& a=z.l;
    if(z.bright||!haloOnly(z.ghost)||tie(l.x,l.y,l.u,l.v)!=tie(a.x,a.y,a.u,a.v))continue;
    // Only a strong, parallel, overlapping trail in an adjoining image
    // can explain a halo. Never reject an independent bright detection.
    for(auto &own:data[i])if(own.bright&&own.l.same(l))return false;
    for(int j:{i-1,i+1})if(abs(rows[j].ts-rows[i].ts)<180)
     for(auto &other:data[j]){
      auto &b=other.l;
      if(b.raw<35||b.raw<1.4*a.raw||b.cross(l)>.2*b.L()*l.L())continue;
      if(b.offset(l)<=14*b.L()&&b.dist(l)<b.L()+l.L())return true;
     }
   }
   return false;
  }),ls.end());
 }
