#include "Composite.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <stdexcept>
#include <tuple>

namespace astrotrails {
namespace {
double median(std::vector<double> v) {
   if(v.empty())return NAN;
   std::sort(v.begin(),v.end());
   return (v[(v.size()-1)/2]+v[v.size()/2])/2;
}
using Row=std::array<double,45>;

// Median of three bilinear residual samples along the fitted direction.
// The transverse strip spans 22 pixels on each side, in millionths.
// Clipped samples have no valid color. With clipped=true they still count as a
// lower bound of the signal, unless the reference shows a bright star there.
Row strip(const Plane& sub,const Plane& ref,int w,int h,const Line& l,double t,bool clipped) {
   auto value=[&](double x,double y)->double{
      if(!(x>=1 && y>=1 && x<w-2 && y<h-2))return NAN;
      int u=int(x),v=int(y);
      size_t i=size_t(v)*w+u;
      for(size_t j:{i,i+1,i+w,i+w+1})
         if(!(sub[j]>0 && ref[j]>0 && ref[j]<.97 && (sub[j]<.97 || (clipped && ref[j]<.5))))return NAN;
      auto r=[&](size_t j){return double(sub[j])-ref[j];};
      return std::lerp(std::lerp(r(i),r(i+1),x-u),std::lerp(r(i+w),r(i+w+1),x-u),y-v);
   };
   Row row;
   for(int k=-22;k<=22;++k) {
      double x=l.X(t)+k*l.c,y=l.Y(t)+k*l.s;
      double a=value(x,y),b=value(x-l.s,y+l.c),c=value(x+l.s,y-l.c);
      row[k+22]=std::round(1e6*(a+b+c-std::min({a,b,c})-std::max({a,b,c})));
   }
   return row;
}

std::vector<Row> strips(const Plane& sub,const Plane& ref,int w,int h,const Line& l,bool clipped) {
   std::vector<Row> rows;
   for(double t=l.t0;t<=l.t1;t+=3)rows.push_back(strip(sub,ref,w,h,l,t,clipped));
   return rows;
}
// Smooth nine rows and subtract the sky measured on both flanks.
bool profile(const std::vector<Row>& rows,int i,Row& p,double& noise) {
   std::vector<double> left,right,dev;
   for(int k=0;k<45;++k) {
      std::vector<double> samples;
      for(int j=std::max(0,i-4);j<=std::min(i+4,int(rows.size())-1);++j)
         if(std::isfinite(rows[j][k]))samples.push_back(rows[j][k]);
      p[k]=samples.size()>=4?median(samples):NAN;
      if(std::isfinite(p[k]) && (k<9 || k>=36))(k<9?left:right).push_back(p[k]);
   }
   if(left.size()<5 || right.size()<5)return false;
   double a=median(left),b=median(right);
   for(int k=0;k<45;++k) {
      p[k]-=std::lerp(a,b,(k-4)/36.);
      if((k<9 || k>=36)&&std::isfinite(p[k]))dev.push_back(std::abs(p[k]));
   }
   noise=std::max(28.,1.4826*median(dev));
   return true;
}

using Color=std::array<double,3>;
struct Node {
   double t,center,peak;
   int row,best;
   std::array<double,11> shape{};
   Color color{1,1,1};   // Linear, relative to luminance.
   double luminance=1;   // Relative to the main channel.
};
struct Track {
   size_t index;
   Line line;
   bool branch;
   std::vector<Node> nodes;
};
// Follow the ridge in the main channel. Empty when support is insufficient.
std::vector<Node> trace(const Plane& sub,const Plane& ref,int w,int h,const Line& l,bool branch) {
   auto rows=strips(sub,ref,w,h,l,true);
   std::vector<Node> nodes;
   std::vector<double> peaks;
   for(int i=0;i<int(rows.size());++i) {
      Row p;
      double noise;
      if(!profile(rows,i,p,noise))continue;
      int best=-1, radius=branch?3:6;
      double score=0;
      for(int k=22-radius;k<=22+radius;++k) {
         if(!(p[k]>=p[k-1] && p[k]>p[k+1] && p[k]>=std::max(140.,4*noise)))continue;
         double q=p[k]/(1+std::pow((k-22)/4.,2));
         if(q>score){best=k;score=q;}
      }
      if(best<0)continue;
      double amp=p[best];
      if(!(p[best-1]+p[best+1]>=.42*amp && p[best-2]+p[best+2]<=1.7*amp))continue;
      double delta=std::clamp(.5*(p[best+1]-p[best-1])/(2*amp-p[best-1]-p[best+1]),-.5,.5);
      Node n{l.t0+3*i,best+delta-22,amp,i,best};
      n.shape[5]=1;
      for(int side:{-1,1})for(int d=1;d<=(branch?3:4);++d) {
         double val=p[best+side*d];
         n.shape[5+side*d]=std::isfinite(val)?std::clamp(val/amp,0.,n.shape[5+side*(d-1)]):0;
      }
      nodes.push_back(n);
      peaks.push_back(amp);
   }
   if(nodes.size()<6 || nodes.size()<.3*rows.size())return {};
   double typical=median(peaks);
   // Drop short outliers such as stars. A long run is the object itself flashing or fading.
   auto side=[&](const Node& n){return n.peak>3.6*typical?1:n.peak<.14*typical?-1:0;};
   std::vector<Node> kept;
   for(size_t i=0,j;i<nodes.size();i=j) {
      for(j=i+1;j<nodes.size() && side(nodes[j])==side(nodes[i]) && nodes[j].t-nodes[j-1].t<=12;)++j;
      if(!side(nodes[i]) || nodes[j-1].t-nodes[i].t>=60)kept.insert(kept.end(),nodes.begin()+i,nodes.begin()+j);
   }
   nodes=std::move(kept);
   if(nodes.size()<6)return {};
   return nodes;
}

// Amplitude of one channel at every node, weighted by the traced profile.
void measure(Track& track,const Plane& sub,const Plane& ref,int w,int h,int channel,double gain) {
   auto rows=strips(sub,ref,w,h,track.line,false);
   for(auto& n:track.nodes) {
      Row p;
      double noise,sum=0,weight=0;
      if(profile(rows,n.row,p,noise))for(int d=-4;d<=4;++d)if(std::isfinite(p[n.best+d])) {
         sum+=p[n.best+d]*n.shape[5+d];weight+=n.shape[5+d]*n.shape[5+d];
      }
      n.color[channel]=weight>0?std::max(0.,gain*sum/weight):NAN;
   }
}
// A running median rejects noise and stars but keeps sharp changes of color.
void smooth(std::vector<Node>& nodes) {
   auto raw=nodes;
   for(int i=0;i<int(nodes.size());++i) {
      std::array<std::vector<double>,3> samples;
      std::vector<double> level;
      for(int j=std::max(0,i-10);j<=std::min(i+10,int(raw.size())-1);++j) {
         auto& c=raw[j].color;
         double y=.2126*c[0]+.7152*c[1]+.0722*c[2];
         if(!(y>0 && c[1]>0))continue;
         for(int k=0;k<3;++k)samples[k].push_back(c[k]/y);
         level.push_back(y/c[1]);
      }
      nodes[i].color={1,1,1};
      if(level.empty())continue;
      for(int k=0;k<3;++k)nodes[i].color[k]=median(samples[k]);
      nodes[i].luminance=median(level);
   }
}

bool paint(Layers& out,Plane& level,const Track& track) {
   auto& l=track.line;
   auto& nodes=track.nodes;
   const bool branch=track.branch;
   int w=out.width,h=out.height;
   if(nodes.empty())return false;
   // Traverse the dominant axis once, keeping the brightest contribution at crossings.
   bool horizontal=std::abs(l.s)>=std::abs(l.c);
   bool drawn=false;
   for(int i=0;i<(horizontal?w:h);++i) {
      int mid=int(std::round((l.rho-i*(horizontal?l.c:l.s))/(horizontal?l.s:l.c)));
      for(int j=mid-12;j<=mid+12;++j) {
         int x=horizontal?i:j,y=horizontal?j:i;
         if(x<0 || y<0 || x>=w || y>=h)continue;
         double t=-x*l.s+y*l.c;
         auto it=std::upper_bound(nodes.begin(),nodes.end(),t,[](double v,const Node& n){return v<n.t;});
         if(it==nodes.begin() || it==nodes.end())continue;
         auto& a=it[-1];auto& b=*it;
         double dt=b.t-a.t;
         if(dt>12 || std::abs(a.center-b.center)>2.1)continue;
         // Bridge at most two missing pair samples, only along the same ridge.
         if(branch && dt>3 && (dt>9 || std::abs(a.center-b.center)>1.0 ||
            std::max(a.peak,b.peak)>2.5*std::min(a.peak,b.peak)))continue;
         double f=(t-a.t)/dt;
         double d=x*l.c+y*l.s-l.rho-std::lerp(a.center,b.center,f)+5;
         if(!(d>=0 && d<10))continue;
         int k=int(d);
         auto sample=[&](auto& n){return n.peak*std::lerp(n.shape[k],n.shape[k+1],d-k);};
         double raw=std::lerp(sample(a),sample(b),f)*std::min({1.,(t-nodes.front().t)/10,(nodes.back().t-t)/10});
         if(!(raw>0))continue;
         drawn=true;
         size_t index=size_t(y)*w+x;
         double value=std::min(1.,std::asinh(raw*std::lerp(a.luminance,b.luminance,f)/850)/7.6);
         if(value>level[index]) {
            level[index]=float(value);
            // The curve sets brightness only. Encode color ratios for display and
            // scale all channels together at the limit so that the hue is kept.
            Color c{1,1,1};
            if(out.trails.size()==3)for(int k=0;k<3;++k)
               c[k]=std::pow(std::lerp(a.color[k],b.color[k],f),1/2.2);
            double scale=value/std::max(1.,value*std::max({c[0],c[1],c[2]}));
            for(size_t k=0;k<out.trails.size();++k)out.trails[k][index]=float(std::min(1.,scale*c[k]));
            out.mask[index]=float(std::min(1.,raw/std::lerp(a.peak,b.peak,f)));
         }
      }
   }
   return drawn;
}
}

Layers Compose(const Catalog& c,const Results& r,const Selection& s,int w,int h,const std::vector<Plane>& ref,
               const std::array<double,3>& gain,const ChannelLoader& load,const Checkpoint& check) {
   if(w<=0 || h<=0 || (ref.size()!=1 && ref.size()!=3) || s.choices.size()!=r.trails.size())
      throw std::invalid_argument("Invalid composition");
   const size_t area=size_t(w)*h;
   for(auto& plane:ref)if(plane.size()!=area)throw std::invalid_argument("Invalid composition");
   std::map<std::string,std::vector<size_t>> groups;
   size_t count=0;
   for(size_t i=0;i<s.choices.size();++i)if(s.choices[i]==Choice::Keep){
      groups[r.trails[i].file].push_back(i);++count;
   }
   if(!count)throw std::invalid_argument("No selection");
   // One linear reference per run. Check the entire selection before reading pixels.
   std::map<std::string,const Frame*> sources;
   for(auto& f:c.frames)sources.emplace(f.file,&f);
   const Frame* first=nullptr;
   auto group=[](const Frame& f){return std::tie(f.object,f.filter,f.seconds,f.channels);};
   for(auto& entry:groups) {
      auto source=sources.find(entry.first);
      if(source==sources.end() || source->second->width!=w || source->second->height!=h)
         throw std::invalid_argument("Size mismatch");
      if(!first)first=source->second;
      if(group(*first)!=group(*source->second))throw std::invalid_argument("Mixed groups");
   }
   Layers out{w,h,std::vector<Plane>(ref.size(),Plane(area)),Plane(area),{},{}};
   Plane level(area);
   const int main=ref.size()==3?1:0;
   for(auto& [file,indices]:groups){
      auto step=[&]{
         if(check && !check(out.used.size()+out.omitted.size(),count))throw std::runtime_error("Cancelled");
      };
      auto read=[&](int k){
         step();
         auto sub=load(*sources.at(file),k);
         if(sub.size()!=area)throw std::invalid_argument("Size mismatch");
         return sub;
      };
      std::vector<Track> tracks;
      bool found=false;
      {
         auto sub=read(main);
         for(auto i:indices) {
            step();
            std::string status=i<r.evidence.size()?r.evidence[i].Status():"";
            bool branch=status=="pair" || status=="moving_pair";
            auto& t=tracks.emplace_back(Track{i,r.trails[i].line,branch,{}});
            t.nodes=trace(sub,ref[main],w,h,t.line,branch);
            found|=!t.nodes.empty();
            if(ref.size()==3)measure(t,sub,ref[main],w,h,main,gain[main]);
         }
      }
      // One exposure plane in memory at a time.
      if(found && ref.size()==3) {
         for(int k:{0,2}) {
            auto sub=read(k);
            for(auto& t:tracks)measure(t,sub,ref[k],w,h,k,gain[k]);
         }
         for(auto& t:tracks)smooth(t.nodes);
      }
      for(auto& t:tracks)(paint(out,level,t)?out.used:out.omitted).push_back(t.index);
   }
   return out;
}
void Screen(float* target,const Plane& layer,double opacity) {
   if(!target || !(opacity>=0 && opacity<=1))throw std::invalid_argument("Invalid opacity");
   for(size_t i=0;i<layer.size();++i)if(layer[i]>0)
      target[i]+=float((1.-target[i])*layer[i]*opacity);
}
}
