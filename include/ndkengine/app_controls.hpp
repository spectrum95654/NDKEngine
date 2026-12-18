#pragma once
#include "app_models.hpp"
#include "advanced.hpp"
#include "models/GDIHistory.hpp"
namespace ndke {
void paint_textbox(UI&,Rect,const TextEditModel&,std::string_view placeholder={},ControlState={});
void paint_table(UI&,Rect,const DataTable&,int first,int row_height,const std::vector<std::string>& headers);
void paint_history(Graphics&,Theme,Rect,const gdi_engine::TemperatureSeries&,std::uint64_t now,std::uint32_t span,unsigned max_value);
}
