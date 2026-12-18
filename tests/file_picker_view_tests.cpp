#include "ndkengine/file_picker_view.hpp"
#include <cassert>
#include <iostream>
#include <vector>
using namespace ndke;
int main(){
 FileEntry e{"a.ZIP","a.ZIP",false,1024,{}};assert(file_icon(e,true).glyph==Glyph::Archive);e.path="x.apk";assert(file_icon(e,false).glyph==Glyph::Package);e.path="x.cpp";assert(file_icon(e,true).glyph==Glyph::CodeFile);e.path="x.png";assert(file_icon(e,true).glyph==Glyph::ImageFile);e.path="x.mp4";assert(file_icon(e,true).glyph==Glyph::VideoFile);e.path="x.mp3";assert(file_icon(e,true).glyph==Glyph::AudioFile);e.path="x.xlsx";assert(file_icon(e,true).glyph==Glyph::TableFile);e.path="x.pdf";assert(file_icon(e,true).glyph==Glyph::PdfFile);e.directory=true;assert(file_icon(e,true).glyph==Glyph::Folder);assert(file_size_label(1024)=="1.0 KiB");assert(file_size_label(0)=="0 B");assert(file_name_fit("áéíóú",30,10)=="áé…");assert(file_name_fit("abc",30,10)=="abc");
 FilePicker p;p.root="/storage";p.current="/storage/Download";
 assert(picker_back_action(p,PickerMenu::Sort,false)==PickerBack::CloseMenu);
 assert(picker_back_action(p,PickerMenu::Search,true)==PickerBack::CloseMenu);
 assert(picker_back_action(p,PickerMenu::None,true)==PickerBack::CancelScan);
 assert(picker_back_action(p,PickerMenu::None,false)==PickerBack::Parent);
 p.current=p.root;assert(picker_back_action(p,PickerMenu::None,false)==PickerBack::ClosePicker);
 assert(picker_back_action(FilePicker{},PickerMenu::None,true)==PickerBack::ClosePicker);
 p.current="/storage/Download";for(int i=0;i<1000;++i)p.entries.push_back({"a.zip","Archivo de prueba muy largo.zip",false,1024,fs::file_time_type::clock::now()});
 for(auto dims:{std::pair<int,int>{360,640},{320,500},{640,300}}){for(auto menu:{PickerMenu::None,PickerMenu::Locations,PickerMenu::Sort,PickerMenu::Search,PickerMenu::Filter,PickerMenu::NewFolder}){auto [w,h]=dims;std::vector<Pixel> storage(std::size_t(w)*h+2,0xabcdef12);Graphics g({storage.data()+1,w,h,w});IconWorkspace icons;VirtualList list;std::vector<std::pair<Rect,int>> hits;auto capture=[](void* ctx,Rect r,int id){static_cast<std::vector<std::pair<Rect,int>>*>(ctx)->push_back({r,id});};paint_file_picker(g,icons,dark_theme(),1,nullptr,1,{0,0,w,h},p,list,0,false,"1000 elementos",menu,0,0,capture,&hits);assert(storage.front()==0xabcdef12&&storage.back()==0xabcdef12);assert(icons.misses()>0);assert(list.visible().end<1000);assert(std::any_of(hits.begin(),hits.end(),[](const auto& x){return x.second==int(PickerAction::Select);}));for(const auto& [r,id]:hits){(void)id;assert(r.x>=0&&r.y>=0&&r.x+r.w<=w&&r.y+r.h<=h);}auto misses=icons.misses();paint_file_picker(g,icons,light_theme(),1,nullptr,1,{0,0,w,h},p,list,0,false,"",menu,0,0,nullptr,nullptr);assert(icons.hits()>0&&icons.misses()>=misses);}}
 std::cout<<"file picker view tests passed\n";
}
