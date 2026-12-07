#pragma once
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>
namespace Hi3dPerf {
using Clock=std::chrono::steady_clock;
inline double Ms(Clock::duration duration){return std::chrono::duration<double,std::milli>(duration).count();}
inline std::string Json(const std::string& s){std::string o="\"";for(unsigned char c:s){if(c=='"'||c=='\\')o+='\\';if(c>=32)o+=char(c);}return o+'"';}
// CPU frame intervals include XR pacing, and are not GPU timestamps. No
// automatic quality changes; device measurements remain visible to analysis.
class Recorder {
 std::ofstream file_;std::vector<double> intervals_,work_;int phase_=-1;double budget_=0;Clock::time_point last_{};bool have_=false;
 void Values(const char* name,const std::vector<double>& values){file_<<",\""<<name<<"\":[";for(size_t i=0;i<values.size();++i){if(i)file_<<',';file_<<values[i];}file_<<']';}
public:
 void Open(const std::string& path,const std::string& device,const std::string& runtime,int width,int height){
  file_.open(path,std::ios::app);if(!file_)return;file_<<std::setprecision(7)<<"{\"type\":\"session\",\"version\":6908,\"device\":"<<Json(device)<<",\"runtime\":"<<Json(runtime)<<",\"widthPerEye\":"<<width<<",\"heightPerEye\":"<<height<<",\"scope\":\"CPU frame intervals and pre-render work; no GPU timing\"}\n";file_.flush();intervals_.reserve(360);work_.reserve(360);
 }
 void Flush(){if(!file_||intervals_.empty())return;file_<<"{\"type\":\"frames\",\"phase\":"<<phase_<<",\"budgetMs\":"<<budget_;Values("frameIntervalsMs",intervals_);Values("preRenderCpuMs",work_);file_<<"}\n";file_.flush();intervals_.clear();work_.clear();}
 void Frame(Clock::time_point start,double cpuMs,int phase,bool active,double periodMs){
  if(!file_)return;if(!active){Flush();have_=false;return;}
  if(phase!=phase_){Flush();phase_=phase;have_=false;}
  budget_=std::isfinite(periodMs)&&periodMs>0?periodMs:0;
  if(have_){double delta=Ms(start-last_);if(std::isfinite(delta)&&delta>0&&std::isfinite(cpuMs)&&cpuMs>=0){intervals_.push_back(delta);work_.push_back(cpuMs);}}
  last_=start;have_=true;if(intervals_.size()>=360)Flush();
 }
 void Load(int slot,double cpuMs,double gpuSubmitCpuMs,double longestUploadMs,size_t bytes){
  if(!file_)return;file_<<"{\"type\":\"asset\",\"slot\":"<<slot<<",\"bytes\":"<<bytes<<",\"readParsePrepareCpuMs\":"<<cpuMs<<",\"gpuSubmissionCpuMs\":"<<gpuSubmitCpuMs<<",\"longestSubmissionCpuMs\":"<<longestUploadMs<<"}\n";file_.flush();
 }
 ~Recorder(){Flush();}
};
}
