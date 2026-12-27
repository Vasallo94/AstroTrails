#include "Lines.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <utility>

namespace astrotrails {
namespace {
struct Vote { int count; double c,s,rho; };
struct Hit { double t; int index; };

// Limit the influence of saturated sources and dense knots along a trail.
bool Refine(Line& line,const std::vector<Point>& points) {
   for(int pass=0;pass<4;++pass) {
      std::vector<Hit> hits;
      double r=pass==0 ? 8 : pass==1 ? 6 : 4.5;
      for(size_t j=0;j<points.size();++j) {
         auto p=points[j];
         if(std::abs(p.x*line.c+p.y*line.s-line.rho)<r)
            hits.push_back({p.y*line.c-p.x*line.s,int(j)});
      }
      if(hits.size()<38) return false;
      std::stable_sort(hits.begin(),hits.end(),[](auto a,auto b){return a.t<b.t;});
      // Pick the longest run with support in distinct twelve-pixel intervals.
      size_t first=0,last=0;
      int best=0;
      for(size_t i=0;i<hits.size();) {
         size_t j=i+1;
         int count=1;
         double edge=hits[i].t+12;
         for(;j<hits.size() && hits[j].t-hits[j-1].t<=90;++j)
            if(hits[j].t>=edge) {
               edge+=12*(1+int((hits[j].t-edge)/12));
               ++count;
            }
         if(count>best){best=count;first=i;last=j-1;}
         i=j;
      }
      line.t0=hits[first].t;
      line.t1=hits[last].t;
      line.support=int(last-first+1);
      const double length=line.t1-line.t0;
      line.coverage=best/(1+std::floor(length/12));
      if(length<240 || line.support<38) return false;
      if(pass==3) return length>=300 && line.coverage>=0.62 && line.support>=length*0.115;
      double x=0,y=0,xx=0,yy=0,xy=0,weight=0;
      for(size_t i=first;i<=last;++i) {
         auto p=points[hits[i].index];
         double w=std::min(p.weight,90);
         x+=p.x*w; y+=p.y*w; xx+=p.x*w*p.x; yy+=p.y*w*p.y; xy+=p.x*w*p.y; weight+=w;
      }
      double a=0.5*std::atan2(2*(xy-x*y/weight),xx-yy-(x*x-y*y)/weight);
      line.c=-std::sin(a);line.s=std::cos(a);line.rho=(x*line.c+y*line.s)/weight;
   }
   return false;
}

bool Same(const Line& a,const Line& b) {
   double dot=a.c*b.c+a.s*b.s;
   if(std::abs(dot)<0.9998) return false;
   double t=(a.t0+a.t1)/2;
   return std::abs(a.X(t)*b.c+a.Y(t)*b.s-b.rho)<10;
}
}

std::vector<Line> FindLines(std::vector<Point> points,int width,int height) {
   if(width<1||height<1||width>100000||height>100000) throw std::invalid_argument("Invalid geometry");
   std::erase_if(points,[=](const Point& p){
      return p.x<0 || p.y<0 || p.x>=width || p.y>=height || p.weight<=0;
   });
   if(points.size()<38) return {};
   if(points.size()>30000) {
      std::stable_sort(points.begin(),points.end(),[](auto a,auto b){return a.weight>b.weight;});
      points.resize(30000);
   }
   const int offset=int(std::ceil(std::hypot(width,height)/6))+2;
   std::vector<int> bins(2*offset+1);
   std::vector<Vote> peaks;
   for(int k=0;k<900;++k) {
      double theta=k*std::numbers::pi/900, c=std::cos(theta),s=std::sin(theta);
      std::fill(bins.begin(),bins.end(),0);
      for(auto p:points) ++bins[int((p.x*c+p.y*s)/6+offset)];
      int limit=std::max(32,int(points.size()*12.0/std::hypot(width,height)+22));
      for(int i=1;i<int(bins.size())-1;++i)
         if(bins[i]>=limit && bins[i]>bins[i-1] && bins[i]>=bins[i+1])
            peaks.push_back({bins[i],c,s,(i-offset+0.5)*6});
   }
   // std::sort breaks ties differently on each system and would change the results.
   std::stable_sort(peaks.begin(),peaks.end(),[](auto a,auto b){return a.count>b.count;});
   std::vector<Line> lines;
   int tried=0;
   for(auto v:peaks) {
      Line line{v.c,v.s,v.rho,0,0,0,0};
      // Registration padding produces steps along the frame boundary.
      // Keep oblique trails crossing that same border.
      if(std::abs(v.c)<0.017 && std::min(std::abs(v.rho),std::abs(v.rho-v.s*height))<0.025*height) continue;
      if(std::abs(v.s)<0.017 && std::min(std::abs(v.rho),std::abs(v.rho-v.c*width))<0.025*width) continue;
      bool redundant=false;
      for(const auto& l:lines) if(Same(l,line)) {redundant=true;break;}
      if(redundant) continue;
      if(++tried>140) break;
      if(!Refine(line,points)) continue;
      double mid=(line.t0+line.t1)/2;
      if(std::abs(line.c)<0.045 && std::min(line.Y(mid),height-line.Y(mid))<0.025*height) continue;
      if(std::abs(line.s)<0.045 && std::min(line.X(mid),width-line.X(mid))<0.025*width) continue;
      bool duplicate=false;
      for(auto& l:lines) if(Same(line,l)) {
         if(line.support>l.support) l=line;
         duplicate=true;
         break;
      }
      if(!duplicate)lines.push_back(line);
   }
   // A long gap can split one peak into disjoint runs. Look for a second
   // supported run on the same axis without voting across the empty gap.
   const auto firstPass=lines.size();
   for(size_t j=0;j<firstPass;++j) {
      auto l=lines[j];
      std::vector<Point> outside;
      for(auto p:points) {
         double t=l.c*p.y-l.s*p.x;
         if((t<l.t0-90 || t>l.t1+90) && std::abs(l.c*p.x+l.s*p.y-l.rho)<8)
            outside.push_back(p);
      }
      if(outside.size()>=38 && Refine(l,outside)) lines.push_back(l);
   }
   // A broad bright feature can cast several peaks. Keep independent branches
   // and crossings but suppress fits that reuse most of a stronger run.
   std::stable_sort(lines.begin(),lines.end(),[](auto& a,auto& b){return a.support>b.support;});
   std::vector<unsigned char> used(points.size(),0);
   std::vector<Line> unique;
   for(const auto& l:lines) {
      std::vector<size_t> ids;
      size_t shared=0;
      for(size_t i=0;i<points.size();++i) {
         auto p=points[i];
         double t=l.c*p.y-l.s*p.x;
         if(t>=l.t0 && t<=l.t1 && std::abs(l.c*p.x+l.s*p.y-l.rho)<4.5) {
            ids.push_back(i);
            shared+=used[i];
         }
      }
      if(shared*5>=ids.size()*3) continue;
      unique.push_back(l);
      for(auto i:ids)used[i]=1;
   }
   RefineTracks(unique,points);
   return unique;
}
}
