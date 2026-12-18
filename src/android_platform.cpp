#include "ndkengine/android_platform.hpp"
#include "ndkengine/app_models.hpp"
#include <atomic>
#include <cerrno>
#include <deque>
#include <condition_variable>
#include <thread>
#include <cstdio>
#include <fcntl.h>
#include <mutex>
#include <stdexcept>
#include <unordered_map>
#include <sys/eventfd.h>
#include <unistd.h>
namespace ndke {
namespace {
struct Request {std::uint64_t id;std::string op,arg,value;int flags;};
struct JniError:std::runtime_error {using std::runtime_error::runtime_error;};
// All framework UI calls occur on the Android main thread. No custom Java classes.
struct Jni {
 JNIEnv* e;
 void check(){if(e->ExceptionCheck()){e->ExceptionClear();throw JniError("Error de API Android");}}
 template<class T>T need(T p){check();if(!p)throw JniError("API Android no disponible");return p;}
 jclass cls(const char* n){return need(e->FindClass(n));}
 jmethodID method(jobject o,const char* n,const char* s){auto c=need(e->GetObjectClass(o));auto m=e->GetMethodID(c,n,s);e->DeleteLocalRef(c);return need(m);}
 jmethodID sm(jclass c,const char* n,const char* s){return need(e->GetStaticMethodID(c,n,s));}
 jstring str(std::string_view s){auto u=utf16(s);return need(e->NewString(reinterpret_cast<const jchar*>(u.data()),jsize(u.size())));}
 std::string text(jstring s){if(!s)return {};auto n=e->GetStringLength(s);if(n>4*1024*1024)throw JniError("Texto demasiado grande");auto p=need(e->GetStringChars(s,nullptr));std::string out;try{out=utf8({reinterpret_cast<const char16_t*>(p),size_t(n)});}catch(...){e->ReleaseStringChars(s,p);throw;}e->ReleaseStringChars(s,p);return out;}
 template<class... A> jobject obj(jobject o,const char* n,const char* s,A... a){auto r=e->CallObjectMethod(o,method(o,n,s),a...);check();return r;}
 template<class... A> jobject so(jclass c,const char* n,const char* s,A... a){auto r=e->CallStaticObjectMethod(c,sm(c,n,s),a...);check();return r;}
 template<class... A> jobject make(const char* c,const char* sig,A... a){auto k=cls(c);auto m=need(e->GetMethodID(k,"<init>",sig));return need(e->NewObject(k,m,a...));}
 template<class... A> void call(jobject o,const char* n,const char* s,A... a){e->CallVoidMethod(o,method(o,n,s),a...);check();}
 template<class... A> jint integer(jobject o,const char* n,const char* s,A... a){auto r=e->CallIntMethod(o,method(o,n,s),a...);check();return r;}
 template<class... A> bool boolean(jobject o,const char* n,const char* s,A... a){auto r=e->CallBooleanMethod(o,method(o,n,s),a...);check();return r==JNI_TRUE;}
 jint intfield(jobject o,const char* n){auto c=need(e->GetObjectClass(o));auto f=need(e->GetFieldID(c,n,"I"));auto r=e->GetIntField(o,f);check();return r;}
 jint staticint(const char* c,const char* n){auto k=cls(c);auto f=need(e->GetStaticFieldID(k,n,"I"));auto r=e->GetStaticIntField(k,f);check();return r;}
 jbyteArray bytes(std::string_view v){auto b=need(e->NewByteArray(jsize(v.size())));if(!v.empty())e->SetByteArrayRegion(b,0,jsize(v.size()),reinterpret_cast<const jbyte*>(v.data()));check();return b;}
 std::string bytes_text(jbyteArray b,size_t max=4*1024*1024){need(b);auto n=e->GetArrayLength(b);if(size_t(n)>max)throw JniError("Datos demasiado grandes");std::string out(size_t(n),'\0');if(n)e->GetByteArrayRegion(b,0,n,reinterpret_cast<jbyte*>(out.data()));check();return out;}
 jbyteArray decode(std::string_view v){return static_cast<jbyteArray>(need(so(cls("android/util/Base64"),"decode","(Ljava/lang/String;I)[B",str(v),0)));}
 std::string encode(jbyteArray v){return text(static_cast<jstring>(so(cls("android/util/Base64"),"encodeToString","([BI)Ljava/lang/String;",v,2)));}
 jobjectArray strings(std::initializer_list<std::string_view> v){auto a=need(e->NewObjectArray(jsize(v.size()),cls("java/lang/String"),nullptr));jsize i=0;for(auto t:v){auto st=str(t);e->SetObjectArrayElement(a,i++,st);check();e->DeleteLocalRef(st);}return a;}
 jobject service(jobject a,const char* name){return need(obj(a,"getSystemService","(Ljava/lang/String;)Ljava/lang/Object;",str(name)));}
 jobject decor(jobject a){return need(obj(need(obj(a,"getWindow","()Landroid/view/Window;")),"getDecorView","()Landroid/view/View;"));}
 std::string as_text(jobject o){return o?text(static_cast<jstring>(obj(o,"toString","()Ljava/lang/String;"))):std::string{};}
};
struct Frame {JNIEnv* e;bool ok;explicit Frame(JNIEnv* x):e(x),ok(e->PushLocalFrame(128)==0){}~Frame(){if(e->ExceptionCheck())e->ExceptionClear();if(ok)e->PopLocalFrame(nullptr);}};
std::mutex registry_lock;
std::unordered_map<ANativeActivity*,std::shared_ptr<AndroidPlatformState>> registry;
std::atomic<std::uint64_t> sequence{1};
}
struct AndroidPlatformState {
 ANativeActivity* a{}; ALooper* main{};int fd=-1;ALooper* owner{};bool closing=false,owner_claimed=false;std::mutex lock;std::deque<Request> queue;std::vector<PlatformResult> replies;size_t outstanding=0;
 std::condition_variable cv;std::deque<Request> io_queue;std::thread worker;
 jobject dialog{},field{},accept{};std::uint64_t dialog_id=0;int edit_kind=-1;size_t edit_limit=0;
 void (*old_destroy)(ANativeActivity*){};void (*old_focus)(ANativeActivity*,int){};void (*old_resume)(ANativeActivity*){};
 void reply(std::uint64_t id,int status,std::string value={}){std::lock_guard<std::mutex> g(lock);if(closing||!owner)return;replies.push_back({id,status,std::move(value)});ALooper_wake(owner);}
 void clear_dialog(Jni& j){for(auto p:{dialog,field,accept})if(p)j.e->DeleteGlobalRef(p);dialog=field=accept=nullptr;dialog_id=0;edit_kind=-1;edit_limit=0;}
 void finish_dialog(){if(!dialog)return;Jni j{a->env};Frame f(j.e);auto id=dialog_id;try{if(!f.ok)throw JniError("JNI sin memoria");if(j.boolean(dialog,"isShowing","()Z"))return;bool save=!accept||j.boolean(accept,"isChecked","()Z");std::string value;if(save&&field&&edit_kind!=5){value=j.as_text(j.obj(field,"getText","()Landroid/text/Editable;"));auto u=utf16(value);TextEditModel model(static_cast<EditKind>(edit_kind),edit_limit);if(!model.assign(u)||(edit_kind==4&&u.find_first_of(u"0123456789")==std::u16string::npos))throw JniError("Texto inválido");}clear_dialog(j);reply(id,save?1:0,std::move(value));}catch(const std::exception& x){clear_dialog(j);reply(id,-1,x.what());}}
 void show_dialog(Jni& j,const Request& r){
  finish_dialog();if(dialog){reply(r.id,-1,"Diálogo ocupado");return;}
  bool editing=r.op=="edit";int kind=editing?r.flags&255:-1;size_t limit=editing?size_t((unsigned(r.flags)>>8)&0x1ffff):0;if(editing&&(kind<0||kind>5||limit>65536))throw JniError("Tipo de campo inválido");
  bool dark=editing?(r.flags&0x40000000)!=0:(r.flags&256)!=0;
  auto theme=j.staticint("android/R$style",dark?"Theme_Material_Dialog_Alert":"Theme_Material_Light_Dialog_Alert");
  auto b=j.make("android/app/AlertDialog$Builder","(Landroid/content/Context;I)V",a->clazz,theme);
  auto ctx=j.need(j.obj(b,"getContext","()Landroid/content/Context;"));
  j.obj(b,"setTitle","(Ljava/lang/CharSequence;)Landroid/app/AlertDialog$Builder;",j.str(r.arg));
  jobject edit=nullptr,check=nullptr;
  bool confirm=editing?kind!=5:(r.flags&255)==1;
  if(editing||confirm){
   auto layout=j.make("android/widget/LinearLayout","(Landroid/content/Context;)V",ctx);j.call(layout,"setOrientation","(I)V",jint(1));
   auto res=j.need(j.obj(ctx,"getResources","()Landroid/content/res/Resources;"));auto dm=j.need(j.obj(res,"getDisplayMetrics","()Landroid/util/DisplayMetrics;"));auto dfield=j.need(j.e->GetFieldID(j.e->GetObjectClass(dm),"density","F"));int pad=int(20*j.e->GetFloatField(dm,dfield));j.call(layout,"setPadding","(IIII)V",pad,pad,pad,0);
   if(editing){edit=j.make("android/widget/EditText","(Landroid/content/Context;)V",ctx);j.call(edit,"setTextSize","(F)V",jfloat(14));j.call(edit,"setSingleLine","(Z)V",jboolean(kind!=1));int type=kind==4?2|4096|8192:1|(kind==1?131072:kind==3?128|524288:kind==2?524288:0);j.call(edit,"setInputType","(I)V",jint(type));
    auto filters=j.need(j.e->NewObjectArray(1,j.cls("android/text/InputFilter"),nullptr));auto filter=j.make("android/text/InputFilter$LengthFilter","(I)V",jint(limit));j.e->SetObjectArrayElement(filters,0,filter);j.check();j.call(edit,"setFilters","([Landroid/text/InputFilter;)V",filters);j.call(edit,"setSaveEnabled","(Z)V",jboolean(false));j.call(edit,"setText","(Ljava/lang/CharSequence;)V",j.str(r.value));j.call(edit,"setSelection","(I)V",j.integer(edit,"length","()I"));
    if(kind==1){j.call(edit,"setMinLines","(I)V",4);j.call(edit,"setMaxLines","(I)V",8);j.call(edit,"setGravity","(I)V",48);}
    if(kind==5){j.call(edit,"setKeyListener","(Landroid/text/method/KeyListener;)V",static_cast<jobject>(nullptr));j.call(edit,"setTextIsSelectable","(Z)V",jboolean(true));}
    if(kind==2)j.call(edit,"setImeOptions","(I)V",3);
    j.call(layout,"addView","(Landroid/view/View;)V",edit);
   }else{auto label=j.make("android/widget/TextView","(Landroid/content/Context;)V",ctx);j.call(label,"setText","(Ljava/lang/CharSequence;)V",j.str(r.value));j.call(layout,"addView","(Landroid/view/View;)V",label);}
   if(confirm){check=j.make("android/widget/CheckBox","(Landroid/content/Context;)V",ctx);j.call(check,"setText","(Ljava/lang/CharSequence;)V",j.str(editing?"Guardar cambios al cerrar":"Confirmar al cerrar"));j.call(check,"setChecked","(Z)V",jboolean(false));j.call(layout,"addView","(Landroid/view/View;)V",check);}
   j.obj(b,"setView","(Landroid/view/View;)Landroid/app/AlertDialog$Builder;",layout);
  }else j.obj(b,"setMessage","(Ljava/lang/CharSequence;)Landroid/app/AlertDialog$Builder;",j.str(r.value));
  j.obj(b,"setPositiveButton","(Ljava/lang/CharSequence;Landroid/content/DialogInterface$OnClickListener;)Landroid/app/AlertDialog$Builder;",j.str("Cerrar"),static_cast<jobject>(nullptr));
  auto d=j.need(j.obj(b,"create","()Landroid/app/AlertDialog;"));auto win=j.need(j.obj(d,"getWindow","()Landroid/view/Window;"));
  if(kind==3)j.call(win,"addFlags","(I)V",8192); // FLAG_SECURE before showing password
  if(editing&&kind!=5){j.boolean(edit,"requestFocus","()Z");j.call(win,"setSoftInputMode","(I)V",jint(16|5));}
  try{dialog=j.need(j.e->NewGlobalRef(d));if(edit)field=j.need(j.e->NewGlobalRef(edit));if(check)accept=j.need(j.e->NewGlobalRef(check));dialog_id=r.id;edit_kind=kind;edit_limit=limit;j.call(d,"show","()V");}
  catch(...){clear_dialog(j);throw;}
 }
 // The worker is lazy and uses only non-UI framework methods. It is joined on destruction.
 bool stopped(){std::lock_guard<std::mutex> g(lock);return closing;}
 jobject content_uri(Jni& j,std::string_view value){if(value.rfind("content://",0)!=0)throw JniError("Se requiere URI content autorizada");return j.need(j.so(j.cls("android/net/Uri"),"parse","(Ljava/lang/String;)Landroid/net/Uri;",j.str(value)));}
 struct Close {Jni& j;jobject o;~Close(){if(o)try{j.call(o,"close","()V");}catch(...) {}}};
 std::string secure(Jni& j,jobject act,const Request& r){
  if(r.arg.empty()||r.arg.size()>256||utf8(utf16(r.arg))!=r.arg||utf8(utf16(r.value))!=r.value)throw JniError("Nombre o texto seguro inválido");
  auto prefs=j.need(j.obj(act,"getSharedPreferences","(Ljava/lang/String;I)Landroid/content/SharedPreferences;",j.str("ndke-secure"),0));
  if(r.op=="secure-delete"){auto ed=j.need(j.obj(prefs,"edit","()Landroid/content/SharedPreferences$Editor;"));j.obj(ed,"remove","(Ljava/lang/String;)Landroid/content/SharedPreferences$Editor;",j.str(r.arg));if(!j.boolean(ed,"commit","()Z"))throw JniError("No se guardó el cambio");return {};}
  bool writing=r.op=="secure-set";auto alias=j.str("ndke-aes-gcm-v1");auto ks=j.need(j.so(j.cls("java/security/KeyStore"),"getInstance","(Ljava/lang/String;)Ljava/security/KeyStore;",j.str("AndroidKeyStore")));j.call(ks,"load","(Ljava/security/KeyStore$LoadStoreParameter;)V",static_cast<jobject>(nullptr));
  auto blob=writing?std::string{}:j.text(static_cast<jstring>(j.obj(prefs,"getString","(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;",j.str(r.arg),static_cast<jobject>(nullptr))));
  if(!writing&&blob.empty())return {};
  if(!j.boolean(ks,"containsAlias","(Ljava/lang/String;)Z",alias)){
   if(!writing)throw JniError("Clave de Android Keystore no disponible");
   auto kg=j.need(j.so(j.cls("javax/crypto/KeyGenerator"),"getInstance","(Ljava/lang/String;Ljava/lang/String;)Ljavax/crypto/KeyGenerator;",j.str("AES"),j.str("AndroidKeyStore")));
   auto b=j.make("android/security/keystore/KeyGenParameterSpec$Builder","(Ljava/lang/String;I)V",alias,3);
   j.obj(b,"setBlockModes","([Ljava/lang/String;)Landroid/security/keystore/KeyGenParameterSpec$Builder;",j.strings({"GCM"}));j.obj(b,"setEncryptionPaddings","([Ljava/lang/String;)Landroid/security/keystore/KeyGenParameterSpec$Builder;",j.strings({"NoPadding"}));
   auto spec=j.need(j.obj(b,"build","()Landroid/security/keystore/KeyGenParameterSpec;"));j.call(kg,"init","(Ljava/security/spec/AlgorithmParameterSpec;)V",spec);j.need(j.obj(kg,"generateKey","()Ljavax/crypto/SecretKey;"));
  }
  auto key=j.need(j.obj(ks,"getKey","(Ljava/lang/String;[C)Ljava/security/Key;",alias,static_cast<jobject>(nullptr)));
  auto c=j.need(j.so(j.cls("javax/crypto/Cipher"),"getInstance","(Ljava/lang/String;)Ljavax/crypto/Cipher;",j.str("AES/GCM/NoPadding")));
  if(writing){j.call(c,"init","(ILjava/security/Key;)V",1,key);j.call(c,"updateAAD","([B)V",j.bytes(r.arg));auto data=static_cast<jbyteArray>(j.need(j.obj(c,"doFinal","([B)[B",j.bytes(r.value))));auto iv=static_cast<jbyteArray>(j.need(j.obj(c,"getIV","()[B")));auto encrypted=j.encode(iv)+":"+j.encode(data);auto ed=j.need(j.obj(prefs,"edit","()Landroid/content/SharedPreferences$Editor;"));j.obj(ed,"putString","(Ljava/lang/String;Ljava/lang/String;)Landroid/content/SharedPreferences$Editor;",j.str(r.arg),j.str(encrypted));if(!j.boolean(ed,"commit","()Z"))throw JniError("No se guardó el secreto");return {};}
  auto colon=blob.find(':');if(colon==std::string::npos)throw JniError("Secreto cifrado inválido");auto iv=j.decode(std::string_view(blob).substr(0,colon));auto data=j.decode(std::string_view(blob).substr(colon+1));auto spec=j.make("javax/crypto/spec/GCMParameterSpec","(I[B)V",128,iv);j.call(c,"init","(ILjava/security/Key;Ljava/security/spec/AlgorithmParameterSpec;)V",2,key,spec);j.call(c,"updateAAD","([B)V",j.bytes(r.arg));return j.bytes_text(static_cast<jbyteArray>(j.obj(c,"doFinal","([B)[B",data)));
 }
 std::string storage(Jni& j,jobject act,const Request& r){
  constexpr size_t max=1024*1024;
  auto resolver=j.need(j.obj(act,"getContentResolver","()Landroid/content/ContentResolver;"));auto uri=content_uri(j,r.arg);
  if(r.op=="write"){if(r.value.size()>2*max)throw JniError("Archivo demasiado grande");auto data=j.decode(r.value);auto n=j.e->GetArrayLength(data);if(size_t(n)>max)throw JniError("Archivo demasiado grande");auto out=j.need(j.obj(resolver,"openOutputStream","(Landroid/net/Uri;Ljava/lang/String;)Ljava/io/OutputStream;",uri,j.str("wt")));Close closer{j,out};j.call(out,"write","([B)V",data);j.call(out,"close","()V");closer.o=nullptr;return {};}
  if(r.op=="children"){
   auto doc=j.cls("android/provider/DocumentsContract");auto m=j.sm(doc,"isDocumentUri","(Landroid/content/Context;Landroid/net/Uri;)Z");bool is_doc=j.e->CallStaticBooleanMethod(doc,m,act,uri);j.check();auto id=j.need(j.so(doc,is_doc?"getDocumentId":"getTreeDocumentId","(Landroid/net/Uri;)Ljava/lang/String;",uri));auto list=j.need(j.so(doc,"buildChildDocumentsUriUsingTree","(Landroid/net/Uri;Ljava/lang/String;)Landroid/net/Uri;",uri,id));
   auto cursor=j.need(j.obj(resolver,"query","(Landroid/net/Uri;[Ljava/lang/String;Ljava/lang/String;[Ljava/lang/String;Ljava/lang/String;)Landroid/database/Cursor;",list,j.strings({"document_id","_display_name","mime_type"}),static_cast<jobject>(nullptr),static_cast<jobject>(nullptr),static_cast<jobject>(nullptr)));Close closer{j,cursor};auto rows=j.make("org/json/JSONArray","()V");size_t count=0;
   while(j.boolean(cursor,"moveToNext","()Z")){if(++count>10000||stopped())throw JniError("Consulta cancelada o demasiado extensa");Frame row(j.e);if(!row.ok)throw JniError("JNI sin memoria");auto id2=j.need(j.obj(cursor,"getString","(I)Ljava/lang/String;",0));auto u=j.need(j.so(doc,"buildDocumentUriUsingTree","(Landroid/net/Uri;Ljava/lang/String;)Landroid/net/Uri;",uri,id2));auto o=j.make("org/json/JSONObject","()V");auto add=[&](const char* key,jobject val){j.obj(o,"put","(Ljava/lang/String;Ljava/lang/Object;)Lorg/json/JSONObject;",j.str(key),val);};add("uri",j.str(j.as_text(u)));add("name",j.obj(cursor,"getString","(I)Ljava/lang/String;",1));add("mime",j.obj(cursor,"getString","(I)Ljava/lang/String;",2));j.obj(rows,"put","(Ljava/lang/Object;)Lorg/json/JSONArray;",o);}
   return j.as_text(rows);
  }
  auto in=j.need(j.obj(resolver,"openInputStream","(Landroid/net/Uri;)Ljava/io/InputStream;",uri));Close closer{j,in};auto buffer=j.need(j.e->NewByteArray(65536));std::string data,temp;int fd=-1;size_t total=0;bool importing=r.op=="import-file";
  try{if(importing){auto cache=j.need(j.obj(act,"getCacheDir","()Ljava/io/File;"));temp=j.text(static_cast<jstring>(j.obj(cache,"getAbsolutePath","()Ljava/lang/String;")))+"/ndke-import-XXXXXX";fd=mkstemp(temp.data());if(fd<0){temp.clear();throw JniError("No se creó archivo temporal");}}
   for(;;){if(stopped())throw JniError("Operación cancelada");auto n=j.integer(in,"read","([B)I",buffer);if(n<0)break;if(n==0||n>65536)throw JniError("Lectura inválida");total+=size_t(n);if(total>(importing?512ull*max:max))throw JniError("Archivo demasiado grande");std::string chunk(size_t(n),'\0');j.e->GetByteArrayRegion(buffer,0,n,reinterpret_cast<jbyte*>(chunk.data()));j.check();if(importing){size_t off=0;while(off<chunk.size()){auto w=write(fd,chunk.data()+off,chunk.size()-off);if(w<0&&errno==EINTR)continue;if(w<=0)throw JniError("Error de escritura");off+=size_t(w);}}else data+=chunk;}
   j.call(in,"close","()V");closer.o=nullptr;if(importing){if(fsync(fd)!=0)throw JniError("Error al sincronizar archivo");if(close(fd)!=0){fd=-1;throw JniError("Error al cerrar archivo");}fd=-1;return temp;}return j.encode(j.bytes(data));
  }catch(...){if(fd>=0)close(fd);if(importing&&!temp.empty())unlink(temp.c_str());throw;}
 }
 void io_loop(){JNIEnv* env=nullptr;auto vm=a->vm;if(vm->functions->AttachCurrentThread(vm,reinterpret_cast<void**>(&env),nullptr)!=JNI_OK)env=nullptr;
  for(;;){Request r;{std::unique_lock<std::mutex> g(lock);cv.wait(g,[&]{return closing||!io_queue.empty();});if(closing)break;r=std::move(io_queue.front());io_queue.pop_front();}if(!env){reply(r.id,-1,"No se pudo adjuntar JNI");continue;}Jni j{env};Frame f(env);try{if(!f.ok)throw JniError("JNI sin memoria");auto value=r.op.rfind("secure-",0)==0?secure(j,a->clazz,r):storage(j,a->clazz,r);if(stopped()&&r.op=="import-file")unlink(value.c_str());else reply(r.id,1,std::move(value));}catch(const std::exception& x){reply(r.id,-1,x.what());}}
  if(env)vm->DetachCurrentThread();
 }
 void execute(const Request& r){Jni j{a->env};Frame f(j.e);try{if(!f.ok)throw JniError("JNI sin memoria");auto act=a->clazz;auto& op=r.op;
  if(op=="edit"||op=="dialog"){show_dialog(j,r);return;}
  std::string value;int status=1;
  if(op=="clipboard-set"){auto cm=j.service(act,"clipboard");auto clip=j.need(j.so(j.cls("android/content/ClipData"),"newPlainText","(Ljava/lang/CharSequence;Ljava/lang/CharSequence;)Landroid/content/ClipData;",j.str("NDKEngine"),j.str(r.value)));j.call(cm,"setPrimaryClip","(Landroid/content/ClipData;)V",clip);}
  else if(op=="clipboard-get"){auto cm=j.service(act,"clipboard");auto clip=j.obj(cm,"getPrimaryClip","()Landroid/content/ClipData;");if(clip&&j.integer(clip,"getItemCount","()I")>0){auto item=j.need(j.obj(clip,"getItemAt","(I)Landroid/content/ClipData$Item;",0));value=j.as_text(j.obj(item,"coerceToText","(Landroid/content/Context;)Ljava/lang/CharSequence;",act));}}
  else if(op=="settings-get"||op=="settings-set"){auto prefs=j.need(j.obj(act,"getSharedPreferences","(Ljava/lang/String;I)Landroid/content/SharedPreferences;",j.str("ndke"),0));if(op=="settings-get")value=j.text(static_cast<jstring>(j.obj(prefs,"getString","(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;",j.str(r.arg),j.str(r.value))));else{auto ed=j.need(j.obj(prefs,"edit","()Landroid/content/SharedPreferences$Editor;"));j.obj(ed,"putString","(Ljava/lang/String;Ljava/lang/String;)Landroid/content/SharedPreferences$Editor;",j.str(r.arg),j.str(r.value));j.call(ed,"apply","()V");}}
  else if(op=="theme"){auto res=j.need(j.obj(act,"getResources","()Landroid/content/res/Resources;"));auto cfg=j.need(j.obj(res,"getConfiguration","()Landroid/content/res/Configuration;"));value=(j.intfield(cfg,"uiMode")&48)==32?"dark":"light";}
  else if(op=="haptic"){status=j.boolean(j.decor(act),"performHapticFeedback","(I)Z",1)?1:0;}
  else if(op=="announce")j.call(j.decor(act),"announceForAccessibility","(Ljava/lang/CharSequence;)V",j.str(r.value));
  else if(op=="toast"){auto toast=j.need(j.so(j.cls("android/widget/Toast"),"makeText","(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;",act,j.str(r.value),0));j.call(toast,"show","()V");}
  else if(op=="permission"){status=j.integer(act,"checkSelfPermission","(Ljava/lang/String;)I",j.str(r.arg))==0?1:-2;if(status==-2)value="Concede el permiso en Ajustes de Android";}
  else if(op=="app-settings"){auto name=j.as_text(j.obj(act,"getPackageName","()Ljava/lang/String;"));auto uri=j.need(j.so(j.cls("android/net/Uri"),"parse","(Ljava/lang/String;)Landroid/net/Uri;",j.str("package:"+name)));auto i=j.make("android/content/Intent","(Ljava/lang/String;Landroid/net/Uri;)V",j.str("android.settings.APPLICATION_DETAILS_SETTINGS"),uri);j.call(act,"startActivity","(Landroid/content/Intent;)V",i);}
  else if(op=="open-url"){if(r.arg.rfind("https://",0)!=0&&r.arg.rfind("http://",0)!=0)throw JniError("URL no HTTP(S)");auto uri=j.need(j.so(j.cls("android/net/Uri"),"parse","(Ljava/lang/String;)Landroid/net/Uri;",j.str(r.arg)));auto i=j.make("android/content/Intent","(Ljava/lang/String;Landroid/net/Uri;)V",j.str("android.intent.action.VIEW"),uri);j.call(act,"startActivity","(Landroid/content/Intent;)V",i);}
  else if(op=="share"){auto i=j.make("android/content/Intent","(Ljava/lang/String;)V",j.str("android.intent.action.SEND"));j.obj(i,"setType","(Ljava/lang/String;)Landroid/content/Intent;",j.str("text/plain"));j.obj(i,"putExtra","(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;",j.str("android.intent.extra.TEXT"),j.str(r.value));auto chooser=j.need(j.so(j.cls("android/content/Intent"),"createChooser","(Landroid/content/Intent;Ljava/lang/CharSequence;)Landroid/content/Intent;",i,j.str(r.arg)));j.call(act,"startActivity","(Landroid/content/Intent;)V",chooser);}
  else if(op=="insets"){auto i=j.obj(j.decor(act),"getRootWindowInsets","()Landroid/view/WindowInsets;");if(!i){status=0;}else if(j.staticint("android/os/Build$VERSION","SDK_INT")>=30){auto t=j.cls("android/view/WindowInsets$Type");auto mask=[&](const char* n){auto v=j.e->CallStaticIntMethod(t,j.sm(t,n,"()I"));j.check();return v;};auto bars=j.need(j.obj(i,"getInsets","(I)Landroid/graphics/Insets;",mask("systemBars")|mask("displayCutout")));auto ime=j.need(j.obj(i,"getInsets","(I)Landroid/graphics/Insets;",mask("ime")));value=std::to_string(j.intfield(bars,"left"))+","+std::to_string(j.intfield(bars,"top"))+","+std::to_string(j.intfield(bars,"right"))+","+std::to_string(j.intfield(bars,"bottom"))+","+std::to_string(j.intfield(ime,"bottom"));}else{for(auto n:{"getSystemWindowInsetLeft","getSystemWindowInsetTop","getSystemWindowInsetRight","getSystemWindowInsetBottom"})value+=std::to_string(j.integer(i,n,"()I"))+",";value+="0";}}
  else if(op=="notify"){if(j.staticint("android/os/Build$VERSION","SDK_INT")>=33&&j.integer(act,"checkSelfPermission","(Ljava/lang/String;)I",j.str("android.permission.POST_NOTIFICATIONS"))!=0){status=-2;value="Concede permiso de notificaciones en Ajustes";}else{auto nm=j.service(act,"notification");auto ch=j.make("android/app/NotificationChannel","(Ljava/lang/String;Ljava/lang/CharSequence;I)V",j.str("ndke"),j.str("NDKEngine"),3);j.call(nm,"createNotificationChannel","(Landroid/app/NotificationChannel;)V",ch);auto b=j.make("android/app/Notification$Builder","(Landroid/content/Context;Ljava/lang/String;)V",act,j.str("ndke"));j.obj(b,"setSmallIcon","(I)Landroid/app/Notification$Builder;",j.staticint("android/R$drawable","ic_dialog_info"));j.obj(b,"setContentTitle","(Ljava/lang/CharSequence;)Landroid/app/Notification$Builder;",j.str(r.arg));j.obj(b,"setContentText","(Ljava/lang/CharSequence;)Landroid/app/Notification$Builder;",j.str(r.value));j.obj(b,"setAutoCancel","(Z)Landroid/app/Notification$Builder;",jboolean(true));auto n=j.need(j.obj(b,"build","()Landroid/app/Notification;"));j.call(nm,"notify","(ILandroid/app/Notification;)V",r.flags,n);}}
  else {status=-2;value="Operación no disponible sin DEX propio";}
  reply(r.id,status,std::move(value));
 }catch(const std::exception& x){reply(r.id,-1,x.what());}}
};
namespace {
std::shared_ptr<AndroidPlatformState> lookup(ANativeActivity* a){std::lock_guard<std::mutex> g(registry_lock);auto it=registry.find(a);return it==registry.end()?nullptr:it->second;}
int dispatch(int fd,int events,void* ptr){auto& s=*static_cast<AndroidPlatformState*>(ptr);if(!(events&ALOOPER_EVENT_INPUT))return 1;std::uint64_t n;while(read(fd,&n,sizeof(n))<0&&errno==EINTR){};std::deque<Request> q;{std::lock_guard<std::mutex> g(s.lock);q.swap(s.queue);}for(const auto& r:q)s.execute(r);return 1;}
void focus(ANativeActivity* a,int focused){if(auto s=lookup(a)){if(focused)s->finish_dialog();if(s->old_focus)s->old_focus(a,focused);}}
void resume(ANativeActivity* a){if(auto s=lookup(a)){s->finish_dialog();if(s->old_resume)s->old_resume(a);}}
void destroy(ANativeActivity* a){auto s=lookup(a);if(!s)return;{std::lock_guard<std::mutex> g(s->lock);s->closing=true;s->queue.clear();s->io_queue.clear();}ALooper_removeFd(s->main,s->fd);close(s->fd);s->fd=-1;Jni j{a->env};Frame f(j.e);if(s->dialog){try{j.call(s->dialog,"dismiss","()V");}catch(...){}s->clear_dialog(j);}s->cv.notify_all();if(s->old_destroy)s->old_destroy(a);if(s->worker.joinable())s->worker.join();ALooper_release(s->main);{std::lock_guard<std::mutex> g(registry_lock);registry.erase(a);}}
}
bool attach_android_platform(ANativeActivity* a){if(!a||lookup(a))return false;auto loop=ALooper_forThread();if(!loop)return false;auto s=std::make_shared<AndroidPlatformState>();s->a=a;s->main=loop;s->fd=eventfd(0,EFD_CLOEXEC|EFD_NONBLOCK);if(s->fd<0)return false;ALooper_acquire(loop);if(ALooper_addFd(loop,s->fd,ALOOPER_POLL_CALLBACK,ALOOPER_EVENT_INPUT,dispatch,s.get())!=1){close(s->fd);ALooper_release(loop);return false;}std::lock_guard<std::mutex> g(registry_lock);registry.emplace(a,std::move(s));return true;}
void hook_android_platform(ANativeActivity* a){if(auto s=lookup(a)){s->old_destroy=a->callbacks->onDestroy;s->old_focus=a->callbacks->onWindowFocusChanged;s->old_resume=a->callbacks->onResume;a->callbacks->onDestroy=destroy;a->callbacks->onWindowFocusChanged=focus;a->callbacks->onResume=resume;}}
AndroidPlatform::AndroidPlatform(ANativeActivity* a,ALooper* loop):state_(lookup(a)){if(!state_||!loop){state_.reset();return;}std::lock_guard<std::mutex> g(state_->lock);if(state_->owner_claimed||state_->closing){state_.reset();return;}state_->owner_claimed=true;state_->owner=loop;ALooper_acquire(loop);}
AndroidPlatform::~AndroidPlatform(){if(state_){std::lock_guard<std::mutex> g(state_->lock);if(state_->owner)ALooper_release(state_->owner);state_->owner=nullptr;state_->queue.clear();state_->io_queue.clear();state_->replies.clear();state_->outstanding=0;}}
bool AndroidPlatform::ready()const{if(!state_)return false;std::lock_guard<std::mutex> g(state_->lock);return !state_->closing;}
std::uint64_t AndroidPlatform::request(std::string_view op,std::string_view arg,std::string_view value,int flags){if(!state_||op.size()>64||arg.size()>65536||value.size()>4*1024*1024)return 0;auto& s=*state_;std::lock_guard<std::mutex> g(s.lock);if(s.closing||s.outstanding>=128)return 0;auto id=sequence.fetch_add(1);if(op=="secure-get"||op=="secure-set"||op=="secure-delete"||op=="read"||op=="write"||op=="children"||op=="import-file"){if(!s.worker.joinable()){try{s.worker=std::thread([ptr=&s]{ptr->io_loop();});}catch(...){return 0;}}s.io_queue.push_back({id,std::string(op),std::string(arg),std::string(value),flags});++s.outstanding;s.cv.notify_one();return id;}s.queue.push_back({id,std::string(op),std::string(arg),std::string(value),flags});std::uint64_t one=1;ssize_t rc;do{rc=write(s.fd,&one,sizeof(one));}while(rc<0&&errno==EINTR);if(rc<0&&errno!=EAGAIN){s.queue.pop_back();return 0;}++s.outstanding;return id;}
std::vector<PlatformResult> AndroidPlatform::drain(){std::vector<PlatformResult> out;if(state_){std::lock_guard<std::mutex> g(state_->lock);out.swap(state_->replies);state_->outstanding-=out.size();}return out;}
}
