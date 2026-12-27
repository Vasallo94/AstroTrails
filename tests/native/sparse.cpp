#include "../../src/detection/Detection.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <fstream>
#include <cstdlib>

int main(int argc,char** argv){
   if(argc<4) return 2;
   int w=std::stoi(argv[1]),h=std::stoi(argv[2]);
   std::cout<<std::setprecision(12);
   bool group=std::string(argv[3])=="--group";
   astrotrails::Series series(w,h,group?argc-4:0);
   for(int i=group?4:3;i<argc;i++){
      std::ifstream in(argv[i]);
      char ch=0;
      if(!(in>>ch)||ch!='[')return 3;
      std::vector<astrotrails::Point> points;
      if(in.peek()==']')in>>ch;
      else do{
         int x,y,q;
         if(!(in>>x>>ch)||ch!=','||!(in>>y>>ch)||ch!=','||!(in>>q>>ch)||x<0||x>=w||y<0||y>=h||q<1)return 4;
         points.push_back({x,y,q});
      }while(ch==',');
      if(ch!=']')return 5;
      if(group){
         series.Add(i-4,argv[i],std::move(points));
         continue;
      }
      std::cout<<argv[i]<<" "<<points.size();
      for(auto l:astrotrails::FindLines(std::move(points),w,h))
         std::cout<<" "<<l.c<<","<<l.s<<","<<l.rho<<","<<l.t0<<","<<l.t1<<","<<l.coverage<<","<<l.support;
      std::cout<<'\n';
   }
   if(group){
      astrotrails::Results out;
      series.Finish(out);
      std::cerr<<argc-4<<" "<<out.stationary;
      for(auto& file:out.tracking)std::cerr<<" "<<file;
      std::cerr<<'\n';
      for(auto& [file,l]:out.trails)
         std::cout<<file<<" "<<l.c<<","<<l.s<<","<<l.rho<<","<<l.t0<<","<<l.t1<<","<<l.coverage<<","<<l.support<<'\n';
   }
}
