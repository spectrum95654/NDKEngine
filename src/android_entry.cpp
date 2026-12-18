#include "ndkengine/android_platform.hpp"
// native_app_glue retains its normal lifecycle implementation under a private name.
extern "C" void ndke_glue_onCreate(ANativeActivity*,void*,size_t);
extern "C" __attribute__((visibility("default"))) void ANativeActivity_onCreate(ANativeActivity* a,void* saved,size_t size){
 bool ready=ndke::attach_android_platform(a);
 ndke_glue_onCreate(a,saved,size);
 if(ready)ndke::hook_android_platform(a);
}
