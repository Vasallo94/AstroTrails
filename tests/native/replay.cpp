#include "../../src/interface/Selection.h"
#include <fstream>
#include <iostream>

static std::string read(const char* path) {
   std::ifstream in(path,std::ios::binary);
   if(!in)throw std::runtime_error("Cannot read fixture");
   return {std::istreambuf_iterator<char>(in),{}};
}
// Check a saved review against the current folder and its pre-review CSV.
// No pixels are read for detection and no decisions are written.
int main(int argc,char** argv) try {
   if(argc!=4)return 2;
   auto catalog=astrotrails::Scan(argv[1]);
   if(!catalog.errors.empty() || catalog.frames.empty())return 3;
   auto state=astrotrails::Restore(catalog,read(argv[2]));
   auto& r=state.results;
   if(!r.errors.empty() || !r.validationErrors.empty() || r.cancelled || r.validationCancelled)return 4;
   auto copy=astrotrails::Restore(catalog,Serialize(catalog,r,state.selection,state.detail,state.guides,state.rgb));
   if(copy.selection.Csv(copy.results)!=state.selection.Csv(r))return 5;
   astrotrails::Selection pending;
   pending.Reset(r);
   if(pending.Csv(r)!=read(argv[3]))return 6;
   std::cout<<catalog.frames.size()<<" frames, "<<r.trails.size()<<" candidates, "
            <<state.selection.visible.at(state.selection.pos)+1<<" selected, RGB "<<state.rgb<<"\n";
} catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
