#pragma once
#include "Composite.h"
#include <stdexcept>
namespace astrotrails {
struct AlignmentError : std::runtime_error {
   using std::runtime_error::runtime_error;
};
struct Offset {
   int x=0,y=0;
   bool reverse=false;
};
// Translation in registered coordinates followed by an optional half-turn.
Offset Match(const Plane& reference,const Plane& target,int width,int height,bool allowHalfTurn);
// Gains that give the median field star the color of a Sun-like star.
// All zero when there are too few usable stars.
std::array<double,3> StarBalance(const std::vector<Plane>& rgb,int width,int height);
void MapLayer(Plane&,int width,int height,Offset);
}
