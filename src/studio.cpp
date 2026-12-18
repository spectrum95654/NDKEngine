#include "ndkengine/ui.hpp"
#include "ndkengine/advanced.hpp"
#include "ndkengine/android_text.hpp"
#include <fstream>
#include <string>
#include <ctime>
#include "ndkengine/models/GDIActionGeometry.hpp"
#include "ndkengine/models/GDIInteractionModel.hpp"
#include <android/configuration.h>
#include <android/input.h>
#include <android/keycodes.h>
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
constexpr int H=646;
constexpr std::string_view tabs[]={"UI","Iconos","Datos","Más","Info","Edit."},items[]={"NDKEngine","GDIEngine","PredatorNative","EliteHotkeys","NativeNV","IGLNative","WUHideNative","GitHub Manager","Studio","Datalogger"},choices[]={"Equilibrado","Silencioso","Turbo"},cells[]={"CPU","RAM","GPU","20","25","32","35","40","50"};
constexpr int samples[]={12,35,29,65,43,80,52,70,42,60,88,71};
struct Hit {Rect r;int id;};
struct Studio {
 android_app* app{};AndroidText* font{};IconWorkspace icons{};bool dirty=true,dark=true,ready=false,paused=false,focused=false,on=true,check=true,radio=false,dropdown=false,dialog=false,animate=false,dragged=false;
 int page=0,number=0,value=52,content=646,palette_columns=5,keyboard_focus=0,initial_value=52,initial_low=20,initial_high=72,range_low=20,range_high=72,range_handle=0,first=0,selected=0,choice=0,color=0,family=0,pressed=0,pointer=-1,lastY=0,downY=0,downX=0,ox=0,oy=0,count=0,scroll=0,viewport=640,layout_width=360,clipX=0,clipY=0,buffer_width=0;float scale=1,font_scale=1;VirtualList list{}; ColorEditor color_editor{},initial_color{}; CurveEditor curve_editor{},initial_curve{}; PopupMenu popup{}; int thumb_offset=0; char row_text[64]{}; std::array<Hit,64> hits{};std::uint64_t frames=0,total_us=0,last_us=0;double idle_cpu=-1;std::uint64_t idle_ms=0;long rss_kb=-1,pss_kb=-1;
 int dp(int n)const{return int(std::lround(n*scale));}
 int max_scroll()const{return std::max(0,dp(content)-viewport);}
 Rect rect(int x,int y,int w,int h)const{AdaptiveLayout layout{{scale,font_scale},layout_width,viewport,scroll};auto q=[&](int a){return layout.x(a);};return {ox+q(x),oy+dp(y)-scroll,q(x+w)-q(x),dp(y+h)-dp(y)};}
 Rect hitrect(int id)const{for(int i=count-1;i>=0;--i)if(hits[i].id==id)return hits[i].r;return {};}
 std::string settings()const{return app&&app->activity&&app->activity->internalDataPath?std::string(app->activity->internalDataPath)+"/studio.ini":std::string();}
 void load(){auto p=settings();if(p.empty())return;std::ifstream f(p);int d=1,v=52,l=20,h=72,c=0;if(f>>d>>v>>l>>h>>c){dark=d!=0;value=std::clamp(v,0,100);range_low=std::clamp(l,0,100);range_high=std::clamp(h,range_low,100);choice=std::clamp(c,0,2);}}
 void save()const{auto p=settings();if(p.empty())return;auto tmp=p+".tmp";std::ofstream f(tmp,std::ios::trunc);f<<int(dark)<<' '<<value<<' '<<range_low<<' '<<range_high<<' '<<choice<<'\n';f.close();if(f)std::rename(tmp.c_str(),p.c_str());}
 void hit(Rect r,int id){if(count<int(hits.size()))hits[count++]={{r.x+clipX,r.y+clipY,r.w,r.h},id};}
 int at(int x,int y)const{for(int i=count-1;i>=0;--i)if(hits[i].r.contains(x,y))return hits[i].id;return 0;}
};
void memory(Studio& s){std::ifstream f("/proc/self/smaps_rollup");std::string line;while(std::getline(f,line)){long v;if(std::sscanf(line.c_str(),"Rss: %ld kB",&v)==1)s.rss_kb=v;if(std::sscanf(line.c_str(),"Pss: %ld kB",&v)==1)s.pss_kb=v;}}
std::uint64_t nowms(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
void draw(Studio& s){
 if(!s.ready||s.paused||!s.app->window)return;
 auto started=std::chrono::steady_clock::now();
 ARect damage{0,0,0,0};bool partial=!s.dirty&&s.animate&&s.page==3&&!s.dropdown&&!s.dialog&&s.buffer_width==ANativeWindow_getWidth(s.app->window)&&s.viewport==ANativeWindow_getHeight(s.app->window);
 if(partial){auto r=s.rect(0,472+(s.content-H),360,60);damage={0,std::max(0,r.y),s.buffer_width,std::min(s.viewport,r.y+r.h)};if(damage.bottom<=damage.top)return;}
 ANativeWindow_Buffer b{};
 if(ANativeWindow_lock(s.app->window,&b,partial?&damage:nullptr)!=0){s.dirty=false;return;}
 s.clipX=partial?std::clamp(damage.left,0,b.width):0;s.clipY=partial?std::clamp(damage.top,0,b.height):0;
 int right=partial?std::clamp(damage.right,s.clipX,b.width):b.width,bottom=partial?std::clamp(damage.bottom,s.clipY,b.height):b.height;
 Surface surf{b.bits&&right>s.clipX&&bottom>s.clipY?static_cast<Pixel*>(b.bits)+std::size_t(s.clipY)*b.stride+s.clipX:nullptr,right-s.clipX,bottom-s.clipY,b.stride};
 if(b.format==WINDOW_FORMAT_RGBA_8888&&surf.valid()){
  int density=AConfiguration_getDensity(s.app->config);float dp=DisplayMetrics::from_dpi(density).density;
  s.scale=dp;s.viewport=b.height;s.buffer_width=b.width;s.layout_width=std::min(b.width,s.dp(720));s.ox=(b.width-s.layout_width)/2;s.oy=0;AdaptiveLayout layout{{s.scale,s.font_scale},s.layout_width,s.viewport,s.scroll};
  s.palette_columns=layout.columns(s.layout_width-2*s.dp(12),48,0,10);if(s.palette_columns<1)s.palette_columns=1;
  int palette_h=((20+s.palette_columns-1)/s.palette_columns)*48;
  s.content=H+(s.page==3?palette_h-96:0);s.scroll=std::clamp(s.scroll,0,s.max_scroll());
  Graphics g(surf);auto t=s.dark?ndke::dark_theme():ndke::light_theme();UI ui(g,s.icons,t,s.scale,s.font,s.font_scale);g.basic().clear(t.background);s.count=0;
  auto R=[&](int x,int y,int w,int h){auto q=s.rect(x,y,w,h);q.x-=s.clipX;q.y-=s.clipY;return q;};
  auto text=[&](int x,int y,int w,int h,std::string_view str,int sz=14){ui.label(R(x,y,w,h),str,sz);};
  auto btn=[&](int id,int x,int y,int w,int h,std::string_view str,bool selected=false,Glyph glyph=Glyph::Count){auto q=R(x,y,w,h);ui.button(q,str,{selected,s.pressed==id,false,s.keyboard_focus==id},glyph);s.hit(q,id);};
  text(12,10,270,28,"NDKEngine Studio",18);text(12,39,270,20,"0.4.0-dev1 · ARM64 NEON",12);{auto q=R(12,10,336,48);q.x+=q.w-std::min(q.w,s.dp(52));q.w=std::min(q.w,s.dp(52));ui.button(q,s.dark?"Día":"Noche",{false,s.pressed==1,false,s.keyboard_focus==1});s.hit(q,1);}
  ui.tabs(R(12,68,336,48),tabs,6,s.page);for(int i=0;i<6;++i){int a=12+336*i/6,z=12+336*(i+1)/6;s.hit(R(a,68,z-a,48),10+i);}
  if(s.page==0){
   text(12,120,336,24,"Controles táctiles");btn(20,12,150,164,48,"Botón",s.on,Glyph::Save);ui.button(R(184,150,164,48),"Deshabilitado",{false,false,true});
   ui.panel(R(12,210,336,96));text(24,216,125,40,"Switch");auto q=R(160,212,80,44);ui.toggle(q,s.on,{false,s.pressed==21,false,s.keyboard_focus==21});s.hit(q,21);text(24,260,90,36,"Casilla");q=R(120,256,48,44);ui.check(q,s.check,false,{false,s.pressed==22,false,s.keyboard_focus==22});s.hit(q,22);text(190,260,95,36,"Radio");q=R(294,256,44,44);ui.radio(q,s.radio,{false,s.pressed==23,false,s.keyboard_focus==23});s.hit(q,23);
   ui.panel(R(12,318,336,124));char v[16];std::snprintf(v,sizeof(v),"Valor %d",s.value);text(24,324,312,26,v);q=R(24,350,312,44);ui.slider(q,s.value,0,100,{false,s.pressed==24,false,s.keyboard_focus==24});s.hit(q,24);q=R(24,394,312,48);ui.range(q,s.range_low,s.range_high);s.hit(q,25);
   ui.panel(R(12,452,336,90));text(24,456,312,25,"Progreso");ProgressModel p{};p.value=s.value;p.options.thickness=10;ui.progress(R(24,488,312,38),p);btn(26,12,552,164,48,"Diálogo");btn(27,184,552,164,48,"Restaurar",false,Glyph::Refresh);
  }else if(s.page==1){
   text(12,120,336,24,"Iconos vectoriales · GDIEngine");btn(30,12,151,164,44,"Anterior");btn(31,184,151,164,44,"Siguiente");
   constexpr IconFamily families[]={IconFamily::Basic,IconFamily::List,IconFamily::Action,IconFamily::Module,IconFamily::Cooling,IconFamily::RgbDevice,IconFamily::RgbLabel,IconFamily::Power,IconFamily::Profile,IconFamily::Osd,IconFamily::Notice,IconFamily::PredatorExtra,IconFamily::Emblem,IconFamily::Caption,IconFamily::UiDetail};
   constexpr int counts[]={int(Glyph::Count),int(ListGlyph::Count),13,5,4,3,4,3,5,19,5,5,1,3,2};constexpr const char* names[]={"BASIC","LIST","ACTION","MODULE","COOLING","RGB DEVICE","RGB LABEL","POWER","PROFILE","OSD","NOTICE","EXTRA","EMBLEM","CAPTION","UI DETAIL"};
   int f=s.family;text(12,205,336,30,names[f],16);for(int i=0;i<counts[f];++i){auto q=R(12+(i%6)*56,242+(i/6)*50,50,46);ui.panel(q);int size=std::min({s.dp(24),q.w-8,q.h-8,256});if(size>0)s.icons.draw(g,q.x+(q.w-size)/2,q.y+(q.h-size)/2,size,{families[f],unsigned(i+(f==2?1:f==6?2:0))},t.text);}
   char cache[48];std::snprintf(cache,sizeof(cache),"Caché de iconos: %zu B",s.icons.bytes());text(12,596,336,20,cache,12);
  }else if(s.page==2){
   text(12,120,336,24,"Listas, tablas y gráficas");auto q=R(12,152,316,180);s.list.range(10000,std::max(1,q.h/4),q.h);paint_virtual_list(g,s.icons,t,s.scale,s.font,s.font_scale,q,s.list,s.selected,[](void* ctx,int i) noexcept -> std::string_view {auto& a=*static_cast<Studio*>(ctx);std::snprintf(a.row_text,sizeof(a.row_text),"%d · %s",i+1,items[i%10].data());return a.row_text;},&s);auto bar=R(330,152,18,180);paint_scroll_thumb(g,t,bar,s.list,s.dp(16));s.hit(q,40);s.hit(bar,43);
   btn(41,12,338,164,44,"Arriba");btn(42,184,338,164,44,"Abajo");ui.grid(R(12,392,336,90),cells,3,3,s.selected%3);ui.graph(R(12,492,164,102),samples,12,0,100);ui.graph(R(184,492,164,102),samples,12,0,100,true);
  }else if(s.page==3){
   text(12,120,336,24,"Progreso, color y menú");auto q=R(12,150,336,46);ui.dropdown(q,choices[s.choice],s.dropdown);s.hit(q,50);
   ProgressModel p{};p.value=s.value;p.options.shape=ProgressShape::Ring;p.options.percentage=true;ui.progress(R(12,208,104,96),p);p.options.shape=ProgressShape::Semicircle;ui.progress(R(126,208,104,96),p);p.options.shape=ProgressShape::Vertical;p.options.thickness=20;p.options.percentage=false;ui.progress(R(244,208,104,96),p);
   std::array<Pixel,20> colors{};for(std::size_t i=0;i<colors.size();++i){auto c=color_model::unpack(color_model::palette[i]);colors[i]=rgba(c.r,c.g,c.b);}q=R(12,314,336,palette_h);ui.palette(q,colors.data(),20,s.palette_columns,s.color);s.hit(q,51);int shift=palette_h-96;btn(52,12,420+shift,336,48,s.animate?"Detener carga":"Iniciar carga",s.animate);
   LoadingStyle style{};for(int i=0;i<6;++i){style.shape=LoadingShape(i);ui.loading(R(12+i*56,476+shift,50,50),style,s.animate?loading_phase(nowms(),style):unsigned(i*120));}ui.notice(R(12,536+shift,336,56),"OSD nativo · Notificación",1);
   if(s.dropdown){s.count=0;auto anchor=R(12,150,336,46);s.hit(anchor,50);const PopupItem options[]={{choices[0]},{choices[1]},{choices[2]}};int previous=s.popup.first;if(s.popup.open({0,0,surf.width,surf.height},anchor,anchor.w,s.dp(48),3,s.dp(4))){s.popup.scroll(previous);paint_popup(ui,s.popup,options,s.choice);for(int i=0;i<s.popup.rows;++i)s.hit(s.popup.item_rect(i),60+s.popup.first+i);}else s.dropdown=false;}
  }else if(s.page==4){
   text(12,120,336,26,"Diagnóstico · medición puntual",16);char info[112];
   std::snprintf(info,sizeof(info),"Cuadros: %llu · media: %.2f ms",(unsigned long long)s.frames,s.frames?double(s.total_us)/s.frames/1000:0.);text(12,155,336,30,info);
   if(s.rss_kb>=0)std::snprintf(info,sizeof(info),"RSS: %.1f MiB",s.rss_kb/1024.);else std::snprintf(info,sizeof(info),"RSS: no disponible");text(12,192,336,30,info);
   if(s.pss_kb>=0)std::snprintf(info,sizeof(info),"PSS: %.1f MiB",s.pss_kb/1024.);else std::snprintf(info,sizeof(info),"PSS: no disponible");text(12,226,336,30,info);
   if(s.idle_cpu>=0)std::snprintf(info,sizeof(info),"CPU en última espera: %.2f %% (%llu ms)",s.idle_cpu,(unsigned long long)s.idle_ms);else std::snprintf(info,sizeof(info),"CPU: espera y vuelve a medir");text(12,260,336,30,info,12);
   std::snprintf(info,sizeof(info),"Caché: %zu B texto · %zu B iconos",s.font?s.font->bytes():0,s.icons.bytes());text(12,294,336,30,info,12);btn(80,12,334,336,48,"Actualizar medición");
   text(12,396,336,28,"Campo numérico (0–100)");std::snprintf(info,sizeof(info),"%d",s.number);ui.field(R(84,434,192,48),info);btn(81,12,434,64,48,"−");btn(82,284,434,64,48,"+");
   text(12,500,336,26,"Sin renderizado continuo en reposo",12);text(12,534,336,26,"Texto de prueba: Perú, acción, ñ, áéíóú",12);
  }else{
   text(12,120,336,24,"Editor HSV y curva térmica");
   auto spectrum=R(12,152,336,132),hue=R(12,294,336,28);paint_color_editor(g,spectrum,hue,s.color_editor);s.hit(spectrum,90);s.hit(hue,91);
   auto c=s.color_editor.color();char hex[20];std::snprintf(hex,sizeof(hex),"#%02X%02X%02X",unsigned(c&255),unsigned((c>>8)&255),unsigned((c>>16)&255));g.round(R(12,334,48,38),6,c);text(70,334,220,38,hex);
   auto cr=R(12,382,336,142);paint_curve(g,t,cr,s.curve_editor.curve,s.curve_editor.selected,s.dp(12));s.hit(cr,92);
   btn(93,12,536,164,44,"Eliminar nodo");btn(94,184,536,164,44,"Restaurar");
   text(12,582,336,26,"Toca para añadir; arrastra para editar",12);
  }
  text(12,616+(s.page==3?palette_h-96:0),336,22,"Abel Elias Ledo Amachi",12);
  if(s.dialog){s.count=0;auto old=s.scroll;s.scroll=0;int center=std::max(0,int((b.height/s.scale-198)/2));g.basic().fill({0,0,b.width,b.height},t.background);ui.dialog(R(18,center,324,198),"Diálogo nativo","Modelos GDIEngine");btn(70,32,center+128,296,48,"Cerrar");s.scroll=old;}

 }
 if(ANativeWindow_unlockAndPost(s.app->window)!=0)__android_log_print(ANDROID_LOG_WARN,"NDKEngine","window post failed");
 s.clipX=s.clipY=0;s.dirty=false;s.last_us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-started).count();s.total_us+=s.last_us;++s.frames;
}
void reset(Studio& s){s.pointer=-1;s.pressed=0;s.dragged=false;}
void command(android_app* app,int32_t cmd){auto& s=*static_cast<Studio*>(app->userData);switch(cmd){case APP_CMD_INIT_WINDOW:s.ready=app->window!=nullptr;if(s.ready){ANativeWindow_setBuffersGeometry(app->window,0,0,WINDOW_FORMAT_RGBA_8888);s.dirty=true;}break;case APP_CMD_TERM_WINDOW:s.ready=false;s.count=0;reset(s);s.icons.clear();if(s.font)s.font->clear();break;case APP_CMD_GAINED_FOCUS:s.focused=true;s.dirty=true;break;case APP_CMD_LOST_FOCUS:s.focused=false;reset(s);s.dirty=true;break;case APP_CMD_PAUSE:s.paused=true;reset(s);s.icons.clear();if(s.font)s.font->clear();s.save();__android_log_print(ANDROID_LOG_INFO,"NDKEngine","frames=%llu mean_draw_us=%llu",(unsigned long long)s.frames,(unsigned long long)(s.frames?s.total_us/s.frames:0));break;case APP_CMD_RESUME:s.paused=false;s.dirty=true;break;case APP_CMD_LOW_MEMORY:s.icons.clear();if(s.font)s.font->clear();break;case APP_CMD_WINDOW_REDRAW_NEEDED:s.dirty=true;if(s.ready&&!s.paused)draw(s);break;case APP_CMD_WINDOW_RESIZED:case APP_CMD_CONTENT_RECT_CHANGED:case APP_CMD_CONFIG_CHANGED:reset(s);if(s.font){s.font_scale=s.font->font_scale(app->activity->clazz);s.font->clear();}s.dirty=true;break;default:break;}}
int value_at(Studio& s,int id,int x){auto r=s.hitrect(id);int rad=std::min({std::max(1,s.dp(touch_metrics.slider_thumb/2)),r.h/2,r.w/4});return slider_value_at(x-r.x-rad,0,100,r.w-2*rad);}
void slider(Studio& s,int x){if(s.pressed==25){int v=value_at(s,25,x);if(s.range_handle==0)s.range_low=std::min(v,s.range_high);else s.range_high=std::max(v,s.range_low);}else s.value=value_at(s,24,x);s.dirty=true;}
void activate(Studio& s,int id,int x,int y){if(id>=10&&id<=15){s.page=id-10;if(s.page==4)memory(s);s.scroll=0;s.dropdown=false;s.dialog=false;return;}switch(id){case 1:s.dark=!s.dark;break;case 20:case 21:s.on=!s.on;break;case 22:s.check=!s.check;break;case 23:s.radio=!s.radio;break;case 24:slider(s,x);break;case 26:s.dialog=true;break;case 27:s.value=52;s.range_low=20;s.range_high=72;s.on=s.check=true;s.radio=false;break;case 30:s.family=(s.family+14)%15;break;case 31:s.family=(s.family+1)%15;break;case 40:{auto r=s.rect(12,152,316,180);int i=s.list.hit(y-r.y);if(i>=0)s.selected=i;break;}case 41:s.list.move(-s.list.row_height());break;case 42:s.list.move(s.list.row_height());break;case 50:s.dropdown=!s.dropdown;s.popup.close();break;case 51:{auto r=s.hitrect(51);int cols=s.palette_columns,rows=(20+cols-1)/cols;int i=std::clamp((y-r.y)*rows/std::max(1,r.h),0,rows-1)*cols+std::clamp((x-r.x)*cols/std::max(1,r.w),0,cols-1);if(i<20)s.color=i;break;}case 52:s.animate=!s.animate;break;case 60:case 61:case 62:s.choice=id-60;s.dropdown=false;break;case 70:s.dialog=false;break;case 80:memory(s);break;case 81:s.number=stepped_value(s.number,0,100,1,-1);break;case 82:s.number=stepped_value(s.number,0,100,1,1);break;case 93:s.curve_editor.remove();break;case 94:s.curve_editor={};break;default:break;}}
void edit_touch(Studio& s,int x,int y){switch(s.pressed){case 90:s.color_editor.spectrum_at(s.hitrect(90),x,y);break;case 91:s.color_editor.hue_at(s.hitrect(91),x);break;case 92:s.curve_editor.move(curve_plot(s.hitrect(92),s.dp(12)),x,y);break;case 43:{auto r=s.hitrect(43);s.list.drag_thumb(y-r.y-s.thumb_offset,r.h,s.dp(16));break;}default:return;}s.dirty=true;}
int32_t input(android_app* app,AInputEvent* ev){auto& s=*static_cast<Studio*>(app->userData);if(!s.ready||s.paused)return 0;if(AInputEvent_getType(ev)==AINPUT_EVENT_TYPE_KEY){if(AKeyEvent_getAction(ev)==AKEY_EVENT_ACTION_UP&&AKeyEvent_getKeyCode(ev)==AKEYCODE_BACK&&(s.dialog||s.dropdown)){s.dialog=s.dropdown=false;s.dirty=true;return 1;}if(AKeyEvent_getAction(ev)==AKEY_EVENT_ACTION_UP){int key=AKeyEvent_getKeyCode(ev);if(key==AKEYCODE_TAB||key==AKEYCODE_DPAD_DOWN||key==AKEYCODE_DPAD_UP){if(s.count){int index=-1;for(int i=0;i<s.count;++i)if(s.hits[i].id==s.keyboard_focus)index=i;index=key==AKEYCODE_DPAD_UP?(index<=0?s.count-1:index-1):(index+1)%s.count;s.keyboard_focus=s.hits[index].id;auto r=s.hits[index].r;if(!s.dialog&&!s.dropdown){if(r.y<0)s.scroll=std::max(0,s.scroll+r.y);if(r.y+r.h>s.viewport)s.scroll=std::min(s.max_scroll(),s.scroll+r.y+r.h-s.viewport);}s.dirty=true;}return 1;}if((key==AKEYCODE_ENTER||key==AKEYCODE_DPAD_CENTER)&&s.keyboard_focus){auto r=s.hitrect(s.keyboard_focus);activate(s,s.keyboard_focus,r.x+r.w/2,r.y+r.h/2);s.dirty=true;return 1;}if((key==AKEYCODE_DPAD_LEFT||key==AKEYCODE_DPAD_RIGHT)&&s.keyboard_focus==24){s.value=stepped_value(s.value,0,100,1,key==AKEYCODE_DPAD_LEFT?-1:1);s.dirty=true;return 1;}}return 0;}if(AInputEvent_getType(ev)!=AINPUT_EVENT_TYPE_MOTION)return 0;int action=AMotionEvent_getAction(ev),type=action&AMOTION_EVENT_ACTION_MASK;size_t count=AMotionEvent_getPointerCount(ev);if(type==AMOTION_EVENT_ACTION_CANCEL){if(s.pressed==24||s.pressed==25){s.value=s.initial_value;s.range_low=s.initial_low;s.range_high=s.initial_high;}if(s.pressed==90||s.pressed==91)s.color_editor=s.initial_color;if(s.pressed==92)s.curve_editor=s.initial_curve;reset(s);s.dirty=true;return 1;}if(type==AMOTION_EVENT_ACTION_DOWN&&count){int x=int(AMotionEvent_getX(ev,0)),y=int(AMotionEvent_getY(ev,0));s.pointer=AMotionEvent_getPointerId(ev,0);s.keyboard_focus=0;s.pressed=s.at(x,y);s.lastY=s.downY=y;s.downX=x;s.dragged=false;s.initial_value=s.value;s.initial_low=s.range_low;s.initial_high=s.range_high;if((s.dropdown||s.dialog)&&!s.pressed){s.dropdown=s.dialog=false;s.dirty=true;return 1;}if(s.pressed==25){int v=value_at(s,25,x);s.range_handle=std::abs(v-s.range_low)<=std::abs(v-s.range_high)?0:1;}if(s.pressed==24||s.pressed==25)slider(s,x);s.initial_color=s.color_editor;s.initial_curve=s.curve_editor;
if(s.pressed==92){auto p=curve_plot(s.hitrect(92),s.dp(12));if(!s.curve_editor.select(p,x,y,s.dp(16)))s.curve_editor.add(p,x,y);}
if(s.pressed==43){auto r=s.hitrect(43);auto th=s.list.thumb(r.h,s.dp(16));int local=y-r.y;s.thumb_offset=local>=th.top&&local<th.top+th.height?local-th.top:th.height/2;}
if(s.pressed==90||s.pressed==91||s.pressed==43)edit_touch(s,x,y);s.dirty=true;return 1;}if(s.pointer<0)return 1;for(size_t i=0;i<count;++i)if(AMotionEvent_getPointerId(ev,i)==s.pointer){int x=int(AMotionEvent_getX(ev,i)),y=int(AMotionEvent_getY(ev,i));if(type==AMOTION_EVENT_ACTION_MOVE){if(s.pressed==24||s.pressed==25)slider(s,x);else if(s.pressed==90||s.pressed==91||s.pressed==92||s.pressed==43)edit_touch(s,x,y);else if(!s.dialog&&!s.dropdown&&s.pressed!=40){if(std::abs(y-s.downY)>s.dp(8))s.dragged=true;if(s.dragged){s.scroll=std::clamp(s.scroll+s.lastY-y,0,s.max_scroll());s.lastY=y;s.dirty=true;}}if(s.dropdown&&s.pressed>=60&&s.pressed<=62){int delta=(s.lastY-y)/std::max(1,s.dp(48));if(delta){s.popup.scroll(delta);s.lastY-=delta*s.dp(48);s.dragged=true;s.dirty=true;}}if(s.pressed==40){if(std::abs(y-s.downY)>s.dp(8))s.dragged=true;if(s.dragged){s.list.move(s.lastY-y);s.lastY=y;s.dirty=true;}}}if(type==AMOTION_EVENT_ACTION_UP||(type==AMOTION_EVENT_ACTION_POINTER_UP&&i==size_t((action&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT))){if(s.pressed==24||s.pressed==25)slider(s,x);else if(s.pressed==90||s.pressed==91||s.pressed==92||s.pressed==43)edit_touch(s,x,y);else if(!s.dragged&&s.pressed==s.at(x,y))activate(s,s.pressed,x,y);reset(s);s.dirty=true;}break;}return 1;}
}
void android_main(android_app* app){AndroidText font(app->activity->vm);Studio s{};s.app=app;s.font=&font;s.font_scale=font.font_scale(app->activity->clazz);s.load();app->userData=&s;app->onAppCmd=command;app->onInputEvent=input;for(;;){if(app->destroyRequested)return;auto loading=s.rect(0,472+s.content-H,360,60);bool anim=s.animate&&s.page==3&&s.focused&&s.ready&&!s.paused&&!s.dialog&&!s.dropdown&&loading.y<s.viewport&&loading.y+loading.h>0;if((s.dirty||anim)&&s.ready&&!s.paused)draw(s);android_poll_source* source=nullptr;auto wait_start=nowms();auto cpu_start=std::clock();int result=ALooper_pollOnce(anim?34:-1,nullptr,nullptr,reinterpret_cast<void**>(&source));auto elapsed=nowms()-wait_start;auto cpu_end=std::clock();if(!anim&&elapsed>=1000&&cpu_start!=std::clock_t(-1)&&cpu_end>=cpu_start){s.idle_ms=elapsed;s.idle_cpu=100000.*double(cpu_end-cpu_start)/CLOCKS_PER_SEC/elapsed;}if(result>=0&&source)source->process(app,source);if(result==ALOOPER_POLL_ERROR){ANativeActivity_finish(app->activity);return;}}}
