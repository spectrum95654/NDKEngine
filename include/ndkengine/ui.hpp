#pragma once
#include "graphics.hpp"
#include "text.hpp"
#include "display.hpp"
#include "icons.hpp"
#include "models/GDILayout.hpp"
#include "models/GDIProgressModel.hpp"
#include "models/GDILoadingModel.hpp"
#include "models/GDIColorModel.hpp"
#include <string_view>
namespace ndke {
struct Theme { Pixel background,surface,border,text,muted,accent,selected,disabled; };
constexpr Theme light_theme() noexcept{return {rgba(255,255,255),rgba(248,249,250),rgba(220,225,230),rgba(35,35,35),rgba(100,108,118),rgba(0,113,197),rgba(232,242,251),rgba(247,247,247)};}
constexpr Theme dark_theme() noexcept{return {rgba(27,29,32),rgba(37,40,44),rgba(64,70,77),rgba(241,242,244),rgba(169,177,185),rgba(81,168,237),rgba(38,67,91),rgba(32,34,37)};}
struct Metrics { int control=40,radius=8,icon=20,text=14,title=18,gap=8,border=1,focus=2,touch=48,check=20,slider_thumb=16,slider_track=4; };
inline constexpr Metrics touch_metrics{};
struct ControlState {bool selected=false,pressed=false,disabled=false,focused=false;};
using ProgressModel=gdi_engine::ProgressModel;
using LoadingStyle=gdi_engine::LoadingStyle;
class UI {
    Graphics& g_;IconWorkspace& icons_;Theme t_;float scale_;TextService* text_;float font_scale_;
    int px(int n)const noexcept;
    Pixel status(gdi_engine::ProgressStatus)const noexcept;
public:
    UI(Graphics& g,IconWorkspace& icons,Theme t,float scale=1,TextService* text=nullptr,float font_scale=1) noexcept:g_(g),icons_(icons),t_(t),scale_(scale),text_(text),font_scale_(font_scale){}
    void label(Rect,std::string_view,int size=14,bool centered=false,Pixel color=0) noexcept;
    void panel(Rect,int radius=8) noexcept;
    void button(Rect,std::string_view,ControlState={},Glyph=Glyph::Count) noexcept;
    void toggle(Rect,bool on,ControlState={}) noexcept;
    void check(Rect,bool on,bool partial=false,ControlState={}) noexcept;
    void radio(Rect,bool on,ControlState={}) noexcept;
    void slider(Rect,int value,int low=0,int high=100,ControlState={}) noexcept;
    int slider_value(Rect,int x,int low=0,int high=100) const noexcept;
    void range(Rect,int a,int b,int low=0,int high=100) noexcept;
    void progress(Rect,const ProgressModel&,unsigned phase=0) noexcept;
    void loading(Rect,LoadingStyle,unsigned phase) noexcept;
    void dropdown(Rect,std::string_view,bool open,ControlState={}) noexcept;
    void list(Rect,const std::string_view*,int count,int first,int selected,int row_height) noexcept;
    void grid(Rect,const std::string_view*,int rows,int cols,int selected=-1) noexcept;
    void tabs(Rect,const std::string_view*,int count,int active) noexcept;
    void palette(Rect,const Pixel*,int count,int columns,int selected) noexcept;
    void scrollbar(Rect,int first,int visible,int total) noexcept;
    void graph(Rect,const int*,int count,int low,int high,bool bars=false) noexcept;
    void notice(Rect,std::string_view,int kind) noexcept;
    void dialog(Rect,std::string_view,std::string_view) noexcept;
    void field(Rect,std::string_view,ControlState={}) noexcept;
    void edit_field(Rect,std::string_view,ControlState={},Glyph=Glyph::Count,bool multiline=false) noexcept;
};
}
