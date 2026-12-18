#include "ndkengine/catalog_controls.hpp"
#include "ndkengine/interaction.hpp"
#include <cassert>
#include <vector>
#include <iostream>
using namespace ndke;
int main(){
 LayerBuffer b(128);assert(b.resize(4,4));b.mark(7);assert(b.matches(7));assert(!b.resize(20,20)&&b.matches(7));Renderer(b.surface()).clear(rgba(255,0,0));Pixel dst[64]{};Surface s{dst,8,8,8};composite_layer(s,{0,0,8,8},b.image(),2,2,255,0);assert(dst[18]==rgba(255,0,0)&&dst[0]==0);assert(!hit_rounded({0,0,10,10},5,{0,0}));assert(hit_rounded({0,0,10,10},5,{5,5}));assert(hit_ellipse({0,0,10,10},{5,5}));FPoint tri[]={{0,0},{4,0},{0,4}};assert(hit_polygon(tri,3,{1,1})&&!hit_polygon(tri,3,{3,3}));
 Pixel im[]={rgba(1,0,0),rgba(2,0,0),rgba(3,0,0),rgba(4,0,0)};Renderer(s).clear(0);transform_image(s,{0,0,8,8},{im,2,2,2},{0,1,-1,0,2,0},ImageFilter::Nearest);assert(dst[0]==im[2]&&dst[1]==im[0]&&dst[8]==im[3]);
 FillCommand f[]={{{0,0,5,5},rgba(1,2,3)},{{1,1,2,2},rgba(4,5,6)}};fill_batch(s,{1,1,2,2},f,2);assert(dst[9]==rgba(4,5,6));b.release();assert(!b.matches(7)&&b.bytes()==0);
 Rect r{2,3,11,20};for(int i=0;i<4;++i){auto c=navigation_item(r,4,i,true);for(int x=c.x;x<c.x+c.w;++x)assert(navigation_hit(r,4,x,3,true)==i);}assert(drawer_bounds(r,20).w==11&&sheet_bounds(r,4).y==19);
 AccordionSection sections[]={{"a",10,true},{"b",10,false}};assert(accordion_header({0,0,20,80},sections,2,1,10).y==20);assert(accordion_hit({0,0,20,80},sections,2,10,4,21)==1);
 assert(month_days(2000,2)==29&&month_days(1900,2)==28&&month_offset(2026,12)==1);for(int i=1;i<=31;++i){auto c=date_cell({0,0,70,70},{2026,12,1},i);assert(date_hit({0,0,70,70},{2026,12,1},c.x,c.y)==i);}assert(time_hit({0,0,100,100},{50,10},true)==0);assert(time_hit({0,0,100,100},{90,50},false)==3);
 std::string_view words[]={"abc","bcd","ab"};int matches[3]{};assert(search_matches("ab",words,3,matches,3)==2&&matches[1]==2);
 TouchCapture touch;assert(touch.down(1,4,{0,0}));assert(!touch.down(2,5,{1,0}));assert(touch.down(2,4,{2,0}));assert(touch.move(2,{4,0})&&touch.zoom()==2);touch.up(1);touch.up(2);assert(!touch.owner());assert(!touch.double_tap({1,1},0)&&touch.double_tap({1,1},200));touch.cancel();
 Scroll2D scroll;scroll.range(100,200,30,50);scroll.drag(20,30);assert(scroll.x()==20&&scroll.y()==30);Transition tr{{0,100},Easing::Smooth,0,10};assert(tr.value(50)==5&&!tr.active(100));Transition panel{{0,100},Easing::Linear,0,1};assert(slide_panel({10,20,30,40},panel,50,true,40).y==40);
 DamageRegion d;d.add({0,0,4,4},{0,0,100,100});d.add({20,20,4,4},{0,0,100,100});assert(d.count==2&&d.rect.w==24);d.add({4,0,2,2},{0,0,100,100});assert(d.count==2);
 TreeRow tree[]={{"root",0,true,false},{"child",1,false,false},{"other",0,true,true},{"child2",1,false,false}};int indexes[4]{};assert(visible_tree_rows(tree,4,indexes,4)==3&&indexes[1]==2);
 std::cout<<"PASS catalog and layers\n";
}
