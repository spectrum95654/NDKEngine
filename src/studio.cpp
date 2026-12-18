#include "ndkengine/renderer.hpp"
#include <android/configuration.h>
#include <android/input.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace ndke;
namespace {
struct Studio {
    android_app* app{};
    bool dirty=true, dark=true, focused=false, paused=false, ready=false;
    int value=52, pressed=0, pointer=-1, frames=0;
    // Rectangles are in window pixels; buttons[0]=theme, buttons[1]=slider.
    Rect buttons[2]{};
    int w=0,h=0;
};
void draw(Studio& s) {
    if(!s.ready||s.paused||!s.app->window)return;
    ANativeWindow_Buffer b{};
    if(ANativeWindow_lock(s.app->window,&b,nullptr)!=0) {
        __android_log_print(ANDROID_LOG_WARN,"NDKEngine","window lock failed");
        s.dirty=false; return;
    }
    const bool valid=b.format==WINDOW_FORMAT_RGBA_8888&&Surface{static_cast<Pixel*>(b.bits),b.width,b.height,b.stride}.valid();
    if(valid){
        s.w=b.width;s.h=b.height;
        Renderer r({static_cast<Pixel*>(b.bits),b.width,b.height,b.stride});
        Pixel bg=s.dark?rgba(18,22,30):rgba(242,245,249);
        Pixel panel=s.dark?rgba(31,39,52):rgba(255,255,255);
        Pixel fg=s.dark?rgba(237,242,249):rgba(23,32,44);
        Pixel muted=s.dark?rgba(157,175,194):rgba(82,99,119);
        Pixel accent=s.dark?rgba(74,165,248):rgba(24,108,190);
        Pixel track=s.dark?rgba(52,66,84):rgba(218,227,236);
        r.clear(bg);
        // Prototype layout: fit 320x432 logical units within current surface.
        float scale=std::min(b.width/320.f,b.height/432.f);
        const int ox=(b.width-int(320*scale))/2,oy=(b.height-int(432*scale))/2;
        auto q=[&](int n){return int(std::lround(n*scale));};
        auto rect=[&](int x,int y,int w,int h){return Rect{ox+q(x),oy+q(y),q(w),q(h)};};
        auto txt=[&](int x,int y,const char* t,int size,Pixel c){r.text(ox+q(x),oy+q(y),t,std::clamp(q(size),1,128),c);};
        auto box=[&](int x,int y,int w,int h,Pixel c){r.rounded(rect(x,y,w,h),q(8),c);};
        txt(16,18,"NDKENGINE",2,fg);
        txt(16,42,"STUDIO 0.1.0 ARM64",1,muted);
        box(16,66,288,100,panel);
        txt(28,79,"RENDERER",1,muted);
        txt(28,101,"NEON",3,fg);
        txt(28,136,"RGBA FRAMEBUFFER",1,muted);
        s.buttons[0]=rect(16,180,288,44);
        r.rounded(s.buttons[0],q(8),s.pressed==1?track:panel);
        txt(130,198,s.dark?"LIGHT MODE":"DARK MODE",1,fg);
        box(16,238,288,98,panel);
        txt(28,252,"SLIDER",1,muted);
        char val[16];std::snprintf(val,sizeof(val),"%d",s.value);
        txt(244,250,val,2,fg);
        s.buttons[1]=rect(28,274,264,50);
        r.rounded(rect(35,296,250,8),q(4),track);
        r.rounded(rect(35,296,250*s.value/100,8),q(4),accent);
        r.rounded(rect(27+250*s.value/100,288,16,24),q(8),accent);
        box(16,352,288,46,panel);
        txt(28,365,"EVENT DRIVEN",1,fg);
        txt(28,380,"NO CONTINUOUS RENDERING",1,muted);
        ++s.frames;
        txt(16,411,"ABEL ELIAS LEDO AMACHI",1,muted);
        __android_log_print(ANDROID_LOG_DEBUG,"NDKEngine","frame=%d %dx%d stride=%d %s",s.frames,b.width,b.height,b.stride,"NEON");
    } else {
        __android_log_print(ANDROID_LOG_ERROR,"NDKEngine","unexpected buffer format or geometry: %d",b.format);
    }
    if(ANativeWindow_unlockAndPost(s.app->window)!=0)
        __android_log_print(ANDROID_LOG_WARN,"NDKEngine","window post failed");
    s.dirty=false;
}
void command(android_app* app,int32_t cmd){
    auto& s=*static_cast<Studio*>(app->userData);
    switch(cmd){
    case APP_CMD_INIT_WINDOW:
        s.ready=app->window!=nullptr;
        if(s.ready){ANativeWindow_setBuffersGeometry(app->window,0,0,WINDOW_FORMAT_RGBA_8888);s.dirty=true;}
        break;
    case APP_CMD_TERM_WINDOW:s.ready=false;s.pressed=0;s.pointer=-1;for(auto& b:s.buttons)b={};break;
    case APP_CMD_GAINED_FOCUS:s.focused=true;s.dirty=true;break;
    case APP_CMD_LOST_FOCUS:s.focused=false;s.pressed=0;s.pointer=-1;s.dirty=true;break;
    case APP_CMD_PAUSE:s.paused=true;s.pressed=0;s.pointer=-1;break;
    case APP_CMD_RESUME:s.paused=false;s.dirty=true;break;
    case APP_CMD_WINDOW_REDRAW_NEEDED:s.dirty=true;if(s.ready&&!s.paused)draw(s);break;
    case APP_CMD_WINDOW_RESIZED:
    case APP_CMD_CONTENT_RECT_CHANGED:case APP_CMD_CONFIG_CHANGED:s.dirty=true;break;
    default:break;
    }
}
void slider(Studio& s,int x){
    auto b=s.buttons[1];
    int margin=std::max(1,b.w*7/264), span=std::max(1,b.w-2*margin);
    int v=std::clamp(int(std::lround(100.0*(x-b.x-margin)/span)),0,100);
    if(v!=s.value){s.value=v;s.dirty=true;}
}
int32_t input(android_app* app,AInputEvent* event){
    auto& s=*static_cast<Studio*>(app->userData);
    if(!s.ready||s.paused||AInputEvent_getType(event)!=AINPUT_EVENT_TYPE_MOTION)return 0;
    int action=AMotionEvent_getAction(event);
    int type=action&AMOTION_EVENT_ACTION_MASK;
    const size_t count=AMotionEvent_getPointerCount(event);
    if(type==AMOTION_EVENT_ACTION_CANCEL){s.pointer=-1;s.pressed=0;s.dirty=true;return 1;}
    if(type==AMOTION_EVENT_ACTION_DOWN&&count){
        int x=int(AMotionEvent_getX(event,0)), y=int(AMotionEvent_getY(event,0));
        s.pointer=AMotionEvent_getPointerId(event,0);s.pressed=0;
        for(int i=0;i<2;i++) if(s.buttons[i].contains(x,y)){s.pressed=i+1;break;}
        if(s.pressed==2) slider(s,x);
        s.dirty=s.dirty||s.pressed!=0;return 1;
    }
    if(s.pointer<0)return 1;
    for(size_t i=0;i<count;i++)if(AMotionEvent_getPointerId(event,i)==s.pointer){
        int x=int(AMotionEvent_getX(event,i)), y=int(AMotionEvent_getY(event,i));
        if(type==AMOTION_EVENT_ACTION_MOVE&&s.pressed==2)slider(s,x);
        if(type==AMOTION_EVENT_ACTION_UP || (type==AMOTION_EVENT_ACTION_POINTER_UP && i==size_t((action&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT))){
            if(s.pressed==1&&s.buttons[0].contains(x,y))s.dark=!s.dark;
            if(s.pressed==2)slider(s,x);
            s.pointer=-1;s.pressed=0;s.dirty=true;
        }
        break;
    }
    return 1;
}
}
void android_main(android_app* app){
    Studio s{};s.app=app;app->userData=&s;
    app->onAppCmd=command;app->onInputEvent=input;
    for(;;){
        if(app->destroyRequested)return;
        if(s.dirty&&s.ready&&!s.paused)draw(s);
        android_poll_source* source=nullptr;
        int result=ALooper_pollOnce(-1,nullptr,nullptr,reinterpret_cast<void**>(&source));
        if(result>=0&&source)source->process(app,source);
        if(result==ALOOPER_POLL_ERROR){
            __android_log_print(ANDROID_LOG_ERROR,"NDKEngine","looper error");
            ANativeActivity_finish(app->activity);return;
        }
    }
}
