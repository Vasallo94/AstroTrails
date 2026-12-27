#include "Detection.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

namespace astrotrails {
Series::Series(int w,int h,size_t n):width(w),height(h),count(n) {
   if(n>=8)occupied.resize(size_t(w/3)*(h/3));
}

void Series::Add(size_t index,const std::string& file,std::vector<Point> points) {
   if(!occupied.empty()){
      auto samples=std::min<size_t>(32,count);
      for(size_t k=0;k<samples;++k)
         if((2*k+1)*count/(2*samples)==index)
            for(auto p:points)
               if(p.x>=0&&p.y>=0&&p.x/3<width/3&&p.y/3<height/3)
                  occupied[(p.y/3)*(width/3)+p.x/3]|=1u<<k;
   }
   for(auto l:FindLines(std::move(points),width,height))candidates.push_back({file,l});
}

namespace {
// Test the actual supporting cells, even if fitted endpoints vary from frame to frame.
bool Persistent(const Line& l,const std::vector<unsigned>& masks,int w,int h){
   if(masks.empty())return false;
   int n=int((l.t1-l.t0)/24);
   std::array<int,32> hits{};
   for(int k=0;k<n;++k){
      unsigned present=0;
      for(double t=l.t0+k*24;t<l.t0+(k+1)*24;t+=3)
         for(int d=-5;d<=5;d+=2){
            int x=int(std::round((l.X(t)+l.c*d-1)/3));
            int y=int(std::round((l.Y(t)+l.s*d-1)/3));
            if(x>=0&&y>=0&&x<w&&y<h)present|=masks[y*w+x];
         }
      for(;present;present&=present-1)++hits[std::countr_zero(present)];
   }
   return n>0&&std::count_if(hits.begin(),hits.end(),[n](int v){return v>=0.60*n;})>=4;
}

// A common displacement of many widely separated stars suggests tracking loss.
// Do not reject an unrelated crossing in the same frame.
bool Tracking(const Line& a,const std::vector<Detection>& frame,int w,int h){
   std::vector<double> offsets,lengths;
   for(auto& d:frame){
      auto& b=d.line;
      if(std::abs(a.c*b.s-a.s*b.c)>0.028)continue;
      double t=(b.t0+b.t1)/2,u=a.c*b.X(t)+a.s*b.Y(t);
      if(std::any_of(offsets.begin(),offsets.end(),[u](double x){return std::abs(u-x)<25;}))continue;
      offsets.push_back(u);
      lengths.push_back(b.t1-b.t0);
   }
   if(offsets.size()<8)return false;
   auto [lo,hi]=std::minmax_element(offsets.begin(),offsets.end());
   if(*hi-*lo<0.35*(std::abs(a.c)*w+std::abs(a.s)*h))return false;
   std::sort(lengths.begin(),lengths.end());
   double m=lengths[lengths.size()/2];
   return a.t1-a.t0<1.6*m&&std::count_if(lengths.begin(),lengths.end(),[m](double v){
      return v>=0.7*m&&v<=1.3*m;
   })>=6;
}
}
void Series::Finish(Results& out){
   out.stationary+=RemoveStationary(candidates);
   out.stationary+=std::erase_if(candidates,[&](auto& d){return Persistent(d.line,occupied,width/3,height/3);});
   for(size_t i=0;i<candidates.size();){
      size_t j=i+1;
      while(j<candidates.size()&&candidates[j].file==candidates[i].file)++j;
      std::vector<Detection> frame(candidates.begin()+i,candidates.begin()+j);
      bool flagged=false;
      for(auto& d:frame){
         if(frame.size()>=8&&Tracking(d.line,frame,width,height))flagged=true;
         else out.trails.push_back(d);
      }
      if(flagged)out.tracking.push_back(frame.front().file);
      i=j;
   }
}
}
