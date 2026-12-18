#pragma once
#include "file_picker.hpp"
#include "advanced.hpp"
namespace ndke {
// Reusable presentation. Host owns file permissions, asynchronous scans and text input.
enum class PickerAction : int { Up=200, List=201, Scroll=202, Sort=203, Direction=204, Filter=205, NewFolder=206, Cancel=207, Select=208, Home=209, Search=210, Refresh=211, Hidden=212, Root=213, Download=214, Documents=215, ByName=216, ByDate=217, BySize=218, Parent=219, OpenSearch=220, OpenFilter=221, OpenNewFolder=222 };
enum class PickerMenu { None, Locations, Sort, Search, Filter, NewFolder };
// Host-independent Back policy; the host executes navigation and cancellation.
enum class PickerBack { CloseMenu, CancelScan, Parent, ClosePicker };
inline PickerBack picker_back_action(const FilePicker& picker,PickerMenu menu,bool loading) {
    if(menu!=PickerMenu::None) return PickerBack::CloseMenu;
    if(picker.root.empty()||picker.current.empty()) return PickerBack::ClosePicker;
    if(loading) return PickerBack::CancelScan;
    if(picker.current!=picker.root && picker.contains(picker.current.parent_path())) return PickerBack::Parent;
    return PickerBack::ClosePicker;
}
struct FileIcon {Glyph glyph;Pixel ink;};
FileIcon file_icon(const FileEntry&,bool dark);
std::string file_size_label(std::uintmax_t);
std::string file_name_fit(std::string_view,int pixels,int text_pixels);
using PickerHit=void(*)(void*,Rect,int);
void paint_file_picker(Graphics&,IconWorkspace&,Theme,float,TextService*,float,Rect,const FilePicker&,VirtualList&,int selected,bool loading,std::string_view status,PickerMenu,int pressed,int focused,PickerHit,void*);
}
