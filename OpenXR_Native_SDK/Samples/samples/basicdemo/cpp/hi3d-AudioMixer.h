#pragma once
#include <algorithm>
#include <fstream>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include "hi3d-VoiceGuide.h"
namespace Tabletop {
struct Wave {
 int channels=0,rate=0;std::vector<float> samples;
 explicit Wave(const std::vector<uint8_t>& b){
  auto u16=[&](size_t p){uint16_t v;memcpy(&v,b.data()+p,2);return v;};auto u32=[&](size_t p){uint32_t v;memcpy(&v,b.data()+p,4);return v;};
  if(b.size()<44||memcmp(b.data(),"RIFF",4)||memcmp(b.data()+8,"WAVE",4))throw std::runtime_error("Invalid audio WAV");
  int format=0,bits=0;size_t start=0,length=0;
  for(size_t p=12;p+8<=b.size();){size_t n=u32(p+4);if(n>b.size()-p-8)throw std::runtime_error("Truncated WAV");if(!memcmp(b.data()+p,"fmt ",4)&&n>=16){format=u16(p+8);channels=u16(p+10);rate=int(u32(p+12));bits=u16(p+22);}if(!memcmp(b.data()+p,"data",4)){start=p+8;length=n;}p+=8+n+(n&1);}
  if(format!=1||bits!=16||channels<1||channels>2||rate<=0||!length||length%(2*channels))throw std::runtime_error("Unsupported WAV encoding");
  samples.resize(length/2);for(size_t i=0;i<samples.size();++i){int16_t v;memcpy(&v,b.data()+start+i*2,2);samples[i]=v/32768.f;}
 }
 float Read(double index,int channel,bool loop)const{size_t count=samples.size()/channels;if(loop&&index>=count)index=std::fmod(index,double(count));if(index<0||index>=count)return 0;size_t i=size_t(index),j=loop?(i+1)%count:std::min(i+1,count-1);float k=float(index-i);int c=std::min(channel,channels-1);return samples[i*channels+c]*(1-k)+samples[j*channels+c]*k;}
};
enum class ScoreCue { Light, Dive, Align, Return };
struct SoundMix {
 int music=2,effects=2;
 static float Gain(int setting){return setting==2?1.f:setting==1?.48f:0.f;}
 static SoundMix Load(const std::string& path){SoundMix m;int a,b;std::ifstream f(path);if(f>>a>>b&&a>=0&&a<=2&&b>=0&&b<=2)m={a,b};return m;}
};
class AudioMixer {
 struct Voice{int id=-1;double frame=0;float gain=0,pan=0,tail=-1;};struct Cue{int id;float gain,pan;};
 std::array<Voice,12> voices_{};std::array<Cue,32> queue_{};std::atomic<unsigned> write_{0},read_{0};
 // Guide commands use a separate slot so muting never clears the effects queue.
 std::array<std::array<std::optional<Wave>,GuideClipCount>,2> guideWaves_;
 std::atomic<unsigned> guideCommand_{0}, completedGuide_{0};unsigned handledGuide_=0;
 std::atomic<int> guideVoice_{0};int playingVoice_=0;Voice guide_;float guideDuck_=1.f;
 std::vector<Wave> waves_;std::array<double,2> beds_{};float level_=0,starMix_=0;
 std::atomic<bool> stellar_{false},paused_{true},externalSpeech_{false};std::atomic<float> target_{.24f};
 std::atomic<float> musicSetting_{1},effectsSetting_{1};float transport_=0;std::atomic<unsigned> scoreTarget_{255u};
 std::array<float,3> scoreMix_{1,0,0};double scoreFrame_=0;std::array<std::optional<Wave>,3> score_;float musicGain_=1,fxGain_=1;bool scoreReady_=false;
 static constexpr int ScoreAccent=20;
 const Wave* Effect(int id)const{return id>=0&&id<int(waves_.size())?&waves_[id]:nullptr;}
public:
 template<class Loader>bool Init(Loader load){
  const char* files[]={"underwater-ambience","whale-call","jelly-pulse","submarine-launch","crab-mechanism","city-resonance","touch-echo","grip-magic","release-water","reef-crystal","reality-reveal","starbed","star-kang","star-xu","star-lou","star-shi","star-chime","portal-open","fish-rustle","joint-servo"};
  waves_.clear();for(auto name:files)waves_.emplace_back(load(std::string("ocean/hi3d-")+name+".wav"));
  try{const char* stems[]={"harbour","trench","court"};for(size_t i=0;i<score_.size();++i)score_[i].emplace(load(std::string("ocean/hi3d-score-")+stems[i]+".wav"));
   scoreReady_=std::all_of(score_.begin(),score_.end(),[&](const auto& s){return s&&s->rate==score_[0]->rate&&s->channels==2&&s->samples.size()==score_[0]->samples.size();});
  }catch(const std::exception&){scoreReady_=false;}
  for(const char* name:{"light","dive","align","return"})try{waves_.emplace_back(load(std::string("ocean/hi3d-score-")+name+".wav"));}catch(const std::exception&){break;}
  return true;
 }
 template<class Loader>bool InitGuide(Loader load){
  bool ok=true;
  for(size_t voice=0;voice<guideWaves_.size();++voice)for(size_t i=0;i<GuideClipCount;++i){try{guideWaves_[voice][i].emplace(load(std::string("ocean/hi3d-guide-")+(voice?"female-":"")+GuideClipNames[i]+".wav"));}catch(const std::exception&){ok=false;}}
  return ok;
 }
 void SetGuideVoice(int voice){guideVoice_.store(voice==1?1:0);}
 void Guide(int id){
  unsigned cue=id>=0&&id<GuideClipCount&&guideWaves_[guideVoice_.load()][id]?unsigned(id+1):0;
  guideCommand_.store(((guideCommand_.load()+64u)&~63u)|cue);
 }
 bool GuideBusy()const{auto command=guideCommand_.load();return (command&63u)!=0&&completedGuide_.load()!=command;}
 void Stellar(bool s){stellar_.store(s);}void Pause(bool p){paused_.store(p);}void Level(float v){if(std::isfinite(v))target_.store(std::clamp(v,0.f,1.f));}
 void MixSettings(SoundMix m){musicSetting_.store(SoundMix::Gain(m.music));effectsSetting_.store(SoundMix::Gain(m.effects));}
 void Speaking(bool speaking){externalSpeech_.store(speaking);}
 void SceneScore(float a,float b,float c){
  const auto w=[](float v){return unsigned(std::lround(std::clamp(v,0.f,1.f)*255));};
  const float total=a+b+c;if(total>.001f)scoreTarget_.store(w(a/total)|(w(b/total)<<8)|(w(c/total)<<16));
 }
 void Accent(ScoreCue accent,float gain=.65f){Play(ScoreAccent+int(accent),gain);}
 void Play(int id,float gain=.6f,float pan=0){if(!std::isfinite(gain)||!std::isfinite(pan)||id>=int(waves_.size()))return;auto w=write_.load();if(w-read_.load()>=queue_.size())return;queue_[w%queue_.size()]={id,std::clamp(gain,0.f,1.f),std::clamp(pan,-1.f,1.f)};write_.store(w+1);}
 void Mix(float* out,int frames,int rate){
  const unsigned command=guideCommand_.load();
  if(command!=handledGuide_){handledGuide_=command;playingVoice_=guideVoice_.load();guide_={int(command&63u)-1,0,.94f,0};}
  const bool paused=paused_.load();
  if((paused&&transport_<=0)||waves_.size()<20||rate<=0){std::fill(out,out+frames*2,0);return;}
  unsigned r=read_.load(),w=write_.load();while(r<w){auto c=queue_[r%queue_.size()];if(c.id<0){for(auto& v:voices_)if(v.id>=0&&v.id<ScoreAccent)v.tail=.14f;}else for(auto& v:voices_)if(v.id<0){v={c.id,0,c.gain,c.pan,-1};break;}++r;}read_.store(r);
  const float target=target_.load(),stellar=stellar_?1.f:0.f,musicTarget=musicSetting_.load(),effectsTarget=effectsSetting_.load();
  const bool external=externalSpeech_.load();const unsigned mix=scoreTarget_.load();float weights[3];
  for(int i=0;i<3;++i)weights[i]=float((mix>>(8*i))&255)/255;
  for(int f=0;f<frames;++f){
   // Fade before freezing playback clocks. Resume the same samples without a gain step.
   transport_=std::clamp(transport_+(paused?-1.f/(rate*.025f):1.f/(rate*.060f)),0.f,1.f);
   if(paused&&transport_<=0){std::fill(out+f*2,out+frames*2,0);break;}
   float duck=1;for(const auto& v:voices_)if(v.id>0&&v.id<ScoreAccent)duck=std::min(duck,1-fxGain_*(v.id==1?.27f:.09f));
   const bool speaking=guide_.id>=0,dialogue=speaking||external;
   guideDuck_+=((dialogue?.40f:1.f)-guideDuck_)*std::min(1.f,1.f/(rate*(dialogue?.09f:.52f)));
   level_+=(target-level_)*std::min(1.f,1.f/(rate*.18f));
   musicGain_+=(musicTarget-musicGain_)*std::min(1.f,1.f/(rate*.06f));fxGain_+=(effectsTarget-fxGain_)*std::min(1.f,1.f/(rate*.06f));
   float value[2]{};
   if(scoreReady_){
    for(int i=0;i<3;++i){scoreMix_[i]+=(weights[i]-scoreMix_[i])*std::min(1.f,1.f/(rate*.26f));if(scoreMix_[i]<.0001f)continue;
     for(int c=0;c<2;++c)value[c]+=score_[i]->Read(scoreFrame_,c,true)*scoreMix_[i];}
    scoreFrame_+=double(score_[0]->rate)/rate;const auto count=score_[0]->samples.size()/2;if(scoreFrame_>=count)scoreFrame_-=count;
   }else{
    starMix_+=std::clamp(stellar-starMix_,-1.f/(rate*.4f),1.f/(rate*.4f));
    for(int c=0;c<2;++c)value[c]=waves_[0].Read(beds_[0],c,true)*(1-starMix_)+waves_[11].Read(beds_[1],c,true)*starMix_;
    for(int i=0;i<2;++i){const auto& wave=waves_[i*11];const auto count=wave.samples.size()/wave.channels;
     beds_[i]+=double(wave.rate)/rate;if(beds_[i]>=count)beds_[i]-=count;
    }
   }
   for(float& c:value)c*=level_*duck*guideDuck_*musicGain_;
   for(auto& v:voices_)if(v.id>0){const auto& wave=*Effect(v.id);const bool cue=v.id>=ScoreAccent;
    const auto count=wave.samples.size()/wave.channels;
    const float env=std::clamp(std::min(float(v.frame/wave.rate/.025),float((count-v.frame)/wave.rate/.07)),0.f,1.f)*(v.tail<0?1.f:v.tail/.14f);
    const float layer=cue?musicGain_*(.30f+.70f*guideDuck_):fxGain_*(.54f+.46f*guideDuck_);
    for(int c=0;c<2;++c)value[c]+=wave.Read(v.frame,c,false)*v.gain*env*layer*(c==0?1-std::max(0.f,v.pan):1+std::min(0.f,v.pan));
    v.frame+=double(wave.rate)/rate;if(v.frame>=count||(v.tail>=0&&(v.tail=std::max(0.f,v.tail-1.f/rate))==0))v.id=-1;}
   if(speaking){
    const auto& wave=*guideWaves_[playingVoice_][guide_.id];
    const auto count=wave.samples.size()/wave.channels;
    const float fade=std::min({1.f,float(guide_.frame/wave.rate/.02),float((count-guide_.frame)/wave.rate/.03)});
    const float speech=wave.Read(guide_.frame,0,false)*guide_.gain*fade;
    value[0]+=speech;value[1]+=speech;
    guide_.frame+=double(wave.rate)/rate;if(guide_.frame>=count){guide_.id=-1;completedGuide_.store(handledGuide_);}
   }
   for(int c=0;c<2;++c)out[f*2+c]=std::tanh(value[c]*.85f)*transport_*transport_;
  }
 }
};
}
