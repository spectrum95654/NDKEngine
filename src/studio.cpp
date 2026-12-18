#include "ndkengine/ui.hpp"
#include "ndkengine/vector_graphics.hpp"
#include "ndkengine/containers.hpp"
#include "ndkengine/instruments.hpp"
#include "ndkengine/catalog_controls.hpp"
#include "ndkengine/technical.hpp"
#include "ndkengine/frame_scheduler.hpp"
#include <android/choreographer.h>
#include "ndkengine/interaction.hpp"
#include "ndkengine/frame_metrics.hpp"
#include "ndkengine/advanced.hpp"
#include "ndkengine/android_text.hpp"
#include "ndkengine/android_platform.hpp"
#include "ndkengine/app_controls.hpp"
#include "ndkengine/tasks.hpp"
#include "ndkengine/file_picker_view.hpp"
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
constexpr std::string_view tabs[]={"UI","Iconos","Datos","Más","Info","HSV","Texto","App"},items[]={"NDKEngine","GDIEngine","PredatorNative","EliteHotkeys","NativeNV","IGLNative","WUHideNative","GitHub Manager","Studio","Datalogger"},choices[]={"Equilibrado","Silencioso","Turbo"},cells[]={"CPU","RAM","GPU","20","25","32","35","40","50"};
constexpr int samples[]={12,35,29,65,43,80,52,70,42,60,88,71};
struct Hit {Rect r;int id;};
struct Studio {
 FilePicker picker;VirtualList picker_list;bool picker_active=false,picker_loading=false;int picker_selected=-1;std::string picker_status,picker_last;TaskManager::Cancel picker_job;std::uint64_t picker_generation=0;PickerMenu picker_menu=PickerMenu::None;bool back_owned=false;
 std::uint64_t edit_poll=0,edit_next=0;int edit_visible=0,edit_hit=0;TextEditModel picker_edit{};
 int technical_chip=1,technical_step=1,technical_number=50,technical_rating=4,technical_segment=1; FrameScheduler frame_scheduler;
 int demo_nav=0,demo_overlay=0,demo_tree_selected=0;TextEditModel demo_search_text{EditKind::Search,128};bool demo_expand=true,demo_tree_open=true,demo_minutes=false;Date demo_date{2026,12,18};TimeValue demo_time{10,30};ImageViewport demo_image,initial_image;TouchCapture image_touch;double pinch_base=1;FPoint image_last{};LayerBuffer demo_gradient_cache{2*1024*1024};
 SplitView demo_split;double initial_split=.5, dial_value=.52,initial_dial=.52;
 DamageRegion damage; AndroidPlatform* platform{}; TaskManager* tasks{}; std::uint64_t pending_edit=0,pending_service=0;int edit_index=-1,service_op=0;std::array<TextEditModel,6> edits{TextEditModel(EditKind::Text),TextEditModel(EditKind::Multiline),TextEditModel(EditKind::Search),TextEditModel(EditKind::Password,256),TextEditModel(EditKind::Numeric,32),TextEditModel(EditKind::ReadOnly)}; DataTable table; ExpandableList sections; LogModel logs{}; Notice notice; NavigationManager navigation; std::string service_status="Selecciona una operación"; bool sorting=false; bool working=false; gdi_engine::TemperatureSeries history;
 android_app* app{};AndroidText* font{};IconWorkspace icons{};bool dirty=true,dark=true,ready=false,paused=false,focused=false,on=true,check=true,radio=false,dropdown=false,dialog=false,animate=false,dragged=false;
 int page=0,number=0,value=52,content=646,palette_columns=5,keyboard_focus=0,initial_value=52,initial_low=20,initial_high=72,range_low=20,range_high=72,range_handle=0,first=0,selected=0,choice=0,color=0,family=0,pressed=0,pointer=-1,lastY=0,downY=0,downX=0,ox=0,oy=0,count=0,scroll=0,viewport=640,layout_width=360,clipX=0,clipY=0,buffer_width=0;float scale=1,font_scale=1;VirtualList list{}; ColorEditor color_editor{},initial_color{}; CurveEditor curve_editor{},initial_curve{}; PopupMenu popup{}; int thumb_offset=0; char row_text[64]{}; std::array<Hit,128> hits{};std::uint64_t input_us=0,last_latency_us=0,frames=0,total_us=0,last_us=0;double idle_cpu=-1;std::uint64_t idle_ms=0;long rss_kb=-1,pss_kb=-1,private_kb=-1;FrameMetrics metrics;
 int dp(int n)const{return int(std::lround(n*scale));}
 int max_scroll()const{return std::max(0,dp(content)-std::min(viewport,edit_visible>0?edit_visible:viewport));}
 Rect rect(int x,int y,int w,int h)const{AdaptiveLayout layout{{scale,font_scale},layout_width,viewport,scroll};auto q=[&](int a){return layout.x(a);};return {ox+q(x),oy+dp(y)-scroll,q(x+w)-q(x),dp(y+h)-dp(y)};}
 Rect hitrect(int id)const{for(int i=count-1;i>=0;--i)if(hits[i].id==id)return hits[i].r;return {};}
 std::string settings()const{return app&&app->activity&&app->activity->internalDataPath?std::string(app->activity->internalDataPath)+"/studio.ini":std::string();}
 void load(){auto p=settings();if(p.empty())return;std::ifstream f(p);int d=1,v=52,l=20,h=72,c=0;if(f>>d>>v>>l>>h>>c){dark=d!=0;value=std::clamp(v,0,100);range_low=std::clamp(l,0,100);range_high=std::clamp(h,range_low,100);choice=std::clamp(c,0,2);}}
 void save()const{auto p=settings();if(p.empty())return;auto tmp=p+".tmp";std::ofstream f(tmp,std::ios::trunc);f<<int(dark)<<' '<<value<<' '<<range_low<<' '<<range_high<<' '<<choice<<'\n';f.close();if(f)std::rename(tmp.c_str(),p.c_str());}
 void hit(Rect r,int id){if(count<int(hits.size()))hits[count++]={{r.x+clipX,r.y+clipY,r.w,r.h},id};}
 int at(int x,int y)const{for(int i=count-1;i>=0;--i)if(hits[i].r.contains(x,y))return hits[i].id;return 0;}
};
void memory(Studio& s){s.rss_kb=s.pss_kb=s.private_kb=-1;std::ifstream f("/proc/self/smaps_rollup");std::string line;long clean=-1,dirty=-1;while(std::getline(f,line)){long v;if(std::sscanf(line.c_str(),"Rss: %ld kB",&v)==1)s.rss_kb=v;if(std::sscanf(line.c_str(),"Pss: %ld kB",&v)==1)s.pss_kb=v;if(std::sscanf(line.c_str(),"Private_Clean: %ld kB",&v)==1)clean=v;if(std::sscanf(line.c_str(),"Private_Dirty: %ld kB",&v)==1)dirty=v;}if(clean>=0&&dirty>=0)s.private_kb=clean+dirty;}
using FrameClock=std::chrono::steady_clock;
std::uint64_t elapsed_us(FrameClock::time_point a,FrameClock::time_point b){return std::chrono::duration_cast<std::chrono::microseconds>(b-a).count();}
std::uint64_t nowms(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
void draw(Studio& s){
 if(!s.ready||s.paused||!s.app->window)return;
 auto started=std::chrono::steady_clock::now();
 ARect damage{0,0,0,0};bool stable=s.buffer_width==ANativeWindow_getWidth(s.app->window)&&s.viewport==ANativeWindow_getHeight(s.app->window);bool partial=!s.picker_active&&!s.dirty&&stable&&!s.dropdown&&!s.dialog&&!s.demo_overlay&&!s.notice.visible(nowms());
 if(partial){if(s.animate&&s.page==3)s.damage.add(s.rect(0,472+(s.content-H),360,60),{0,0,s.buffer_width,s.viewport});auto r=s.damage.rect;partial=!s.damage.empty();if(partial)damage={r.x,r.y,r.x+r.w,r.y+r.h};}
 ANativeWindow_Buffer b{};
 if(ANativeWindow_lock(s.app->window,&b,partial?&damage:nullptr)!=0){s.dirty=false;s.damage.clear();s.buffer_width=0;s.input_us=0;return;}
 auto acquired=FrameClock::now();
 s.clipX=partial?std::clamp(damage.left,0,b.width):0;s.clipY=partial?std::clamp(damage.top,0,b.height):0;
 int right=partial?std::clamp(damage.right,s.clipX,b.width):b.width,bottom=partial?std::clamp(damage.bottom,s.clipY,b.height):b.height;
 Surface surf{b.bits&&right>s.clipX&&bottom>s.clipY?static_cast<Pixel*>(b.bits)+std::size_t(s.clipY)*b.stride+s.clipX:nullptr,right-s.clipX,bottom-s.clipY,b.stride};
 if(b.format==WINDOW_FORMAT_RGBA_8888&&surf.valid()){
  int density=AConfiguration_getDensity(s.app->config);float dp=DisplayMetrics::from_dpi(density).density;
  s.scale=dp;s.viewport=b.height;s.buffer_width=b.width;s.layout_width=std::min(b.width,s.dp(720));s.ox=(b.width-s.layout_width)/2;s.oy=0;AdaptiveLayout layout{{s.scale,s.font_scale},s.layout_width,s.viewport,s.scroll};
  s.palette_columns=layout.columns(s.layout_width-2*s.dp(12),48,0,10);if(s.palette_columns<1)s.palette_columns=1;
  int palette_h=((20+s.palette_columns-1)/s.palette_columns)*48;
  s.content=(s.page==4?852:s.page==6?750:s.page==7?970:s.page==2?3190:H)+(s.page==3?palette_h-96:0);s.scroll=std::clamp(s.scroll,0,s.max_scroll());
  Graphics g(surf);auto t=s.dark?ndke::dark_theme():ndke::light_theme();UI ui(g,s.icons,t,s.scale,s.font,s.font_scale);g.basic().clear(t.background);s.count=0;
  auto R=[&](int x,int y,int w,int h){auto q=s.rect(x,y,w,h);q.x-=s.clipX;q.y-=s.clipY;return q;};
  auto text=[&](int x,int y,int w,int h,std::string_view str,int sz=14){ui.label(R(x,y,w,h),str,sz);};
  auto btn=[&](int id,int x,int y,int w,int h,std::string_view str,bool selected=false,Glyph glyph=Glyph::Count){auto q=R(x,y,w,h);ui.button(q,str,{selected,s.pressed==id,false,s.keyboard_focus==id},glyph);s.hit(q,id);};
  text(12,10,270,28,"NDKEngine Studio",18);text(12,39,270,20,"0.5.8 · ARM64 NEON",12);{auto q=R(12,10,336,48);q.x+=q.w-std::min(q.w,s.dp(52));q.w=std::min(q.w,s.dp(52));ui.button(q,s.dark?"Día":"Noche",{false,s.pressed==1,false,s.keyboard_focus==1});s.hit(q,1);}
  ui.tabs(R(12,68,336,48),tabs,8,s.page);for(int i=0;i<8;++i){int a=12+336*i/8,z=12+336*(i+1)/8;s.hit(R(a,68,z-a,48),10+i);}
  if(s.picker_active){
   s.count=0;s.scroll=0;g.basic().clear(t.background);
   paint_file_picker(g,s.icons,t,s.scale,s.font,s.font_scale,{s.ox,0,s.layout_width,s.viewport},s.picker,s.picker_list,s.picker_selected,s.picker_loading,s.picker_status,s.picker_menu,s.pressed,s.keyboard_focus,[](void* ctx,Rect r,int id){static_cast<Studio*>(ctx)->hit(r,id);},&s);
  }else if(s.page==0){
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
   text(12,610,336,26,"Primitivas vectoriales",14);
   const GradientStop stops[]={{0,t.accent},{.5,rgba(170,80,200)},{1,rgba(240,165,55)}};
   auto a=R(12,642,104,70),b=R(128,642,104,70),c=R(244,642,104,70);
   auto gradient_area=R(12,642,336,70);auto clipped=intersect_rect(gradient_area,{0,0,surf.width,surf.height});
   if(clipped.w&&clipped.h){auto render_gradients=[&](Surface dst,Rect x,Rect y,Rect z){linear_gradient(dst,x,{double(x.x),double(x.y)},{double(x.x+x.w),double(x.y)},stops,3);radial_gradient(dst,y,{y.x+y.w*.5,y.y+y.h*.5},std::max(1.,y.w*.5),stops,3);angular_gradient(dst,z,{z.x+z.w*.5,z.y+z.h*.5},0,stops,3);};
    auto key=std::uint64_t(t.background)<<32|t.accent;
    if(s.demo_gradient_cache.resize(gradient_area.w,gradient_area.h)){if(!s.demo_gradient_cache.matches(key)){auto dst=s.demo_gradient_cache.surface();Renderer(dst).clear(t.background);auto local=[&](Rect q){q.x-=gradient_area.x;q.y-=gradient_area.y;return q;};render_gradients(dst,local(a),local(b),local(c));s.demo_gradient_cache.mark(key);}composite_layer(surf,clipped,s.demo_gradient_cache.image(),gradient_area.x,gradient_area.y);}
    else render_gradients(surf,a,b,c);
   }
   auto curve=R(12,726,336,72);FPoint path[128];auto n=cubic_points({double(curve.x),double(curve.y+curve.h)},{curve.x+curve.w*.25,double(curve.y-20)},{curve.x+curve.w*.75,double(curve.y-20)},{double(curve.x+curve.w),double(curve.y+curve.h)},path,128);if(n)fill_polygon(surf,path,n,t.accent);
   auto qsplit=R(12,816,336,68);auto parts=s.demo_split.layout(qsplit,false,s.dp(8),s.dp(40),s.dp(40));ui.panel(parts.first);ui.panel(parts.second);g.basic().fill(parts.divider,t.accent);ui.label(parts.first,"Panel A",14,true);ui.label(parts.second,"Panel B",14,true);auto touch=parts.divider;touch.x-=s.dp(12);touch.w+=s.dp(24);s.hit(touch,44);
   text(12,898,336,24,"Instrumentos gráficos",14);
   auto gauge=R(12,930,156,136),rotary=R(192,930,156,136);
   paint_gauge(g,t,gauge,s.dial_value);paint_rotary(g,t,rotary,s.dial_value);s.hit(rotary,45);
   char dial_label[24];std::snprintf(dial_label,sizeof(dial_label),"%d %%",int(std::lround(s.dial_value*100)));ui.label(R(192,1068,156,24),dial_label,14,true);
   ui.label(R(12,1068,156,24),"Gauge",14,true);
   constexpr std::uint8_t heat[]={0,25,75,120,220,255,30,150,190,240,140,80,90,210,255,50,40,160,255,190,60,90,200,30};
   paint_heatmap(g,R(12,1100,336,66),heat,24,4,6,t.surface,t.accent,s.dp(2));
   constexpr float wave[]={0,.1f,-.2f,.8f,-.9f,.5f,.2f,-.3f,.9f,-.8f,.4f,-.1f,.1f,.3f,-.5f,.9f,-.4f,.2f,0};
   auto wr=R(12,1176,336,100);ui.panel(wr);paint_waveform(g,R(20,1184,320,84),wave,int(sizeof(wave)/sizeof(wave[0])),-1,1,t.accent);
   text(12,1290,336,24,"Navegación y paneles");
   constexpr NavItem nav[]={{"Inicio"},{"Datos"},{"Ajustes"}};auto navr=R(12,1320,336,44);paint_navigation(ui,navr,nav,3,s.demo_nav,true);for(int i=0;i<3;++i)s.hit(navigation_item(navr,3,i,true),300+i);
   btn(303,12,1374,164,44,"Panel lateral");btn(304,184,1374,164,44,"Panel inferior");
   AccordionSection acc[]={{"Detalles",s.dp(35),s.demo_expand},{"Información",0,false}};auto ar=R(12,1428,336,125);paint_accordion(ui,ar,acc,2,s.dp(40));s.hit(accordion_header(ar,acc,2,0,s.dp(40)),305);if(s.demo_expand)ui.label(R(24,1468,312,35),"Contenido expandible",12);
   text(12,1560,336,24,"TreeView y visor de código");
   TreeRow tree[]={{"NDKEngine",0,true,s.demo_tree_open},{"src",1,false,false},{"include",1,false,false},{"README.md",1,false,false}};auto tree_r=R(12,1590,164,128);VirtualList tl;tl.range(s.demo_tree_open?4:1,std::max(1,s.dp(32)),tree_r.h);paint_tree(ui,tree_r,tl,tree,s.demo_tree_open?4:1,s.demo_tree_selected,s.dp(12));s.hit(tree_r,306);
   constexpr std::string_view lines[]={"#include <ui.hpp>","void draw() {","  render();","}"};auto code_r=R(184,1590,164,128);VirtualList cl;cl.range(4,std::max(1,s.dp(32)),code_r.h);paint_code(ui,code_r,cl,[](void* ctx,int i)noexcept{return static_cast<const std::string_view*>(ctx)[i];},const_cast<std::string_view*>(lines),-1,s.dp(24));
   auto query_text=s.demo_search_text.display();auto sr=R(12,1726,336,44);paint_textbox(ui,sr,s.demo_search_text,"Buscar...",{false,false,false,s.keyboard_focus==307});s.hit(sr,307);int matches[10];int matches_n=search_matches(query_text,items,10,matches,10);auto results=R(12,1774,336,84);paint_search_results(ui,results,items,matches,std::min(3,matches_n),-1,s.dp(28));for(int i=0;i<std::min(3,matches_n);++i)s.hit({results.x,results.y+i*s.dp(28),results.w,s.dp(28)},330+matches[i]);
   char date_text[40];std::snprintf(date_text,sizeof(date_text),"Fecha · %02d/%02d/%04d",s.demo_date.day,s.demo_date.month,s.demo_date.year);text(12,1860,336,26,date_text);btn(308,12,1888,60,36,"<");btn(309,288,1888,60,36,">");auto calendar=R(12,1928,336,224);paint_calendar(ui,calendar,s.demo_date);s.hit(calendar,310);
   char time_text[32];std::snprintf(time_text,sizeof(time_text),"Hora · %02d:%02d",s.demo_time.hour,s.demo_time.minute);text(12,2160,336,26,time_text);btn(311,12,2190,164,36,s.demo_minutes?"Minutos":"Horas");btn(313,184,2190,164,36,"AM / PM");auto clock=R(12,2230,164,150);paint_clock(g,ui,t,clock,s.demo_time,s.demo_minutes);s.hit(clock,312);
   const double pie_values[]={3,2,1};const Pixel pie_colors[]={t.accent,rgba(40,170,100),rgba(240,165,55)};paint_pie(g,R(184,2230,164,150),pie_values,pie_colors,3);
   constexpr Pixel image[]={rgba(255,0,0),rgba(0,255,0),rgba(0,0,255),rgba(255,255,0)};auto imr=R(12,2390,220,50);paint_image_view(surf,imr,{image,2,2,2},s.demo_image);s.hit(imr,319);btn(314,244,2390,104,50,"Zoom");
   if(intersect_rect(R(12,2450,336,710),{0,0,surf.width,surf.height}).h){
    constexpr std::string_view labels[]={"Inicio","Datos","Final"};
    TextRun runs[]={{R(12,2450,336,24),"Controles técnicos",16,t.accent},{R(12,2474,336,24),"Texto por segmentos",12,t.muted}};paint_rich_text(ui,runs,2);
    paint_chips(ui,R(12,2500,336,36),labels,3,s.technical_chip);s.hit(R(12,2500,336,36),350);paint_steps(g,ui,t,R(12,2540,336,64),labels,3,s.technical_step);s.hit(R(12,2540,336,64),351);
    paint_timeline(g,ui,t,R(12,2610,164,90),labels,3,s.technical_step);paint_number_picker(ui,R(184,2610,164,90),s.technical_number,0,100);s.hit(R(184,2610,164,90),352);
    paint_rating(g,R(12,2704,164,36),s.technical_rating,5,t.accent,t.border);s.hit(R(12,2704,164,36),353);ui.tabs(R(184,2704,164,36),labels,3,s.technical_segment);s.hit(R(184,2704,164,36),354);
    const PlotPoint pts[]={{0,2},{.2,6},{.4,3},{.6,8},{.8,5},{1,7}};
    for(int i=0;i<5;++i){auto q=R(12+(i%2)*172,2748+(i/2)*88,164,80);if(intersect_rect(q,{0,0,surf.width,surf.height}).h)paint_plot(g,t,q,pts,6,PlotStyle(i),0,10);}
    DiagramNode nodes[]={{R(184,2924,74,36),"MCU"},{R(274,2924,74,36),"Datos"}};DiagramEdge edges[]={{0,1}};paint_diagram(g,ui,t,nodes,2,edges,1);
    paint_ruler(g,ui,t,R(12,3018,336,44),0,1,25);
    auto path=R(12,3070,164,76);FPoint handles[]={{double(path.x),double(path.y+path.h-5)},{double(path.x+path.w/3),double(path.y)},{double(path.x+path.w*2/3),double(path.y+path.h)},{double(path.x+path.w-5),double(path.y+5)}};paint_path_editor(g,t,handles,4,1);
    auto map=R(184,3070,164,76);ui.panel(map);g.basic().fill(minimap_view(map,{0,0,1000,1000},{200,300,400,300}),t.accent);
   }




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
   std::snprintf(info,sizeof(info),"Evento→post: %.2f ms (no latencia de pantalla)",s.last_latency_us/1000.);text(12,490,336,26,info,12);text(12,518,336,26,"Sin renderizado continuo en reposo",12);
   auto last=s.metrics.last();auto summary=s.metrics.summary();
   if(s.private_kb>=0)std::snprintf(info,sizeof(info),"Privada (clean + dirty): %.1f MiB",s.private_kb/1024.);else std::snprintf(info,sizeof(info),"Privada: no disponible");text(12,548,336,26,info,12);
   std::snprintf(info,sizeof(info),"Último: lock %.2f · dibujo %.2f ms",last.acquire_us/1000.,last.draw_us/1000.);text(12,576,336,26,info,12);
   std::snprintf(info,sizeof(info),"Post %.2f ms · región %.1f %%",last.post_us/1000.,last.damage_percent);text(12,604,336,26,info,12);
   std::snprintf(info,sizeof(info),"Ventana: %zu cuadros · P95 %.2f ms",s.metrics.size(),summary.p95_us/1000.);text(12,632,336,26,info,12);
   std::snprintf(info,sizeof(info),"Mín %.2f · máx %.2f · media %.2f ms",summary.min_us/1000.,summary.max_us/1000.,summary.mean_us/1000.);text(12,660,336,26,info,12);
   std::snprintf(info,sizeof(info),"Iconos: %llu aciertos · %llu fallos",(unsigned long long)s.icons.hits(),(unsigned long long)s.icons.misses());text(12,688,336,26,info,12);
   std::snprintf(info,sizeof(info),"Texto: %llu aciertos · %llu fallos",(unsigned long long)(s.font?s.font->hits():0),(unsigned long long)(s.font?s.font->misses():0));text(12,716,336,26,info,12);
   text(12,744,336,26,"Texto de prueba: Perú, acción, ñ, áéíóú",12);
  }else if(s.page==5){
   text(12,120,336,24,"Editor HSV y curva térmica");
   auto spectrum=R(12,152,336,132),hue=R(12,294,336,28);paint_color_editor(g,spectrum,hue,s.color_editor);s.hit(spectrum,90);s.hit(hue,91);
   auto c=s.color_editor.color();char hex[20];std::snprintf(hex,sizeof(hex),"#%02X%02X%02X",unsigned(c&255),unsigned((c>>8)&255),unsigned((c>>16)&255));g.round(R(12,334,48,38),6,c);text(70,334,220,38,hex);
   auto cr=R(12,382,336,142);paint_curve(g,t,cr,s.curve_editor.curve,s.curve_editor.selected,s.dp(12));s.hit(cr,92);
   btn(93,12,536,164,44,"Eliminar nodo");btn(94,184,536,164,44,"Restaurar");
   text(12,582,336,26,"Toca para añadir; arrastra para editar",12);
  }else if(s.page==6){
   constexpr const char* names[]={"TextBox","TextArea","SearchBox","PasswordBox","NumericBox","ReadOnlyBox"};
   text(12,120,336,26,"Edición nativa de texto",16);
   for(int i=0;i<6;++i){int y=152+84*i;text(12,y,336,26,names[i],12);auto q=R(12,y+28,336,48);paint_textbox(ui,q,s.edits[i],"Toca para editar",{false,false,false,s.pending_edit&&s.edit_index==i});s.hit(q,100+i);}
   btn(106,12,660-4,164,44,"Deshacer texto");btn(107,184,660-4,164,44,"Rehacer texto");
  }else if(s.page==7){
   text(12,120,336,26,"Servicios Android y modelos",16);
   btn(120,12,152,164,44,"Archivo");btn(121,184,152,164,44,"Carpeta");btn(122,12,204,164,44,"Copiar texto");btn(123,184,204,164,44,"Pegar texto");btn(124,12,256,164,44,"Tema sistema");btn(125,184,256,164,44,"Vibración");btn(126,12,308,164,44,"Tarea asíncrona",s.working);btn(127,184,308,164,44,"Toast");
   text(12,360,336,40,s.service_status,12);
   btn(128,12,404,336,44,s.sections.groups[0].expanded?"− Repositorio":"+ Repositorio");if(s.sections.groups[0].expanded)text(24,452,312,34,s.sections.groups[0].children[0]);
   auto tableRect=R(12,492,336,144);paint_table(ui,tableRect,s.table,0,std::max(1,tableRect.h/4),{"Archivo","Estado"});s.hit(R(12,492,336,36),129);for(int i=0;i<3;++i)s.hit(R(12,528+36*i,336,36),130+i);
   text(12,642,336,24,"Histórico · muestra estática");paint_history(g,t,R(12,670,336,104),s.history,12000,12000,100);
   text(12,782,336,24,"Log · eventos locales");VirtualList log;auto q=R(12,812,336,92);log.range(int(s.logs.size()),std::max(1,s.dp(28)),q.h);log.set(INT32_MAX);paint_virtual_list(g,s.icons,t,s.scale,s.font,s.font_scale,q,log,-1,[](void* ctx,int i) noexcept -> std::string_view{return static_cast<Studio*>(ctx)->logs.line(size_t(i));},&s);
  }
  if(!s.picker_active)text(12,(s.page==2||s.page==4||s.page>=6)?s.content-22:616+(s.page==3?palette_h-96:0),336,22,"Abel Elias Ledo Amachi",12);
  if(s.notice.visible(nowms())){auto q=R(12,0,336,48);q.y=std::max(0,surf.height-s.dp(54));ui.notice(q,s.notice.text,s.notice.kind);}
  if(s.demo_overlay&&!s.picker_active){s.count=0;Rect work{0,0,surf.width,surf.height};Rect panel=s.demo_overlay==1?drawer_bounds(work,std::min(s.dp(260),surf.width)):sheet_bounds(work,std::min(s.dp(230),surf.height));paint_overlay(g,t,work,panel);s.hit(work,315);auto nav=Rect{panel.x+s.dp(12),panel.y+s.dp(16),std::max(0,panel.w-s.dp(24)),std::min(s.dp(144),std::max(0,panel.h-s.dp(20)))};constexpr NavItem opts[]={{"Inicio"},{"Datos"},{"Cerrar"}};paint_navigation(ui,nav,opts,3,s.demo_nav,false);for(int i=0;i<3;++i)s.hit(navigation_item(nav,3,i,false),316+i);}
  if(s.dialog){s.count=0;auto old=s.scroll;s.scroll=0;int center=std::max(0,int((b.height/s.scale-198)/2));g.basic().fill({0,0,b.width,b.height},t.background);ui.dialog(R(18,center,324,198),"Diálogo nativo","Modelos GDIEngine");btn(70,32,center+128,296,48,"Cerrar");s.scroll=old;}

 }
 auto painted=FrameClock::now();
 int posted=ANativeWindow_unlockAndPost(s.app->window);auto finished=FrameClock::now();
 s.clipX=s.clipY=0;s.dirty=false;s.damage.clear();
 if(posted!=0||b.format!=WINDOW_FORMAT_RGBA_8888||!surf.valid()){s.buffer_width=0;s.input_us=0;__android_log_print(ANDROID_LOG_WARN,"NDKEngine","window frame failed");return;}
 s.last_us=elapsed_us(started,finished);s.total_us+=s.last_us;++s.frames;
 s.metrics.add({elapsed_us(started,acquired),elapsed_us(acquired,painted),elapsed_us(painted,finished),s.last_us,damage_percent(surf.width,surf.height,b.width,b.height)});
 if(s.input_us){auto end=std::chrono::duration_cast<std::chrono::microseconds>(finished.time_since_epoch()).count();s.last_latency_us=std::uint64_t(end)-s.input_us;s.input_us=0;}
}
void reset(Studio& s){s.image_touch.cancel();s.demo_split.end_drag();s.pointer=-1;s.pressed=0;s.dragged=false;}
void command(android_app* app,int32_t cmd){auto& s=*static_cast<Studio*>(app->userData);switch(cmd){case APP_CMD_INIT_WINDOW:s.ready=app->window!=nullptr;if(s.ready){ANativeWindow_setBuffersGeometry(app->window,0,0,WINDOW_FORMAT_RGBA_8888);s.dirty=true;}break;case APP_CMD_TERM_WINDOW:s.ready=false;s.buffer_width=0;s.damage.clear();s.count=0;reset(s);s.demo_gradient_cache.release();s.icons.clear();if(s.font)s.font->clear();break;case APP_CMD_GAINED_FOCUS:s.focused=true;s.dirty=true;break;case APP_CMD_LOST_FOCUS:s.focused=false;reset(s);s.dirty=true;break;case APP_CMD_PAUSE:s.paused=true;reset(s);s.demo_gradient_cache.release();s.icons.clear();if(s.font)s.font->clear();s.save();__android_log_print(ANDROID_LOG_INFO,"NDKEngine","frames=%llu mean_draw_us=%llu",(unsigned long long)s.frames,(unsigned long long)(s.frames?s.total_us/s.frames:0));break;case APP_CMD_RESUME:s.paused=false;s.dirty=true;break;case APP_CMD_LOW_MEMORY:s.demo_gradient_cache.release();s.icons.clear();if(s.font)s.font->clear();break;case APP_CMD_WINDOW_REDRAW_NEEDED:s.dirty=true;if(s.ready&&!s.paused)draw(s);break;case APP_CMD_WINDOW_RESIZED:case APP_CMD_CONTENT_RECT_CHANGED:case APP_CMD_CONFIG_CHANGED:reset(s);if(s.font){s.font_scale=s.font->font_scale(app->activity->clazz);s.font->clear();}s.dirty=true;break;default:break;}}
int value_at(Studio& s,int id,int x){auto r=s.hitrect(id);int rad=std::min({std::max(1,s.dp(touch_metrics.slider_thumb/2)),r.h/2,r.w/4});return slider_value_at(x-r.x-rad,0,100,r.w-2*rad);}
void slider(Studio& s,int x){int old_value=s.value,old_low=s.range_low,old_high=s.range_high;if(s.pressed==25){int v=value_at(s,25,x);if(s.range_handle==0)s.range_low=std::min(v,s.range_high);else s.range_high=std::max(v,s.range_low);}else s.value=value_at(s,24,x);
 if(old_value==s.value&&old_low==s.range_low&&old_high==s.range_high)return;
 if(s.page!=0||s.picker_active||s.dropdown||s.dialog||!s.buffer_width){s.dirty=true;return;}
 // Include the panel background, label and dependent progress. A down/up
 // still redraws fully (focus/pressed changes); moves use damage only.
 s.damage.add(s.rect(12,318,336,s.pressed==25?124:224),{0,0,s.buffer_width,s.viewport});
}
void start_edit(Studio& s,int index,int hit,TextEditModel& m){if(!s.platform||s.pending_edit)return;auto r=s.hitrect(hit);if(r.w<=0||r.h<=0)return;s.edit_index=index;s.edit_hit=hit;s.edit_next=nowms()+150;s.edit_visible=0;s.pending_edit=s.platform->edit_inline(r,utf8(m.text()),int(m.kind())|(int(m.limit())<<8)|(s.dark?0x40000000:0),std::max(1,int(std::lround(14*s.scale*s.font_scale))),s.dp(8),s.dp(6),std::max(1,s.dp(2)));if(!s.pending_edit){s.edit_index=-1;s.notice.show("Servicio de texto no disponible",nowms());}}
void picker_close(Studio& s){if(s.picker_job)*s.picker_job=true;++s.picker_generation;s.picker_active=false;s.picker_loading=false;s.picker_selected=-1;s.picker.entries.clear();s.picker_menu=PickerMenu::None;s.scroll=0;s.dirty=true;}
void picker_scan(Studio& s,const fs::path& target,bool initial=false){if(!s.tasks)return;if(s.picker_job)*s.picker_job=true;auto generation=++s.picker_generation;auto next=std::make_shared<FilePicker>();next->root=s.picker.root;next->current=s.picker.current;next->folders=s.picker.folders;next->extension=s.picker.extension;next->search=s.picker.search;next->show_hidden=s.picker.show_hidden;next->sort=s.picker.sort;next->ascending=s.picker.ascending;auto last=s.picker_last;s.picker_loading=true;s.picker_selected=-1;s.picker_status.clear();s.dirty=true;s.picker_job=s.tasks->submit([next,target,initial,last](const std::atomic_bool& stop){if(initial)next->open(target,last,next->folders);next->scan(initial?next->current:target,&stop);},[&s,next,generation](std::exception_ptr error,bool cancelled){if(generation!=s.picker_generation||!s.picker_active)return;s.picker_loading=false;if(error){try{std::rethrow_exception(error);}catch(const std::exception& e){s.picker_status=e.what();}catch(...){s.picker_status="Error de almacenamiento";}}else if(!cancelled){s.picker=std::move(*next);s.picker_list.set(0);s.picker_status=std::to_string(s.picker.entries.size())+" elementos";}s.dirty=true;});if(!s.picker_job){s.picker_loading=false;s.picker_status="No se pudo iniciar la lectura";}}
// One committed Back action at a time, never leave the authorized root.
bool back_available(const Studio& s){return s.pending_edit||s.dialog||s.dropdown||s.demo_overlay||s.picker_active||s.navigation.can_back();}
void handle_back(Studio& s){
 reset(s);s.keyboard_focus=0;
 if(s.pending_edit){if(s.platform)s.platform->close_editor();return;}
 if(s.demo_overlay){s.demo_overlay=0;s.dirty=true;return;}
 if(s.dialog||s.dropdown){s.dialog=s.dropdown=false;s.dirty=true;return;}
 if(s.picker_active){
  switch(picker_back_action(s.picker,s.picker_menu,s.picker_loading)){
   case PickerBack::CloseMenu:s.picker_menu=PickerMenu::None;break;
   case PickerBack::CancelScan:
    if(s.picker_job)*s.picker_job=true;
    ++s.picker_generation;s.picker_job.reset();s.picker_loading=false;
    s.picker_status="Lectura cancelada";break;
   case PickerBack::Parent:picker_scan(s,s.picker.current.parent_path());break;
   case PickerBack::ClosePicker:picker_close(s);break;
  }
  s.dirty=true;return;
 }
 if(s.navigation.back()){s.page=s.navigation.current();s.scroll=0;s.dirty=true;}
}
void picker_open(Studio& s,std::string root,bool folders){s.picker=FilePicker{};s.picker.folders=folders;s.picker_active=true;s.picker_menu=PickerMenu::None;s.scroll=0;picker_scan(s,root,true);}
void picker_action(Studio& s,int id,int y){if(id==207){picker_close(s);return;}if(s.picker_loading)return;try{switch(id){case 200:if(s.picker.current!=s.picker.root)picker_scan(s,s.picker.current.parent_path());break;case 201:{int i=s.picker_list.hit(y-s.hitrect(201).y);if(i>=0&&size_t(i)<s.picker.entries.size()){auto e=s.picker.entries[size_t(i)];if(e.directory)picker_scan(s,e.path);else{s.picker_selected=i;s.picker_status=e.name+" · "+std::to_string(e.size)+" B";}}break;}case 203:s.picker_menu=s.picker_menu==PickerMenu::Sort?PickerMenu::None:PickerMenu::Sort;break;case 209:s.picker_menu=s.picker_menu==PickerMenu::Locations?PickerMenu::None:PickerMenu::Locations;break;case 220:s.picker_menu=s.picker_menu==PickerMenu::Search?PickerMenu::None:PickerMenu::Search;break;case 221:s.picker_menu=s.picker_menu==PickerMenu::Filter?PickerMenu::None:PickerMenu::Filter;break;case 222:s.picker_menu=s.picker_menu==PickerMenu::NewFolder?PickerMenu::None:PickerMenu::NewFolder;break;case 210:s.picker_edit=TextEditModel(EditKind::Search,255);s.picker_edit.reset(utf16(s.picker.search));start_edit(s,8,210,s.picker_edit);break;case 211:picker_scan(s,s.picker.current);break;case 212:s.picker.show_hidden=!s.picker.show_hidden;picker_scan(s,s.picker.current);break;case 213:s.picker_menu=PickerMenu::None;picker_scan(s,s.picker.root);break;case 214:case 215:s.picker_menu=PickerMenu::None;picker_scan(s,s.picker.root/(id==214?"Download":"Documents"));break;case 216:case 217:case 218:s.picker.sort=FileSort(id-216);s.picker.order();s.picker_selected=-1;s.picker_list.set(0);s.picker_menu=PickerMenu::None;break;case 219:if(s.picker.current!=s.picker.root)picker_scan(s,s.picker.current.parent_path());break;case 204:s.picker.ascending=!s.picker.ascending;s.picker.order();s.picker_selected=-1;s.picker_list.set(0);break;case 205:if(!s.picker.folders){s.picker_edit=TextEditModel(EditKind::Text,64);s.picker_edit.reset(utf16(s.picker.extension));start_edit(s,7,205,s.picker_edit);}break;case 206:s.picker_edit=TextEditModel(EditKind::Text,255);start_edit(s,6,206,s.picker_edit);break;case 208:{auto selected=s.picker.folders?s.picker.current:s.picker_selected>=0?s.picker.entries[size_t(s.picker_selected)].path:fs::path{};if(selected.empty()){s.picker_status="Selecciona un archivo";break;}auto result=s.picker.select(selected);s.picker_last=s.picker.current.string();std::ofstream f(s.settings()+".folder",std::ios::trunc);f<<s.picker_last;s.service_status=result.string();s.logs.add("Selección: "+s.service_status);picker_close(s);break;}default:break;}}catch(const std::exception& e){s.picker_status=e.what();}}
void activate(Studio& s,int id,int x,int y){if(s.pending_edit){if(s.platform)s.platform->close_editor();return;}if(s.picker_active){picker_action(s,id,y);return;}if(id>=10&&id<=17){s.page=id-10;s.navigation.push(s.page);if(s.page==4)memory(s);if(s.page!=2)s.demo_gradient_cache.release();s.demo_overlay=0;s.scroll=0;s.dropdown=false;s.dialog=false;return;}if(id>=330&&id<340){s.demo_search_text.assign(utf16(items[id-330]));return;}switch(id){case 350:case 351:case 353:case 354:{auto r=s.hitrect(id);int n=id==353?5:3;int v=std::clamp(int(1LL*(x-r.x)*n/std::max(1,r.w)),0,n-1);if(id==350)s.technical_chip=v;else if(id==351)s.technical_step=v;else if(id==353)s.technical_rating=v+1;else s.technical_segment=v;break;}case 352:{auto r=s.hitrect(id);int v=std::clamp(int(3LL*(y-r.y)/std::max(1,r.h)),0,2);s.technical_number=std::clamp(s.technical_number+v-1,0,100);break;}case 300:case 301:case 302:s.demo_nav=id-300;break;case 303:s.demo_overlay=1;break;case 304:s.demo_overlay=2;break;case 305:s.demo_expand=!s.demo_expand;break;case 306:{int i=(y-s.hitrect(306).y)/std::max(1,s.dp(32));if(i==0){s.demo_tree_open=!s.demo_tree_open;s.demo_tree_selected=0;}else if(s.demo_tree_open&&i<4)s.demo_tree_selected=i;break;}case 307:start_edit(s,9,307,s.demo_search_text);break;case 308:case 309:{auto& d=s.demo_date;int step=id==308?-1:1;if((step<0&&d.year==1&&d.month==1)||(step>0&&d.year==9999&&d.month==12))break;d.month+=step;if(d.month<1){d.month=12;--d.year;}if(d.month>12){d.month=1;++d.year;}d.day=std::min(d.day,month_days(d.year,d.month));break;}case 310:{int day=date_hit(s.hitrect(310),s.demo_date,x,y);if(day>0)s.demo_date.day=day;break;}case 311:s.demo_minutes=!s.demo_minutes;break;case 312:{int v=time_hit(s.hitrect(312),{double(x),double(y)},s.demo_minutes);if(v>=0){if(s.demo_minutes)s.demo_time.minute=v;else s.demo_time.hour=s.demo_time.hour/12*12+v;}break;}case 313:s.demo_time.hour=(s.demo_time.hour+12)%24;break;case 314:s.demo_image.set_zoom(s.demo_image.zoom>=4?1:s.demo_image.zoom*2);break;case 315:case 318:s.demo_overlay=0;break;case 316:case 317:s.demo_nav=id-316;s.demo_overlay=0;break;case 1:s.dark=!s.dark;break;case 20:case 21:s.on=!s.on;break;case 22:s.check=!s.check;break;case 23:s.radio=!s.radio;break;case 24:slider(s,x);break;case 26:s.dialog=true;break;case 27:s.value=52;s.range_low=20;s.range_high=72;s.on=s.check=true;s.radio=false;break;case 30:s.family=(s.family+14)%15;break;case 31:s.family=(s.family+1)%15;break;case 40:{auto r=s.rect(12,152,316,180);int i=s.list.hit(y-r.y);if(i>=0)s.selected=i;break;}case 41:s.list.move(-s.list.row_height());break;case 42:s.list.move(s.list.row_height());break;case 50:s.dropdown=!s.dropdown;s.popup.close();break;case 51:{auto r=s.hitrect(51);int cols=s.palette_columns,rows=(20+cols-1)/cols;int i=std::clamp((y-r.y)*rows/std::max(1,r.h),0,rows-1)*cols+std::clamp((x-r.x)*cols/std::max(1,r.w),0,cols-1);if(i<20)s.color=i;break;}case 52:s.animate=!s.animate;break;case 60:case 61:case 62:s.choice=id-60;s.dropdown=false;break;case 70:s.dialog=false;break;case 80:memory(s);break;case 81:s.number=stepped_value(s.number,0,100,1,-1);break;case 82:s.number=stepped_value(s.number,0,100,1,1);break;case 93:s.curve_editor.remove();break;case 94:s.curve_editor={};break;
case 100:case 101:case 102:case 103:case 104:case 105:{start_edit(s,id-100,id,s.edits[id-100]);break;}
case 106:s.edits[0].undo();break;case 107:s.edits[0].redo();break;
case 120:case 121:case 122:case 123:case 124:case 125:case 127:{if(!s.platform||s.pending_service)break;const char* op=(id==120||id==121)?"storage-access":id==122?"clipboard-set":id==123?"clipboard-get":id==124?"theme":id==125?"haptic":"toast";s.service_op=id;s.pending_service=s.platform->request(op,id==120?"*/*":"",id==122?utf8(s.edits[0].text()):id==127?"NDKEngine Studio":"",(id==120||id==121)?1:0);if(!s.pending_service)s.service_status="Puente no disponible";break;}
case 126:if(!s.working&&s.tasks){auto handle=s.tasks->submit([](const std::atomic_bool& stop){for(int i=0;i<10&&!stop;++i)std::this_thread::sleep_for(std::chrono::milliseconds(50));},[&s](std::exception_ptr e,bool cancelled){s.working=false;s.service_status=e?"Error":cancelled?"Cancelado":"Tarea completada";s.logs.add(s.service_status);s.notice.show(s.service_status,nowms());s.dirty=true;});s.working=bool(handle);}break;
case 128:s.sections.toggle(0);break;case 129:s.sorting=!s.sorting;s.table.sort(0,s.sorting);break;case 130:case 131:case 132:s.table.toggle(id-130);break;default:break;}}
void edit_touch(Studio& s,int x,int y){switch(s.pressed){case 44: {auto r=s.rect(12,816,336,68);if(s.demo_split.drag(r,false,s.dp(8),x,s.dp(40),s.dp(40))){if(s.page==2&&!s.picker_active&&!s.dialog&&!s.dropdown&&s.buffer_width)s.damage.add(r,{0,0,s.buffer_width,s.viewport});else s.dirty=true;}return;}case 45: {double v=rotary_value_at(s.hitrect(45),{double(x),double(y)},s.dial_value);v=std::round(v*100)/100;if(v!=s.dial_value){s.dial_value=v;if(s.page==2&&!s.picker_active&&!s.dialog&&!s.dropdown&&s.buffer_width)s.damage.add(s.rect(12,930,336,162),{0,0,s.buffer_width,s.viewport});else s.dirty=true;}return;}case 90:s.color_editor.spectrum_at(s.hitrect(90),x,y);break;case 91:s.color_editor.hue_at(s.hitrect(91),x);break;case 92:s.curve_editor.move(curve_plot(s.hitrect(92),s.dp(12)),x,y);break;case 202:{auto r=s.hitrect(202);s.picker_list.drag_thumb(y-r.y-s.thumb_offset,r.h,s.dp(16));break;}case 43:{auto r=s.hitrect(43);s.list.drag_thumb(y-r.y-s.thumb_offset,r.h,s.dp(16));break;}default:return;}s.dirty=true;}
int32_t input(android_app* app,AInputEvent* ev){auto& s=*static_cast<Studio*>(app->userData);if(!s.ready||s.paused)return 0;s.input_us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();if(AInputEvent_getType(ev)==AINPUT_EVENT_TYPE_KEY){
 if(AKeyEvent_getKeyCode(ev)==AKEYCODE_BACK){
  const auto action=AKeyEvent_getAction(ev);
  if(action==AKEY_EVENT_ACTION_DOWN){s.back_owned=back_available(s);return s.back_owned?1:0;}
  if(action==AKEY_EVENT_ACTION_UP){
   const bool owned=s.back_owned||back_available(s);s.back_owned=false;
   if(!owned)return 0;
   if(!(AKeyEvent_getFlags(ev)&AKEY_EVENT_FLAG_CANCELED))handle_back(s);
   return 1;
  }
  return s.back_owned?1:0;
 }
 if(AKeyEvent_getAction(ev)==AKEY_EVENT_ACTION_UP){int key=AKeyEvent_getKeyCode(ev);if(key==AKEYCODE_TAB||key==AKEYCODE_DPAD_DOWN||key==AKEYCODE_DPAD_UP){if(s.count){int index=-1;for(int i=0;i<s.count;++i)if(s.hits[i].id==s.keyboard_focus)index=i;index=key==AKEYCODE_DPAD_UP?(index<=0?s.count-1:index-1):(index+1)%s.count;s.keyboard_focus=s.hits[index].id;auto r=s.hits[index].r;if(!s.dialog&&!s.dropdown){if(r.y<0)s.scroll=std::max(0,s.scroll+r.y);if(r.y+r.h>s.viewport)s.scroll=std::min(s.max_scroll(),s.scroll+r.y+r.h-s.viewport);}s.dirty=true;}return 1;}if((key==AKEYCODE_ENTER||key==AKEYCODE_DPAD_CENTER)&&s.keyboard_focus){auto r=s.hitrect(s.keyboard_focus);activate(s,s.keyboard_focus,r.x+r.w/2,r.y+r.h/2);s.dirty=true;return 1;}if((key==AKEYCODE_DPAD_LEFT||key==AKEYCODE_DPAD_RIGHT)&&s.keyboard_focus==24){s.value=stepped_value(s.value,0,100,1,key==AKEYCODE_DPAD_LEFT?-1:1);s.dirty=true;return 1;}}return 0;}if(AInputEvent_getType(ev)!=AINPUT_EVENT_TYPE_MOTION)return 0;int action=AMotionEvent_getAction(ev),type=action&AMOTION_EVENT_ACTION_MASK;size_t count=AMotionEvent_getPointerCount(ev);if(type==AMOTION_EVENT_ACTION_CANCEL){if(s.pressed==319){s.demo_image=s.initial_image;reset(s);s.dirty=true;return 1;}if(s.pressed==24||s.pressed==25){s.value=s.initial_value;s.range_low=s.initial_low;s.range_high=s.initial_high;}if(s.pressed==90||s.pressed==91)s.color_editor=s.initial_color;if(s.pressed==92)s.curve_editor=s.initial_curve;if(s.pressed==45){s.dial_value=s.initial_dial;s.damage.add(s.rect(12,930,336,162),{0,0,s.buffer_width,s.viewport});reset(s);return 1;}if(s.pressed==44){s.demo_split.set_ratio(s.initial_split);s.damage.add(s.rect(12,816,336,68),{0,0,s.buffer_width,s.viewport});reset(s);return 1;}reset(s);s.dirty=true;return 1;}if(type==AMOTION_EVENT_ACTION_DOWN&&count){int x=int(AMotionEvent_getX(ev,0)),y=int(AMotionEvent_getY(ev,0));s.pointer=AMotionEvent_getPointerId(ev,0);s.keyboard_focus=0;s.pressed=s.at(x,y);s.lastY=s.downY=y;s.downX=x;s.dragged=false;s.initial_value=s.value;s.initial_low=s.range_low;s.initial_high=s.range_high;if((s.dropdown||s.dialog)&&!s.pressed){s.dropdown=s.dialog=false;s.dirty=true;return 1;}if(s.pressed==25){int v=value_at(s,25,x);s.range_handle=std::abs(v-s.range_low)<=std::abs(v-s.range_high)?0:1;}if(s.pressed==24||s.pressed==25)slider(s,x);s.initial_color=s.color_editor;s.initial_curve=s.curve_editor;s.initial_split=s.demo_split.ratio();s.initial_dial=s.dial_value;if(s.pressed==319){s.initial_image=s.demo_image;s.image_last={double(x),double(y)};s.image_touch.down(s.pointer,319,s.image_last);return 1;}if(s.pressed==45)edit_touch(s,x,y);if(s.pressed==44)s.demo_split.begin_drag(s.rect(12,816,336,68),false,s.dp(8),x,s.dp(40),s.dp(40));
if(s.pressed==92){auto p=curve_plot(s.hitrect(92),s.dp(12));if(!s.curve_editor.select(p,x,y,s.dp(16)))s.curve_editor.add(p,x,y);}
if(s.pressed==43||s.pressed==202){auto r=s.hitrect(s.pressed);auto th=(s.pressed==43?s.list:s.picker_list).thumb(r.h,s.dp(16));int local=y-r.y;s.thumb_offset=local>=th.top&&local<th.top+th.height?local-th.top:th.height/2;}
if(s.pressed==90||s.pressed==91||(s.pressed==43||s.pressed==202))edit_touch(s,x,y);if(s.pressed!=44&&s.pressed!=45)s.dirty=true;return 1;}if(s.pressed==319){auto point=[&](size_t i){return FPoint{double(AMotionEvent_getX(ev,i)),double(AMotionEvent_getY(ev,i))};};size_t index=size_t((action&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);
 if(type==AMOTION_EVENT_ACTION_POINTER_DOWN&&index<count){for(size_t i=0;i<count;++i)if(i!=index)s.image_touch.move(AMotionEvent_getPointerId(ev,i),point(i));if(s.image_touch.down(AMotionEvent_getPointerId(ev,index),319,point(index)))s.pinch_base=s.demo_image.zoom;s.dragged=true;}
 if(type==AMOTION_EVENT_ACTION_MOVE){for(size_t i=0;i<count;++i)s.image_touch.move(AMotionEvent_getPointerId(ev,i),point(i));if(s.image_touch.pinching())s.demo_image.set_zoom(s.pinch_base*s.image_touch.zoom());else if(count==1){auto p=point(0);s.demo_image.pan(p.x-s.image_last.x,p.y-s.image_last.y);s.image_last=p;}s.damage.add(s.hitrect(319),{0,0,s.buffer_width,s.viewport});}
 if((type==AMOTION_EVENT_ACTION_POINTER_UP||type==AMOTION_EVENT_ACTION_UP)&&index<count){s.image_touch.up(AMotionEvent_getPointerId(ev,index));if(type==AMOTION_EVENT_ACTION_UP)reset(s);else for(size_t i=0;i<count;++i)if(i!=index){s.image_last=point(i);break;}}
 return 1;}if(s.pointer<0)return 1;for(size_t i=0;i<count;++i)if(AMotionEvent_getPointerId(ev,i)==s.pointer){int x=int(AMotionEvent_getX(ev,i)),y=int(AMotionEvent_getY(ev,i));if(type==AMOTION_EVENT_ACTION_MOVE){if(s.pressed==24||s.pressed==25)slider(s,x);else if(s.pressed==44||s.pressed==45||s.pressed==90||s.pressed==91||s.pressed==92||(s.pressed==43||s.pressed==202))edit_touch(s,x,y);else if(!s.picker_active&&!s.dialog&&!s.dropdown&&!s.demo_overlay&&s.pressed!=40){if(std::abs(y-s.downY)>s.dp(8))s.dragged=true;if(s.dragged){s.scroll=std::clamp(s.scroll+s.lastY-y,0,s.max_scroll());s.lastY=y;s.dirty=true;}}if(s.dropdown&&s.pressed>=60&&s.pressed<=62){int delta=(s.lastY-y)/std::max(1,s.dp(48));if(delta){s.popup.scroll(delta);s.lastY-=delta*s.dp(48);s.dragged=true;s.dirty=true;}}if(s.pressed==40||s.pressed==201){if(std::abs(y-s.downY)>s.dp(8))s.dragged=true;if(s.dragged){(s.pressed==40?s.list:s.picker_list).move(s.lastY-y);s.lastY=y;s.dirty=true;}}}if(type==AMOTION_EVENT_ACTION_UP||(type==AMOTION_EVENT_ACTION_POINTER_UP&&i==size_t((action&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT))){if(s.pressed==24||s.pressed==25)slider(s,x);else if(s.pressed==44||s.pressed==45||s.pressed==90||s.pressed==91||s.pressed==92||(s.pressed==43||s.pressed==202))edit_touch(s,x,y);else if(!s.dragged&&s.pressed==s.at(x,y))activate(s,s.pressed,x,y);bool was_split=s.pressed==44||s.pressed==45;reset(s);if(!was_split)s.dirty=true;}break;}return 1;}
}
void android_main(android_app* app){AndroidText font(app->activity->vm);Studio s{};AndroidPlatform platform(app->activity,app->looper);TaskManager tasks([app]{ALooper_wake(app->looper);});s.platform=&platform;s.tasks=&tasks;s.demo_search_text.reset(u"Engine");s.edits[0].reset(u"spectrum95654/NDKEngine");s.edits[1].reset(u"Mensaje de commit\nMejoras del motor");s.edits[4].reset(u"100");s.edits[5].reset(u"/storage/emulated/0/NDKEngine");s.table.rows={{"main.cpp","M"},{"ui.hpp","A"},{"old.hpp","D"}};s.table.reset();s.sections.groups={{"Repositorio",{"NDKEngine · main"},false}};s.logs.add("Studio iniciado");for(unsigned i=0;i<12;++i)s.history.add(1000*i,samples[i]);s.app=app;s.font=&font;s.font_scale=font.font_scale(app->activity->clazz);s.load();{std::ifstream f(s.settings()+".folder");std::getline(f,s.picker_last);}app->userData=&s;app->onAppCmd=command;app->onInputEvent=input;for(;;){if(app->destroyRequested)return;tasks.drain();for(auto& reply:platform.drain()){if(reply.id==s.pending_edit){int index=s.edit_index;s.pending_edit=0;s.edit_index=-1;s.edit_visible=0;s.edit_hit=0;if(reply.status<0)s.notice.show(reply.value.empty()?"Edición no disponible":reply.value,nowms());if(reply.status==1){if(index>=0&&index<6&&s.edits[index].kind()!=EditKind::ReadOnly){if(!s.edits[index].assign(utf16(reply.value)))s.notice.show("Texto inválido",nowms());}else if(index==9){s.demo_search_text.assign(utf16(reply.value));}else if(s.picker_active&&index==6&&!reply.value.empty()){try{s.picker.mkdir(reply.value);s.picker_menu=PickerMenu::None;picker_scan(s,s.picker.current);}catch(const std::exception& e){s.picker_status=e.what();}}else if(s.picker_active&&index==8){s.picker.search=reply.value;picker_scan(s,s.picker.current);}else if(s.picker_active&&index==7){auto ext=reply.value;if(ext.empty()||ext=="*")ext.clear();else if(ext.front()!='.')ext="."+ext;if(ext.find_first_of("/\\")!=std::string::npos)s.picker_status="Extensión inválida";else{s.picker.extension=ext;picker_scan(s,s.picker.current);}}}s.dirty=true;}else if(reply.id==s.edit_poll){s.edit_poll=0;if(s.pending_edit&&reply.status==1&&!reply.value.empty()&&!s.picker_active){int bottom=std::atoi(reply.value.c_str());if(bottom>0&&bottom<=s.viewport){s.edit_visible=bottom;auto r=s.hitrect(s.edit_hit);if(r.y+r.h>bottom-s.dp(8)){int next=std::min(s.max_scroll(),s.scroll+r.y+r.h-bottom+s.dp(8));if(next!=s.scroll){s.scroll=next;s.dirty=true;}}}}}else if(reply.id==s.pending_service){s.pending_service=0;if(reply.status==1){if(s.service_op==120||s.service_op==121){picker_open(s,reply.value,s.service_op==121);s.service_status="Almacenamiento autorizado";}else if(s.service_op==123){s.service_status=s.edits[0].assign(utf16(reply.value))?"Texto pegado":"Texto rechazado";}else if(s.service_op==124){s.dark=reply.value=="dark";s.service_status="Tema aplicado";}else s.service_status=(s.service_op==120||s.service_op==121)?reply.value:"Operación completada";}else s.service_status=reply.status==0?"Cancelado":reply.value.empty()?"Operación fallida":reply.value;s.logs.add(s.service_op==120||s.service_op==121?"Selector terminado":s.service_status);s.dirty=true;}}if(!s.notice.text.empty()&&!s.notice.visible(nowms())){s.notice.text.clear();s.dirty=true;}if(s.pending_edit&&!s.paused&&!s.edit_poll&&nowms()>=s.edit_next){auto r=s.hitrect(s.edit_hit);if(r.w>0&&r.h>0)s.edit_poll=platform.update_editor(r);s.edit_next=nowms()+150;}auto loading=s.rect(0,472+s.content-H,360,60);bool anim=s.animate&&s.page==3&&s.focused&&s.ready&&!s.paused&&!s.dialog&&!s.dropdown&&loading.y<s.viewport&&loading.y+loading.h>0;bool needs=(s.dirty||anim||!s.damage.empty())&&s.ready&&!s.paused; if(s.frame_scheduler.consume()&&needs)draw(s);else if(s.frame_scheduler.request(needs))AChoreographer_postFrameCallback(AChoreographer_getInstance(),[](long,void* data){static_cast<Studio*>(data)->frame_scheduler.signal();},&s);android_poll_source* source=nullptr;auto wait_start=nowms();int wait=anim?34:!s.notice.text.empty()?int(s.notice.until>wait_start?std::min<std::uint64_t>(3000,s.notice.until-wait_start):0):-1;if(s.pending_edit&&!s.paused){auto next=nowms();int poll=s.edit_next>next?int(s.edit_next-next):25;wait=wait<0?poll:std::min(wait,poll);}auto cpu_start=std::clock();int result=ALooper_pollOnce(wait,nullptr,nullptr,reinterpret_cast<void**>(&source));auto elapsed=nowms()-wait_start;auto cpu_end=std::clock();if(!anim&&elapsed>=1000&&cpu_start!=std::clock_t(-1)&&cpu_end>=cpu_start){s.idle_ms=elapsed;s.idle_cpu=100000.*double(cpu_end-cpu_start)/CLOCKS_PER_SEC/elapsed;}if(result>=0&&source)source->process(app,source);if(result==ALOOPER_POLL_ERROR){ANativeActivity_finish(app->activity);return;}}}
