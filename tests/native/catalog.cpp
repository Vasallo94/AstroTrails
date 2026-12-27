#include "../../src/catalog/Catalog.h"
#include <iostream>
#include <fstream>
#include <unistd.h>
namespace fs=std::filesystem;
int main(int argc,char** argv){
   if (argc>1) {
      int status=0;
      for(int i=1;i<argc;++i){
         auto c=astrotrails::Scan(argv[i]);
         std::cout << c.Report(true) << std::endl;
         if(c.frames.empty() || !c.errors.empty()) status=1;
      }
      return status;
   }
   char temp[]="/tmp/astrotrails-XXXXXX";
   if(!mkdtemp(temp)) return 1;
   fs::path d=temp;
   struct Cleanup {fs::path p; ~Cleanup(){fs::remove_all(p);}} cleanup{d};
   if(!astrotrails::Scan(d).frames.empty()) return 2;
   std::ofstream(d/"test.xdrz")<<"aux";
   std::ofstream(d/"bad.XISF")<<"broken";
   fs::create_directory(d/"other");
   std::ofstream(d/"other"/"nested.xisf")<<"broken";
   fs::create_symlink(d/"bad.XISF",d/"link.xisf");
   auto c=astrotrails::Scan(d);
   if(c.errors.size()!=1 || c.skipped!=1 || !c.frames.empty()) return 3;
   c.frames={{"a","A","","",20,10,3,15},{"b","A","","",20,10,3,15},{"c","B","","",21,10,1,30}};
   if(c.Report(true).find("2 × 15 s")==std::string::npos || c.Report(false).find("Warning")==std::string::npos) return 4;
}
