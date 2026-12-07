#pragma once
#include <android/native_activity.h>
#include <jni.h>
#include "hi3d-VoiceGuide.h"
namespace Tabletop {
class AndroidNarration {
 ANativeActivity* activity_=nullptr;
 jclass cls_=nullptr;
 jmethodID play_=nullptr,stop_=nullptr,busy_=nullptr,pause_=nullptr,restore_=nullptr;
 int suspended_=-1;
 struct Env {
  JavaVM* vm; JNIEnv* e=nullptr; bool attached=false;
  explicit Env(JavaVM* v):vm(v){if(vm->GetEnv(reinterpret_cast<void**>(&e),JNI_VERSION_1_6)!=JNI_OK)attached=vm->AttachCurrentThread(&e,nullptr)==JNI_OK;}
  ~Env(){if(attached)vm->DetachCurrentThread();}
 };
public:
 bool Init(ANativeActivity* activity){
  activity_=activity;Env scope(activity_->vm);auto* e=scope.e;if(!e||e->PushLocalFrame(8)!=JNI_OK)return false;
  auto activityClass=e->GetObjectClass(activity_->clazz);
  auto loaderMethod=e->GetMethodID(activityClass,"getClassLoader","()Ljava/lang/ClassLoader;");
  auto loader=loaderMethod?e->CallObjectMethod(activity_->clazz,loaderMethod):nullptr;
  if(loader&&!e->ExceptionCheck()){
   auto loaderClass=e->GetObjectClass(loader);auto load=e->GetMethodID(loaderClass,"loadClass","(Ljava/lang/String;)Ljava/lang/Class;");
   auto name=e->NewStringUTF("com.hi3d.pico.fantasyocean.nativev069.Hi3dNarration");
   auto cls=load&&name&&!e->ExceptionCheck()?static_cast<jclass>(e->CallObjectMethod(loader,load,name)):nullptr;
   if(cls&&!e->ExceptionCheck()){
    cls_=static_cast<jclass>(e->NewGlobalRef(cls));
    play_=e->GetStaticMethodID(cls,"play","(Landroid/content/Context;Ljava/lang/String;)V");
    if(!e->ExceptionCheck())stop_=e->GetStaticMethodID(cls,"stop","(Landroid/content/Context;)V");
    if(!e->ExceptionCheck())busy_=e->GetStaticMethodID(cls,"isBusy","()Z");
    if(!e->ExceptionCheck())pause_=e->GetStaticMethodID(cls,"setPaused","(Z)V");
    if(!e->ExceptionCheck())restore_=e->GetStaticMethodID(cls,"restore","(Landroid/content/Context;)Ljava/lang/String;");
   }
  }
  if(e->ExceptionCheck())e->ExceptionClear();e->PopLocalFrame(nullptr);return Available();
 }
 bool Available()const{return cls_&&play_&&stop_&&busy_&&pause_&&restore_;}
 int Restore(){
  if(!Available())return -1;Env scope(activity_->vm);auto* e=scope.e;if(!e)return -1;
  auto path=static_cast<jstring>(e->CallStaticObjectMethod(cls_,restore_,activity_->clazz));
  if(e->ExceptionCheck()){e->ExceptionClear();return -1;}if(!path)return -1;
  int result=-1;if(auto* utf=e->GetStringUTFChars(path,nullptr)){
   std::string value(utf);e->ReleaseStringUTFChars(path,utf);
   for(int i=0;i<GuideClipCount;++i){auto stem=std::string(GuideClipNames[i])+".wav";
    if(value=="ocean/hi3d-guide-"+stem||value=="ocean/hi3d-guide-female-"+stem){result=i;break;}}
  }
  if(e->ExceptionCheck())e->ExceptionClear();e->DeleteLocalRef(path);return result;
 }
 void Play(int cue,bool female){
  if(!Available()||cue<0||cue>=GuideClipCount)return;Env scope(activity_->vm);auto* e=scope.e;if(!e)return;
  auto path=std::string("ocean/hi3d-guide-")+(female?"female-":"")+GuideClipNames[cue]+".wav";
  if(auto p=e->NewStringUTF(path.c_str())){e->CallStaticVoidMethod(cls_,play_,activity_->clazz,p);e->DeleteLocalRef(p);}
  if(e->ExceptionCheck())e->ExceptionClear();
 }
 void SetPaused(bool paused){if(!Available()||suspended_==int(paused))return;
  Env scope(activity_->vm);if(!scope.e)return;scope.e->CallStaticVoidMethod(cls_,pause_,jboolean(paused));
  if(scope.e->ExceptionCheck())scope.e->ExceptionClear();else suspended_=int(paused);
 }
 void Stop(){if(!Available())return;Env scope(activity_->vm);if(scope.e){scope.e->CallStaticVoidMethod(cls_,stop_,activity_->clazz);if(scope.e->ExceptionCheck())scope.e->ExceptionClear();}}
 bool Busy(){if(!Available())return false;Env scope(activity_->vm);if(!scope.e)return false;auto value=scope.e->CallStaticBooleanMethod(cls_,busy_);if(scope.e->ExceptionCheck()){scope.e->ExceptionClear();return false;}return value;}
 ~AndroidNarration(){if(cls_){Env scope(activity_->vm);if(scope.e)scope.e->DeleteGlobalRef(cls_);}}
};
}
