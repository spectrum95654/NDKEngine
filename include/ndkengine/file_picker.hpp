#pragma once
#include <filesystem>
#include <vector>
#include <algorithm>
#include <atomic>
#include <stdexcept>
#include <string>
#include <cctype>
namespace ndke {
// Path-based picker for explicitly authorized storage. No SAF or hidden APIs.
namespace fs = std::filesystem;
enum class FileSort {Name, Date, Size};
struct FileEntry {fs::path path;std::string name;bool directory;std::uintmax_t size;fs::file_time_type date;};
struct FilePicker {
 fs::path root,current;bool folders=false,show_hidden=false;std::string extension,search;FileSort sort=FileSort::Name;bool ascending=true;std::vector<FileEntry> entries;
 static std::string lower(std::string s){for(auto& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
 bool contains(const fs::path& p)const {if(root.empty()||!root.is_absolute()||!p.is_absolute())return false;auto a=root.begin(),b=p.begin();for(;a!=root.end();++a,++b)if(b==p.end()||*a!=*b)return false;auto rel=p.lexically_relative(root);auto i=rel.begin();if(i!=rel.end()&&lower(i->string())=="android"&&++i!=rel.end()&&(lower(i->string())=="data"||lower(i->string())=="obb"))return false;return true;}
 fs::path checked(const fs::path& p)const {auto abs=p.lexically_normal();if(!contains(abs))throw std::runtime_error("Ruta fuera del almacenamiento permitido");auto q=root;for(const auto& part:abs.lexically_relative(root)){if(part==".")continue;q/=part;if(fs::is_symlink(fs::symlink_status(q)))throw std::runtime_error("Enlace simbólico no permitido");}auto canonical=fs::canonical(abs);if(!contains(canonical))throw std::runtime_error("Ruta fuera del almacenamiento permitido");return canonical;}
 void open(const fs::path& base,const fs::path& initial,bool directory){root=fs::canonical(base);folders=directory;current=root;entries.clear();if(!initial.empty())try{auto p=checked(initial);if(fs::is_directory(p))current=p;}catch(const std::exception&){} }
 bool matches(const fs::path& p)const {return extension.empty()||lower(p.extension().string())==lower(extension);}
 void order(){std::sort(entries.begin(),entries.end(),[&](const auto& a,const auto& b){if(a.directory!=b.directory)return a.directory;int cmp=0;if(sort==FileSort::Date)cmp=a.date<b.date?-1:a.date>b.date?1:0;if(sort==FileSort::Size)cmp=a.size<b.size?-1:a.size>b.size?1:0;if(!cmp){auto x=lower(a.name),y=lower(b.name);cmp=x<y?-1:x>y?1:a.name<b.name?-1:a.name>b.name?1:0;}return ascending?cmp<0:cmp>0;});}
 void scan(const fs::path& p,const std::atomic_bool* stop=nullptr){auto dir=checked(p);if(!fs::is_directory(dir))throw std::runtime_error("No es una carpeta");std::vector<FileEntry> out;for(const auto& item:fs::directory_iterator(dir)){if(stop&&*stop)return;auto path=item.path();if(!contains(path))continue;auto name=path.filename().string();if(!show_hidden&&!name.empty()&&name.front()=='.')continue;std::error_code ec;auto st=item.symlink_status(ec);if(ec||fs::is_symlink(st))continue;bool d=fs::is_directory(st);if(!d&&(!fs::is_regular_file(st)||folders||!matches(path)))continue;if(!search.empty()&&lower(name).find(lower(search))==std::string::npos)continue;auto bytes=d?0:item.file_size(ec);if(ec)bytes=0;ec.clear();auto date=item.last_write_time(ec);if(ec)date={};if(out.size()>=50000)throw std::runtime_error("Carpeta demasiado grande (límite 50000 elementos)");out.push_back({path,path.filename().string(),d,bytes,date});}current=dir;entries=std::move(out);order();}
 fs::path select(const fs::path& p)const {auto q=checked(p);if(folders?!fs::is_directory(q):(!fs::is_regular_file(q)||!matches(q)))throw std::runtime_error("Selección inválida");return q;}
 fs::path mkdir(std::string name)const {if(name.empty()||name=="."||name==".."||name.find_first_of("/\\\0",0,3)!=std::string::npos||std::any_of(name.begin(),name.end(),[](unsigned char c){return c<32;}))throw std::runtime_error("Nombre de carpeta inválido");auto p=checked(current)/name;if(!contains(p)||!fs::create_directory(p))throw std::runtime_error("No se pudo crear la carpeta (puede existir)");return p;}
};
}
