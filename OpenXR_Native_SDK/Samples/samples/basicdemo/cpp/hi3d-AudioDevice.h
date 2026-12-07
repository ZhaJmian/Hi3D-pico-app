#pragma once
#include "hi3d-AudioMixer.h"
#include <aaudio/AAudio.h>
#include <chrono>
#include <dlfcn.h>
namespace Tabletop {
class Audio {
 AudioMixer mixer_;AAudioStream* stream_=nullptr;std::atomic<bool> broken_{false};bool loaded_=false;aaudio_format_t format_=AAUDIO_FORMAT_PCM_FLOAT;
 std::chrono::steady_clock::time_point nextOpen_{};aaudio_result_t lastError_=AAUDIO_OK;
 void Close(){if(stream_){AAudioStream_requestStop(stream_);AAudioStream_close(stream_);stream_=nullptr;}}
 bool Open(){
  Close();broken_=false;
  for(int attempt=0;attempt<3;++attempt){
   AAudioStreamBuilder* b=nullptr;auto result=AAudio_createStreamBuilder(&b);if(result!=AAUDIO_OK){lastError_=result;continue;}
   AAudioStreamBuilder_setDirection(b,AAUDIO_DIRECTION_OUTPUT);AAudioStreamBuilder_setChannelCount(b,2);AAudioStreamBuilder_setSharingMode(b,AAUDIO_SHARING_MODE_SHARED);
   AAudioStreamBuilder_setFormat(b,attempt==1?AAUDIO_FORMAT_PCM_I16:AAUDIO_FORMAT_PCM_FLOAT);
   AAudioStreamBuilder_setPerformanceMode(b,attempt==0?AAUDIO_PERFORMANCE_MODE_LOW_LATENCY:AAUDIO_PERFORMANCE_MODE_NONE);
   if(attempt==0)AAudioStreamBuilder_setSampleRate(b,48000);
   using Usage=void(*)(AAudioStreamBuilder*,aaudio_usage_t);using Content=void(*)(AAudioStreamBuilder*,aaudio_content_type_t);
   auto usage=reinterpret_cast<Usage>(dlsym(RTLD_DEFAULT,"AAudioStreamBuilder_setUsage"));if(usage)usage(b,AAUDIO_USAGE_GAME);
   auto content=reinterpret_cast<Content>(dlsym(RTLD_DEFAULT,"AAudioStreamBuilder_setContentType"));if(content)content(b,AAUDIO_CONTENT_TYPE_MUSIC);
   AAudioStreamBuilder_setDataCallback(b,Callback,this);AAudioStreamBuilder_setErrorCallback(b,Error,this);
   result=AAudioStreamBuilder_openStream(b,&stream_);AAudioStreamBuilder_delete(b);lastError_=result;
   if(result!=AAUDIO_OK){stream_=nullptr;continue;}
   format_=AAudioStream_getFormat(stream_);
   if(AAudioStream_getChannelCount(stream_)!=2||(format_!=AAUDIO_FORMAT_PCM_FLOAT&&format_!=AAUDIO_FORMAT_PCM_I16)){Close();continue;}
   result=AAudioStream_requestStart(stream_);lastError_=result;if(result==AAUDIO_OK)return true;Close();
  }
  broken_=true;return false;
 }
public:
 template<class Loader>bool Init(Loader load){loaded_=mixer_.Init(load);return loaded_;}
 template<class Loader>bool InitGuide(Loader load){return mixer_.InitGuide(load);}
 void SetGuideVoice(int voice){mixer_.SetGuideVoice(voice);}
 void Guide(int cue){mixer_.Guide(cue);}
 bool GuideBusy()const{return mixer_.GuideBusy();}
 // Reopen and state changes run on the application thread, not the callback.
 bool Service(bool focused){
  if(!loaded_)return false;auto now=std::chrono::steady_clock::now();
  if(!focused){mixer_.Pause(true);if(stream_&&AAudioStream_getState(stream_)==AAUDIO_STREAM_STATE_STARTED)AAudioStream_requestPause(stream_);return Healthy();}
  if(stream_){auto state=AAudioStream_getState(stream_);if(state==AAUDIO_STREAM_STATE_DISCONNECTED||state==AAUDIO_STREAM_STATE_CLOSED)broken_=true;}
  if(!Healthy()&&now>=nextOpen_){nextOpen_=now+std::chrono::seconds(2);Open();}
  if(Healthy()){auto state=AAudioStream_getState(stream_);if(state==AAUDIO_STREAM_STATE_PAUSED||state==AAUDIO_STREAM_STATE_STOPPED||state==AAUDIO_STREAM_STATE_OPEN){auto result=AAudioStream_requestStart(stream_);if(result!=AAUDIO_OK){lastError_=result;broken_=true;}}}
  return Healthy();
 }
 ~Audio(){Close();}bool Healthy()const{return stream_&&!broken_;}int LastError()const{return lastError_;}
 void MixSettings(SoundMix m){mixer_.MixSettings(m);}
 void Speaking(bool s){mixer_.Speaking(s);}
 void SceneScore(float a,float b,float c){mixer_.SceneScore(a,b,c);}
 void Accent(ScoreCue cue,float gain=.65f){mixer_.Accent(cue,gain);}
 void Stellar(bool s){mixer_.Stellar(s);}void Pause(bool p){mixer_.Pause(p);}void Level(float l){mixer_.Level(l);}void StopEffects(){mixer_.Play(-1,0);}void Play(int id,float gain=.6f,float pan=0){mixer_.Play(id,gain,pan);}
private:
 static void Error(AAudioStream*,void* data,aaudio_result_t){static_cast<Audio*>(data)->broken_=true;}
 static aaudio_data_callback_result_t Callback(AAudioStream* stream,void* data,void* buffer,int32_t frames){
  auto& a=*static_cast<Audio*>(data);int rate=AAudioStream_getSampleRate(stream);
  if(a.format_==AAUDIO_FORMAT_PCM_FLOAT)a.mixer_.Mix(static_cast<float*>(buffer),frames,rate);
  else {std::array<float,1024> temp{};auto* out=static_cast<int16_t*>(buffer);for(int offset=0;offset<frames;offset+=512){int n=std::min(512,frames-offset);a.mixer_.Mix(temp.data(),n,rate);for(int i=0;i<n*2;++i)out[offset*2+i]=int16_t(std::lrint(std::clamp(temp[i],-1.f,1.f)*32767.f));}}
  return AAUDIO_CALLBACK_RESULT_CONTINUE;
 }
};
}
