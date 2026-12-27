#include "../../src/detection/Detection.h"
#include <cmath>
#include <stdexcept>
#include <string>

using namespace astrotrails;

int main(){
   // RGB profiles with known baseline shifts. Each slice contains two
   // resolved peaks, a single centered peak, a displaced peak, or sky.
   constexpr int n=30;
   auto profiles=[](int pairs,int on,int off,float sky){
      Profiles p;
      for(auto& channel:p)for(int j=0;j<n;++j)for(int x=-20;x<=20;++x){
         auto peak=[](double d){return 0.02*std::exp(-0.5*d*d);};
         double v=sky;
         if(j<pairs)v+=peak(x-3)+peak(x+3);
         else if(j<pairs+on)v+=peak(x);
         else if(j<pairs+on+off)v+=peak(x-5);
         channel.push_back(float(v));
      }
      return p;
   };
   std::vector<Profiles> refs;
   for(float sky:{0.12f,0.2f,0.4f,0.7f,0.75f})refs.push_back(profiles(0,0,0,sky));
   // A transient in one reference should not create a ghost in the residual.
   refs[2]=profiles(0,n,0,0.4f);
   auto run=[&](int pairs,int on,int off=0){
      return Evaluate(profiles(pairs,on,off,0.35f),refs,3);
   };
   auto is=[](Evidence e,const char* status){return std::string(e.Status())==status;};
   if(!is(run(0,n),"strong")||!is(run(0,23),"supported"))return 1;
   if(!is(run(0,19),"review")||!is(run(0,7),"weak"))return 2;
   if(!is(run(0,0,n),"weak")||!is(run(0,0),"weak"))return 3;
   auto pair=run(12,18);
   if(!is(pair,"pair")||pair.left!=-3||pair.right!=3||pair.paired!=12)return 4;
   if(!is(run(9,21),"review"))return 5;
   if(!is(run(2,28),"strong"))return 6;
   auto moving=profiles(0,0,0,0.2f);
   for(auto& p:moving)for(int j=0;j<n;++j)for(int x=-20;x<=20;++x){
      double d=x-(j%2?3:-3);
      p[j*41+20+x]+=float(0.02*(std::exp(-0.5*(d-4)*(d-4))+std::exp(-0.5*(d+4)*(d+4))));
   }
   auto drift=Evaluate(moving,refs,3);
   if(!is(drift,"moving_pair")||drift.gapPx!=8||drift.gapVotes!=n||drift.paired)return 10;
   auto missing=profiles(0,n,0,0.3f);
   for(auto& v:missing[2])v=NAN;
   if(!is(Evaluate(missing,refs,3),"insufficient"))return 7;
   missing[2].pop_back();
   try{Evaluate(missing,refs,3);return 8;}catch(const std::runtime_error&){}
   try{Evaluate(refs[0],{refs[1]},3);return 9;}catch(const std::runtime_error&){}
   return 0;
}
