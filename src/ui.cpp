#include "ndkengine/ui.hpp"
#include "ndkengine/models/GDIActionGeometry.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace ndke {
namespace { using namespace gdi_engine; constexpr double pi=3.141592653589793; Pixel contrast(Pixel c){return 299*(c&255u)+587*((c>>8)&255u)+114*((c>>16)&255u)>=145000?rgba(0,0,0):rgba(255,255,255);} }
int UI::px(int n)const noexcept{return std::max(1,int(std::lround(n*std::clamp(std::isfinite(scale_)?scale_:1.f,.25f,8.f))));}
Pixel UI::status(ProgressStatus s)const noexcept{switch(s){case ProgressStatus::Success:return rgba(36,138,78);case ProgressStatus::Error:return rgba(205,55,62);case ProgressStatus::Paused:case ProgressStatus::Warning:return rgba(178,118,20);default:return t_.accent;}}
void UI::label(Rect r,std::string_view s,int size,bool centered,Pixel c) noexcept {
    if(r.w<=0||r.h<=0||r.x>=g_.surface().width||r.y>=g_.surface().height||std::int64_t(r.x)+r.w<=0||std::int64_t(r.y)+r.h<=0)return;
    if(text_&&text_->draw(g_,r,s,std::max(1,int(std::lround(px(size)*std::clamp(font_scale_,.5f,3.f)))),centered,c?c:t_.text))return;
    int k=std::max(1,px(size)/7);k=std::min(k,std::max(1,r.h/7));int max=r.w/(6*k);if(max<=0)return;
    s=s.substr(0,std::size_t(max));int w=int(s.size())*6*k;
    g_.basic().text(r.x+(centered?(r.w-w)/2:0),r.y+std::max(0,(r.h-7*k)/2),s,k,c?c:t_.text);
}
void UI::panel(Rect r,int radius) noexcept {g_.frame(r,px(radius),px(1),t_.surface,t_.border);}
void UI::button(Rect r,std::string_view text,ControlState s,Glyph glyph) noexcept {
    auto ink=s.disabled?t_.muted:t_.text;auto paper=s.disabled?t_.disabled:s.pressed?blend(t_.selected,t_.accent,3):s.selected?t_.selected:t_.surface;
    g_.frame(r,px(8),px(s.focused?2:1),paper,s.focused||s.selected?t_.accent:t_.border);
    int m=px(8),n=std::min({px(touch_metrics.icon),r.h-2*m,r.w/3});
    if(glyph!=Glyph::Count&&n>0){icons_.draw(g_,r.x+m,r.y+(r.h-n)/2,n,glyph,ink);label({r.x+2*m+n,r.y,r.w-3*m-n,r.h},text,14,false,ink);}
    else label({r.x+m,r.y,r.w-2*m,r.h},text,14,true,ink);
}
void UI::toggle(Rect r,bool on,ControlState s) noexcept {
    int h=std::min({r.h,r.w/2,px(24)}),w=std::min(r.w,px(40));if(h<4||w<h)return;int x=r.x+(r.w-w)/2,y=r.y+(r.h-h)/2;
    auto track=s.disabled?t_.disabled:on?t_.accent:t_.border;if(s.pressed&&!s.disabled)track=blend(track,t_.text,2);if(s.focused)g_.frame({x,y,w,h},h/2,px(2),track,t_.text);else g_.round({x,y,w,h},h/2,track);
    double rad=(h-2*px(3))/2.;g_.circle(x+(on?w-h/2.:h/2.),y+h/2.,rad,s.disabled?t_.muted:rgba(255,255,255));
}
void UI::check(Rect r,bool on,bool partial,ControlState s) noexcept {
    int n=std::min({r.w,r.h,px(touch_metrics.check)});if(n<4)return;int x=r.x+(r.w-n)/2,y=r.y+(r.h-n)/2;auto paper=s.disabled?t_.disabled:on||partial?t_.accent:t_.surface;
    if(s.pressed&&!s.disabled)paper=blend(paper,t_.text,2);g_.frame({x,y,n,n},px(4),px(s.focused?2:1),paper,s.focused?t_.text:on?t_.accent:t_.border);
    if(on||partial){auto ink=contrast(paper);if(partial)g_.line({x+n*.25,y+n*.5},{x+n*.75,y+n*.5},px(2),ink);else{g_.line({x+n*.22,y+n*.5},{x+n*.43,y+n*.72},px(2),ink);g_.line({x+n*.43,y+n*.72},{x+n*.8,y+n*.27},px(2),ink);}}
}
void UI::radio(Rect r,bool on,ControlState s) noexcept {int n=std::min({r.w,r.h,px(touch_metrics.check)});if(n<4)return;double x=r.x+r.w/2.,y=r.y+r.h/2.;g_.circle(x,y,n/2.,s.disabled?t_.muted:s.focused?t_.text:on?t_.accent:t_.border);g_.circle(x,y,n/2.-px(2),t_.surface);if(on)g_.circle(x,y,n/4.,s.disabled?t_.muted:t_.accent);}
void UI::slider(Rect r,int v,int low,int high,ControlState s) noexcept {
    int rad=std::min({px(touch_metrics.slider_thumb/2),r.h/2,r.w/4});if(rad<1)return;int l=r.x+rad,span=r.w-2*rad,y=r.y+r.h/2,t=std::max(2,px(4));int n=slider_offset(v,low,high,span);auto ink=s.disabled?t_.muted:t_.accent;
    g_.round({l,y-t/2,span,t},t/2,t_.border);g_.round({l,y-t/2,n,t},t/2,ink);if(s.focused&&!s.disabled)g_.circle(l+n,y,rad+px(2),t_.text);g_.circle(l+n,y,rad,s.pressed&&!s.disabled?blend(ink,t_.text,2):ink);
}
int UI::slider_value(Rect r,int x,int low,int high)const noexcept {int rad=std::min({px(touch_metrics.slider_thumb/2),r.h/2,r.w/4});return slider_value_at(x-r.x-rad,low,high,r.w-2*rad);}
void UI::range(Rect r,int a,int b,int low,int high) noexcept {if(a>b)std::swap(a,b);int rad=std::min({px(touch_metrics.slider_thumb/2),r.h/2,r.w/4});if(rad<1)return;int l=r.x+rad,w=r.w-2*rad,y=r.y+r.h/2,t=px(4),x1=slider_offset(a,low,high,w),x2=slider_offset(b,low,high,w);g_.round({l,y-t/2,w,t},t/2,t_.border);g_.round({l+x1,y-t/2,x2-x1,t},t/2,t_.accent);g_.circle(l+x1,y,rad,t_.accent);g_.circle(l+x2,y,rad,t_.accent);}
void UI::progress(Rect r,const ProgressModel& p,unsigned phase) noexcept {
    if(r.w<=0||r.h<=0)return;
    int value=p.percent();auto ink=status(p.options.status);bool ind=p.options.mode==ProgressMode::Indeterminate;unsigned seg=p.options.segment_count();
    if(p.options.shape==ProgressShape::Bar||p.options.shape==ProgressShape::Vertical){bool vert=p.options.shape==ProgressShape::Vertical;int extent=vert?r.h:r.w;int thick=p.options.thickness>0?px(p.options.thickness):(vert?r.w:r.h);thick=std::min(thick,vert?r.w:r.h);int rad=p.options.radius<0?thick/2:px(p.options.radius);if(p.options.radius==0)rad=0;
        Rect track=vert?Rect{r.x+(r.w-thick)/2,r.y,thick,r.h}:Rect{r.x,r.y+(r.h-thick)/2,r.w,thick};g_.round(track,rad,t_.border);
        auto span=ind?progress_span(extent,phase):ProgressSpan{0,slider_offset(value,0,100,extent)};
        for(unsigned i=0;i<seg;++i){int a=int(std::int64_t(extent)*i/seg),b=int(std::int64_t(extent)*(i+1)/seg);if(seg>1)b=std::max(a,b-px(2));a=std::max(a,span.start);b=std::min(b,span.end);if(b>a)g_.round(vert?Rect{track.x,r.y+r.h-b,thick,b-a}:Rect{r.x+a,track.y,b-a,thick},rad,ink);}
    }else{bool half=p.options.shape==ProgressShape::Semicircle;double width=px(p.options.thickness>0?p.options.thickness:5);double rad=std::min(r.w/2.,half?double(r.h):r.h/2.)-width/2-1;if(rad<=0)return;double x=r.x+r.w/2.,y=half?r.y+r.h-width/2:r.y+r.h/2.,start=half?180:-90,sweep=half?180:360;g_.arc(x,y,rad,start,sweep,width,t_.border);double active=ind?sweep*.25:sweep*value/100.,offset=ind?(half?sweep*.75*progress_semicircle_phase(phase)/750.:sweep*(phase%1000)/1000.):0.;g_.arc(x,y,rad,start+offset,active,width,ink);}
    if(p.options.show_label()&&!ind){char buf[8];std::snprintf(buf,sizeof(buf),"%d",value);Rect lr=r;if(p.options.shape==ProgressShape::Semicircle){lr.y+=r.h/2;lr.h-=r.h/2;}label(lr,buf,14,true,t_.text);}
}
void UI::loading(Rect r,LoadingStyle s,unsigned phase) noexcept {
    double x=r.x+r.w/2.,y=r.y+r.h/2.,rad=std::min(r.w,r.h)/2.-px(s.thickness)-2,w=px(s.thickness);if(rad<=0)return;double a=360.*(phase%1000)/1000.;switch(s.shape){case LoadingShape::Ring:g_.arc(x,y,rad,0,360,w,t_.border);g_.arc(x,y,rad,a,90,w,t_.accent);break;case LoadingShape::Arc:g_.arc(x,y,rad,a,120,w,t_.accent);break;case LoadingShape::DoubleArc:g_.arc(x,y,rad,a,85,w,t_.accent);g_.arc(x,y,rad,a+180,85,w,t_.accent);break;case LoadingShape::Pulse:g_.circle(x,y,rad*(.35+.65*std::abs(std::sin(a*pi/360))),t_.accent);break;case LoadingShape::Dots:case LoadingShape::Segments:for(int i=0;i<8;++i){double angle=i*pi/4,weight=(i+8-int(phase%1000*8/1000))%8;auto color=blend(t_.muted,t_.accent,unsigned(16-weight*2));if(s.shape==LoadingShape::Dots)g_.circle(x+rad*std::cos(angle),y+rad*std::sin(angle),w,color);else g_.arc(x,y,rad,i*45.,25,w,color);}break;}
}
void UI::dropdown(Rect r,std::string_view text,bool open,ControlState s) noexcept {button(r,"",s);int n=std::min(px(20),r.h);icons_.draw(g_,r.x+r.w-n-px(8),r.y+(r.h-n)/2,n,open?ListGlyph::Up:ListGlyph::Down,t_.muted);label({r.x+px(8),r.y,r.w-n-px(24),r.h},text);}
void UI::list(Rect r,const std::string_view* values,int count,int first,int selected,int rowh) noexcept {if(!values||rowh<=0||count<=0||r.w<=0||r.h<=0)return;panel(r);first=std::clamp(first,0,count-1);for(int i=0;i<r.h/rowh&&first+i<count;++i){Rect q{r.x+px(3),r.y+i*rowh,r.w-2*px(3),rowh};if(first+i==selected)g_.round(q,px(6),t_.selected);label({q.x+px(8),q.y,q.w-px(16),q.h},values[first+i]);}}
void UI::grid(Rect r,const std::string_view* values,int rows,int cols,int selected) noexcept {if(!values||rows<1||cols<1||rows>256||cols>256||r.w<=0||r.h<=0)return;panel(r);for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){int l=r.x+r.w*x/cols,t=r.y+r.h*y/rows;Rect q{l,t,r.x+r.w*(x+1)/cols-l,r.y+r.h*(y+1)/rows-t};if(y==selected)g_.basic().fill(q,t_.selected);g_.basic().fill({q.x,q.y,q.w,1},t_.border);g_.basic().fill({q.x,q.y,1,q.h},t_.border);label(q,values[y*cols+x],12,true);}}
void UI::tabs(Rect r,const std::string_view* values,int count,int active) noexcept {if(!values||count<=0||count>64)return;for(int i=0;i<count;++i){int x=r.x+r.w*i/count;button({x,r.y,r.x+r.w*(i+1)/count-x-px(2),r.h},values[i],{i==active});}}
void UI::palette(Rect r,const Pixel* colors,int count,int columns,int selected) noexcept {if(!colors||count<=0||count>256||columns<=0||columns>count)return;int rows=(count+columns-1)/columns;for(int i=0;i<count;++i){int x=i%columns,y=i/columns,l=r.x+r.w*x/columns,t=r.y+r.h*y/rows;Rect q{l,t,r.x+r.w*(x+1)/columns-l-px(3),r.y+r.h*(y+1)/rows-t-px(3)};g_.frame(q,px(5),px(i==selected?2:1),colors[i],i==selected?contrast(colors[i]):t_.border);if(i==selected)icons_.draw(g_,q.x+(q.w-px(18))/2,q.y+(q.h-px(18))/2,px(18),{IconFamily::Action,unsigned(action_geometry::ActionIcon::Check)},contrast(colors[i]));}}
void UI::scrollbar(Rect r,int first,int visible,int total) noexcept {if(total<=0||visible>=total||r.h<=0||r.w<=0)return;int h=std::max(px(12),slider_offset(std::max(1,visible),0,total,r.h));h=std::min(h,r.h);int y=slider_offset(first,0,total-std::max(1,visible),r.h-h);g_.round(r,r.w/2,t_.border);g_.round({r.x,r.y+y,r.w,h},r.w/2,t_.muted);}
void UI::graph(Rect r,const int* a,int count,int low,int high,bool bars) noexcept {if(!a||count<1||count>4096||r.w<=0||r.h<=0||low>=high)return;panel(r);int gap=px(5),w=r.w-2*gap,h=r.h-2*gap;if(w<1||h<1)return;for(int i=0;i<=4;++i)g_.basic().fill({r.x+gap,r.y+gap+h*i/4,w,1},t_.border);FPoint previous{};for(int i=0;i<count;++i){int x=r.x+gap+(count==1?w/2:int(std::int64_t(w)*i/(count-1))),y=r.y+gap+h-slider_offset(a[i],low,high,h);if(bars){int l=r.x+gap+int(std::int64_t(w)*i/count),right=r.x+gap+int(std::int64_t(w)*(i+1)/count);g_.round({l,y,std::max(1,right-l-px(2)),r.y+gap+h-y},px(2),t_.accent);}else if(i)g_.line(previous,{double(x),double(y)},px(2),t_.accent);previous={double(x),double(y)};}}
void UI::notice(Rect r,std::string_view text,int kind) noexcept {panel(r);int n=std::min(px(24),r.h);icons_.draw(g_,r.x+px(8),r.y+(r.h-n)/2,n,{IconFamily::Notice,unsigned(std::clamp(kind,0,4))},t_.accent);label({r.x+n+px(16),r.y,r.w-n-px(24),r.h},text);}
void UI::dialog(Rect r,std::string_view title,std::string_view body) noexcept {panel(r,12);label({r.x+px(10),r.y+px(6),r.w-px(20),px(32)},title,18);label({r.x+px(10),r.y+px(42),r.w-px(20),px(32)},body,14);}
void UI::field(Rect r,std::string_view value,ControlState s) noexcept {g_.frame(r,px(6),px(s.focused?2:1),s.disabled?t_.disabled:t_.surface,s.focused?t_.accent:t_.border);label({r.x+px(8),r.y,r.w-px(16),r.h},value);}
void UI::edit_field(Rect r,std::string_view value,ControlState s,Glyph glyph,bool multiline) noexcept {
    g_.frame(r,px(6),px(s.focused?2:1),s.disabled?t_.disabled:t_.surface,s.focused?t_.accent:t_.border);
    int margin=px(8),n=std::min({px(18),r.h-2*margin,r.w/3});Rect q{r.x+margin,r.y,r.w-2*margin,r.h};
    if(glyph!=Glyph::Count&&n>0){icons_.draw(g_,q.x,r.y+(r.h-n)/2,n,glyph,t_.muted);q.x+=n+margin;q.w-=n+margin;}
    if(!multiline){label(q,value,14,false,s.disabled?t_.muted:t_.text);return;}
    int line=std::max(1,px(20));q.y+=px(3);q.h=line;int rows=std::max(0,(r.h-px(6))/line);for(int i=0;i<rows&&!value.empty();++i){auto k=value.find('\n');auto part=value.substr(0,k);if(!part.empty()&&part.back()=='\r')part.remove_suffix(1);label(q,part);if(k==std::string_view::npos)break;value.remove_prefix(k+1);q.y+=line;}
}

}
