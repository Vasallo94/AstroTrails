#include "../../src/detection/Detection.h"
#include <iostream>
#include <iomanip>
#include <map>
int main() {
   using namespace astrotrails;
   std::map<int,std::vector<Detection>> series;
   int group;
   Detection d;
   auto& l=d.line;
   while(std::cin>>group>>d.file>>l.c>>l.s>>l.rho>>l.t0>>l.t1>>l.coverage>>l.support)
      series[group].push_back(d);
   if(!std::cin.eof())return 2;
   std::cout<<std::setprecision(12);
   for(auto& [key,items]:series) {
      RemoveStationary(items);
      for(const auto& item:items) {
         const auto& a=item.line;
         std::cout<<item.file<<' '<<a.c<<','<<a.s<<','<<a.rho<<','<<a.t0<<','<<a.t1<<','<<a.coverage<<','<<a.support<<'\n';
      }
   }
}
