#include "../../src/detection/Detection.h"
#include <cmath>
#include <random>
#include <iostream>

using namespace astrotrails;
int main() {
   // Synthetic registered series with static stars, noise, a gap and a crossing.
   constexpr int W=1200,H=900;
   Catalog catalog;
   for(int i=0;i<7;++i)catalog.frames.push_back({std::to_string(i),"field","G","",W,H,1,i<5?30.:60.});
   auto load=[](const Frame& f) {
      int id=std::stoi(f.file);
      std::mt19937 rng(id);
      std::normal_distribution<float> noise(0,0.001f);
      Plane raw(W*H);
      for(int y=0;y<H;++y)for(int x=0;x<W;++x){
         float v=0.2f+noise(rng)+0.01f*id;
         if(x%110<6 && y%70<6) v+=0.1f;
         if(id==1 && x>80 && x<1100 && (x<450||x>474) && std::abs(y-100.-0.5*x)<3)v+=0.025f;
         if(id==1 && y>100 && y<800 && std::abs(x-620)<3)v+=0.025f;
         if(id==3 && y==5)v+=0.1f;
         raw[y*W+x]=v;
      }
      return Bin(raw.data(),W,H);
   };
   auto r=Detect(catalog,load);
   std::cout<<r.Summary(false);
   if(r.processed!=5 || r.errors.size()!=1 || r.trails.size()!=2)return 1;
   bool vertical=false,diagonal=false;
   for(auto& d:r.trails){
      if(d.file!="1")return 2;
      auto& l=d.line;
      if(std::abs(l.c*620+l.s*150-l.rho)<4 && std::abs(l.c*620+l.s*750-l.rho)<4)vertical=true;
      if(std::abs(l.c*100+l.s*150-l.rho)<4 && std::abs(l.c*1000+l.s*600-l.rho)<4)diagonal=true;
   }
   if(!vertical||!diagonal)return 3;
   auto stopped=Detect(catalog,load,[](size_t,size_t){return false;});
   if(!stopped.cancelled || stopped.processed)return 4;
   if(!FindLines({},W,H).empty())return 5;
   std::vector<Point> edge;
   for(int x=20;x<1150;x+=3)edge.push_back({x,19,55});
   if(!FindLines(edge,W,H).empty())return 7;
   for(int x=20;x<330;x+=3)edge.push_back({x,840-2*x,50});
   auto lines=FindLines(edge,W,H);
   if(lines.size()!=1 || lines[0].t1-lines[0].t0<600)return 8;
   auto flat=Detect(catalog,[](const Frame&){return Plane((W/3)*(H/3),0.2f);});
   if(!flat.trails.empty())return 9;
   auto interrupted=Detect(catalog,load,[](size_t n,size_t){return n<2;});
   if(!interrupted.cancelled||interrupted.processed!=2||interrupted.trails.size()!=2)return 10;
   auto broken=Detect(catalog,[](const Frame&){return Plane{};});
   if(broken.errors.empty()||broken.processed)return 11;
   std::vector<Detection> series;
   for(int i=0;i<4;i++)series.push_back({std::to_string(i),{0.6,0.8,100.+i,12,712,1,400}});
   series.push_back({"4",{0.6,0.8,102,712,1412,1,400}});
   if(RemoveStationary(series)!=4||series.size()!=1||series[0].file!="4")return 12;
   series.resize(6,series.front());
   if(RemoveStationary(series)!=0)return 13;
   std::vector<Point> split;
   for(int x=80;x<1120;x+=3)if(x<500||x>700)split.push_back({x,300,65});
   auto joined=FindLines(split,W,H);
   if(joined.size()!=1||joined[0].t1-joined[0].t0<1000||joined[0].coverage>=0.95)return 14;
   std::vector<Point> pair;
   for(int x=100;x<800;x+=3){
      pair.push_back({x,301,180});
      pair.push_back({x+180,310,95});
   }
   auto branches=FindLines(pair,W,H);
   if(branches.size()!=2)return 15;
   for(auto& branch:branches)if(std::abs(branch.t1-branch.t0-700)>60)return 16;
   // Distinct parallel paths beyond a gap must not join.
   for(auto& p:split)if(p.x>700)p.y+=15;
   if(FindLines(split,W,H).size()!=2)return 17;
   Series repeated(W,H,8);
   for(int i=0;i<8;++i){
      std::vector<Point> frame;
      for(int x=40+i*42;x<850+i*30;x+=3)frame.push_back({x,301,60});
      if(i==2)for(int y=91;y<805;y+=3)frame.push_back({421,y,70});
      repeated.Add(i,std::to_string(i),std::move(frame));
   }
   Results rr;
   repeated.Finish(rr);
   if(rr.stationary!=8||rr.trails.size()!=1||rr.trails.front().file!="2")return 18;
   Series tracking(W,H,1);
   std::vector<Point> streaks;
   for(int y=70;y<=790;y+=90)
      for(int x=190;x<=850;x+=3)streaks.push_back({x,y,100});
   for(int y=40;y<=850;y+=3)streaks.push_back({550,y,110});
   tracking.Add(0,"drift",std::move(streaks));
   Results drift;
   tracking.Finish(drift);
   if(drift.tracking.size()!=1||drift.trails.size()!=1||std::abs(drift.trails[0].line.c)<0.99)return 19;
   r.trails[0].file="=a,\"b";
   if(r.Csv().find("\"'=a,\"\"b\"")==std::string::npos)return 6;
   return 0;
}
