#pragma once
#include "catalog_controls.hpp"
namespace ndke {
struct TextRun {Rect bounds; std::string_view text; int size=14; Pixel color=0;};
void paint_rich_text(UI&,const TextRun*,int) noexcept;
void paint_chips(UI&,Rect,const std::string_view*,int,int selected) noexcept;
void paint_steps(Graphics&,UI&,Theme,Rect,const std::string_view*,int,int) noexcept;
void paint_timeline(Graphics&,UI&,Theme,Rect,const std::string_view*,int,int) noexcept;
void paint_number_picker(UI&,Rect,int,int,int) noexcept;
void paint_rating(Graphics&,Rect,int,int,Pixel,Pixel) noexcept;
struct PlotPoint {double x,y;};
enum class PlotStyle {Scatter,Polar,Radar,Histogram,Waterfall};
void paint_plot(Graphics&,Theme,Rect,const PlotPoint*,int,PlotStyle,double low,double high) noexcept;
struct DiagramNode {Rect bounds;std::string_view label;};
struct DiagramEdge {int from,to;};
void paint_diagram(Graphics&,UI&,Theme,const DiagramNode*,int,const DiagramEdge*,int) noexcept;
void paint_ruler(Graphics&,UI&,Theme,Rect,double start,double step,int divisions) noexcept;
Rect minimap_view(Rect map,Rect world,Rect viewport) noexcept;
int nearest_handle(const FPoint*,int,FPoint,double radius) noexcept;
bool move_gradient_stop(GradientStop*,int,int,double) noexcept;
void paint_path_editor(Graphics&,Theme,const FPoint*,int,int) noexcept;
// Host owns page content; navigation and range reuse UI::tabs and UI::range.
struct CarouselModel {int page=0;bool move(int delta,int count) noexcept;};
}
