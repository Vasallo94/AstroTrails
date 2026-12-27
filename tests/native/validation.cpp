#include "../../src/detection/Detection.h"
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
using namespace astrotrails;

int main(){
   Catalog c;
   constexpr int w=800,h=400;
   for(int i=0;i<5;++i)c.frames.push_back({std::to_string(i),"field","G","",w,h,1,30});
   Results r;
   // Vertical trails, increasing t goes down the sensor.
   for(int x:{90,200,300,400,500,600,4})
      r.trails.push_back({"1",{1,0,double(x),20,380,1,100}});
   r.trails.push_back({"3",{1,0,90,20,380,1,100}});
   int reads=0;
   auto load=[&](const Frame& f,int){
      ++reads;
      std::mt19937 gen(std::stoi(f.file));
      std::normal_distribution<float> noise(0,0.001);
      Plane p(w*h);
      for(int y=0;y<h;++y)for(int x=0;x<w;++x){
         auto peak=[x](double center,double width){
            return 0.02*std::exp(-0.5*std::pow((x-center)/width,2));
         };
         double v=0.1+noise(gen)+0.01*std::stoi(f.file)+peak(300,2);
         if(f.file=="1"){
            v+=peak(90,1.4)+peak(197,1)+peak(203,1)+peak(400,3);
            if(y<80)v+=peak(500,1);
            if(x>570 && x<630)v=NAN;
         }
         p[y*w+x]=v;
      }
      return p;
   };
   auto original=r.Csv();
   Validate(r,c,load);
   std::cout<<r.Csv();
   if(reads!=7 || r.evidence.size()!=8 || !r.validationErrors.empty())return 1;
   size_t i=0;
   for(auto label:{"strong","pair","weak","strong","weak","insufficient","insufficient","weak"})
      if(std::string(r.evidence[i++].Status())!=label)return 2;
   if(r.Summary(true).find("Posible doble")==std::string::npos)return 3;
   if(r.evidence[1].left!=-3 || r.evidence[1].right!=3)return 7;
   Validate(r,c,load,[](size_t n,size_t total){return n<1 && total==2;});
   if(!r.validationCancelled || !r.evidence[0].total || r.evidence.back().total)return 4;
   Validate(r,c,[](const Frame&,int){return Plane{};});
   if(r.validationErrors.empty()||r.validationCancelled||r.evidence.front().total)return 5;
   r.evidence.clear();
   if(r.Csv()!=original)return 6;
   // Oblique, three-frame RGB group with a different filter and a sky gradient.
   Catalog rgb=c;
   for(int i=0;i<3;++i)rgb.frames.push_back({"rgb"+std::to_string(i),"field","L","",w,h,3,30});
   Results diagonal;
   diagonal.trails.push_back({"rgb1",{0.6,-0.8,120,190,620,1,100}});
   Validate(diagonal,rgb,[](const Frame& f,int){
      if(f.filter!="L")throw std::runtime_error("Wrong group");
      Plane p(w*h);
      for(int y=0;y<h;++y)for(int x=0;x<w;++x){
         double d=0.6*x-0.8*y-120;
         p[y*w+x]=0.1+0.00001*x+(f.file=="rgb1" ? 0.02*std::exp(-d*d/4) : 0);
      }
      return p;
   });
   if(std::string(diagonal.evidence.front().Status())!="strong")return 8;
   if(diagonal.Csv().find("r_contrast")==std::string::npos)return 9;
   for(int c=0;c<3;++c)if(diagonal.evidence.front().hits[c]!=26)return 10;
   auto color=[&](int mask){
      Validate(diagonal,rgb,[&](const Frame& f,int ch){
         Plane p(w*h,0.2f);
         if(f.file=="rgb1" && (mask&(1<<ch)))
            for(int y=0;y<h;++y)for(int x=0;x<w;++x){
               double d=0.6*x-0.8*y-120;
               p[y*w+x]+=float(0.02*std::exp(-d*d/4));
            }
         return p;
      });
      return diagonal.evidence.front();
   };
   auto green=color(2),rb=color(5);
   if(std::string(green.Status())!="review"||green.hits[0]||green.hits[2]||!green.hits[1])return 11;
   if(std::string(rb.Status())!="strong"||rb.hits[1]||!rb.hits[0]||!rb.hits[2])return 12;
   if(diagonal.trails.size()!=1)return 13;
   Validate(diagonal,rgb,[&](const Frame& f,int ch){
      if(f.file=="rgb1" && ch==2)throw std::runtime_error("Unreadable blue channel");
      return Plane(w*h,0.2f);
   });
   if(diagonal.validationErrors.empty()||diagonal.evidence.front().total)return 14;
}
