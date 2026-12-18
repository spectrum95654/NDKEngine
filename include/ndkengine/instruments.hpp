#pragma once
#include "ui.hpp"
namespace ndke {
// Allocation-free, caller-owned models; physical pixel coordinates.
// Gauge and rotary use the same 270-degree clockwise scale with a bottom gap.
// Values are normalized to [0,1]; NaN is treated as zero.
struct DialGeometry { FPoint center{}; double radius{},stroke{}; };
DialGeometry dial_geometry(Rect bounds) noexcept;
// Returns previous in the center/dead zone; the bottom gap holds the previous endpoint.
double rotary_value_at(Rect bounds,FPoint pointer,double previous) noexcept;
void paint_gauge(Graphics&,Theme,Rect,double value) noexcept;
void paint_rotary(Graphics&,Theme,Rect,double value) noexcept;
// Row-major intensity [0,255]; length must cover rows*columns.
// Draws only visible cells. No allocation; gap in physical pixels.
void paint_heatmap(Graphics&,Rect,const std::uint8_t* values,std::size_t length,
                  int rows,int columns,Pixel low,Pixel high,int gap=1) noexcept;
// Min/max envelope per output column preserves brief peaks when downsampling.
// Connects neighboring columns; finite values only; no allocation or retained data.
void paint_waveform(Graphics&,Rect,const float* samples,int count,float low,float high,Pixel ink) noexcept;
}
