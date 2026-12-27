#include "Selection.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace astrotrails {
void Selection::Reset(const Results& r) {
   choices.assign(r.trails.size(),Choice::Pending);
   dirty=false;
   Show(r,Filter::All);
}
void Selection::Show(const Results& r,Filter f) {
   filter=f;
   visible.clear();
   pos=0;
   for(size_t i=0;i<choices.size();++i) {
      std::string status=i<r.evidence.size()?r.evidence[i].Status():"pending";
      bool pair=status=="moving_pair" || status=="pair";
      if(f==Filter::All || (f==Filter::Pending && choices[i]==Choice::Pending) ||
         (f==Filter::Keep && choices[i]==Choice::Keep) ||
         (f==Filter::Reject && choices[i]==Choice::Reject) ||
         (f==Filter::Double && pair) ||
         (f==Filter::Review && (pair || status=="review" || status=="weak" || status=="insufficient")))
         visible.push_back(i);
   }
}
void Selection::Decide(const Results& r,Choice choice) {
   if(visible.empty())return;
   size_t i=visible.at(pos);
   if(choices.at(i)!=choice)dirty=true;
   choices[i]=choice;
   Show(r,filter);
   auto next=std::upper_bound(visible.begin(),visible.end(),i);
   if(!visible.empty())pos=next==visible.end()?visible.size()-1:size_t(next-visible.begin());
}
std::string Selection::Csv(const Results& r) const {
   if(choices.size()!=r.trails.size())throw std::logic_error("Selection mismatch");
   // Append only at record boundaries, including for quoted multiline file names.
   auto input=r.Csv();
   std::string out;
   bool quoted=false;
   size_t row=0;
   for(char c:input) {
      if(c=='"')quoted=!quoted;
      if(c=='\n' && !quoted) {
         if(row==0)out+=",decision";
         else {
            auto d=choices.at(row-1);
            out+=d==Choice::Keep?",keep":d==Choice::Reject?",reject":",pending";
         }
         ++row;
      }
      out+=c;
   }
   if(row!=choices.size()+1)throw std::logic_error("Incomplete CSV");
   return out;
}

static float Median(Plane& a) {
   auto m=a.begin()+a.size()/2;
   std::nth_element(a.begin(),m,a.end());
   return *m;
}
Raster Preview(const Plane& raw,int w,int h,const Line& l,int detail,bool guides) {
   constexpr int W=previewWidth,H=previewHeight;
   if(w<=0 || h<=0 || raw.size()!=size_t(w)*h || !(l.t1>l.t0))
      throw std::invalid_argument("Invalid preview");
   const double length=l.t1-l.t0;
   const double scale=detail<0?length/(W-41):1.0;
   const double mid=l.t0+length*(detail<0?0.5:detail/10.0);
   Plane values(W*H,NAN),sample;
   // Average along the trail for long overviews. Leave off-frame samples blank.
   int n=std::clamp(int(std::ceil(scale)),1,64);
   for(int y=0;y<H;++y)for(int x=0;x<W;++x) {
      double sum=0;
      int count=0;
      for(int k=0;k<n;++k) {
         double t=mid+(x-(W-1)*0.5+(k+0.5)/n-0.5)*scale;
         double d=y-H/2;
         int u=int(std::round(l.X(t)+l.c*d)),v=int(std::round(l.Y(t)+l.s*d));
         if(u<0 || v<0 || u>=w || v>=h)continue;
         float value=raw[size_t(v)*w+u];
         if(std::isfinite(value) && value>0){sum+=value;++count;}
      }
      if(count)sample.push_back(values[y*W+x]=float(sum/count));
   }
   if(sample.empty())throw std::runtime_error("No readable signal");
   float center=Median(sample);
   for(float& a:sample)a=std::abs(a-center);
   double noise=std::max(1e-10,1.4826*Median(sample));
   Raster pixels(W*H,0xff101923u);
   for(int y=0;y<H;++y)for(int x=0;x<W;++x) {
      int i=y*W+x;
      if(std::isfinite(values[i])) {
         double z=(double(values[i])-center)/noise;
         int b=int(std::clamp(54+64*std::asinh(z/2),0.,255.));
         pixels[i]=0xff000000u+0x010101u*b;
      }
      int dy=std::abs(y-H/2);
      if(guides && ((dy==15 && x%16<8) ||
         (detail<0 && (x==20 || x==W-21) && dy>=10 && dy<26)))
         pixels[i]=0xff52deceu;
   }
   return pixels;
}

Raster ColorPreview(const Profiles& planes,int w,int h,const Line& l,int detail,bool guides) {
   // Same sampling and robust display stretch in each band. Guides are already RGB.
   auto result=Preview(planes[0],w,h,l,detail,guides);
   for(int channel=1;channel<3;++channel) {
      auto band=Preview(planes[channel],w,h,l,detail,guides);
      uint32_t mask=channel==1?0xff00u:0xffu;
      for(size_t i=0;i<result.size();++i)
         result[i]=(result[i]&~mask)|(band[i]&mask);
   }
   return result;
}
}
