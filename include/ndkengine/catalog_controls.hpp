#pragma once
#include "ui.hpp"
#include "advanced.hpp"
#include "layers.hpp"
#include <array>
#include <string_view>
namespace ndke {
struct NavItem {std::string_view label;Glyph icon=Glyph::Count;bool enabled=true;};
// Common geometry for hit-testing and painting; item index -1 means no selection.
Rect navigation_item(Rect,int count,int index,bool horizontal) noexcept;
int navigation_hit(Rect,int count,int x,int y,bool horizontal) noexcept;
void paint_navigation(UI&,Rect,const NavItem*,int count,int selected,bool horizontal) noexcept;
Rect drawer_bounds(Rect work,int width,bool right=false) noexcept;
Rect sheet_bounds(Rect work,int height) noexcept;
void paint_overlay(Graphics&,Theme,Rect work,Rect panel,unsigned scrim=100) noexcept;
// Accordion uses existing expandable model in the host; sections supply pixel heights.
struct AccordionSection {std::string_view label;int content_height;bool expanded;};
Rect accordion_header(Rect,const AccordionSection*,int count,int index,int row_height) noexcept;
int accordion_hit(Rect,const AccordionSection*,int count,int row_height,int x,int y) noexcept;
void paint_accordion(UI&,Rect,const AccordionSection*,int count,int row_height) noexcept;
// Pre-flattened visible tree from host. VirtualList requests only visible rows.
struct TreeRow {std::string_view label;int depth;bool expandable=false,expanded=false;};
// Valid preorder depths, output indexes of visible rows. Returns -1 on invalid/capacity.
int visible_tree_rows(const TreeRow*,int count,int* indexes,int capacity) noexcept;
void paint_tree(UI&,Rect,const VirtualList&,const TreeRow*,int count,int selected,int indent) noexcept;
void paint_code(UI&,Rect,const VirtualList&,RowProvider,void*,int selected,int gutter) noexcept;
int search_matches(std::string_view needle,const std::string_view*,int count,int* results,int capacity) noexcept;
void paint_search_results(UI&,Rect,const std::string_view*,const int*,int count,int selected,int row_height) noexcept;
struct Date {int year=2026,month=1,day=1;};
int month_days(int year,int month) noexcept;
int month_offset(int year,int month) noexcept; // Monday=0
Rect date_cell(Rect,Date month,int day) noexcept;
int date_hit(Rect,Date month,int x,int y) noexcept;
void paint_calendar(UI&,Rect,Date) noexcept;
struct TimeValue {int hour=0,minute=0;};
int time_hit(Rect,FPoint,bool minutes) noexcept; // returns -1 outside dial, hour 0..11 or minute 0..59
void paint_clock(Graphics&,UI&,Theme,Rect,TimeValue,bool minutes) noexcept;
struct ImageViewport {double zoom=1,offset_x=0,offset_y=0;void set_zoom(double)noexcept;void pan(double,double)noexcept;Transform2D transform(Rect,ImageView)const noexcept;};
void paint_image_view(Surface,Rect,ImageView,const ImageViewport&,ImageFilter=ImageFilter::Bilinear) noexcept;
void paint_pie(Graphics&,Rect,const double*,const Pixel*,int count) noexcept;
}
