#pragma once
#include <android/native_activity.h>
#include <memory>
#include <android/looper.h>
#include <cstdint>
#include <string>
#include <vector>
#include <string_view>
#include "renderer.hpp"
namespace ndke {
struct PlatformResult {std::uint64_t id;int status;std::string value;}; // 1 success, 0 cancelled/denied, -1 failure, -2 unavailable
// Main-thread JNI dispatcher. Attach before starting native_app_glue.
struct AndroidPlatformState;
bool attach_android_platform(ANativeActivity*);
// Install after glue has initialized its callbacks.
void hook_android_platform(ANativeActivity*);
// Owner is the native event thread; replies wake its looper.
class AndroidPlatform {
 std::shared_ptr<AndroidPlatformState> state_;
public:
 AndroidPlatform(ANativeActivity*,ALooper*);~AndroidPlatform();AndroidPlatform(const AndroidPlatform&)=delete;AndroidPlatform& operator=(const AndroidPlatform&)=delete;
 bool ready()const;
 std::uint64_t request(std::string_view op,std::string_view arg={},std::string_view value={},int flags=0);
 std::vector<PlatformResult> drain();
 std::uint64_t dialog(std::string_view title,std::string_view message,bool confirm=false,bool dark=true){return request("dialog",title,message,(confirm?1:0)|(dark?256:0));}
 // An editor session returns the final value on dismissal; poll only during editing.
 std::uint64_t edit_inline(Rect r,std::string_view value,int flags,int text_px,int padding_px,int radius_px,int stroke_px){return request("edit-inline",std::to_string(r.x)+","+std::to_string(r.y)+","+std::to_string(r.w)+","+std::to_string(r.h)+","+std::to_string(text_px)+","+std::to_string(padding_px)+","+std::to_string(radius_px)+","+std::to_string(stroke_px),value,flags);}
 std::uint64_t update_editor(Rect r){return request("edit-poll",std::to_string(r.x)+","+std::to_string(r.y)+","+std::to_string(r.w)+","+std::to_string(r.h));}
 std::uint64_t close_editor(){return request("edit-close");}
 // Returns the shared-storage root if granted. For a denied request, optionally opens settings.
 std::uint64_t storage_access(bool ask=false){return request("storage-access",{},{},ask?1:0);}
 // Legacy SAF requests require callbacks and remain unavailable without app DEX.
 std::uint64_t pick_file(std::string_view mime="*/*"){return request("pick-file",mime);}
 std::uint64_t pick_folder(){return request("pick-folder");}
 std::uint64_t create_file(std::string_view mime,std::string_view name){return request("create-file",mime,name);}
 std::uint64_t list_children(std::string_view uri){return request("children",uri);}
 std::uint64_t read_file(std::string_view uri){return request("read",uri);}
 std::uint64_t write_file(std::string_view uri,std::string_view base64){return request("write",uri,base64);}
 std::uint64_t import_file(std::string_view uri){return request("import-file",uri);}
 std::uint64_t clipboard_get(){return request("clipboard-get");}
 std::uint64_t clipboard_set(std::string_view value){return request("clipboard-set",{},value);}
 std::uint64_t setting(std::string_view key,std::string_view fallback={}){return request("settings-get",key,fallback);}
 std::uint64_t set_setting(std::string_view key,std::string_view value){return request("settings-set",key,value);}
 std::uint64_t secure_get(std::string_view key){return request("secure-get",key);}
 std::uint64_t secure_set(std::string_view key,std::string_view value){return request("secure-set",key,value);}
 std::uint64_t secure_delete(std::string_view key){return request("secure-delete",key);}
 std::uint64_t app_settings(){return request("app-settings");}
 std::uint64_t permission(std::string_view name){return request("permission",name);}
 std::uint64_t notify(std::string_view title,std::string_view body,int id){return request("notify",title,body,id);}
 std::uint64_t open_url(std::string_view url){return request("open-url",url);}
 std::uint64_t share_text(std::string_view title,std::string_view value){return request("share",title,value);}
 std::uint64_t theme(){return request("theme");}
 std::uint64_t insets(){return request("insets");}
 std::uint64_t haptic(){return request("haptic");}
 std::uint64_t announce(std::string_view value){return request("announce",{},value);}

};
}
