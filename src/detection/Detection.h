#pragma once
#include "Lines.h"
#include <array>
#include "../catalog/Catalog.h"

namespace astrotrails {
using Plane=std::vector<float>;
using Loader=std::function<Plane(const Frame&)>;
struct Detection {
   std::string file;
   Line line;
};
struct Evidence {
   int channels=0, centered=0, corroborated=0;
   int gapVotes=0, gapPx=0;
   std::array<int,3> hits{}, valid{};
   std::array<double,3> contrast{};
   int total=0, usable=0, signal=0, paired=0;
   int left=0,right=0;
   const char* Status() const;
};
struct Results {
   std::vector<Evidence> evidence;
   std::vector<std::string> validationErrors;
   bool validationCancelled=false;
   size_t processed=0;
   bool cancelled=false;
   size_t stationary=0;
   std::vector<std::string> tracking;
   std::vector<std::string> errors;
   std::vector<Detection> trails;
   std::string Summary(bool spanish, size_t selected=std::string::npos) const;
   std::string Csv() const;
};
size_t RemoveStationary(std::vector<Detection>& trails);
// One instance per registered group. Sample up to 32 frames for repeat tests.
class Series {
   int width,height;
   size_t count;
   std::vector<unsigned> occupied;
   std::vector<Detection> candidates;
public:
   Series(int w,int h,size_t n);
   void Add(size_t index,const std::string& file,std::vector<Point> points);
   void Finish(Results& out);
};
using Checkpoint=std::function<bool(size_t,size_t)>;
Plane Bin(const float* raw,int width,int height);
Results Detect(const Catalog&,const Loader&,const Checkpoint& check={});
Plane LoadPlane(const std::filesystem::path&, const Frame&, int requested=-1);
using ChannelLoader=std::function<Plane(const Frame&,int)>;
using Profiles=std::array<Plane,3>;
Plane SampleStrip(const Line&,const Plane&,int width,int height);
Evidence Evaluate(const Profiles&,const std::vector<Profiles>&,int channels);
void Validate(Results&,const Catalog&,const ChannelLoader&,const Checkpoint& check={});
}
