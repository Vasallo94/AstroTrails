#include "Lines.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace astrotrails {
namespace {
double Along(const Line& a,const Line& b,double t){return a.c*b.Y(t)-a.s*b.X(t);}
double Across(const Line& a,const Line& b,double t){return a.c*b.X(t)+a.s*b.Y(t)-a.rho;}
double Length(const Line& a){return a.t1-a.t0;}

// Recount support after changing either axis or endpoints. Gaps count against coverage.
void Measure(Line& a,const std::vector<Point>& points){
   std::vector<bool> bins(1+int(Length(a)/12));
   a.support=0;
   for(auto p:points){
      double t=a.c*p.y-a.s*p.x;
      if(t>=a.t0&&t<=a.t1&&std::abs(a.c*p.x+a.s*p.y-a.rho)<4.5){
         bins[int((t-a.t0)/12)]=true;
         ++a.support;
      }
   }
   a.coverage=double(std::count(bins.begin(),bins.end(),true))/bins.size();
}

bool Join(Line& a,const Line& b,const std::vector<Point>& points){
   if(std::abs(a.c*b.s-a.s*b.c)>0.006)return false;
   double u=Along(a,b,b.t0),v=Along(a,b,b.t1);
   if(u>v)std::swap(u,v);
   double gap=std::max(u-a.t1,a.t0-v);
   if(gap<0||gap>std::min(420.,0.46*(Length(a)+Length(b))))return false;
   bool forward=Along(a,b,b.t0)<Along(a,b,b.t1);
   double inner=(forward==(u>a.t1))?b.t0:b.t1;
   if(std::abs(Across(a,b,inner))>3)return false;
   // Fit the two outer endpoints and verify both inner endpoints against the chord.
   auto first=u>a.t1?a:b,last=u>a.t1?b:a;
   double t=Along(a,first,first.t0)<Along(a,first,first.t1)?first.t0:first.t1;
   double z=Along(a,last,last.t0)>Along(a,last,last.t1)?last.t0:last.t1;
   double x=first.X(t),y=first.Y(t),dx=last.X(z)-x,dy=last.Y(z)-y,n=std::hypot(dx,dy);
   Line l{dy/n,-dx/n,0,0,0,0,0};
   l.rho=x*l.c+y*l.s;l.t0=y*l.c-x*l.s;l.t1=l.t0+n;
   for(auto& q:{a,b})for(auto end:{q.t0,q.t1})if(std::abs(Across(l,q,end))>3)return false;
   Measure(l,points);
   if(l.coverage<0.6)return false;
   a=l;
   return true;
}

constexpr int radius=24,step=24;
struct Peak {int row;double offset;};
struct Ridge {
   double slope,base;
   std::vector<Peak> hits;
   double At(int row)const{return base+slope*row;}
};
// For each longitudinal slice keep transverse peaks, including fainter companions.
using Profile=std::array<double,2*radius+1>;
std::vector<Ridge> Ridges(const std::vector<Profile>& rows){
   std::vector<Peak> peaks;
   int paired=0;
   for(int i=0;i<int(rows.size());++i){
      auto& p=rows[i];
      auto start=peaks.size();
      for(int k=2;k<2*radius-1;++k)
         if(p[k]>=100&&p[k]>p[k-1]&&p[k]>=p[k+1])
            peaks.push_back({i,double(k-radius)});
      if(peaks.size()>=start+2)++paired;
   }
   if(paired<4)return {};
   // Short overlaps can produce a single misleading fit through the two tails.
   // Try both assignments of the tails to the two peaks in the overlap.
   std::vector<Peak> lower,upper;
   for(size_t i=1;i<peaks.size();++i){
      auto x=peaks[i-1],y=peaks[i];
      if(x.row==y.row&&y.offset-x.offset>=6&&y.offset-x.offset<=18){
         lower.push_back(x);upper.push_back(y);
      }
   }
   if(lower.size()>=4&&lower.back().row-lower.front().row+1<=int(lower.size()*1.4)){
      auto left=lower.front().row,right=lower.back().row;
      auto tail=[&](bool before,std::vector<Peak> core){
         Ridge r{0,0,core};
         for(auto h:peaks)if(before?h.row<left:h.row>right)r.hits.push_back(h);
         std::stable_sort(r.hits.begin(),r.hits.end(),[](auto a,auto b){return a.row<b.row;});
         if(r.hits.size()<12){r.hits.clear();return r;}
         double x=0,y=0,xx=0,xy=0,n=r.hits.size();
         for(auto h:r.hits){x+=h.row;y+=h.offset;xx+=h.row*h.row;xy+=h.row*h.offset;}
         if(xx*n<=x*x){r.hits.clear();return r;}
         r.slope=(xy-x*y/n)/(xx-x*x/n);r.base=(y-r.slope*x)/n;
         std::erase_if(r.hits,[&](Peak h){return std::abs(r.At(h.row)-h.offset)>2;});
         if(r.hits.size()<0.9*n||r.hits.size()<12||r.hits.size()<0.72*(r.hits.back().row-r.hits.front().row+1))
            r.hits.clear();
         return r;
      };
      for(int pass=0;pass<2;++pass){
         auto a=tail(true,lower),b=tail(false,upper);
         if(!a.hits.empty()&&!b.hits.empty()&&std::abs(a.slope-b.slope)<0.35)return {a,b};
         lower.swap(upper);
      }
   }
   std::vector<Ridge> tracks;
   for(int run=0;run<3;++run){
      Ridge best{};
      // A local slope search tolerates a seed that cuts diagonally between two peaks.
      for(int k=-36;k<=36;++k){
         double slope=k/32.;
         std::array<int,101> votes{};
         for(auto p:peaks){
            int bin=50+int(std::round(p.offset-slope*(p.row-int(rows.size()/2))));
            if(bin>0&&bin<100)for(int j=bin-1;j<=bin+1;++j)++votes[j];
         }
         auto it=std::max_element(votes.begin(),votes.end());
         if(*it<10||*it<int(best.hits.size()))continue;
         Ridge r{slope,double(it-votes.begin()-50)-slope*int(rows.size()/2),{}};
         for(int pass=0;pass<3;++pass){
            r.hits.clear();
            for(auto p:peaks){
               auto dist=[&](Peak h){return std::abs(h.offset-r.At(h.row));};
               if(dist(p)>2.0)continue;
               if(!r.hits.empty()&&r.hits.back().row==p.row){
                  if(dist(p)<dist(r.hits.back()))r.hits.back()=p;
               }else r.hits.push_back(p);
            }
            if(r.hits.size()<10)break;
            double x=0,y=0,xx=0,xy=0,n=r.hits.size();
            for(auto h:r.hits){x+=h.row;y+=h.offset;xx+=h.row*h.row;xy+=h.row*h.offset;}
            r.slope=(xy-x*y/n)/(xx-x*x/n);r.base=(y-r.slope*x)/n;
         }
         if(r.hits.size()>best.hits.size())best=std::move(r);
      }
      if(best.hits.size()<10)break;
      std::erase_if(peaks,[&](Peak p){return std::abs(p.offset-best.At(p.row))<3.5;});
      if(best.hits.size()>=0.65*(best.hits.back().row-best.hits.front().row+1))
         tracks.push_back(std::move(best));
   }
   return tracks;
}
// When two ridges share part of their profile, preserve a well-supported
// oblique extension beyond both of them without inventing a third peak.
Ridge Extension(const std::vector<Profile>& rows,int start,int end,int direction){
   Ridge r{};
   double x=0,y=0,xx=0,xy=0;
   int gap=0;
   for(int j=start;j>=0&&j<int(rows.size());j+=direction){
      double best=1e6;
      int offset=0;
      auto& p=rows[j];
      for(int k=2;k<2*radius-1;++k)
         if(p[k]>=100&&p[k]>p[k-1]&&p[k]>=p[k+1]){
            double dist=std::abs(k-radius-r.At(j));
            if(dist<best){best=dist;offset=k-radius;}
         }
      if(best>(r.hits.size()<6?6:2.5)){
         if(++gap>=3&&!r.hits.empty())break;
         if((j-end)*direction>=0&&r.hits.size()<10)return {};
         continue;
      }
      gap=0;
      r.hits.push_back({j,double(offset)});
      x+=j;y+=offset;xx+=j*j;xy+=j*offset;
      double n=r.hits.size();
      if(n>=6){r.slope=(xy-x*y/n)/(xx-x*x/n);r.base=(y-r.slope*x)/n;}
      if((j-end)*direction==0&&n<10)return {};
   }
   if(direction<0)std::reverse(r.hits.begin(),r.hits.end());
   if(r.hits.size()<12||r.hits.size()<0.65*(r.hits.back().row-r.hits.front().row+1))return {};
   return r;
}

bool Split(const Line& seed,const std::vector<Point>& points,Line& a,Line& b,
           Line& extension,bool& unsupported){
   double origin=seed.t0-96;
   std::vector<Profile> rows(int((Length(seed)+192)/step)+1);
   for(auto p:points){
      double t=seed.c*p.y-seed.s*p.x-origin;
      double d=seed.c*p.x+seed.s*p.y-seed.rho;
      if(t<0||t>=step*rows.size()||std::abs(d)>radius)continue;
      auto& row=rows[int(t/step)];
      for(int k=std::max(0,int(d+radius)-2);k<=std::min(2*radius,int(d+radius)+3);++k)
         row[k]+=std::min(600,p.weight)*std::max(0.,1-std::abs(d+radius-k)/2.6);
   }
   int valid=0,paired=0,centered=0;
   for(int j=4;j<int(rows.size())-4;++j){
      auto& p=rows[j];
      int count=0;
      bool central=false;
      for(int k=2;k<2*radius-1;++k)
         if(p[k]>=100&&p[k]>p[k-1]&&p[k]>=p[k+1]){
            ++count;
            central|=std::abs(k-radius)<=3;
         }
      valid+=count>0;paired+=count>1;centered+=central;
   }
   unsupported=valid>0.65*(rows.size()-8)&&paired>=4&&centered*2<=valid;
   auto tracks=Ridges(rows);
   if(tracks.size()<2)return false;
   auto& r=tracks[0];auto& s=tracks[1];
   int valleys=0,common=0;
   for(auto h:r.hits){
      int j=h.row;
      if(j<s.hits.front().row||j>s.hits.back().row)continue;
      ++common;
      int x=radius+int(std::round(r.At(j))),y=radius+int(std::round(s.At(j)));
      if(x>y)std::swap(x,y);
      if(x<1||y>=2*radius||y-x<6||y-x>18)continue;
      auto& p=rows[j];
      double low=std::min(p[x],p[y]);
      if(low>90&&*std::min_element(p.begin()+x+2,p.begin()+y-1)<0.68*low)++valleys;
   }
   if(valleys<4||valleys<common*0.4)return false;
   auto fit=[&](Line& l,const Ridge& ridge){
      double m=ridge.slope/step,n=std::hypot(1.,m);
      l.c=(seed.c+seed.s*m)/n;l.s=(seed.s-seed.c*m)/n;
      l.rho=(seed.rho+ridge.base-m*(origin+step/2))/n;
      l.t0=Along(l,seed,origin+step*ridge.hits.front().row);
      l.t1=Along(l,seed,origin+step*(ridge.hits.back().row+1));
      Measure(l,points);
      return Length(l)>=260&&l.coverage>=0.62&&l.support>=Length(l)*0.115;
   };
   if(!fit(a,r)||!fit(b,s))return false;
   int lo=std::min(r.hits.front().row,s.hits.front().row);
   int hi=std::max(r.hits.back().row,s.hits.back().row);
   Ridge extra{};
   if(lo>=16)extra=Extension(rows,4,lo-1,1);
   else if(int(rows.size())-hi>=17)extra=Extension(rows,int(rows.size())-5,hi+1,-1);
   if(!extra.hits.empty()&&std::abs(extra.slope-r.slope)>0.1&&std::abs(extra.slope-s.slope)>0.1){
      Line l{};
      if(fit(l,extra))extension=l;
   }
   return true;
}
bool Covered(const Line& seed,const Line& a,const Line& b){
   int covered=0;
   for(int i=0;i<20;++i){
      double t=seed.t0+Length(seed)*(i+0.5)/20;
      auto near=[&](const Line& l){
         double u=Along(l,seed,t);
         return u>=l.t0-30&&u<=l.t1+30&&std::abs(Across(l,seed,t))<6;
      };
      if(near(a)||near(b))++covered;
   }
   return covered>=14;
}
}
void RefineTracks(std::vector<Line>& lines,const std::vector<Point>& points){
   std::vector<Line> result;
   std::vector<bool> used(lines.size());
   for(size_t i=0;i<lines.size();++i){
      if(used[i])continue;
      Line a{},b{},extension{};
      bool unsupported=false;
      if(!Split(lines[i],points,a,b,extension,unsupported)||!Covered(lines[i],a,b)){
         used[i]=unsupported;
         continue;
      }
      for(size_t j=0;j<lines.size();++j)if(Covered(lines[j],a,b))used[j]=true;
      result.push_back(a);result.push_back(b);
      if(extension.support)result.push_back(extension);
   }
   for(size_t i=0;i<lines.size();++i)if(!used[i])result.push_back(lines[i]);
   // Keep the longer run if an adjacent seed recovered the same ridge.
   std::stable_sort(result.begin(),result.end(),[](auto& a,auto& b){return Length(a)>Length(b);});
   for(size_t i=0;i<result.size();++i)
      for(size_t j=i+1;j<result.size();){
         auto& a=result[i];auto& b=result[j];
         if(std::abs(Across(a,b,b.t0))<3&&std::abs(Across(a,b,b.t1))<3&&Covered(b,a,a))
            result.erase(result.begin()+j);
         else ++j;
      }
   for(size_t i=0;i<result.size();++i)
      for(size_t j=i+1;j<result.size();)
         if(Join(result[i],result[j],points))result.erase(result.begin()+j);
         else ++j;
   lines=std::move(result);
}
}
