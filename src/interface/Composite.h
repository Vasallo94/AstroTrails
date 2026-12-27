#pragma once
#include "Selection.h"

namespace astrotrails {
struct Layers {
   int width,height;
   std::vector<Plane> trails; // One plane, or display R, G and B.
   Plane mask;
   std::vector<size_t> used,omitted;
};
// Pass one linear reference plane, or R, G and B with their white balance gains.
Layers Compose(const Catalog&,const Results&,const Selection&,int,int,const std::vector<Plane>& reference,
               const std::array<double,3>& gain,const ChannelLoader&,const Checkpoint& check={});
void Screen(float* target,const Plane& layer,double opacity);
}
