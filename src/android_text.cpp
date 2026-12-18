#include "ndkengine/android_text.hpp"
#include "ndkengine/display.hpp"
#include <android/bitmap.h>
#include <algorithm>
#include <cmath>
#include <cstring>
namespace ndke {
namespace {
struct Frame{JNIEnv* e;bool ok;explicit Frame(JNIEnv* p):e(p),ok(p&&p->PushLocalFrame(32)==0){}~Frame(){if(e){if(e->ExceptionCheck())e->ExceptionClear();if(ok)e->PopLocalFrame(nullptr);}}};
constexpr std::size_t budget=512*1024;
}
AndroidText::AndroidText(JavaVM* v) noexcept : vm_(v) {
    if (!v) return;
    void* raw = nullptr;
    const jint status = v->GetEnv(&raw, JNI_VERSION_1_6);
    if (status == JNI_OK) {
        env_ = static_cast<JNIEnv*>(raw);
    } else if (status == JNI_EDETACHED) {
        attached_ = v->AttachCurrentThread(&env_, nullptr) == JNI_OK;
        if (!attached_) env_ = nullptr;
    }
}
AndroidText::~AndroidText(){clear();if(attached_)vm_->DetachCurrentThread();}
void AndroidText::clear()noexcept{std::vector<Entry>().swap(entries_);bytes_=0;hits_=misses_=0;}
float AndroidText::font_scale(jobject a)noexcept{
 Frame f(env_);if(!f.ok||!a)return 1;auto e=env_;auto c=e->GetObjectClass(a);auto m=e->GetMethodID(c,"getResources","()Landroid/content/res/Resources;");if(!m)return 1;auto r=e->CallObjectMethod(a,m);if(!r||e->ExceptionCheck())return 1;
 c=e->GetObjectClass(r);m=e->GetMethodID(c,"getConfiguration","()Landroid/content/res/Configuration;");if(!m)return 1;auto cfg=e->CallObjectMethod(r,m);if(!cfg||e->ExceptionCheck())return 1;
 auto field=e->GetFieldID(e->GetObjectClass(cfg),"fontScale","F");return field?e->GetFloatField(cfg,field):1.f;
}
bool AndroidText::raster(Entry& a){
 Frame f(env_);if(!f.ok)return false;auto e=env_;
 auto paint=e->FindClass("android/graphics/Paint");if(!paint)return false;
 auto ctor=e->GetMethodID(paint,"<init>","(I)V");auto size=e->GetMethodID(paint,"setTextSize","(F)V");auto measure=e->GetMethodID(paint,"measureText","(Ljava/lang/String;)F");auto ascent=e->GetMethodID(paint,"ascent","()F");auto descent=e->GetMethodID(paint,"descent","()F");if(e->ExceptionCheck()||!ctor||!size||!measure||!ascent||!descent)return false;
 auto p=e->NewObject(paint,ctor,3);if(!p||e->ExceptionCheck())return false;e->CallVoidMethod(p,size,float(a.px));
 auto u=utf16(a.text);auto str=e->NewString(reinterpret_cast<const jchar*>(u.data()),jsize(u.size()));if(!str||e->ExceptionCheck())return false;
 float adv=e->CallFloatMethod(p,measure,str),asc=e->CallFloatMethod(p,ascent),desc=e->CallFloatMethod(p,descent);if(e->ExceptionCheck()||!std::isfinite(adv)||!std::isfinite(asc)||!std::isfinite(desc))return false;
 // Shrink only the cached bitmap, not the font. Oversize runs are clipped.
 int visible=std::max(1,std::min(a.w,int(std::min(8192.f,std::ceil(std::max(0.f,adv)+4.f)))));
 auto bitmap=e->FindClass("android/graphics/Bitmap");auto cfg=e->FindClass("android/graphics/Bitmap$Config");if(!bitmap||!cfg||e->ExceptionCheck())return false;
 auto argb=e->GetStaticFieldID(cfg,"ARGB_8888","Landroid/graphics/Bitmap$Config;");auto create=e->GetStaticMethodID(bitmap,"createBitmap","(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;");if(!argb||!create||e->ExceptionCheck())return false;
 auto obj=e->CallStaticObjectMethod(bitmap,create,visible,a.h,e->GetStaticObjectField(cfg,argb));if(!obj||e->ExceptionCheck())return false;
 auto canvas=e->FindClass("android/graphics/Canvas");if(!canvas)return false;auto cc=e->GetMethodID(canvas,"<init>","(Landroid/graphics/Bitmap;)V");auto draw=e->GetMethodID(canvas,"drawText","(Ljava/lang/String;FFLandroid/graphics/Paint;)V");if(!cc||!draw||e->ExceptionCheck())return false;
 auto cv=e->NewObject(canvas,cc,obj);if(!cv||e->ExceptionCheck())return false;
 e->CallVoidMethod(cv,draw,str,0.f,(a.h-asc-desc)/2.f,p);if(e->ExceptionCheck())return false;
 AndroidBitmapInfo info{};if(AndroidBitmap_getInfo(e,obj,&info)!=ANDROID_BITMAP_RESULT_SUCCESS||info.format!=ANDROID_BITMAP_FORMAT_RGBA_8888||info.width!=unsigned(visible)||info.height!=unsigned(a.h))return false;
 a.ink_width=visible;a.offset=a.center?(a.w-visible)/2:0;a.mask.assign(std::size_t(visible)*a.h,0);void* pixels=nullptr;if(AndroidBitmap_lockPixels(e,obj,&pixels)!=ANDROID_BITMAP_RESULT_SUCCESS||!pixels)return false;
 auto data=static_cast<const std::uint8_t*>(pixels);
 for(int y=0;y<a.h;++y)for(int x=0;x<visible;++x)a.mask[std::size_t(y)*visible+x]=std::uint8_t((unsigned(data[std::size_t(y)*info.stride+4*x+3])*16+127)/255);
 AndroidBitmap_unlockPixels(e,obj);return true;
}
bool AndroidText::draw(Graphics& g,Rect r,std::string_view s,int px,bool center,Pixel ink)noexcept{
 if(!env_||s.empty()||r.w<1||r.h<1||px<1||px>256||r.w>4096||r.h>512||s.size()>2048||std::size_t(r.w)*r.h>budget)return false;
 try{for(auto& a:entries_)if(a.text==s&&a.px==px&&a.w==r.w&&a.h==r.h&&a.center==center){++hits_;g.mask(r.x+a.offset,r.y,a.ink_width,r.h,a.mask.data(),a.ink_width,ink);return true;}
 ++misses_;Entry a{std::string(s),px,r.w,r.h,center,0,0,{}};if(!raster(a))return false;
 auto cost=a.mask.size()+a.text.size()+sizeof(Entry);while(!entries_.empty()&&(bytes_+cost>budget||entries_.size()>=96)){auto& b=entries_.front();bytes_-=b.mask.size()+b.text.size()+sizeof(Entry);entries_.erase(entries_.begin());}
 g.mask(r.x+a.offset,r.y,a.ink_width,r.h,a.mask.data(),a.ink_width,ink);if(cost<=budget){entries_.push_back(std::move(a));bytes_+=cost;}return true;
 }catch(...){return false;}
}
}
