from pathlib import Path
import argparse,json,subprocess
P=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('--baseline',type=Path);args=parser.parse_args()
source=P/'OpenXR_Native_SDK/Samples/framework/src/openxrWrapper/BasicOpenXrWrapper.cpp'
def method(path):
 s=path.read_text();start=s.index('    void BasicOpenXrWrapper::GetSystemProperties() {');pos=s.index('{',start);depth=1;end=pos+1
 while depth:
  depth+=(s[end]=='{')-(s[end]=='}');end+=1
 return s[start:end]
prefix=r'''
#include <openxr/openxr.h>
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <cstring>
#define PLOGI(...) ((void)0)
void checked(XrResult r){if(XR_FAILED(r))throw std::runtime_error("mock query failure");}
#define CHECK_XRCMD(cmd) checked(cmd)
#define CHECK_XRRESULT(result,name) checked(result)
bool support=true,fail=false;int visited=0,gazeVisited=0;
XrResult xrGetSystemProperties(XrInstance,XrSystemId,XrSystemProperties* properties){
 if(fail)return XR_ERROR_RUNTIME_FAILURE;
 for(auto* item=static_cast<XrBaseOutStructure*>(properties->next);item;item=item->next){
  assert(++visited<40);
  switch(item->type){
   case XR_TYPE_SYSTEM_PASSTHROUGH_PROPERTIES_FB:reinterpret_cast<XrSystemPassthroughPropertiesFB*>(item)->supportsPassthrough=support;break;
   case XR_TYPE_SYSTEM_PASSTHROUGH_PROPERTIES2_FB:reinterpret_cast<XrSystemPassthroughProperties2FB*>(item)->capabilities=support?XR_PASSTHROUGH_CAPABILITY_BIT_FB|XR_PASSTHROUGH_CAPABILITY_COLOR_BIT_FB:0;break;
   case XR_TYPE_SYSTEM_EYE_GAZE_INTERACTION_PROPERTIES_EXT:++gazeVisited;reinterpret_cast<XrSystemEyeGazeInteractionPropertiesEXT*>(item)->supportsEyeGazeInteraction=XR_TRUE;break;
   case XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT:reinterpret_cast<XrSystemHandTrackingPropertiesEXT*>(item)->supportsHandTracking=XR_TRUE;break;
   default:assert(false);
  }
 }
 std::strcpy(properties->systemName,"mock-runtime");return XR_SUCCESS;
}
class BasicOpenXrWrapper{
public:
 XrSystemProperties system_properties_{XR_TYPE_SYSTEM_PROPERTIES};XrInstance xr_instance_{};XrSystemId xr_system_id_=1;bool eye_tracking_supported_=false,eye=true;
 bool IsExtensionEnabled(const char*){return eye;}
 void GetSystemProperties();
};
'''
suffix=r'''
int main(){int scenarios=0;
 for(bool eyes:{false,true})for(bool supported:{false,true})for(bool error:{false,true}){
  BasicOpenXrWrapper wrapper;wrapper.eye=eyes;support=supported;fail=error;
  XrSystemHandTrackingPropertiesEXT hand{XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT};
  XrSystemPassthroughProperties2FB second{XR_TYPE_SYSTEM_PASSTHROUGH_PROPERTIES2_FB};second.next=&hand;
  XrSystemPassthroughPropertiesFB first{XR_TYPE_SYSTEM_PASSTHROUGH_PROPERTIES_FB};first.next=&second;wrapper.system_properties_.next=&first;
  bool didThrow=false;visited=gazeVisited=0;
  try{wrapper.GetSystemProperties();}catch(const std::runtime_error&){didThrow=true;}
  assert(didThrow==error);
#if OLD_BASELINE
  assert(first.supportsPassthrough==XR_FALSE&&second.capabilities==0&&hand.supportsHandTracking==XR_FALSE);
  if(!error)assert(wrapper.system_properties_.next==nullptr);
#else
  assert(wrapper.system_properties_.next==&first&&first.next==&second&&second.next==&hand&&hand.next==nullptr);
  if(!error){assert(first.supportsPassthrough==supported);assert(bool(second.capabilities&XR_PASSTHROUGH_CAPABILITY_BIT_FB)==supported);assert(hand.supportsHandTracking==XR_TRUE);assert(wrapper.eye_tracking_supported_==eyes);assert(gazeVisited==int(eyes));
   for(int i=0;i<3;++i){visited=gazeVisited=0;wrapper.GetSystemProperties();assert(wrapper.system_properties_.next==&first&&gazeVisited==int(eyes));}
  }
#endif
  ++scenarios;
 }
#if OLD_BASELINE
 std::cout<<"REPRODUCED r8: actual production query drops passthrough/other-feature outputs with and without gaze extension (8 mock-runtime scenarios)\n";
#else
 std::cout<<"PASS fixed production query: gaze and passthrough/hand property outputs coexist; correct supported/unsupported results; restored pointers on success/failure; repeat queries contain no stale local pointer (8 mock-runtime scenarios)\n";
#endif
}
'''
out=P/'tmp';out.mkdir(exist_ok=True);records=P/'records';records.mkdir(exist_ok=True);results=[]
for name,path,old in ([('r8',args.baseline,True)] if args.baseline else [])+[('r9',source,False)]:
 cpp=out/f'hi3d-system-properties-{name}.cpp';exe=out/f'hi3d-system-properties-{name}'
 cpp.write_text(prefix+method(path)+suffix)
 subprocess.run(['clang++','-std=c++17','-O2','-DOLD_BASELINE='+str(int(old)),str(cpp),'-I',str(P/'OpenXR_Native_SDK/OpenXR'),'-o',str(exe)],check=True)
 result=subprocess.run([str(exe)],capture_output=True,text=True,check=True);results.append(result.stdout.strip());print(result.stdout,end='')
(records/'hi3d-mr-properties-tests.json').write_text(json.dumps({'status':'passed','checks':results,'scope':'Compiles the actual production GetSystemProperties method against a mock xrGetSystemProperties. No real headset or camera.'},indent=2))
