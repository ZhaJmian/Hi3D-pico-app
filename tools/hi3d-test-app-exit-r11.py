"""Compile the actual app-exit method with recording Android/OpenXR adapters."""
from pathlib import Path
import json
import subprocess

P = Path(__file__).resolve().parents[1]
S = P / 'OpenXR_Native_SDK/Samples'
C = S / 'samples/basicdemo/cpp'
source = (C / 'hi3d-DigitalPhysical.cpp').read_text()
start = source.index(' void ExitApplication(){')
opening = source.index('{', start)
depth = 1
end = opening + 1
while depth:
    depth += (source[end] == '{') - (source[end] == '}')
    end += 1
method = source[start:end]
assert 'ANativeActivity_finish' in method and 'xrRequestExitSession' in method
assert all(term not in method for term in ['SaveResult', 'Act::Reset', 'std::exit(', 'kill(', 'state_='])
code = r'''
#include "hi3d-Interaction.h"
#include <openxr/openxr.h>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
using namespace Tabletop;
std::vector<std::string> calls;
XrResult runtimeResult=XR_SUCCESS;
struct FakeActivity{};
struct FakeApp{FakeActivity* activity;};
FakeActivity activity;
FakeApp androidApp{&activity};
XRAPI_ATTR XrResult XRAPI_CALL xrRequestExitSession(XrSession session){assert(session!=XR_NULL_HANDLE);calls.push_back("xr-exit");return runtimeResult;}
void ANativeActivity_finish(FakeActivity* target){assert(target==&activity);calls.push_back("android-finish");}
#define PLOGI(...) ((void)0)
struct Audio {
 void StopEffects(){calls.push_back("stop-effects");}
 void Pause(bool value){assert(value);calls.push_back("pause-audio");}
};
struct EntryIntent {int pending=1;void Cancel(){pending=-1;}};
struct App {
 State state_;Attention attention_;Audio audio_;EntryIntent entry_intent_;
 bool exit_requested_=false,confirmation_open_=true,view_menu_=true,running=true;
 float spin_=2;std::string saved;FakeApp* android_app_=&androidApp;
 void ReleaseGrabs(){calls.push_back("release-input");}
 void Persist(){saved=state_.Snapshot();calls.push_back("persist");}
 void ConfigureAudioFocus(bool active){assert(!active);calls.push_back("abandon-audio-focus");}
 bool IsSessionRunning()const{return running;}
 XrSession GetXrSession()const{return (XrSession)17;}
''' + method + r'''
};
int main(){
 int cases=0;
 for(int phase=0;phase<=24;++phase)for(bool paused:{false,true})for(bool running:{false,true})for(XrResult result:{XR_SUCCESS,XR_ERROR_RUNTIME_FAILURE}){
  calls.clear();runtimeResult=result;App app;app.running=running;
  app.state_.phase=Phase(phase);app.state_.assembled=phase>=int(Phase::Quiet);app.state_.paused=paused;
  app.state_.elapsed=2.5f;const auto before=app.state_.Snapshot();
  app.ExitApplication();assert(app.exit_requested_&&app.state_.paused&&app.saved==before);
  assert(!app.confirmation_open_&&!app.view_menu_&&app.entry_intent_.pending==-1&&app.spin_==0);
  assert(app.state_.phase==Phase(phase));
  std::vector<std::string> expected{"release-input","persist","stop-effects","pause-audio","abandon-audio-focus"};
  if(running)expected.push_back("xr-exit");expected.push_back("android-finish");
  assert(calls==expected);app.ExitApplication();assert(calls==expected);++cases;
 }
 std::cout<<"PASS "<<cases<<" production ExitApplication cases: all phases, paused/running combinations, XR success/failure; progress saved, sound/input stopped, Android activity finishes exactly once, no forced kill or fake Take\n";
}
'''
temp = P / 'tmp'
records = P / 'records'
temp.mkdir(exist_ok=True)
records.mkdir(exist_ok=True)
cpp = temp / 'hi3d-app-exit-r11-extracted.cpp'
binary = temp / 'hi3d-app-exit-r11-extracted'
cpp.write_text(code)
subprocess.run(['clang++', '-std=c++17', '-O2', str(cpp), '-I', str(C),
                '-I', str(P / 'OpenXR_Native_SDK/OpenXR'), '-o', str(binary)], check=True)
output = subprocess.run([str(binary)], capture_output=True, text=True, check=True).stdout.strip()
(records / 'hi3d-app-exit-r11-tests.json').write_text(json.dumps({
    'status': 'passed', 'productionMethod': 'TabletopWorld::ExitApplication',
    'cases': 200, 'check': output, 'actualAndroidDevice': 'not-run'
}, ensure_ascii=False, indent=2))
print(output)
