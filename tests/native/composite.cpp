#include "../../src/interface/Composite.h"
#include <array>
#include <cmath>
#include <stdexcept>
using namespace astrotrails;
int main() {
   constexpr int w=321,h=241;
   Catalog c;
   Frame f;
   f.file="a";f.width=w;f.height=h;f.channels=3;c.frames.push_back(f);
   Results r;
   r.trails={{"a",{0,-1,-80,30,290,1,80}},{"a",{0,-1,-88,100,280,1,80}},
             {"a",{1,0,180,20,220,1,80}},{"ignore",{1,0,130,20,220,1,80}}};
   r.evidence.resize(4);
   for(auto& e:r.evidence){e.gapVotes=8;e.total=e.usable=10;}
   Selection s;
   s.Reset(r);
   s.choices={Choice::Keep,Choice::Reject,Choice::Pending,Choice::Pending};
   Plane ref(w*h,.01f),sub=ref;
   const std::array<double,3> gain{1,1,1};
   for(int y=0;y<h;++y)for(int x=0;x<w;++x)
      sub[y*w+x]+=.003*std::exp(-.5*(y-80)*(y-80))+(x>100?.0015*std::exp(-.5*(y-88)*(y-88)):0)
                  +.002*std::exp(-.5*(x-180)*(x-180));
   int reads=0;
   auto loader=[&](const Frame&,int){++reads;return sub;};
   auto a=Compose(c,r,s,w,h,{ref},gain,loader);
   int i=w*80+160;
   if(a.used.size()!=1 || a.trails[0][i]<.1 || a.mask[i]<.9 || a.trails[0][i+8*w] || a.trails[0][w*50+180])return 1;
   // A missing profile on a stable branch is bridged. A long gap stays empty.
   auto interrupted=sub;
   for(int y=74;y<=86;++y) {
      // Six invalid samples only in the nine-sample window centered on 96.
      for(int x:{84,87,90,102,105,108})interrupted[y*w+x]=1;
      for(int x=204;x<=240;++x)interrupted[y*w+x]=ref[y*w+x];
   }
   auto gap=Compose(c,r,s,w,h,{ref},gain,[&](auto&,int){return interrupted;});
   if(gap.trails[0][80*w+96]<.1 || gap.trails[0][80*w+222]!=0)return 12;
   s.choices[1]=s.choices[2]=Choice::Keep;
   auto b=Compose(c,r,s,w,h,{ref},gain,loader);
   if(reads!=2 || b.used.size()!=3 || b.trails[0][i+8*w]<=0 || b.trails[0][i+8*w]>=b.trails[0][i] ||
      b.trails[0][w*50+180]<=0 || b.trails[0][w*84+160]!=0)return 2;
   auto base=ref;
   Screen(base.data(),b.trails[0],.5);
   if(base[0]!=ref[0] || std::abs(base[i]-(.01+.495*b.trails[0][i]))>1e-6)return 3;
   for(auto v:b.mask)if(!(v>=0 && v<=1))return 4;
   auto blank=Compose(c,r,s,w,h,{ref},gain,[&](auto&,int){return ref;});
   if(!blank.used.empty() || blank.omitted.size()!=3)return 5;
   try{Compose(c,r,s,w,h,{ref},gain,loader,[](size_t,size_t){return false;});return 6;}catch(const std::runtime_error&){}
   s.Reset(r);
   try{Compose(c,r,s,w,h,{ref},gain,loader);return 7;}catch(const std::invalid_argument&){}
   s.choices[0]=Choice::Keep;
   c.frames[0].width++;
   try{Compose(c,r,s,w,h,{ref},gain,loader);return 8;}catch(const std::invalid_argument&){}
   c.frames[0].width--;
   r.evidence.clear();
   r.trails[0].line={.6,-.8,0,30,350,1,100};
   for(int y=0;y<h;++y)for(int x=0;x<w;++x){
      double d=.6*x-.8*y;
      sub[y*w+x]=ref[y*w+x]+.003*std::exp(-.5*d*d);
   }
   auto diagonal=Compose(c,r,s,w,h,{ref},gain,loader);
   if(diagonal.trails[0][120*w+160]<.1 || diagonal.trails[0][0])return 9;
   f.file="ignore";f.seconds=120;c.frames.push_back(f);
   s.choices[3]=Choice::Keep;
   int before=reads;
   try{Compose(c,r,s,w,h,{ref},gain,loader);return 10;}catch(const std::invalid_argument&){}
   if(reads!=before)return 11;
   // A red light with white flashes beside it, as an aircraft leaves. The camera
   // records half the red and a quarter of the blue of a neutral source.
   c.frames.resize(1);
   r.trails={{"a",{0,-1,-80,30,290,1,80}},{"a",{0,-1,-100,100,200,1,80}},{"a",{0,-1,-140,30,290,1,80}}};
   s.Reset(r);
   s.choices={Choice::Keep,Choice::Keep,Choice::Keep};
   const std::array<double,3> camera{.5,1,.25},red{4,1,.2};
   std::vector<Plane> color(3,ref);
   for(int k=0;k<3;++k)for(int y=0;y<h;++y)for(int x=0;x<w;++x)
      color[k][y*w+x]+=camera[k]*(.01*red[k]*std::exp(-.5*(y-80)*(y-80))
         +(x>=100&&x<200?.6*std::exp(-.5*(y-100)*(y-100)):0)
         // Too faint to be recorded in blue.
         +(k<2?.003*std::exp(-.5*(y-140)*(y-140)):0));
   auto rgb=Compose(c,r,s,w,h,{ref,ref,ref},{2,1,4},[&](const Frame&,int k){return color[k];});
   if(rgb.trails.size()!=3 || rgb.used.size()!=3)return 13;
   auto at=[&](int k,int x,int y){return double(rgb.trails[k][y*w+x]);};
   // Chromaticity survives the brightness curve in display values (gamma 2.2).
   for(int x:{60,160,260})
      if(std::abs(at(0,x,80)/at(1,x,80)-std::pow(4,1/2.2))>.05 ||
         std::abs(at(2,x,80)/at(1,x,80)-std::pow(.2,1/2.2))>.05)return 14;
   if(std::abs(at(0,150,100)/at(1,150,100)-1)>.02 || std::abs(at(2,150,100)/at(1,150,100)-1)>.02)return 15;
   // Sixty times the signal must look clearly brighter, not clipped to the same level.
   auto light=[&](int x,int y){return .2126*at(0,x,y)+.7152*at(1,x,y)+.0722*at(2,x,y);};
   if(light(150,100)<1.5*light(150,80) || at(1,150,100)<.9)return 16;
   if(at(2,160,140)!=0 || at(1,160,140)<=0)return 17;
   for(auto& plane:rgb.trails)for(auto v:plane)if(!(v>=0 && v<=1))return 18;
   // A flash on the path itself is signal. A star of the same brightness is not.
   auto flash=ref;
   for(int y=0;y<h;++y)for(int x=0;x<w;++x)
      flash[y*w+x]+=(.01+(x>=120&&x<220?.5:0))*std::exp(-.5*(y-80)*(y-80))
         +.5*std::exp(-.5*((x-60)*(x-60)+(y-80)*(y-80)));
   r.trails.resize(1);s.choices.resize(1);
   auto strobe=Compose(c,r,s,w,h,{ref},gain,[&](const Frame&,int){return flash;});
   if(strobe.trails[0][80*w+170]<.9 || strobe.trails[0][80*w+260]>.6 || strobe.trails[0][80*w+260]<.3)return 20;
   if(strobe.trails[0][80*w+60]>.6)return 21;
   // A flash that clips the sensor is still drawn. A clipped star is not.
   auto clipped=flash,stars=ref;
   for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
      double star=3*std::exp(-.1*((x-280)*(x-280)+(y-80)*(y-80)));
      stars[y*w+x]=float(std::min(1.,ref[y*w+x]+star));
      clipped[y*w+x]=float(std::min(1.,flash[y*w+x]+star+(x>=120&&x<220?2*std::exp(-.5*(y-80)*(y-80)):0)));
   }
   auto burst=Compose(c,r,s,w,h,{stars},gain,[&](const Frame&,int){return clipped;});
   for(int x=126;x<214;++x)if(burst.trails[0][80*w+x]<.9)return 22;
   if(burst.trails[0][80*w+280]>.6)return 23;
   // Mono sources and outputs keep one plane.
   if(Compose(c,r,s,w,h,{ref},gain,[&](const Frame&,int){return color[1];}).trails.size()!=1)return 19;
}
