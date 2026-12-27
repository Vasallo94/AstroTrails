#include "../../src/interface/Selection.h"
#include <iostream>
#include <stdexcept>
using namespace astrotrails;
// Replay measured evidence without distributing private images.
int main(int argc,char**) {
   if(argc>1) {
      Results rows;
      Evidence e;
      std::string file;
      while(std::cin>>file>>e.total>>e.usable>>e.signal>>e.centered>>e.corroborated>>e.paired>>e.gapVotes) {
         rows.trails.push_back({file,{1,0,50,0,600,1,80}});
         rows.evidence.push_back(e);
      }
      if(rows.trails.empty() || !std::cin.eof())return 10;
      Selection review;
      review.Reset(rows);
      for(auto f:{Filter::All,Filter::Review,Filter::Double,Filter::Pending}) {
         review.Show(rows,f);
         std::cout<<review.visible.size()<<" ";
      }
      while(!review.visible.empty())
         review.Decide(rows,review.visible.front()%2?Choice::Reject:Choice::Keep);
      auto csv=review.Csv(rows);
      Catalog c;
      for(auto& d:rows.trails) {
         Frame f;
         f.file=d.file;f.width=800;f.height=800;f.channels=3;
         c.frames.push_back(f);
      }
      auto restored=Restore(c,Serialize(c,rows,review,5,true,true));
      if(restored.selection.Csv(restored.results)!=csv || !restored.selection.visible.empty())return 13;
      if(csv.find(",pending\n")!=std::string::npos)return 11;
      for(auto f:{Filter::Keep,Filter::Reject}) {
         review.Show(rows,f);
         for(auto i:review.visible)if((i%2==0)!=(f==Filter::Keep))return 12;
         std::cout<<review.visible.size()<<" ";
      }
      std::cout<<"OK\n";
      return 0;
   }
   Results r;
   Selection s;
   s.Reset(r);
   s.Decide(r,Choice::Keep);
   Line l{1,0,100,0,799,1,80};
   r.trails={{"a,1",l},{"a,1",l},{"b\"\nc",l}};
   s.Reset(r);
   s.Decide(r,Choice::Keep);
   if(s.pos!=1 || !s.dirty)return 1;
   s.Show(r,Filter::Pending);
   if(s.visible.size()!=2 || s.visible.at(0)!=1)return 2;
   s.Decide(r,Choice::Reject);
   s.Decide(r,Choice::Keep);
   if(!s.visible.empty())return 3;
   s.Show(r,Filter::Reject);
   if(s.visible.size()!=1 || s.visible.front()!=1)return 4;
   s.Decide(r,Choice::Pending);
   if(s.Csv(r).find(",pending\n")==std::string::npos || s.Csv(r).find(",keep\n")==std::string::npos)return 5;
   s.Reset(r);
   if(s.dirty || s.pos || s.visible.size()!=3)return 6;
   Plane p(200*800,0.1);
   for(int y=0;y<800;++y)p[200*y+100]=1;
   for(int i:{-1,0,5,10}) {
      auto a=Preview(p,200,800,l,i,true);
      if(a.size()!=previewWidth*previewHeight || a==Preview(p,200,800,l,i,false))return 7;
      if(a[previewWidth*(previewHeight/2)+previewWidth/2-(i==10)]!=0xffffffffu)return 8;
   }
   try {Preview({},200,800,l,0,true);return 9;}catch(const std::invalid_argument&) {}
   std::cout<<"Selection and preview OK\n";
}
