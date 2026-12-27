#include "../../src/detection/Detection.h"
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

// Replay extracted strips without reading an image or loading PixInsight.
// Manifest lines: candidate_id target_file reference_file ... (2 to 5).
// Strip lines: candidate_id channel_index samples... in units of 1e-8.
using namespace astrotrails;
using Batch=std::map<std::string,Profiles>;
Batch Read(const std::string& path){
   std::ifstream in(path);
   if(!in)throw std::runtime_error("Cannot open "+path);
   Batch batch;
   std::string row;
   while(std::getline(in,row)){
      std::istringstream input(row);
      std::string id,token;
      int ch;
      if(!(input>>id>>ch)||ch<0||ch>2)throw std::runtime_error("Invalid channel");
      auto& p=batch[id][ch];
      if(!p.empty())throw std::runtime_error("Duplicate channel");
      while(input>>token){
         char* end=nullptr;
         double v=std::strtod(token.c_str(),&end);
         if(*end || std::isinf(v))throw std::runtime_error("Invalid sample");
         p.push_back(float(v/1e8));
      }
      if(p.empty() || p.size()%41)throw std::runtime_error("Incomplete strip");
   }
   return batch;
}
int main(int argc,char** argv){
   if(argc!=2)return 2;
   std::ifstream in(argv[1]);
   if(!in)return 3;
   std::map<std::string,Batch> cache;
   Results r;
   std::string row;
   while(std::getline(in,row)){
      std::string id,path;
      std::istringstream input(row);
      if(!(input>>id>>path)||id.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-")!=std::string::npos)return 4;
      auto get=[&](const std::string& name)->const Profiles&{
         if(!cache.count(name))cache.emplace(name,Read(name));
         return cache.at(name).at(id);
      };
      auto& target=get(path);
      std::vector<Profiles> refs;
      while(input>>path)refs.push_back(get(path));
      r.trails.push_back({id,{}});
      r.evidence.push_back(Evaluate(target,refs,target[1].empty()?1:3));
   }
   if(r.trails.empty())return 5;
   std::istringstream csv(r.Csv());
   while(std::getline(csv,row)){
      auto pos=row.find(',');
      for(int i=1;i<8;++i)pos=row.find(',',pos+1);
      std::cout<<row.substr(0,row.find(','))<<row.substr(pos)<<'\n';
   }
}
