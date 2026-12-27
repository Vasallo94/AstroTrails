#pragma once
#include "../detection/Detection.h"
#include <cstdint>

namespace astrotrails {
enum class Choice { Pending, Keep, Reject };
enum class Filter { All, Pending, Keep, Reject, Review, Double };
struct Selection {
   std::vector<Choice> choices;
   std::vector<size_t> visible;
   size_t pos=0;
   Filter filter=Filter::All;
   bool dirty=false;
   void Reset(const Results&);
   void Show(const Results&,Filter);
   void Decide(const Results&,Choice);
   std::string Csv(const Results&) const;
};
constexpr int previewWidth=680, previewHeight=116;
using Raster=std::vector<uint32_t>;
// Along-track coordinates on the horizontal axis, transverse distance vertically.
Raster Preview(const Plane&,int width,int height,const Line&,int detail,bool guides);
Raster ColorPreview(const Profiles&,int width,int height,const Line&,int detail,bool guides);
struct Session {
   Results results;
   Selection selection;
   int detail=5;
   bool guides=true, rgb=false;
};
std::string Serialize(const Catalog&,const Results&,const Selection&,int,bool,bool);
Session Restore(const Catalog&,const std::string&);
}
