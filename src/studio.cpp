#include "ndkengine/ui.hpp"
#include "ndkengine/models/GDIActionGeometry.hpp"
#include "ndkengine/models/GDIInteractionModel.hpp"
#include <android/configuration.h>
#include <android/input.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
using namespace ndke;
namespace {
using namespace gdi_engine;
constexpr int W=360,H=640;
constexpr std::string_view tabs[]={"UI","ICONS","DATA","MORE"},items[]={"NDKENGINE","GDIENGINE","PREDATOR","ELITEHOTKEYS","NATIVENV","IGLNATIVE","WUHIDE","GITHUB MANAGER","STUDIO","DATALOGGER"},choices[]={"BALANCED","SILENT","TURBO"},cells[]={"CPU","RAM","GPU","20","25","32","35","40","50"};
constexpr int samples[]={12,35,29,65,43,80,52,70,42,60,88,71};
struct Hit {Rect r;int id;};
struct Studio {
 android_app* app{};IconWorkspace icons{};bool dirty=true,dark=true,ready=false,paused=false,focused=false,on=true,check=true,radio=false,dropdown=false,dialog=false,animate=false,dragged=false;
 int page=0,value=52,first=0,selected=0,choice=0,color=0,family=0,pressed=0,pointer=-1,lastY=0,ox=0,oy=0,count=0;float scale=1;std::array<Hit,64> hits{};
 Rect rect(int x,int y,int w,int h)const{auto q=[&](int a){return int(std::lround(a*scale));};return {ox+q(x),oy+q(y),q(x+w)-q(x),q(y+h)-q(y)};}
 void hit(Rect r,int id){if(count<int(hits.size()))hits[count++]={r,id};}
 int at(int x,int y)const{for(int i=count-1;i>=0;--i)if(hits[i].r.contains(x,y))return hits[i].id;return 0;}
};
std::uint64_t nowms(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
void draw(Studio& s){
 if(!s.ready||s.paused||!s.app->window)return;
 ANativeWindow_Buffer b{};
 if(ANativeWindow_lock(s.app->window,&b,nullptr)!=0){s.dirty=false;return;}
 Surface surf{static_cast<Pixel*>(b.bits),b.width,b.height,b.stride};
 if(b.format==WINDOW_FORMAT_RGBA_8888&&surf.valid()){
  int density=AConfiguration_getDensity(s.app->config);float dp=density>0&&density<1000?density/160.f:1.f;
  s.scale=std::min({dp,b.width/float(W),b.height/float(H)});s.ox=(b.width-int(std::lround(W*s.scale)))/2;s.oy=(b.height-int(std::lround(H*s.scale)))/2;
  Graphics g(surf);auto t=s.dark?ndke::dark_theme():ndke::light_theme();UI ui(g,s.icons,t,s.scale);g.basic().clear(t.background);s.count=0;
  auto R=[&](int x,int y,int w,int h){return s.rect(x,y,w,h);};
  auto text=[&](int x,int y,int w,int h,std::string_view str,int sz=14){ui.label(R(x,y,w,h),str,sz);};
  auto btn=[&](int id,int x,int y,int w,int h,std::string_view str,bool selected=false,Glyph glyph=Glyph::Count){auto q=R(x,y,w,h);ui.button(q,str,{selected,s.pressed==id},glyph);s.hit(q,id);};
  text(12,10,285,28,"NDKENGINE STUDIO",18);text(12,39,290,20,"0.2.0 DEV1 - ARM64 NEON",12);btn(1,298,10,50,46,s.dark?"DAY":"NIGHT");
  ui.tabs(R(12,68,336,44),tabs,4,s.page);for(int i=0;i<4;++i)s.hit(R(12+i*84,68,84,44),10+i);
  if(s.page==0){
   text(12,120,336,24,"CONTROLS / TOUCH");btn(20,12,150,164,48,"BUTTON",s.on,Glyph::Save);ui.button(R(184,150,164,48),"DISABLED",{false,false,true});
   ui.panel(R(12,210,336,96));text(24,216,125,40,"SWITCH");auto q=R(160,212,80,44);ui.toggle(q,s.on);s.hit(q,21);text(24,260,90,36,"CHECK");q=R(120,256,48,44);ui.check(q,s.check);s.hit(q,22);text(190,260,95,36,"RADIO");q=R(294,256,44,44);ui.radio(q,s.radio);s.hit(q,23);
   ui.panel(R(12,318,336,124));char v[16];std::snprintf(v,sizeof(v),"VALUE %d",s.value);text(24,324,312,26,v);q=R(24,350,312,44);ui.slider(q,s.value);s.hit(q,24);ui.range(R(24,394,312,42),20,std::max(20,s.value));
   ui.panel(R(12,452,336,90));text(24,456,312,25,"PROGRESS");ProgressModel p{};p.value=s.value;p.options.thickness=10;ui.progress(R(24,488,312,38),p);btn(26,12,552,164,48,"DIALOG");btn(27,184,552,164,48,"RESET",false,Glyph::Refresh);
  }else if(s.page==1){
   text(12,120,336,24,"VECTOR ICONS - GDIENGINE");btn(30,12,151,164,44,"PREVIOUS");btn(31,184,151,164,44,"NEXT");
   constexpr IconFamily families[]={IconFamily::Basic,IconFamily::List,IconFamily::Action,IconFamily::Module,IconFamily::Cooling,IconFamily::RgbDevice,IconFamily::RgbLabel,IconFamily::Power,IconFamily::Profile,IconFamily::Osd,IconFamily::Notice,IconFamily::PredatorExtra,IconFamily::Emblem,IconFamily::Caption,IconFamily::UiDetail};
   constexpr int counts[]={int(Glyph::Count),int(ListGlyph::Count),13,5,4,3,4,3,5,19,5,5,1,3,2};constexpr const char* names[]={"BASIC","LIST","ACTION","MODULE","COOLING","RGB DEVICE","RGB LABEL","POWER","PROFILE","OSD","NOTICE","EXTRA","EMBLEM","CAPTION","UI DETAIL"};
   int f=s.family;text(12,205,336,30,names[f],16);for(int i=0;i<counts[f];++i){auto q=R(12+(i%6)*56,242+(i/6)*50,50,46);ui.panel(q);int size=std::min({q.w-8,q.h-8,256});if(size>0)s.icons.draw(g,q.x+(q.w-size)/2,q.y+(q.h-size)/2,size,{families[f],unsigned(i+(f==2?1:f==6?2:0))},t.text);}
   char cache[48];std::snprintf(cache,sizeof(cache),"CACHE %zu B",s.icons.bytes());text(12,596,336,20,cache,12);
  }else if(s.page==2){
   text(12,120,336,24,"LIST / GRID / CHART");auto q=R(12,152,316,180);ui.list(q,items,10,s.first,s.selected,std::max(1,q.h/4));ui.scrollbar(R(334,152,10,180),s.first,4,10);s.hit(q,40);
   btn(41,12,338,164,44,"UP");btn(42,184,338,164,44,"DOWN");ui.grid(R(12,392,336,90),cells,3,3,s.selected%3);ui.graph(R(12,492,164,102),samples,12,0,100);ui.graph(R(184,492,164,102),samples,12,0,100,true);
  }else{
   text(12,120,336,24,"PROGRESS / COLOR / MENU");auto q=R(12,150,336,46);ui.dropdown(q,choices[s.choice],s.dropdown);s.hit(q,50);
   ProgressModel p{};p.value=s.value;p.options.shape=ProgressShape::Ring;p.options.percentage=true;ui.progress(R(12,208,104,96),p);p.options.shape=ProgressShape::Semicircle;ui.progress(R(126,208,104,96),p);p.options.shape=ProgressShape::Vertical;p.options.thickness=20;p.options.percentage=false;ui.progress(R(244,208,104,96),p);
   std::array<Pixel,20> colors{};for(std::size_t i=0;i<colors.size();++i){auto c=color_model::unpack(color_model::palette[i]);colors[i]=rgba(c.r,c.g,c.b);}q=R(12,314,336,96);ui.palette(q,colors.data(),20,10,s.color);s.hit(q,51);btn(52,12,420,336,46,s.animate?"STOP LOADING":"START LOADING",s.animate);
   LoadingStyle style{};for(int i=0;i<6;++i){style.shape=LoadingShape(i);ui.loading(R(12+i*56,476,50,50),style,s.animate?loading_phase(nowms(),style):unsigned(i*120));}ui.notice(R(12,536,336,56),"NATIVE OSD / NOTICE",1);
   if(s.dropdown){ui.panel(R(12,196,336,144));for(int i=0;i<3;++i)btn(60+i,16,198+i*46,328,44,choices[i],s.choice==i);}
  }
  if(s.dialog){s.count=0;g.basic().fill(R(12,220,336,210),t.background);ui.dialog(R(18,226,324,198),"NATIVE DIALOG","GDIENGINE MODELS");btn(70,32,354,296,48,"CLOSE");}
  text(12,616,336,18,"ABEL ELIAS LEDO AMACHI",12);
 }
 if(ANativeWindow_unlockAndPost(s.app->window)!=0)__android_log_print(ANDROID_LOG_WARN,"NDKEngine","window post failed");
 s.dirty=false;
}
void reset(Studio& s){s.pointer=-1;s.pressed=0;s.dragged=false;}
void command(android_app* app,int32_t cmd){auto& s=*static_cast<Studio*>(app->userData);switch(cmd){case APP_CMD_INIT_WINDOW:s.ready=app->window!=nullptr;if(s.ready){ANativeWindow_setBuffersGeometry(app->window,0,0,WINDOW_FORMAT_RGBA_8888);s.dirty=true;}break;case APP_CMD_TERM_WINDOW:s.ready=false;s.count=0;reset(s);s.icons.clear();break;case APP_CMD_GAINED_FOCUS:s.focused=true;s.dirty=true;break;case APP_CMD_LOST_FOCUS:s.focused=false;reset(s);s.dirty=true;break;case APP_CMD_PAUSE:s.paused=true;reset(s);break;case APP_CMD_RESUME:s.paused=false;s.dirty=true;break;case APP_CMD_LOW_MEMORY:s.icons.clear();break;case APP_CMD_WINDOW_REDRAW_NEEDED:s.dirty=true;if(s.ready&&!s.paused)draw(s);break;case APP_CMD_WINDOW_RESIZED:case APP_CMD_CONTENT_RECT_CHANGED:case APP_CMD_CONFIG_CHANGED:reset(s);s.dirty=true;break;default:break;}}
void slider(Studio& s,int x){auto r=s.rect(24,350,312,44);int rad=std::min({std::max(1,int(std::lround(10*s.scale))),r.h/2,r.w/4});s.value=slider_value_at(x-r.x-rad,0,100,r.w-2*rad);s.dirty=true;}
void activate(Studio& s,int id,int x,int y){if(id>=10&&id<=13){s.page=id-10;s.dropdown=false;s.dialog=false;return;}switch(id){case 1:s.dark=!s.dark;break;case 20:case 21:s.on=!s.on;break;case 22:s.check=!s.check;break;case 23:s.radio=!s.radio;break;case 24:slider(s,x);break;case 26:s.dialog=true;break;case 27:s.value=52;s.on=s.check=true;s.radio=false;break;case 30:s.family=(s.family+14)%15;break;case 31:s.family=(s.family+1)%15;break;case 40:{auto r=s.rect(12,152,316,180);s.selected=std::clamp(s.first+(y-r.y)/std::max(1,r.h/4),0,9);break;}case 41:s.first=std::max(0,s.first-1);break;case 42:s.first=std::min(6,s.first+1);break;case 50:s.dropdown=!s.dropdown;break;case 51:{auto r=s.rect(12,314,336,96);s.color=std::clamp((y-r.y)*2/std::max(1,r.h),0,1)*10+std::clamp((x-r.x)*10/std::max(1,r.w),0,9);break;}case 52:s.animate=!s.animate;break;case 60:case 61:case 62:s.choice=id-60;s.dropdown=false;break;case 70:s.dialog=false;break;default:break;}}
int32_t input(android_app* app,AInputEvent* ev){auto& s=*static_cast<Studio*>(app->userData);if(!s.ready||s.paused)return 0;if(AInputEvent_getType(ev)==AINPUT_EVENT_TYPE_KEY){if(AKeyEvent_getAction(ev)==AKEY_EVENT_ACTION_UP&&AKeyEvent_getKeyCode(ev)==AKEYCODE_BACK&&(s.dialog||s.dropdown)){s.dialog=s.dropdown=false;s.dirty=true;return 1;}return 0;}if(AInputEvent_getType(ev)!=AINPUT_EVENT_TYPE_MOTION)return 0;int action=AMotionEvent_getAction(ev),type=action&AMOTION_EVENT_ACTION_MASK;size_t count=AMotionEvent_getPointerCount(ev);if(type==AMOTION_EVENT_ACTION_CANCEL){reset(s);s.dirty=true;return 1;}if(type==AMOTION_EVENT_ACTION_DOWN&&count){int x=int(AMotionEvent_getX(ev,0)),y=int(AMotionEvent_getY(ev,0));s.pointer=AMotionEvent_getPointerId(ev,0);s.pressed=s.at(x,y);s.lastY=y;s.dragged=false;if(s.pressed==24)slider(s,x);s.dirty=true;return 1;}if(s.pointer<0)return 1;for(size_t i=0;i<count;++i)if(AMotionEvent_getPointerId(ev,i)==s.pointer){int x=int(AMotionEvent_getX(ev,i)),y=int(AMotionEvent_getY(ev,i));if(type==AMOTION_EVENT_ACTION_MOVE){if(s.pressed==24)slider(s,x);if(s.pressed==40){int row=std::max(1,s.rect(0,0,1,45).h),delta=(s.lastY-y)/row;if(delta){s.first=std::clamp(s.first+delta,0,6);s.lastY-=delta*row;s.dragged=true;s.dirty=true;}}}if(type==AMOTION_EVENT_ACTION_UP||(type==AMOTION_EVENT_ACTION_POINTER_UP&&i==size_t((action&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT))){if(s.pressed==24)slider(s,x);else if(!s.dragged&&s.pressed==s.at(x,y))activate(s,s.pressed,x,y);reset(s);s.dirty=true;}break;}return 1;}
}
void android_main(android_app* app){Studio s{};s.app=app;app->userData=&s;app->onAppCmd=command;app->onInputEvent=input;for(;;){if(app->destroyRequested)return;bool anim=s.animate&&s.page==3&&s.focused&&s.ready&&!s.paused;if((s.dirty||anim)&&s.ready&&!s.paused)draw(s);android_poll_source* source=nullptr;int result=ALooper_pollOnce(anim?34:-1,nullptr,nullptr,reinterpret_cast<void**>(&source));if(result>=0&&source)source->process(app,source);if(result==ALOOPER_POLL_ERROR){ANativeActivity_finish(app->activity);return;}}}
