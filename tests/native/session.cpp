#include "../../src/interface/Selection.h"
#include <iostream>
#include <stdexcept>
using namespace astrotrails;
static bool refused(const Catalog& c,const std::string& data) {
   try { Restore(c,data);return false; } catch(const std::exception&) { return true; }
}
int main() {
   Catalog c;
   Frame f;
   f.file="Orión \"1\"\n.xisf"; f.width=200;f.height=800;f.channels=3;
   c.frames.push_back(f);
   f.file="second.xisf";
   c.frames.push_back(f);
   Results r;
   Line l{1,0,100,0,799,1,80};
   r.trails={{c.frames[0].file,l},{f.file,l},{f.file,l}};
   r.processed=2;
   r.errors={"test\nmessage"};
   Selection s;
   s.Reset(r);
   s.Decide(r,Choice::Keep);
   auto plain=Restore(c,Serialize(c,r,s,0,true,false));
   if(plain.selection.pos!=1 || plain.results.Csv()!=r.Csv() || plain.results.errors!=r.errors)return 1;
   r.evidence.resize(3);
   for(auto& e:r.evidence) {
      e.channels=3;e.gapVotes=7;e.gapPx=8;e.total=e.usable=10;
      e.valid={1,2,3};e.contrast={0.123456789,2,3};
   }
   s.Show(r,Filter::Double);
   s.Decide(r,Choice::Reject);
   auto data=Serialize(c,r,s,10,false,true);
   auto a=Restore(c,data);
   if(a.selection.Csv(a.results)!=s.Csv(r) || a.selection.dirty || a.selection.pos!=1 ||
      a.selection.filter!=Filter::Double || a.guides || !a.rgb || a.detail!=10)return 2;
   if(!refused(c,data.substr(0,data.size()-1)) || !refused(c,data+"x"))return 3;
   c.frames[0].bytes++;
   if(!refused(c,data))return 4;
   auto report=r.Summary(true,1);
   if(report.find("#2\nsecond.xisf")==std::string::npos || report.find("Orión")!=std::string::npos ||
      r.Summary(false,3).find("second")!=std::string::npos)return 5;
   Profiles planes;
   for(auto& p:planes)p.assign(200*800,0.1);
   for(int y=0;y<800;++y)planes[0][y*200+100]=1;
   auto color=ColorPreview(planes,200,800,l,5,true);
   if(color[previewWidth*(previewHeight/2)+previewWidth/2]!=0xffff3636u ||
      color[previewWidth*(previewHeight/2+15)]!=0xff52deceu)return 6;
   std::cout<<"Session, report and RGB OK\n";
}
