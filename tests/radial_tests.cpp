#include "ndkengine/graphics.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <vector>
#include <iostream>
using namespace ndke;
constexpr double pi=3.14159265358979323846;
constexpr int W=79,H=67,S=83;
constexpr Pixel paper=rgba(11,34,91,255),ink=rgba(241,123,31,185),guard=0xdeadbeef;
// Reference v0.5.3-dev2 supersampling, without radial shortcuts.
void reference(std::vector<Pixel>& v,double x,double y,double radius,double start,double sweep,double width,bool circle){
 sweep=std::clamp(sweep,-360.,360.);if(sweep<0){start+=sweep;sweep=-sweep;}start=std::fmod(start,360.);if(start<0)start+=360.;
 double outer=circle?radius:radius+width/2,inner=circle?0:std::max(0.,radius-width/2);
 for(int yy=0;yy<H;++yy)for(int xx=0;xx<W;++xx){unsigned w=0;for(int sy=0;sy<4;++sy)for(int sx=0;sx<4;++sx){double dx=xx+(sx+.5)/4-x,dy=yy+(sy+.5)/4-y,d2=dx*dx+dy*dy;if(d2<inner*inner||d2>outer*outer)continue;if(circle||sweep>=360){++w;continue;}double a=std::atan2(dy,dx)*180/pi-start;if(a<0)a+=360;if(a<0)a+=360;w+=a<=sweep;}v[1+yy*S+xx]=blend(paper,ink,w);}
}
int main(){
 for(double x:{-1.75,0.,33.125,78.5})for(double y:{0.,31.875,66.})for(double r:{.125,3.5,16.,35.25}){
  std::vector<Pixel> actual(S*H+2,guard),expected;Graphics g({actual.data()+1,W,H,S});
  auto test=[&](double start,double sweep,double width,bool circle){g.basic().clear(paper);expected=actual;reference(expected,x,y,r,start,sweep,width,circle);if(circle)g.circle(x,y,r,ink);else g.arc(x,y,r,start,sweep,width,ink);assert(actual==expected);};
  test(0,360,0,true);for(double sweep:{-250.,1.,90.,180.,359.,360.})test(17.5,sweep,2.75,false);test(-90,270,40,false);
 }
 std::cout<<"PASS: 384 radial cases, exact reference and padding\n";
}
