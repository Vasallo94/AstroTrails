#pragma once
#include <vector>

namespace astrotrails {
struct Point { int x,y,weight; };
struct Line {
   double c,s,rho,t0,t1,coverage;
   int support;
   double X(double t) const {return rho*c-t*s;}
   double Y(double t) const {return rho*s+t*c;}
};
std::vector<Line> FindLines(std::vector<Point> points,int width,int height);
void RefineTracks(std::vector<Line>& lines,const std::vector<Point>& points);
}
