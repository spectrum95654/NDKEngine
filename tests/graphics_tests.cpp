#include "ndkengine/ui.hpp"
#include "ndkengine/models/GDIActionGeometry.hpp"
#include <cassert>
#include <vector>
#include <array>
#include <algorithm>
#include <iostream>
#include <limits>
#include <cstdio>
using namespace ndke;
static Pixel reference(Pixel paper,Pixel ink,unsigned w){w=std::min(w,16u);Pixel p=0;for(unsigned s=0;s<32;s+=8)p|=((((paper>>s)&255)*(16-w)+((ink>>s)&255)*w+8)/16)<<s;return p;}
struct MockText final:TextService {int called=0,px=0;bool draw(Graphics& g,Rect r,std::string_view text,int size,bool,Pixel ink)noexcept override{++called;px=size;assert(text==u8"Perú");g.basic().fill({r.x,r.y,1,1},ink);return true;}void clear()noexcept override{}};
int main(){
 constexpr Pixel guard=0xdeadbeef,black=rgba(0,0,0),white=rgba(255,255,255);
 // Exhaustive channel pairs, all weights, unaligned vector address and odd tail.
 std::array<Pixel,20> pixels{};std::array<std::uint8_t,17> mask{};for(unsigned i=0;i<17;++i)mask[i]=i;
 for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){Pixel p=rgba(a,b,255-a,255-b),ink=rgba(b,a,255-b,255-a);pixels.fill(guard);std::fill_n(pixels.begin()+1,17,p);compose_coverage(pixels.data()+1,mask.data(),17,ink);for(unsigned i=0;i<17;++i)assert(pixels[i+1]==reference(p,ink,i));assert(pixels.front()==guard&&pixels[18]==guard&&pixels[19]==guard);}
 constexpr int W=96,H=80,S=103;std::vector<Pixel> data(S*H+2,guard);Graphics g({data.data()+1,W,H,S});
 auto padding=[&]{assert(data.front()==guard&&data.back()==guard);for(int y=0;y<H;++y)for(int x=W;x<S;++x)assert(data[1+y*S+x]==guard);};
 g.basic().clear(black);g.round({0,0,30,30},10,white);assert(data[1]==black);assert(data[1+15*S+15]==white);assert(std::any_of(data.begin(),data.end(),[&](auto p){return p!=guard&&p!=black&&p!=white;}));padding();
 g.round({-12,-7,22,22},10,white);g.round({INT32_MAX,INT32_MAX,10,10},10,white);g.circle(0,0,7,white);g.line({-20,0},{120,72},3,white);g.arc(90,70,20,180,270,3,white);padding();
 std::array<std::uint8_t,12> m{};m.fill(16);g.mask(-2,-1,4,3,m.data(),4,rgba(1,2,3));assert(data[1]==rgba(1,2,3));padding();
 IconWorkspace icons(4096);g.basic().clear(black);icons.draw(g,1,1,24,Glyph::Search,white);assert(icons.misses()==1&&icons.bytes()==576);auto original=data;g.basic().clear(black);icons.draw(g,1,1,24,Glyph::Search,white);assert(icons.hits()==1&&data==original);
 for(int i=0;i<int(Glyph::Count);++i){g.basic().clear(black);icons.draw(g,0,0,24,Glyph(i),white);assert(std::any_of(data.begin(),data.end(),[&](Pixel p){return p!=black&&p!=guard;}));padding();}
 for(int i=0;i<int(ListGlyph::Count);++i){g.basic().clear(black);icons.draw(g,0,0,24,ListGlyph(i),white);assert(std::any_of(data.begin(),data.end(),[&](Pixel p){return p!=black&&p!=guard;}));padding();}
 for(unsigned i=1;i<=13;++i){g.basic().clear(black);icons.draw(g,0,0,24,{IconFamily::Action,i},white);assert(std::any_of(data.begin(),data.end(),[&](Pixel p){return p!=black&&p!=guard;}));}
 for(unsigned i=0;i<19;++i){g.basic().clear(black);icons.draw(g,0,0,24,{IconFamily::Osd,i},white);assert(std::any_of(data.begin(),data.end(),[&](Pixel p){return p!=black&&p!=guard;}));}
 const std::pair<IconFamily,unsigned> families[]={{IconFamily::Module,5},{IconFamily::Cooling,4},{IconFamily::RgbDevice,3},{IconFamily::Power,3},{IconFamily::Profile,5},{IconFamily::Notice,5},{IconFamily::PredatorExtra,5},{IconFamily::Caption,3},{IconFamily::UiDetail,2},{IconFamily::Emblem,1}};
 for(auto family:families)for(unsigned i=0;i<family.second;++i){g.basic().clear(black);icons.draw(g,0,0,24,{family.first,i},white);assert(std::any_of(data.begin(),data.end(),[&](Pixel p){return p!=black&&p!=guard;}));padding();}
 for(unsigned i=2;i<=5;++i){g.basic().clear(black);icons.draw(g,0,0,24,{IconFamily::RgbLabel,i},white);assert(std::any_of(data.begin(),data.end(),[&](Pixel p){return p!=black&&p!=guard;}));}
 icons.set_budget(0);assert(icons.bytes()==0);icons.draw(g,0,0,24,Glyph::Save,white);assert(icons.bytes()==0);padding();
 UI ui(g,icons,dark_theme(),1);Rect q{3,4,90,38};assert(ui.slider_value(q,11)==0);assert(ui.slider_value(q,85)==100);ui.button(q,"TEST",{},Glyph::Save);ui.toggle(q,true);ui.check(q,true);ui.radio(q,true);ui.range(q,20,80);ui.slider(q,50);ui.dropdown(q,"ITEM",false);ui.field(q,"123");
 ProgressModel progress{};progress.value=65;for(int i=0;i<4;++i){progress.options.shape=gdi_engine::ProgressShape(i);ui.progress(q,progress);progress.options.mode=gdi_engine::ProgressMode::Indeterminate;ui.progress(q,progress,300);progress.options.mode=gdi_engine::ProgressMode::Determinate;}for(int i=0;i<6;++i){LoadingStyle l{};l.shape=gdi_engine::LoadingShape(i);ui.loading(q,l,200);}std::string_view values[]={"A","B","C","D"};ui.list(q,values,4,0,1,12);ui.grid(q,values,2,2,1);ui.tabs(q,values,4,1);Pixel palette[]={black,white,rgba(255,0,0),rgba(0,255,0)};ui.palette(q,palette,4,2,1);int graph[]={0,50,100};ui.graph(q,graph,3,0,100);ui.notice(q,"NOTICE",1);ui.dialog(q,"TITLE","TEXT");padding();
 MockText font;UI localized(g,icons,dark_theme(),2,&font,1.25f);localized.label({4,5,60,30},u8"Perú",14);assert(font.called==1&&font.px==35);localized.label({-100,0,10,30},u8"Perú");assert(font.called==1);padding();
 // Expanded damage rect: redraw a translated sub-surface without touching neighbors.
 g.basic().clear(black);Graphics crop({data.data()+1+10*S+8,30,20,S});crop.basic().clear(white);for(int y=0;y<H;++y)for(int x=0;x<W;++x)assert(data[1+y*S+x]==(x>=8&&x<38&&y>=10&&y<30?white:black));padding();
 // Partial redraw with dependent slider label and progress, including a
 // driver-expanded rectangle and both themes. Compare every pixel and padding.
 for(auto theme:{light_theme(),dark_theme()}){
  constexpr int PW=360,PH=646,PS=368;
  std::vector<Pixel> full(PS*PH,guard),incremental(PS*PH,guard);IconWorkspace cache;
  auto scene=[&](Surface surface,int dx,int dy,int value,int low){
   Graphics paint(surface);UI view(paint,cache,theme,1);auto r=[&](int x,int y,int w,int h){return Rect{x-dx,y-dy,w,h};};
   paint.basic().clear(theme.background);view.button(r(12,150,164,48),"Boton");view.panel(r(12,318,336,124));
   char val[16];std::snprintf(val,sizeof(val),"Valor %d",value);view.label(r(24,324,312,26),val);view.slider(r(24,350,312,44),value,0,100,{false,true});view.range(r(24,394,312,48),low,72);
   view.panel(r(12,452,336,90));ProgressModel p{};p.value=value;p.options.thickness=10;view.progress(r(24,488,312,38),p);view.button(r(12,552,164,48),"Dialogo");
  };
  scene({incremental.data(),PW,PH,PS},0,0,52,20);
  scene({full.data(),PW,PH,PS},0,0,88,20);
  scene({incremental.data()+310*PS+8,344,240,PS},8,310,88,20);assert(full==incremental);
  scene({full.data(),PW,PH,PS},0,0,88,50);
  scene({incremental.data()+318*PS+12,336,124,PS},12,318,88,50);assert(full==incremental);
 }
 std::cout<<"PASS: RGBA coverage, clipping, AA, icon families, cache and control painting\n";
}
