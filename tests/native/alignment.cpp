#include "../../src/interface/Alignment.h"
#include <random>
#include <cmath>
using namespace astrotrails;
int main() {
   constexpr int w=600,h=480;
   std::mt19937 rng(31);
   Plane ref(w*h,.01f);
   for(int i=0;i<150;++i) {
      int u=30+rng()%(w-60),v=30+rng()%(h-60);
      double amp=.01+.001*(rng()%100);
      for(int y=-5;y<=5;++y)for(int x=-5;x<=5;++x)
         ref[(v+y)*w+u+x]+=amp*std::exp(-.25*(x*x+y*y));
   }
   for(Offset d: {Offset{},Offset{0,-1,true},Offset{4,0},Offset{2,-5},Offset{-16,16}}) {
      Plane a=ref;
      for(auto& v:a)v=std::sqrt(v);
      MapLayer(a,w,h,d);
      auto r=Match(ref,a,w,h,true);
      if(r.x!=d.x || r.y!=d.y || r.reverse!=d.reverse)return 1;
   }
   Plane other=ref;
   MapLayer(other,w,h,{42,22});
   try{Match(ref,other,w,h,true);return 2;}catch(const AlignmentError&){}
   try{Match(ref,Plane(w*h),w,h,true);return 3;}catch(const AlignmentError&){}
   Plane dot(20);dot[6]=1;
   MapLayer(dot,5,4,{2,-1,true});
   if(dot[16]!=1 || dot[6])return 4;
   // The typical star of the field sets the white balance, whatever the camera response.
   std::vector<Plane> rgb(3,ref);
   const double camera[]{.78,1,.61};
   for(int k=0;k<3;++k)for(auto& v:rgb[k])v=float(.01*(k+1)+camera[k]*(v-.01));
   auto g=StarBalance(rgb,w,h);
   if(std::abs(g[0]*.78-1.06)>.03 || g[1]!=1 || std::abs(g[2]*.61-.85)>.03)return 5;
   if(StarBalance({Plane(w*h,.1f),Plane(w*h,.1f),Plane(w*h,.1f)},w,h)[1]!=0)return 6;
}
