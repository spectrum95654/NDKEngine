#pragma once
#include "graphics.hpp"
#include "models/detail/GDIIconCache.hpp"
namespace ndke {
enum class Glyph { System, Memory, Graphics, Report, Refresh, Save, Search, Filter, Copy, Paste, Add, Remove, Delete, Edit, Folder, FolderOpen, File, FileAdd, Wifi, Bluetooth, Ethernet, Usb, Drive, Mouse, BarChart, HistoryChart, CurveEditor, Activity, Temperature, Warning, Error, Success, Pause, Lock, Unlock, Terminal, Tree, Archive, Package, CodeFile, ImageFile, VideoFile, AudioFile, TableFile, PdfFile, FolderAdd, Home, Sort, ChevronRight, Count, Monitor=System, Ram=Memory };
enum class ListGlyph { Refresh, Sun, Moon, Close, FolderMinus, Drive, Eye, EyeOff, Down, Up, Check, Square, Circle, CircleCheck, Partial, Stop, Info, Count };
using IconFamily=gdi_engine::detail::IconFamily;
using IconKey=gdi_engine::detail::IconKey;
class IconWorkspace {
    using Cache=gdi_engine::detail::IconCache<IconKey,32>;
    Cache cache_; std::uint64_t hits_=0,misses_=0;
public:
    explicit IconWorkspace(std::size_t budget=Cache::default_budget) noexcept:cache_(budget){}
    void clear() noexcept{cache_.clear();hits_=misses_=0;}
    void set_budget(std::size_t b) noexcept{cache_.set_budget(b);}
    std::size_t bytes() const noexcept{return cache_.bytes();}
    std::uint64_t hits() const noexcept{return hits_;}
    std::uint64_t misses() const noexcept{return misses_;}
    // Top-left position, not centre. Valid family variant and sizes 1..256.
    void draw(Graphics&,int x,int y,int size,IconKey,Pixel ink) noexcept;
    void draw(Graphics& g,int x,int y,int size,Glyph glyph,Pixel ink) noexcept{draw(g,x,y,size,{IconFamily::Basic,unsigned(glyph)},ink);}
    void draw(Graphics& g,int x,int y,int size,ListGlyph glyph,Pixel ink) noexcept{draw(g,x,y,size,{IconFamily::List,unsigned(glyph)},ink);}
};
}
