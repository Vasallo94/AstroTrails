#include "Alignment.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

namespace astrotrails {
namespace {
constexpr int radius=16, side=2*radius+1;
struct Peak { int x=0,y=0; double contrast=0; };
// A compact maximum with support on neighboring pixels. Reject hot pixels,
// registration borders and flat regions. Compare positions, not fluxes.
Peak brightest(const Plane& p,int w,int x0,int y0,int x1,int y1) {
   Peak best;
   for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x) {
      auto a=p.data()+size_t(y)*w+x;
      if(!(a[0]>0 && a[0]>=a[-1] && a[0]>=a[1] && a[0]>=a[w] && a[0]>=a[-w]))continue;
      double floor=std::max({a[-6],a[6],a[6*w],a[-6*w]});
      double signal=(a[-1]+a[1]+a[w]+a[-w])*.25-floor;
      if(std::isfinite(signal) && signal>best.contrast && signal>.15*(a[0]-floor))
         best={x,y,signal};
   }
   return best;
}
struct Votes {
   std::array<int,side*side> bins{},regions{};
   void add(int dx,int dy,int region) {
      int i=(dy+radius)*side+dx+radius;
      ++bins[i];regions[i]|=1<<region;
   }
};
}
Offset Match(const Plane& ref,const Plane& target,int w,int h,bool flip) {
   constexpr int margin=radius+6;
   if(w<2*margin+32 || h<2*margin+32 || ref.size()!=size_t(w)*h || target.size()!=ref.size())
      throw AlignmentError("Geometry");
   Votes votes[2];
   int count=0;
   int step=std::max(24,std::max(w,h)/32);
   for(int y=margin;y<h-margin;y+=step)for(int x=margin;x<w-margin;x+=step) {
      Peak a=brightest(ref,w,x,y,std::min(w-margin,x+step),std::min(h-margin,y+step));
      if(!a.contrast)continue;
      ++count;
      for(int f=0;f<=int(flip);++f){
         int u=f?w-1-a.x:a.x,v=f?h-1-a.y:a.y;
         Peak b=brightest(target,w,u-radius,v-radius,u+radius+1,v+radius+1);
         if(b.contrast)votes[f].add(f?u-b.x:b.x-u,f?v-b.y:b.y-v,(a.x>=w/2)+2*(a.y>=h/2));
      }
   }
   int best=0,runner=0;
   Offset result;
   // Compare distinct peaks, allowing one pixel of scatter around each.
   for(int pass=0;pass<2;++pass)for(int f=0;f<=int(flip);++f)
      for(int i=0;i<side*side;++i) {
         auto& v=votes[f];
         if(!v.bins[i])continue;
         int x=i%side,y=i/side,total=0,regions=0;
         if(pass && f==int(result.reverse) && std::abs(x-radius-result.x)<=2 && std::abs(y-radius-result.y)<=2)continue;
         for(int j=std::max(0,y-1);j<=std::min(side-1,y+1);++j)
            for(int k=std::max(0,x-1);k<=std::min(side-1,x+1);++k){
               total+=v.bins[j*side+k];regions|=v.regions[j*side+k];
            }
         int score=total+v.bins[i];
         if(pass)runner=std::max(runner,score);
         else if(score>best && total>=8 && total*4>=count && std::popcount(unsigned(regions))>=3) {
            best=score;result={x-radius,y-radius,bool(f)};
         }
      }
   if(!best || best<2*runner)throw AlignmentError("Ambiguous field");
   return result;
}
std::array<double,3> StarBalance(const std::vector<Plane>& rgb,int w,int h) {
   constexpr int edge=16,step=64;
   std::vector<double> red,blue;
   if(rgb.size()!=3)return {};
   for(int y=edge;y<h-edge;y+=step)for(int x=edge;x<w-edge;x+=step) {
      Peak p=brightest(rgb[1],w,x,y,std::min(w-edge,x+step),std::min(h-edge,y+step));
      if(!p.contrast)continue;
      double flux[3];
      bool ok=true;
      for(int k=0;k<3;++k) {
         std::vector<double> ring;
         double sum=0,top=0;
         int n=0;
         for(int v=-10;v<=10;++v)for(int u=-10;u<=10;++u) {
            double value=rgb[k][size_t(p.y+v)*w+p.x+u];
            int d=u*u+v*v;
            if(d<=16){sum+=value;top=std::max(top,value);++n;}
            else if(d>=64)ring.push_back(value);
         }
         std::nth_element(ring.begin(),ring.begin()+ring.size()/2,ring.end());
         double sky=n*ring[ring.size()/2];
         flux[k]=sum-sky;
         ok&=top<.8 && flux[k]>.02*sky;
      }
      if(ok){red.push_back(flux[0]/flux[1]);blue.push_back(flux[2]/flux[1]);}
   }
   if(red.size()<20)return {};
   auto median=[](std::vector<double>& v){
      std::nth_element(v.begin(),v.begin()+v.size()/2,v.end());
      return v[v.size()/2];
   };
   // Linear sRGB color of a Sun-like star. Matches a color-calibrated field.
   return {1.06/median(red),1,.85/median(blue)};
}
void MapLayer(Plane& plane,int w,int h,Offset d) {
   if(w<=0 || h<=0 || plane.size()!=size_t(w)*h)throw AlignmentError("Geometry");
   if(d.x || d.y) {
      Plane mapped(plane.size());
      for(int y=0;y<h;++y)if(y+d.y>=0 && y+d.y<h)
         for(int x=0;x<w;++x)if(x+d.x>=0 && x+d.x<w)
            mapped[size_t(y+d.y)*w+x+d.x]=plane[size_t(y)*w+x];
      mapped.swap(plane);
   }
   if(d.reverse)std::reverse(plane.begin(),plane.end());
}
}
