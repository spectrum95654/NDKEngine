#pragma once
#include "ui.hpp"
#include "models/GDICurveModel.hpp"
#include "models/GDIListModel.hpp"
#include "models/GDIDropdownModel.hpp"
#include <cstddef>
namespace ndke {
// Host-owned, allocation-free fixed-row viewport. Only visible rows are requested.
class VirtualList {
    gdi_engine::ScrollModel scroll_;
    int count_=0,row_=1;
public:
    void range(int count,int row_height,int viewport) noexcept;
    int count() const noexcept {return count_;}
    int row_height() const noexcept {return row_;}
    int position() const noexcept {return scroll_.position();}
    int viewport() const noexcept {return scroll_.viewport();}
    bool move(int pixels) noexcept {return scroll_.move(pixels);}
    bool set(int pixels) noexcept {return scroll_.set(pixels);}
    gdi_engine::ListSpan visible() const noexcept;
    int hit(int local_y) const noexcept;
    gdi_engine::ScrollThumb thumb(int track,int minimum) const noexcept {return scroll_.thumb(track,minimum);}
    bool drag_thumb(int top,int track,int minimum) noexcept {return scroll_.drag(top,track,minimum);}
};
// Text view must remain valid until the next provider invocation.
using RowProvider=std::string_view(*)(void*,int) noexcept;
void paint_virtual_list(Graphics&,IconWorkspace&,Theme,float,TextService*,float,Rect,const VirtualList&,int selected,RowProvider,void*) noexcept;
void paint_scroll_thumb(Graphics&,Theme,Rect,const VirtualList&,int minimum) noexcept;
// GDIEngine color and curve models, with Android RGBA and touch geometry.
struct ColorEditor {
    gdi_engine::color_model::Hsv value{0,1,1};
    Pixel color() const noexcept;
    void set_rgb(Pixel) noexcept;
    bool set_hex(std::wstring_view) noexcept;
    void hue_at(Rect,int x) noexcept;
    void spectrum_at(Rect,int x,int y) noexcept;
};
void paint_color_editor(Graphics&,Rect spectrum,Rect hue,const ColorEditor&) noexcept;
gdi_engine::CurvePlot curve_plot(Rect,int inset) noexcept;
void paint_curve(Graphics&,Theme,Rect,const gdi_engine::ThermalCurve&,int selected,int inset) noexcept;
struct CurveEditor {
    gdi_engine::ThermalCurve curve{};
    int selected=-1;
    bool select(gdi_engine::CurvePlot,int x,int y,int radius) noexcept;
    bool move(gdi_engine::CurvePlot,int x,int y) noexcept;
    bool add(gdi_engine::CurvePlot,int x,int y) noexcept;
    bool remove() noexcept;
};
struct PopupItem {std::string_view text;bool enabled=true,checked=false;};
// Nonblocking in-window menu; the host owns items and dispatches selection.
struct PopupMenu {
    Rect bounds{};int row=0,first=0,rows=0,count=0,inset=0;
    bool open(Rect work,Rect anchor,int width,int row_height,int item_count,int padding=4,int max_rows=8) noexcept;
    void close() noexcept {*this={};}
    bool scroll(int delta) noexcept;
    Rect item_rect(int visible_index) const noexcept;
    int hit(int x,int y) const noexcept;
};
void paint_popup(UI&,const PopupMenu&,const PopupItem*,int selected=-1) noexcept;
}
