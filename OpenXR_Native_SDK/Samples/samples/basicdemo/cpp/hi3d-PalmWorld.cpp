#include "AndroidOpenXrProgram.h"
#include "GltfModel.h"
#include "Mesh.h"
#include "Cube.h"
#include "GuiWindow.h"
#include "GuiPlane.h"
#include "ImGuiRenderer.h"
#include "hi3d-PalmState.h"
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <mutex>
#include <cstdio>
#include <atomic>
#include <aaudio/AAudio.h>

using namespace PVRSampleFW;
namespace {
constexpr float Pi=3.14159265359f;
XrQuaternionf Yaw(float a){return {0,std::sin(a/2),0,std::cos(a/2)};}
XrQuaternionf Mul(XrQuaternionf a,XrQuaternionf b){return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};}
float YawOf(XrQuaternionf q){return std::atan2(2*(q.w*q.y+q.x*q.z),1-2*(q.y*q.y+q.x*q.x));}
float Distance(XrVector3f a,XrVector3f b){return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z));}
float Smooth(float x){x=Palm::State::Clamp(x);return x*x*(3-2*x);}
class Chime {
public:
    ~Chime(){if(stream_){AAudioStream_requestStop(stream_);AAudioStream_close(stream_);}}
    void Start(){AAudioStreamBuilder* b=nullptr;if(AAudio_createStreamBuilder(&b)!=AAUDIO_OK)return;
        AAudioStreamBuilder_setDirection(b,AAUDIO_DIRECTION_OUTPUT);AAudioStreamBuilder_setFormat(b,AAUDIO_FORMAT_PCM_FLOAT);
        AAudioStreamBuilder_setChannelCount(b,1);AAudioStreamBuilder_setSampleRate(b,48000);
        AAudioStreamBuilder_setDataCallback(b,Callback,this);
        if(AAudioStreamBuilder_openStream(b,&stream_)==AAUDIO_OK){sample_rate_=AAudioStream_getSampleRate(stream_);AAudioStream_requestStart(stream_);}AAudioStreamBuilder_delete(b);}
    void Play(float frequency){frequency_.store(frequency);remaining_.store(sample_rate_);}
    void Quiet(bool value){quiet_.store(value);}
private:
    static aaudio_data_callback_result_t Callback(AAudioStream*,void* user,void* data,int32_t count){
        auto* self=static_cast<Chime*>(user);auto* out=static_cast<float*>(data);
        int initial=self->remaining_.load();int remaining=initial;const float f=self->frequency_.load();
        for(int i=0;i<count;++i){float v=0;if(remaining>0&&!self->quiet_.load()){float envelope=float(remaining)/self->sample_rate_;v=.06f*envelope*envelope*(std::sin(self->phase_)+.22f*std::sin(2.5f*self->phase_));self->phase_+=2*Pi*f/self->sample_rate_;if(self->phase_>2*Pi)self->phase_-=2*Pi;}if(remaining>0)--remaining;out[i]=v;}
        // Do not overwrite a newly requested note from the render thread.
        self->remaining_.compare_exchange_strong(initial,remaining);
        return AAUDIO_CALLBACK_RESULT_CONTINUE;
    }
    AAudioStream* stream_{nullptr};std::atomic<int> remaining_{0};std::atomic<float> frequency_{440};std::atomic<bool> quiet_{false};int sample_rate_{48000};float phase_{0};
};
}

class PalmWorld final:public AndroidOpenXrProgram {
public:
    explicit PalmWorld(const std::shared_ptr<Configurations>& c):AndroidOpenXrProgram(c){}
    std::string GetApplicationName() override{return "Palm World";}
    bool CustomizedAppPostInit() override {
        if(!AndroidOpenXrProgram::CustomizedAppPostInit())return false;
        storage_=android_app_->activity->internalDataPath;
        ExtractFont();
        state_.session=NewSession();std::ifstream in(storage_+"/hi3d-palm-session.txt");std::string saved;std::getline(in,saved);
        if(!saved.empty()&&state_.Restore(saved))message_="已恢复上次完整阶段，点击继续。";
        seed_=Load("hi3d-starcore-runtime.glb");base_=Load("hi3d-base.glb");petal_source_=Load("hi3d-petal.glb");
        for(int i=0;i<3;++i)forms_[i]=Load(i==0?"hi3d-bud.glb":i==1?"hi3d-crown.glb":"hi3d-ring.glb");
        floor_=Box({.018f,.036f,.07f,1});floor_->SetScale({50,.025f,50});floor_->SetPose({{0,0,0,1},{0,-1.6f,-5}});
        for(int i=0;i<5;++i){floor_rings_[i]=Ring(.004f,{.035f,.15f,.2f,1});floor_rings_[i]->SetScale({float(i+1)*1.2f,1,float(i+1)*1.2f});floor_rings_[i]->SetPose({{0,0,0,1},{0,-1.58f,0}});}
        pedestal_=Box({.032f,.06f,.1f,1});pedestal_->SetScale({.35f,.75f,.35f});pedestal_->SetPose({{0,0,0,1},{0,-1.2f,-.65f}});
        for(int i=0;i<2;++i){handles_[i]=Ring(.09f,{.2f,.85f,.95f,1});handles_[i]->SetScale({.035f,.035f,.035f});}
        socket_=Ring(.07f,{.9f,.6f,.17f,1});socket_->SetScale({.075f,.075f,.075f});socket_->SetPose({{.7071068f,0,0,.7071068f},socket_position_});
        for(int i=0;i<6;++i){portal_[i]=Ring(.015f,{.13f,.42f,.55f,1});crowns_[i]=Ring(.008f,{.9f,.57f,.19f,1});}
        for(int i=0;i<24;++i){rays_[i]=Box({.65f,.42f,.13f,1});rays_[i]->SetVisible(false);}
        AddPanel();UpdateStatus();chime_.Start();last_frame_=std::chrono::steady_clock::now();return true;
    }
    bool CustomizedXrInputHandlerSetup() override{return AndroidOpenXrProgram::CustomizedXrInputHandlerSetup();}
    bool CustomizedPreRenderFrame() override {
        const auto now=std::chrono::steady_clock::now();const float dt=std::min(.05f,std::chrono::duration<float>(now-last_frame_).count());last_frame_=now;
        if(!loaded_&&!load_failed_){try{for(auto& f:loaders_)if(f)f();bool all=seed_->IsValid()&&base_->IsValid()&&petal_source_->IsValid();for(auto& f:forms_)all=all&&f->IsValid();if(all){CreatePetals();loaded_=true;UpdateStatus();}}catch(const std::exception& e){load_failed_=true;message_="场景资产加载失败，请重新启动；仍失败请查看日志。";PLOGE("Palm asset load failed: %s",e.what());UpdateStatus();}}
        const bool focused=IsSessionFocused();chime_.Quiet(state_.paused||!focused);
        const uint32_t pressed=current_frame_in_.all_buttons_bitmask&~last_buttons_;last_buttons_=current_frame_in_.all_buttons_bitmask;
        if(focused&&(pressed&XrFrameIn::kButtonMenu))Queue(Palm::Action::Pause);
        if(focused&&(pressed&XrFrameIn::kButtonB))Queue(Palm::Action::Undo);
        std::vector<Palm::Action> actions;{std::lock_guard<std::mutex> l(mutex_);actions.swap(actions_);}
        for(auto a:actions){
            if(!loaded_&&a!=Palm::Action::Pause&&a!=Palm::Action::Reset)continue;
            if(a==Palm::Action::Reset){state_.session=NewSession();center_={0,-.72f,-.65f};held_hand_=-1;core_hand_=-1;dual_=false;}
            if(state_.Apply(a)){if(a==Palm::Action::Dock)core_hand_=-1;if(a==Palm::Action::Save&&!SaveResult()){state_.stage=Palm::Stage::Frozen;state_.saved=false;message_="保存失败，请重试。";}else message_.clear();Persist();Feedback();UpdateStatus();}
            else if(a==Palm::Action::Dock){message_="请先驭光，保持姿态一秒，再将光核放入金色槽位。";UpdateStatus();}
            else if(a==Palm::Action::Freeze){message_="等待八秒世界回应完成，再确认凝形。";UpdateStatus();}
        }
        if(loaded_&&focused&&!state_.paused)Input(dt);else{held_hand_=-1;core_hand_=-1;dual_=false;joystick_active_=false;for(int i=0;i<2;++i)grip_down_[i]=false;}
        state_.Tick(dt,focused);if(state_.changed){Persist();Feedback();UpdateStatus();}
        status_clock_+=dt;if(status_clock_>.2f){status_clock_=0;UpdateStatus();}
        persist_clock_+=dt;if(persist_clock_>2.f){persist_clock_=0;if(loaded_)Persist();}
        if(loaded_)RenderWorld();return true;
    }
private:
    std::string NewSession()const{return std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());}
    bool AtomicWrite(const std::string& path,const std::string& value){const std::string temp=path+".tmp";{std::ofstream out(temp,std::ios::binary|std::ios::trunc);if(!out)return false;out<<value;out.flush();if(!out)return false;}return std::rename(temp.c_str(),path.c_str())==0;}
    void Persist(){if(!AtomicWrite(storage_+"/hi3d-palm-session.txt",state_.Snapshot()))PLOGW("Palm checkpoint write failed");}
    bool SaveResult(){const char* names[]={"bud","crown","ring"};std::string path=storage_+"/hi3d-palm-"+state_.session+".json";std::ifstream existing(path);if(existing.good())return true;
        const std::string json="{\n  \"schema\": \"hi3d-palm-result-v1\",\n  \"session\": \""+state_.session+"\",\n  \"form\": \""+names[state_.form]+"\",\n  \"asset\": \"hi3d-"+names[state_.form]+".glb\",\n  \"opening\": "+std::to_string(state_.opening)+",\n  \"twist\": 0,\n  \"physicalUnit\": \"meter\",\n  \"printStatus\": \"digital-validation-only\"\n}\n";
        return AtomicWrite(path,json);
    }
    void ExtractFont(){auto bytes=LoadFileFromAsset("hi3d-NotoSansCJKsc-Regular.otf");const std::string path=storage_+"/hi3d-chinese.otf";std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());out.close();ImGuiRenderer::GetInstance()->SetFontFile(path);}
    std::shared_ptr<GltfModel> Load(const char* file){auto p=std::make_shared<GltfModel>();const std::string path=std::string("palm/")+file;p->SetBuilderFunction([this,path](){return Gltf::ModelBuilder(LoadGLTF(LoadFileFromAsset(path)));},true);loaders_.push_back(p->BuildObject(graphics_plugin_->GetPbrResources()));p->SetVisible(false);p->SetMovable(false);scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(p);return p;}
    void CreatePetals(){for(int i=0;i<12;++i){petals_[i]=Clone();world_petals_[i]=Clone();}}
    std::shared_ptr<GltfModel> Clone(){auto p=std::make_shared<GltfModel>();p->ShareGeometryFrom(*petal_source_,graphics_plugin_->GetPbrResources());p->SetMovable(false);scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(p);return p;}
    std::shared_ptr<Mesh> Box(XrColor4f c){auto m=std::make_shared<Mesh>();std::vector<XrVector3f> v(std::begin(CUBE_POS_VERTICES),std::end(CUBE_POS_VERTICES));std::vector<uint32_t> idx(std::begin(CUBE_INDICES),std::end(CUBE_INDICES));m->BuildObject(v,idx,c);m->EnableWireframe(false);m->SetMovable(false);scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(m);return m;}
    std::shared_ptr<Mesh> Ring(float thickness,XrColor4f c){std::vector<XrVector3f> v;std::vector<uint32_t> idx;const int segments=96,sides=8;
        for(int i=0;i<segments;++i)for(int j=0;j<sides;++j){float a=2*Pi*i/segments,b=2*Pi*j/sides;v.push_back({(1+thickness*std::cos(b))*std::cos(a),thickness*std::sin(b),(1+thickness*std::cos(b))*std::sin(a)});}
        for(int i=0;i<segments;++i)for(int j=0;j<sides;++j){uint32_t a=i*sides+j,b=((i+1)%segments)*sides+j,c1=((i+1)%segments)*sides+(j+1)%sides,d=i*sides+(j+1)%sides;idx.insert(idx.end(),{a,c1,b,a,d,c1});}
        auto m=std::make_shared<Mesh>();m->BuildObject(v,idx,c);m->EnableWireframe(false);m->SetMovable(false);scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(m);return m;
    }
    void Feedback(){chime_.Play(state_.stage==Palm::Stage::Resonance?220.f:state_.stage==Palm::Stage::Result?660.f:440.f);const auto input=GetInputState();for(int i=0;i<2;++i)if(current_frame_in_.controller_actives[i]){XrHapticVibration v{XR_TYPE_HAPTIC_VIBRATION};v.amplitude=.25f;v.duration=25000000;v.frequency=XR_FREQUENCY_UNSPECIFIED;XrHapticActionInfo info{XR_TYPE_HAPTIC_ACTION_INFO};info.action=input.vibrate_action;info.subactionPath=input.controller_subaction_paths[i];xrApplyHapticFeedback(GetXrSession(),&info,reinterpret_cast<const XrHapticBaseHeader*>(&v));}}
    void Input(float dt){
        const auto& f=current_frame_in_;bool grips[2],tracked[2];const auto xrInput=GetInputState();
        for(int i=0;i<2;++i){XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
            const XrSpaceLocationFlags required=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_TRACKED_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
            tracked[i]=f.controller_actives[i]&&XR_SUCCEEDED(xrLocateSpace(xrInput.controller_grip_spaces[i],app_space_,f.predicted_display_time,&loc))&&(loc.locationFlags&required)==required;
            grips[i]=tracked[i]&&f.controller_grip_value[i]>.65f;
        }
        if(held_hand_>=0&&!grips[held_hand_]){held_hand_=-1;Persist();}
        if(state_.stage==Palm::Stage::Ready||state_.stage==Palm::Stage::Held){for(int i=0;i<2;++i)if(grips[i]&&!grip_down_[i]&&Distance(f.controller_poses[i].position,{center_.x,center_.y+.095f,center_.z})<.3f){held_hand_=i;if(state_.Apply(Palm::Action::Hold)){Feedback();Persist();}}}
        if(held_hand_>=0&&state_.stage==Palm::Stage::Held){center_=f.controller_poses[held_hand_].position;center_.y-=.095f;}
        const bool both=grips[0]&&grips[1]&&Distance(f.controller_poses[0].position,center_)<.8f&&Distance(f.controller_poses[1].position,center_)<.8f;
        if(both&&(state_.stage==Palm::Stage::Held||state_.Editable())){
            const float distance=Distance(f.controller_poses[0].position,f.controller_poses[1].position);
            if(!dual_){dual_=true;start_distance_=distance;start_opening_=state_.opening;start_yaw_=YawOf(f.controller_poses[1].orientation);start_twist_=state_.twist;state_.previousOpening=state_.opening;state_.previousTwist=state_.twist;held_hand_=-1;}
            if(state_.stage==Palm::Stage::Held&&distance-start_distance_>.06f){state_.Apply(Palm::Action::Open);Feedback();Persist();start_opening_=state_.opening;start_distance_=distance;}
            if(state_.Editable()){float dy=YawOf(f.controller_poses[1].orientation)-start_yaw_;dy=std::atan2(std::sin(dy),std::cos(dy));state_.Shape(start_opening_+(distance-start_distance_)*1.8f,start_twist_+dy,false);}
        }else dual_=false;
        if(state_.Editable()&&!dual_){const auto stick=f.right_joystick_position;const bool active=tracked[1]&&(std::abs(stick.x)>.2f||std::abs(stick.y)>.2f);
            if(active){if(!joystick_active_){state_.previousOpening=state_.opening;state_.previousTwist=state_.twist;}state_.Shape(state_.opening+stick.y*dt*.4f,state_.twist+stick.x*dt,false);}joystick_active_=active;
        }else joystick_active_=false;
        if(state_.stage==Palm::Stage::Shaping&&state_.stable>=.8f){for(int i=0;i<2;++i){if(grips[i]&&!grip_down_[i]&&Distance(f.controller_poses[i].position,{center_.x,center_.y+.095f,center_.z})<.2f)core_hand_=i;if(core_hand_==i&&(!grips[i]||!tracked[i])){if(tracked[i]&&Distance(f.controller_poses[i].position,socket_position_)<.14f)Queue(Palm::Action::Dock);core_hand_=-1;}}}
        for(int i=0;i<2;++i)grip_down_[i]=grips[i];
    }
    void RenderWorld(){
        const bool frozen=state_.stage==Palm::Stage::Frozen||state_.stage==Palm::Stage::Result;
        const bool opened=int(state_.stage)>=int(Palm::Stage::PortalOpen);
        const float expansion=state_.stage==Palm::Stage::PortalOpen?Smooth(state_.elapsed/6.f):opened?1.f:0.f;
        const float collapse=frozen?1.f-Smooth(state_.elapsed/3.f):1.f;
        const float response=state_.stage==Palm::Stage::Resonance?Smooth(state_.elapsed/8.f):frozen?1.f:0.f;
        auto* lighting=dynamic_cast<Pbr::GLResources*>(graphics_plugin_->GetPbrResources());
        if(lighting)lighting->SetLight({.3f,.75f,.6f},{1.f+response*.2f,.93f,1.04f-response*.32f});
        base_->SetVisible(!frozen);base_->SetPose({{0,0,0,1},center_});
        seed_->SetVisible(!frozen);seed_->SetPose({Yaw(state_.twist),state_.stage==Palm::Stage::Resonance?socket_position_:core_hand_>=0?current_frame_in_.controller_poses[core_hand_].position:XrVector3f{center_.x,center_.y+.095f,center_.z}});
        for(int f=0;f<3;++f){forms_[f]->SetVisible(frozen&&f==state_.form);forms_[f]->SetPose({{0,0,0,1},center_});}
        for(int i=0;i<12;++i){const float a=2*Pi*i/12+state_.twist,tilt=state_.opening*.6f;const auto q=Mul(Yaw(a),{0,0,-std::sin(tilt/2),std::cos(tilt/2)});
            petals_[i]->SetVisible(!frozen);petals_[i]->SetPose({q,{center_.x+.023f*std::cos(a),center_.y+.018f,center_.z-.023f*std::sin(a)}});
            const float scale=80.f*expansion*collapse;world_petals_[i]->SetVisible(scale>.01f);world_petals_[i]->SetScale({scale,scale,scale});world_petals_[i]->SetPose({q,{scale*.023f*std::cos(a),-1.58f+scale*.018f,-9.f-scale*.023f*std::sin(a)}});
        }
        for(int i=0;i<2;++i){handles_[i]->SetVisible(!frozen);handles_[i]->SetPose({{.7071068f,0,0,.7071068f},{center_.x+(i==0?-1:1)*(.09f+state_.opening*.08f),center_.y+.09f,center_.z}});}
        socket_->SetVisible(state_.stage==Palm::Stage::Shaping||state_.stage==Palm::Stage::Resonance);
        for(int i=0;i<6;++i){const float size=(1.15f+i*.08f)*expansion*collapse;portal_[i]->SetVisible(size>.01f);portal_[i]->SetScale({size,size,size});portal_[i]->SetPose({{.7071068f,0,0,.7071068f},{0,.15f,-3.1f-i*.15f}});
            const float gate=Smooth(response*1.8f-i*.13f);const float r=(3.8f+i*.65f)*expansion*collapse;crowns_[i]->SetVisible(r>.01f&&gate>.02f);crowns_[i]->SetScale({r,1,r});crowns_[i]->SetPose({Yaw(i*.1f),{0,3.1f+i*.5f,-8.5f}});
        }
        for(int i=0;i<24;++i){const float a=2*Pi*i/24;const float gate=Smooth(response*2-i/24.f);rays_[i]->SetVisible(gate>.01f&&collapse>.01f);rays_[i]->SetScale({.018f,.018f,4.f*gate*collapse});rays_[i]->SetPose({Yaw(a),{std::sin(a)*4.4f,-1.55f,-8.5f+std::cos(a)*4.4f}});}
    }
    void Queue(Palm::Action a){std::lock_guard<std::mutex> l(mutex_);actions_.push_back(a);}
    void AddPanel(){GuiWindow::Builder b;panel_=b.SetTitle("掌心造境").SetSize(1000,890).SetBgColor(.025f,.05f,.1f,.98f).SetTextColor(.92f,.9f,.8f,1).SetFontSize(28).SetText("开界 · 驭光 · 凝形\n射线指向按钮，扳机确认；握键抓取星核与两侧环柄。").Build();
        struct Button{const char* name;int x,y;Palm::Action action;};
        const Button buttons[]={{"拿起星核",25,145,Palm::Action::Hold},{"打开世界",515,145,Palm::Action::Open},{"收拢 −",25,235,Palm::Action::Less},{"展开 +",515,235,Palm::Action::More},{"向左转环",25,325,Palm::Action::TurnLeft},{"向右转环",515,325,Palm::Action::TurnRight},{"撤销形变",25,415,Palm::Action::Undo},{"光核入槽 · 回应",515,415,Palm::Action::Dock},{"芽",25,505,Palm::Action::Bud},{"冠",350,505,Palm::Action::Crown},{"环",675,505,Palm::Action::Ring},{"确认凝形",25,595,Palm::Action::Freeze},{"保存作品编号",515,595,Palm::Action::Save},{"暂停 / 继续",25,795,Palm::Action::Pause},{"重新体验",515,795,Palm::Action::Reset}};
        for(const auto& v:buttons){auto action=v.action;int id=panel_->AddButton(v.name,v.x,v.y,[this,action](){Queue(action);});panel_->SetComponentSize(id,v.y==505?300:460,64);panel_->SetComponentTextSize(id,28);panel_->SetComponentBgColor(id,.08f,.2f,.26f,1);}
        status_id_=panel_->AddText("正在载入真实场景资产…",25,680);panel_->SetComponentSize(status_id_,950,105);panel_->SetComponentTextSize(status_id_,24);
        scenes_.at(SAMPLE_SCENE_TYPE_GUI).AddObject(std::make_shared<GuiPlane>(XrPosef{{0,0,0,1},{-1.12f,-.1f,-1.65f}},XrVector3f{.9f,.8f,1},panel_));
    }
    void UpdateStatus(){if(!panel_)return;const char* stages[]={"准备 · 拿起掌心星核","掌心 · 拉开两侧环柄","开界 · 光穹正在展开","驭光 · 双手拉距，右手转环","共鸣 · 世界回应","凝形 · 已吸附到打印终态","完成 · 作品已保存"};const char* names[]={"芽","冠","环"};std::string text=loaded_?stages[int(state_.stage)]:load_failed_?"载入失败":"正在载入真实场景资产…";
        text+="  |  "+std::string(names[state_.form])+"  开度 "+std::to_string(int(state_.opening*100))+"%";
        if(state_.paused)text+="  [已暂停]";
        if(state_.stage==Palm::Stage::Resonance)text+=state_.elapsed>=8.f?"\n请选择芽 / 冠 / 环，再确认凝形。":"\n光沿肋片传播，请欣赏八秒世界回应。";
        else if(state_.stage==Palm::Stage::Result)text+="\n作品编号 "+state_.session+"；实体文件与凝形预览同版。";
        else if(state_.stage==Palm::Stage::Shaping)text+="\n稳定后把光核放入金色槽；也可点击入槽按钮。";
        else text+="\n单手可用面板完整体验；右摇杆调开度与转环。";
        if(!message_.empty())text+="\n"+message_;panel_->UpdateText(status_id_,text.c_str());
    }
    Palm::State state_;std::string storage_,message_;std::shared_ptr<GuiWindow> panel_;int status_id_{-1};
    std::vector<std::function<void()>> loaders_;std::shared_ptr<GltfModel> seed_,base_,petal_source_;std::array<std::shared_ptr<GltfModel>,3> forms_;std::array<std::shared_ptr<GltfModel>,12> petals_,world_petals_;
    std::shared_ptr<Mesh> floor_,pedestal_,socket_;std::array<std::shared_ptr<Mesh>,2> handles_;std::array<std::shared_ptr<Mesh>,5> floor_rings_;std::array<std::shared_ptr<Mesh>,6> portal_,crowns_;std::array<std::shared_ptr<Mesh>,24> rays_;
    std::mutex mutex_;std::vector<Palm::Action> actions_;Chime chime_;bool loaded_{false},load_failed_{false},dual_{false},joystick_active_{false};bool grip_down_[2]{false,false};int held_hand_{-1},core_hand_{-1};uint32_t last_buttons_{0};
    XrVector3f center_{0,-.72f,-.65f},socket_position_{.3f,-.55f,-.8f};float start_distance_{0},start_opening_{0},start_yaw_{0},start_twist_{0},status_clock_{0},persist_clock_{0};std::chrono::steady_clock::time_point last_frame_;
};
void android_main(struct android_app* app){auto c=std::make_shared<Configurations>();c->target_refresh_rate="72";auto p=std::make_shared<PalmWorld>(c);p->Run(app);}
