#include "ndkengine/file_picker.hpp"
#include <cassert>
#include <fstream>
#include <chrono>
#include <iostream>
using namespace ndke;
int main(){
 auto base=fs::temp_directory_path()/ ("ndke-picker-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));fs::create_directory(base);
 struct Cleanup{fs::path p;~Cleanup(){std::error_code ec;fs::remove_all(p,ec);}} cleanup{base};
 auto root=base/"shared";fs::create_directories(root/"Download");fs::create_directories(root/"Android"/"data");fs::create_directories(root/"Android"/"obb");fs::create_directory(base/"outside");fs::create_directory_symlink(base/"outside",root/"link");
 std::ofstream(root/"Download"/"a.ZIP")<<"1";std::ofstream(root/"Download"/"b.zip")<<"1234";std::ofstream(root/"Download"/"x.txt")<<"text";fs::create_directory(root/"Download"/"sub");fs::create_symlink(root/"Download"/"a.ZIP",root/"Download"/"alias.zip");
 auto now=fs::file_time_type::clock::now();fs::last_write_time(root/"Download"/"a.ZIP",now-std::chrono::hours(1));fs::last_write_time(root/"Download"/"b.zip",now);
 FilePicker p;p.open(root,root/"Download",false);assert(p.current==root/"Download");p.scan(p.current);assert(p.entries.size()==4);assert(p.entries[0].directory);
 p.extension=".zip";p.scan(p.current);assert(p.entries.size()==3);assert(p.entries[1].name=="a.ZIP");assert(p.entries[2].name=="b.zip");p.sort=FileSort::Size;p.ascending=false;p.order();assert(p.entries[0].directory&&p.entries[1].name=="b.zip");p.sort=FileSort::Date;p.order();assert(p.entries[1].name=="b.zip");assert(p.select(p.entries[1].path)==root/"Download"/"b.zip");
 auto reject=[&](auto f){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}assert(rejected);};reject([&]{p.select(root/"Download"/"x.txt");});reject([&]{p.scan(base/"outside");});reject([&]{p.scan(root/"link");});reject([&]{p.scan(root/"Android"/"data");});reject([&]{p.mkdir("../bad");});reject([&]{p.mkdir("a/b");});reject([&]{p.mkdir("sub");});
 assert(p.mkdir("new folder")==root/"Download"/"new folder");p.folders=true;p.scan(p.current);assert(p.entries.size()==2);assert(p.select(p.current)==p.current);reject([&]{p.select(root/"Download"/"b.zip");});
 p.scan(root/"Android");assert(p.entries.empty());p.open(root,base/"outside",true);assert(p.current==root);p.scan(root);assert(p.entries.size()==2);
 p.open(root,root/"Download",false);p.extension.clear();std::ofstream(root/"Download"/".hidden")<<"secret";p.scan(p.current);assert(std::none_of(p.entries.begin(),p.entries.end(),[](const auto& e){return e.name==".hidden";}));p.show_hidden=true;p.scan(p.current);assert(std::any_of(p.entries.begin(),p.entries.end(),[](const auto& e){return e.name==".hidden";}));p.search="A.ZIP";p.scan(p.current);assert(p.entries.size()==1&&p.entries[0].name=="a.ZIP");p.search.clear();p.scan(root);
 std::atomic_bool stop{true};p.scan(root/"Download",&stop);assert(p.current==root);std::cout<<"file picker tests passed\n";
}
