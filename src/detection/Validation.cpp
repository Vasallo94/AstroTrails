#include "Detection.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <stdexcept>
#include <tuple>

namespace astrotrails {
const char* Evidence::Status() const {
   if(!total)return "pending";
   if(usable<8 || usable*2<total)return "insufficient";
   if(paired>=6 && paired*5>=usable*2)return "pair";
   if(gapVotes>=6 && gapVotes*5>=usable*2)return "moving_pair";
   if(signal*4<usable || centered*4<usable)return "weak";
   if(signal*3<usable*2 || centered*3<usable*2 || corroborated*2<usable)return "review";
   // Intermittent pairs along a poorly centered fit can be a line switching ridges.
   if(paired>=4 && paired*5>=usable && centered*5<usable*4)return "review";
   if(signal*5>=usable*4 && centered*5>=usable*4 && corroborated*4>=usable*3
      && usable*5>=total*4)return "strong";
   return "supported";
}

namespace {
constexpr int radius=20,cols=2*radius+1,step=16;
using Row=std::array<double,cols>;
double Median(double* v,int n){
   if(!n)return NAN;
   std::sort(v,v+n);
   return (v[n/2]+v[(n-1)/2])/2;
}

// Reference strips are measured in the same coordinates as the target.
// Exclude the current exposure even when it is a reference for other files.
bool Residual(Row& row,const Plane& target,const std::vector<Profiles>& refs,int c,size_t start){
   double side[20];
   // Align sky levels before taking the temporal median. Otherwise a single
   // trail on an exposure with a different sky level can enter the reference.
   double skyRef[5];
   for(size_t j=0;j<refs.size();++j){
      int n=0;
      for(int d=-radius;d<=radius;++d)if(std::abs(d)>=11){
         double v=refs[j][c][start+radius+d];
         if(std::isfinite(v))side[n++]=v;
      }
      skyRef[j]=n>=14 ? Median(side,n) : NAN;
   }
   int count=0;
   for(int d=-radius;d<=radius;++d){
      size_t i=start+radius+d;
      double r[5];
      int n=0;
      for(size_t j=0;j<refs.size();++j){
         double v=refs[j][c][i]-skyRef[j];
         if(std::isfinite(v))r[n++]=v;
      }
      double value=n>=2 ? target[i]-Median(r,n) : NAN;
      row[d+radius]=value;
      if(std::abs(d)>=11 && std::isfinite(value))side[count++]=value;
      if(std::abs(d)<=9 && !std::isfinite(value))return false;
   }
   if(count<14)return false;
   double sky=Median(side,count);
   for(int i=0;i<count;++i)side[i]=std::abs(side[i]-sky);
   // One quantization unit avoids division by zero in noiseless images.
   double sigma=std::max(1e-8,1.4826*Median(side,count));
   for(double& v:row)v=(v-sky)/sigma;
   return true;
}

double Central(const Row& z){
   return (z[radius-1]+2*z[radius]+z[radius+1])/4;
}
bool Peak(const Row& z,int k){
   int i=k+radius;
   return z[i]>z[i-1] && z[i]>=z[i+1] && z[i]>3 &&
          std::max(z[i-1],z[i+1])>1.5;
}
}

Plane SampleStrip(const Line& line,const Plane& p,int w,int h){
   if(w<=0||h<=0||p.size()!=size_t(w)*h)throw std::runtime_error("Geometry changed");
   Plane result;
   int rows=int((line.t1-line.t0)/step);
   for(int i=0;i<rows;++i){
      double t=line.t0+i*step;
      for(int d=-radius;d<=radius;++d){
         double x=(line.rho+d)*line.c-line.s*t,y=(line.rho+d)*line.s+line.c*t;
         double sum=0,lo=INFINITY,hi=-INFINITY;
         int n=0;
         for(int j=0;j<step;++j,x-=line.s,y+=line.c){
            int a=int(std::floor(x+0.5)),b=int(std::floor(y+0.5));
            if(a<0||b<0||a>=w||b>=h)continue;
            double v=p[size_t(b)*w+a];
            if(v==0||!std::isfinite(v))continue;
            sum+=v;lo=std::min(lo,v);hi=std::max(hi,v);++n;
         }
         result.push_back(n<12 ? NAN : float(std::floor(1e8*(sum-lo-hi)/(n-2)+0.5)/1e8));
      }
   }
   return result;
}

Evidence Evaluate(const Profiles& target,const std::vector<Profiles>& refs,int channels){
   if((channels!=1&&channels!=3)||refs.size()<2||refs.size()>5||target[0].size()%cols)
      throw std::runtime_error("Invalid profiles");
   for(int c=0;c<channels;++c){
      if(target[c].size()!=target[0].size())throw std::runtime_error("Channel size mismatch");
      for(auto& ref:refs)if(ref[c].size()!=target[c].size())throw std::runtime_error("Reference size mismatch");
   }
   Evidence e;
   e.channels=channels;
   e.total=int(target[0].size()/cols);
   std::array<std::vector<double>,3> contrasts;
   struct Vote {int count=0,error=0;};
   std::map<std::pair<int,int>,Vote> votes;
   std::array<Vote,17> gaps{};
   int gapError=0;
   int bestError=0;
   for(int i=0;i<e.total;++i){
      std::array<Row,3> rows{};
      int available=0,hits=0;
      Row combined{};
      for(int c=0;c<channels;++c){
         if(!Residual(rows[c],target[c],refs,c,size_t(i)*cols))continue;
         ++available;++e.valid[c];
         auto z=Central(rows[c]);
         contrasts[c].push_back(z);
         if(z>=2){++hits;++e.hits[c];}
         for(int k=0;k<cols;++k)combined[k]+=rows[c][k];
      }
      if(available!=channels)continue;
      ++e.usable;
      for(auto& v:combined)v/=std::sqrt(double(channels));
      if(Central(combined)>=3)++e.signal;
      if(hits>=(channels==1?1:2))++e.corroborated;
      std::vector<int> peaks;
      for(int k=-8;k<=8;++k)if(Peak(combined,k))peaks.push_back(k);
      if(std::any_of(peaks.begin(),peaks.end(),[](int k){return std::abs(k)<=2;}))++e.centered;
      // A crossing or a single noisy slice must not generate a second branch.
      std::map<std::pair<int,int>,int> slice;
      std::array<int,17> errors;
      errors.fill(2);
      for(int x:peaks)for(int y:peaks){
         if(y-x<4 || std::abs(x+y)>8)continue;
         auto p=combined.begin()+radius;
         if(*std::min_element(p+x+1,p+y)>=0.7*std::min(p[x],p[y]))continue;
         // On an oblique seed two ridges may move together relative to the
         // axis. Require a clear valley in independent channel profiles too.
         int resolved=0;
         for(int c=0;c<channels;++c){
            auto q=rows[c].begin()+radius;
            double low=std::min(q[x],q[y]);
            if(low>2 && *std::min_element(q+x+1,q+y)<0.8*low)++resolved;
         }
         if(resolved>=(channels==1?1:2)){
            for(int gap=4;gap<=16;++gap)
               errors[gap]=std::min(errors[gap],std::abs(y-x-gap));
         }
         if(x>=0||y<=0||std::abs(x+y)>4)continue;
         for(int a=std::max(-8,x-1);a<=std::min(-1,x+1);++a)
            for(int b=std::max(1,y-1);b<=std::min(8,y+1);++b)if(b-a>=4){
               int err=std::abs(x-a)+std::abs(y-b);
               auto [it,inserted]=slice.emplace(std::make_pair(a,b),err);
               if(!inserted)it->second=std::min(it->second,err);
            }
      }
      for(int gap=4;gap<=16;++gap)if(errors[gap]<=1){
         auto& vote=gaps[gap];
         ++vote.count;vote.error+=errors[gap];
         if(vote.count>e.gapVotes||(vote.count==e.gapVotes&&vote.error<gapError)){
            e.gapVotes=vote.count;e.gapPx=gap;gapError=vote.error;
         }
      }
      for(auto& [key,err]:slice){
         auto& vote=votes[key];
         ++vote.count;vote.error+=err;
         if(vote.count>e.paired||(vote.count==e.paired&&vote.error<bestError)){
            e.paired=vote.count;e.left=key.first;e.right=key.second;bestError=vote.error;
         }
      }
   }
   for(int c=0;c<channels;++c)
      e.contrast[c]=Median(contrasts[c].data(),int(contrasts[c].size()));
   return e;
}

void Validate(Results& out,const Catalog& catalog,const ChannelLoader& load,const Checkpoint& check){
   out.evidence.assign(out.trails.size(),{});
   out.validationErrors.clear();
   out.validationCancelled=false;
   std::map<std::string,std::vector<size_t>> byFile;
   for(size_t i=0;i<out.trails.size();++i)byFile[out.trails[i].file].push_back(i);
   using Group=std::tuple<std::string,std::string,int,int,int,double>;
   std::map<Group,std::vector<const Frame*>> groups;
   for(auto& f:catalog.frames)
      groups[{f.object,f.filter,f.width,f.height,f.channels,f.seconds}].push_back(&f);
   size_t done=0;
   auto stop=[&]{return out.validationCancelled=check && !check(done,byFile.size());};
   for(auto& [key,files]:groups){
      std::vector<const Frame*> targets;
      for(auto f:files)if(byFile.count(f->file))targets.push_back(f);
      if(targets.empty())continue;
      if(files.size()<3){
         out.validationErrors.push_back(targets.front()->file+" — Need at least three frames");
         done+=targets.size();
         continue;
      }
      const int channels=files.front()->channels;
      if(channels!=1&&channels!=3)throw std::runtime_error("Unsupported channels");
      size_t count=std::min<size_t>(files.size(),5);
      // Bound the reference cache (~96 MiB plus one exposure and loader memory).
      for(size_t first=0;first<targets.size();){
         size_t last=first,bins=0;
         do{
            for(auto i:byFile.at(targets[last]->file)){
               auto& l=out.trails[i].line;
               bins+=size_t((l.t1-l.t0)/step)*cols*channels*count;
            }
            ++last;
         }while(last<targets.size() && bins<24000000);
         std::map<size_t,std::vector<Profiles>> refs;
         for(size_t k=0;k<count;++k){
            auto f=files[(2*k+1)*files.size()/(2*count)];
            std::map<size_t,Profiles> strips;
            try{
               for(int c=0;c<channels;++c){
                  if(stop())return;
                  auto p=load(*f,c);
                  for(size_t j=first;j<last;++j)if(targets[j]!=f)
                     for(auto i:byFile.at(targets[j]->file))
                        strips[i][c]=SampleStrip(out.trails[i].line,p,f->width,f->height);
               }
               for(auto& [i,profile]:strips)refs[i].push_back(std::move(profile));
            }catch(const std::runtime_error& ex){
               out.validationErrors.push_back(f->file+" (reference) — "+ex.what());
            }
         }
         for(size_t j=first;j<last;++j){
            auto f=targets[j];
            auto& indices=byFile.at(f->file);
            try{
               std::map<size_t,Profiles> strips;
               for(int c=0;c<channels;++c){
                  if(stop())return;
                  auto p=load(*f,c);
                  for(auto i:indices)strips[i][c]=SampleStrip(out.trails[i].line,p,f->width,f->height);
               }
               for(auto i:indices)out.evidence[i]=Evaluate(strips.at(i),refs[i],channels);
            }catch(const std::runtime_error& ex){
               out.validationErrors.push_back(f->file+" — "+ex.what());
            }
            ++done;
         }
         first=last;
      }
   }
}
}
