#include "ndkengine/vector_graphics.hpp"
#include "ndkengine/containers.hpp"
#include <cassert>
#include <array>
#include <cmath>
#include <limits>
#include <vector>
#include <random>
using namespace ndke;
int main(){
 constexpr auto red=rgba(255,0,0),blue=rgba(0,0,255),white=rgba(255,255,255),black=rgba(0,0,0);
 assert(source_over(blue,rgba(255,0,0,128))==rgba(128,0,127));assert(source_over(0,rgba(255,0,0,128))==rgba(255,0,0,128));assert(source_over(blue,red,0)==blue);assert(source_over(blue,red)==red);
 std::array<Pixel,12*8> p; p.fill(white);Surface s{p.data(),8,8,12};
 GradientStop k[]={{0,black},{1,white}};linear_gradient(s,{0,0,8,2},{.5,0},{7.5,0},k,2);assert(p[0]==black&&p[7]==white&&p[8]==white&&p[2*12]==white);
 radial_gradient(s,{0,2,8,2},{.5,2.5},4,k,2);assert(p[24]==black&&p[28]==white);angular_gradient(s,{0,4,8,2},{.5,4.5},0,k,2);assert(p[49]==black);
 auto before=p;GradientStop bad[]={{1,red},{0,blue}};linear_gradient(s,{0,0,8,8},{0,0},{1,0},bad,2);assert(p==before);
 p.fill(white);Pixel im[]={red,blue};draw_image(s,{-1,0,4,1},{im,2,1,2},ImageFilter::Nearest);assert(p[0]==red&&p[1]==blue&&p[2]==blue&&p[3]==white);
 draw_image(s,{0,1,3,1},{im,2,1,2});assert(p[13]==rgba(128,0,128));
 Pixel transparent[]={rgba(255,0,0,0),blue};draw_image(s,{0,2,3,1},{transparent,2,1,2});assert(p[25]==rgba(127,127,255));
 std::uint8_t mask[]={0,128,255};alpha_mask(s,{0,3,3,1},mask,3,red);assert(p[36]==white&&p[37]==rgba(255,127,127)&&p[38]==red);
 Rect actual;auto clip=clipped_surface(s,{-2,4,5,3},actual);assert(clip.valid()&&actual.x==0&&actual.y==4&&clip.width==3&&clip.height==3);Rect inner;auto nested=clipped_surface(clip,{1,1,5,5},inner);Renderer(nested).clear(black);assert(p[5*12+1]==black&&p[5*12]==white&&p[5*12+3]==white);
 FPoint pts[128];auto n=quadratic_points({0,0},{2,8},{4,0},pts,128);assert(n>2&&pts[0].x==0&&pts[n-1].x==4);assert(!quadratic_points({0,0},{2,8},{4,0},pts,1));n=cubic_points({0,0},{0,6},{8,6},{8,0},pts,128);assert(n>2&&pts[n-1].x==8);assert(!cubic_points({0,0},{0,6},{8,6},{8,0},pts,128,std::numeric_limits<double>::quiet_NaN()));
 auto rot=Transform2D::rotation(90,{1,1}).apply({2,1});assert(std::abs(rot.x-1)<1e-9&&std::abs(rot.y-2)<1e-9);
 p.fill(white);FPoint square[]={{1,1},{4,1},{4,4},{1,4}};fill_polygon(s,square,4,red);assert(p[13]==red&&p[3*12+3]==red&&p[4*12+4]==white);FPoint triangle[]={{0,0},{1,0},{0,1}};fill_polygon(s,triangle,3,black);assert(p[0]!=white&&p[0]!=black);
 Graphics g(s);dashed_line(g,{0,6},{8,6},1,2,2,blue);assert(p[6*12]!=white&&p[6*12+3]==white);for(int y=0;y<8;++y)for(int x=8;x<12;++x)assert(p[y*12+x]==white);
 FlowItem items[]={{40,10},{40,15},{40,20},{120,5}};Rect out[4];int h;assert(flow_layout({10,20,100,100},5,3,items,out,4,h));assert(out[1].x==55&&out[2].y==38&&out[3].y==61&&out[3].w==100&&h==46);assert(!flow_layout({INT32_MAX,0,1,1},0,0,items,out,4,h));
 SplitView split;auto r=split.layout({10,20,100,80},false,10,20,20);assert(r.first.w==45&&r.second.w==45&&r.divider.x==55);assert(split.drag({10,20,100,80},false,10,95,20,20));r=split.layout({10,20,100,80},false,10,20,20);assert(r.first.w==70&&r.second.w==20);r=split.layout({0,0,40,5},true,20,30,30);assert(r.divider.h==5&&r.first.h==0&&r.second.h==0);

 // Pointer capture, no snap on contact, no repaint for identical pixel positions.
 split.set_ratio(.5);split.begin_drag({10,20,100,80},false,10,51,20,20);
 assert(!split.drag({10,20,100,80},false,10,51,20,20));
 assert(split.drag({10,20,100,80},false,10,61,20,20));assert(split.layout({10,20,100,80},false,10,20,20).divider.x==65);
 assert(!split.drag({10,20,100,80},false,10,61,20,20));split.end_drag();
 split.set_ratio(.5);split.begin_drag({0,10,80,100},true,10,60,20,20);assert(split.drag({0,10,80,100},true,10,70,20,20));assert(split.layout({0,10,80,100},true,10,20,20).divider.y==65);split.end_drag();
 // Compare exact 4x4 coverage to original reference including self-intersection,
 // clipping, alpha, padded stride and the tile boundary.
 auto compare=[&](const std::vector<FPoint>& poly,int w,int h){int stride=w+3;std::vector<Pixel> got(stride*h,rgba(80,90,100,130)),ref=got;Pixel ink=rgba(200,50,100,173);fill_polygon({got.data(),w,h,stride},poly.data(),poly.size(),ink);
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){unsigned cov=0;for(int sy=0;sy<4;++sy)for(int sx=0;sx<4;++sx){double u=x+(sx+.5)/4,v=y+(sy+.5)/4;bool inside=false;for(std::size_t i=0,j=poly.size()-1;i<poly.size();j=i++){auto a=poly[i],z=poly[j];if((a.y>v)!=(z.y>v)&&u<(z.x-a.x)*(v-a.y)/(z.y-a.y)+a.x)inside=!inside;}cov+=inside;}if(cov)ref[y*stride+x]=source_over(ref[y*stride+x],ink,(cov*255+8)/16);}
 assert(got==ref);};
 compare({{-5,0},{520,12},{2,15},{550,-2}},530,16);
 std::mt19937 rng(1234);for(int i=0;i<100;++i){std::vector<FPoint> poly;for(int j=0;j<3+i%18;++j)poly.push_back({double(int(rng()%150)-25)/4,double(int(rng()%150)-25)/4});compare(poly,32,32);}
}
