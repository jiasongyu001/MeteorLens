#pragma once
// The border is not a veto. A short duplicate can inherit a confirmed
// moving trail only when both ends lie inside its narrow projected strip.
bool clippedFragment(Line fragment,Line anchor){
 if(!anchor.plane||edge(fragment)>10||edge(anchor)>10)return false;
 double length=anchor.L(),shorter=fragment.L();
 if(length<10||shorter>length*.8||shorter<3)return false;
 if(anchor.cross(fragment)>.42*length*shorter)return false;
 double dx=(anchor.u-anchor.x)/length,dy=(anchor.v-anchor.y)/length;
 auto inside=[&](int x,int y){
  double s=(x-anchor.x)*dx+(y-anchor.y)*dy;
  double r=(x-anchor.x)*dy-(y-anchor.y)*dx;
  return s>=-2&&s<=length+2&&abs(r)<=2.5;
 };
 return inside(fragment.x,fragment.y)&&inside(fragment.u,fragment.v);
}
void checkFragments(Lines& lines){
 for(auto& l:lines)if(l.mode<=1&&edge(l)<=10&&!l.vote)
  for(auto& anchor:lines)if(anchor.plane!=6&&clippedFragment(l,anchor)){
   l.mode=2;l.plane=6;break;
  }
}
