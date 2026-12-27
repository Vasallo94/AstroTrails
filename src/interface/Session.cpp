#include "Selection.h"
#include <cmath>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>

namespace astrotrails {
namespace {
void require(bool ok) {
   if(!ok)throw std::runtime_error("Invalid review session");
}
std::string manifest(const Catalog& c) {
   std::ostringstream o;
   o.imbue(std::locale::classic());
   o<<"AstroTrails 1\n"<<c.frames.size()<<'\n';
   for(auto& f:c.frames)
      o<<std::quoted(f.file)<<' '<<f.bytes<<' '<<std::chrono::duration_cast<std::chrono::nanoseconds>(f.modified.time_since_epoch()).count()
       <<' '<<f.width<<' '<<f.height<<' '<<f.channels<<'\n';
   return o.str();
}
// Detect accidental edits or truncation. This is not an authenticity check.
uint64_t checksum(const std::string& data) {
   uint64_t n=14695981039346656037ull;
   for(unsigned char c:data)n=(n^c)*1099511628211ull;
   return n;
}
}

std::string Serialize(const Catalog& c,const Results& r,const Selection& s,int detail,bool guides,bool rgb) {
   require(s.choices.size()==r.trails.size() && (r.evidence.empty()||r.evidence.size()==r.trails.size()));
   std::ostringstream o;
   o.imbue(std::locale::classic());
   o<<std::setprecision(17)<<manifest(c)<<int(s.filter)<<' '<<s.pos<<' '<<detail<<' '<<guides<<' '<<rgb<<'\n'
    <<r.processed<<' '<<r.stationary<<' '<<r.cancelled<<' '<<r.validationCancelled<<'\n';
   for(auto list:{&r.tracking,&r.errors,&r.validationErrors}) {
      o<<list->size()<<'\n';
      for(auto& text:*list)o<<std::quoted(text)<<'\n';
   }
   o<<r.trails.size()<<' '<<!r.evidence.empty()<<'\n';
   for(size_t i=0;i<r.trails.size();++i) {
      auto& [file,l]=r.trails[i];
      o<<std::quoted(file)<<' '<<l.c<<' '<<l.s<<' '<<l.rho<<' '<<l.t0<<' '<<l.t1<<' '
       <<l.coverage<<' '<<l.support<<' '<<int(s.choices[i])<<'\n';
      if(!r.evidence.empty()) {
         auto& e=r.evidence[i];
         o<<e.channels<<' '<<e.centered<<' '<<e.corroborated<<' '<<e.gapVotes<<' '<<e.gapPx
          <<' '<<e.total<<' '<<e.usable<<' '<<e.signal<<' '<<e.paired<<' '<<e.left<<' '<<e.right;
         for(int k=0;k<3;++k)
            o<<' '<<e.hits[k]<<' '<<e.valid[k]<<' '<<(e.valid[k]?e.contrast[k]:0.);
         o<<'\n';
      }
   }
   auto data=o.str();
   require(data.size()<=64*1024*1024);
   return std::to_string(checksum(data))+"\n"+data;
}

Session Restore(const Catalog& c,const std::string& data) {
   require(data.size()<=64*1024*1024+32);
   auto cut=data.find('\n');
   require(cut<=20);
   auto body=data.substr(cut+1);
   require(data.substr(0,cut)==std::to_string(checksum(body)));
   auto prefix=manifest(c);
   require(body.starts_with(prefix));
   std::map<std::string,const Frame*> frames;
   for(auto& f:c.frames)frames.emplace(f.file,&f);
   std::istringstream in(body.substr(prefix.size()));
   in.imbue(std::locale::classic());
   in.exceptions(std::ios::failbit|std::ios::badbit);
   Session a;
   auto& r=a.results;
   auto& s=a.selection;
   int filter;
   size_t pos,n;
   bool validated;
   in>>filter>>pos>>a.detail>>a.guides>>a.rgb;
   require(filter>=0 && filter<=int(Filter::Double) && a.detail>=0 && a.detail<=10);
   in>>r.processed>>r.stationary>>r.cancelled>>r.validationCancelled;
   require(r.processed<=c.frames.size());
   for(auto list:{&r.tracking,&r.errors,&r.validationErrors}) {
      in>>n;
      require(n<=500000);
      for(size_t j=0;j<n;++j)in>>std::quoted(list->emplace_back());
   }
   in>>n>>validated;
   require(n>0 && n<=500000);
   for(size_t i=0;i<n;++i) {
      auto& [file,l]=r.trails.emplace_back();
      int choice;
      in>>std::quoted(file)>>l.c>>l.s>>l.rho>>l.t0>>l.t1>>l.coverage>>l.support>>choice;
      auto f=frames.at(file);
      double bound=2*std::hypot(f->width,f->height);
      require(choice>=0 && choice<=int(Choice::Reject) && std::abs(std::hypot(l.c,l.s)-1)<1e-5 &&
              std::abs(l.rho)<=bound && std::abs(l.t0)<=bound && std::abs(l.t1)<=bound &&
              l.t1>l.t0 && l.coverage>=0 && l.coverage<=1 && l.support>=0);
      s.choices.push_back(Choice(choice));
      if(validated) {
         auto& e=r.evidence.emplace_back();
         in>>e.channels>>e.centered>>e.corroborated>>e.gapVotes>>e.gapPx
           >>e.total>>e.usable>>e.signal>>e.paired>>e.left>>e.right;
         require(!e.channels || e.channels==f->channels);
         for(int v:{e.total,e.usable,e.centered,e.corroborated,e.signal,e.paired,e.gapVotes})
            require(v>=0 && v<=10000000);
         for(int k=0;k<3;++k)in>>e.hits[k]>>e.valid[k]>>e.contrast[k];
      }
   }
   in>>std::ws;
   require(in.eof());
   s.Show(r,Filter(filter));
   require(pos==0 || pos<s.visible.size());
   s.pos=pos;
   return a;
}
}
