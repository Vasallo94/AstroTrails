#include "Detection.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
#include <tuple>

namespace astrotrails {
Plane Bin(const float* raw,int width,int height) {
   int w=width/3,h=height/3;
   Plane result(size_t(w)*h);
   for(int y=0;y<h;++y)
      for(int x=0;x<w;++x) {
         auto p=raw+size_t(y)*3*width+x*3;
         double sum=0;
         for(int j=0;j<3;++j)
            for(int k=0;k<3;++k) sum+=p[j*width+k];
         result[size_t(y)*w+x]=float(sum);
      }
   return result;
}

namespace {
struct Stats {double median,sigma;};
Stats StatsOf(const Plane& b) {
   std::vector<double> samples;
   for(size_t i=37;i<b.size();i+=251)
      if(b[i]!=0 && std::isfinite(b[i])) samples.push_back(b[i]);
   if(samples.empty()) return {0,0};
   auto mid=samples.begin()+samples.size()/2;
   std::nth_element(samples.begin(),mid,samples.end());
   double median=*mid;
   for(auto& x:samples) x=std::abs(x-median);
   std::nth_element(samples.begin(),mid,samples.end());
   return {median,1.4826*(*mid)};
}

Plane Reference(std::vector<Plane>& refs) {
   for(auto& b:refs){
      double m=StatsOf(b).median;
      for(float& x:b) x=std::isfinite(x)?float(x-m):0;
   }
   Plane ref(refs.front().size());
   for(size_t i=0;i<ref.size();++i) {
      std::array<float,5> a{};
      for(size_t j=0;j<refs.size();++j) a[j]=refs[j][i];
      std::sort(a.begin(),a.begin()+refs.size());
      ref[i]=a[refs.size()/2];
   }
   return ref;
}

// Coordinates refer to the central sample of each 3x3 cell, in original pixels.
std::vector<Point> Extract(const Plane& b,const Plane& ref,Stats background,int w,int h) {
   double m=StatsOf(b).median;
   Plane delta(b.size()),z(b.size());
   for(size_t i=0;i<b.size();++i) delta[i]=float(b[i]-m-ref[i]);
   for(int y=5;y<h-5;++y)
      for(int i=y*w+5;i<(y+1)*w-5;++i)
         z[i]=float(delta[i]-(double(delta[i-5])+delta[i+5]+delta[i-5*w]+delta[i+5*w])*0.25);
   auto [median,sigma]=StatsOf(z);
   if(!(sigma>0)) return {};
   const double cut=median+2.65*sigma,low=median+1.5*sigma,maxRef=background.median+10*background.sigma;
   std::vector<Point> points;
   for(int y=6;y<h-6;++y)
      for(int x=6,i=y*w+6;x<w-6;++x,++i) {
         if(!(z[i]>cut && std::isfinite(z[i]) && ref[i]<maxRef && b[i]>0 &&
              b[i-5]>0 && b[i+5]>0 && b[i-5*w]>0 && b[i+5*w]>0)) continue;
         int adj=0;
         for(int j:{-1,1,-w,w,-w-1,-w+1,w-1,w+1}) adj+=(z[i+j]>low);
         if(adj>=2)
            points.push_back({x*3+1,y*3+1,int(std::min(999.0,std::round(10*(z[i]-median)/sigma)))});
      }
   return points;
}
}

// A frame boundary in a rotated registration can be far from axis aligned.
// Require near-identical endpoints in four distinct files of the same group.
size_t RemoveStationary(std::vector<Detection>& trails) {
   std::vector<bool> discard(trails.size());
   for(size_t i=0;i<trails.size();++i) {
      auto& a=trails[i].line;
      std::array<const std::string*,4> files{&trails[i].file};
      int n=1;
      for(auto& d:trails) {
         auto& b=d.line;
         double cross=a.c*b.s-a.s*b.c;
         if(std::abs(cross)>=0.008)continue;
         double dot=a.c*b.c+a.s*b.s;
         if(std::max(std::abs(dot*a.rho+cross*a.t0-b.rho),
                     std::abs(dot*a.rho+cross*a.t1-b.rho))>=10)continue;
         double p=dot*a.t0-cross*a.rho,q=dot*a.t1-cross*a.rho;
         if(std::max(std::abs(std::min(p,q)-b.t0),std::abs(std::max(p,q)-b.t1))>=40)continue;
         if(std::any_of(files.begin(),files.begin()+n,[&](auto f){return *f==d.file;}))continue;
         files[n++]=&d.file;
         if(n==4){discard[i]=true;break;}
      }
   }
   size_t keep=0;
   for(size_t i=0;i<trails.size();++i)if(!discard[i]){
      if(i!=keep)trails[keep]=std::move(trails[i]);
      ++keep;
   }
   auto count=trails.size()-keep;
   trails.resize(keep);
   return count;
}

Results Detect(const Catalog& catalog,const Loader& load,const Checkpoint& check) {
   using Group=std::tuple<std::string,std::string,int,int,int,double>;
   std::map<Group,std::vector<const Frame*>> groups;
   for(const auto& f:catalog.frames)
      groups[{f.object,f.filter,f.width,f.height,f.channels,f.seconds}].push_back(&f);
   Results out;
   size_t done=0;
   auto abort=[&]{return out.cancelled=check && !check(done,catalog.frames.size());};
   for(const auto& entry:groups) {
      auto& files=entry.second;
      const int w=files.front()->width/3,h=files.front()->height/3;
      auto get=[&](const Frame& f) {
         auto b=load(f);
         if(b.size()!=size_t(w)*h) throw std::runtime_error("Geometry changed");
         return b;
      };
      std::vector<Plane> refs;
      int count=files.size()>=5?5:3;
      if(files.size()>=size_t(count) && w>=13 && h>=13 && size_t(w)*h<100000000) {
         for(int k=0;k<count;++k) {
            if(abort()) return out;
            auto f=files[(2*k+1)*files.size()/(2*count)];
            try { refs.push_back(get(*f)); }
            catch(const std::runtime_error& e) { out.errors.push_back(f->file+" — "+e.what()); }
         }
      }
      if(refs.size()<3) {
         out.errors.push_back(files.front()->file+" — "+std::to_string(files.size())+" frames skipped (need ≥3 readable frames and supported dimensions)");
         done+=files.size();
         continue;
      }
      if(refs.size()==4) refs.pop_back();
      auto ref=Reference(refs);
      refs.clear();
      auto stats=StatsOf(ref);
      Series series(files.front()->width,files.front()->height,files.size());
      for(size_t index=0;index<files.size();++index) {
         auto f=files[index];
         if(abort()) break;
         try {
            auto points=Extract(get(*f),ref,stats,w,h);
            series.Add(index,f->file,std::move(points));
            ++out.processed;
         } catch(const std::runtime_error& e) {
            out.errors.push_back(f->file+" — "+e.what());
         }
         ++done;
      }
      series.Finish(out);
      if(out.cancelled)return out;
   }
   return out;
}

std::string Results::Summary(bool es,size_t selected) const {
   std::ostringstream s;
   if(cancelled) s<<(es?"Cancelado · ":"Cancelled · ");
   s<<processed<<(es?" tomas analizadas · ":" frames scanned · ")<<trails.size()
    <<(es?" trazas candidatas":" candidate trails")<<"\n"
    <<stationary<<(es?" segmentos repetidos excluidos":" repeated segments excluded")<<"\n";
   for(auto& file:tracking) s<<(es?"Posible arrastre de guía, grupo paralelo excluido · ":"Possible tracking error, parallel cluster excluded · ")<<file<<"\n";
   for(auto& e:errors) s<<"! "<<e<<"\n";
   if(validationCancelled)s<<(es?"Validación cancelada\n":"Validation cancelled\n");
   for(auto& err:validationErrors)s<<"! "<<err<<"\n";
   std::map<std::string,std::string> labels{
      {"strong",es?"Confianza alta":"High confidence"},
      {"supported",es?"Confianza media":"Moderate confidence"},
      {"weak",es?"Señal débil o descentrada":"Weak or off-axis"},
      {"review",es?"Revisar":"Review"},{"pair",es?"Posible doble":"Possible pair"},
      {"moving_pair",es?"Revisar doble con separación estable":"Review pair with stable separation"},
      {"insufficient",es?"Datos insuficientes":"Insufficient data"},
      {"pending",es?"Sin validar":"Pending"}};
   std::map<std::string,int> counts;
   for(auto& e:evidence)++counts[e.Status()];
   for(auto& [key,n]:counts)s<<labels.at(key)<<" · "<<n<<"\n";
   s<<std::fixed<<std::setprecision(0);
   size_t i=0;
   for(auto& [file,l]:trails){
      if(selected!=std::string::npos && i!=selected){++i;continue;}
      if(selected!=std::string::npos)s<<"\n#"<<i+1;
      s<<"\n"<<file<<"\n("<<l.X(l.t0)<<", "<<l.Y(l.t0)<<") → ("<<l.X(l.t1)<<", "<<l.Y(l.t1)
       <<")   ·   "<<l.t1-l.t0<<" px   ·   "<<100*l.coverage<<"% "<<(es?"cobertura":"coverage")<<"\n";
      if(i<evidence.size()){
         auto& e=evidence[i];
         s<<labels.at(e.Status());
         if(e.usable)s<<" · "<<e.signal<<"/"<<e.usable<<(es?" tramos con señal":" slices with signal");
         if(e.usable)s<<" · "<<e.centered<<(es?" centrados":" centered")
                      <<" · "<<e.paired<<(es?" con doble pico compatible":" with compatible paired peaks");
         if(e.channels==3)s<<" · RGB "<<e.hits[0]<<"/"<<e.valid[0]<<"  "<<e.hits[1]<<"/"<<e.valid[1]<<"  "<<e.hits[2]<<"/"<<e.valid[2];
         if(std::string(e.Status())=="pair")s<<" · "<<e.left<<" / +"<<e.right<<" px";
         if(std::string(e.Status())=="moving_pair")s<<" · "<<e.gapPx<<" px ("<<e.gapVotes<<"/"<<e.usable<<")";
         s<<"\n";
      }
      ++i;
   }
   return s.str();
}

std::string Results::Csv() const {
   std::ostringstream s;
   s.imbue(std::locale::classic());
   s<<"file,x1,y1,x2,y2,length_px,coverage,support";
   if(!evidence.empty())s<<",validation,slices,usable,signal,paired,offset_a_px,offset_b_px"
      ",centered,corroborated,channels,mono_hits,mono_valid,mono_contrast,r_hits,r_valid,r_contrast,g_hits,g_valid,g_contrast,b_hits,b_valid,b_contrast,gap_votes,gap_px";
   s<<'\n'<<std::fixed<<std::setprecision(4);
   size_t i=0;
   for(auto& [file,l]:trails) {
      s<<'"';
      if(!file.empty() && std::string("=+-@\t\r").find(file[0])!=std::string::npos) s<<"'";
      for(char ch:file) {if(ch=='"')s<<'"';s<<ch;}
      s<<"\","<<l.X(l.t0)<<','<<l.Y(l.t0)<<','<<l.X(l.t1)<<','<<l.Y(l.t1)<<','
       <<l.t1-l.t0<<','<<l.coverage<<','<<l.support;
      if(!evidence.empty()){
         auto& e=evidence.at(i);
         s<<','<<e.Status()<<','<<e.total<<','<<e.usable<<','<<e.signal<<','<<e.paired;
         if(std::string(e.Status())=="pair")s<<','<<e.left<<','<<e.right;
         else s<<",,";
         s<<','<<e.centered<<','<<e.corroborated<<','<<e.channels;
         for(int c=-1;c<3;++c){
            if((c<0 && e.channels==1)||(c>=0 && e.channels==3)){
               int k=std::max(0,c);
               s<<','<<e.hits[k]<<','<<e.valid[k]<<',';
               if(e.valid[k])s<<e.contrast[k];
            }else s<<",,,";
         }
         s<<','<<e.gapVotes<<',';
         if(e.gapVotes)s<<e.gapPx;
      }
      ++i;
      s<<'\n';
   }
   return s.str();
}
}
