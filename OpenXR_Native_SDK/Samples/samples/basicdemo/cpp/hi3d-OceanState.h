#pragma once
#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>

namespace DigitalPhysical {
struct Dwell {
    int target=-1;
    float elapsed=0;
    bool fired=false;
    void Clear(){target=-1;elapsed=0;fired=false;}
    bool Update(int next,float dt){
        if(next<0){Clear();return false;}
        if(next!=target){target=next;elapsed=0;fired=false;}
        if(std::isfinite(dt)&&dt>0)elapsed+=std::min(dt,.1f);
        if(elapsed>=1.6f&&!fired){fired=true;return true;}return false;
    }
};
enum class Stage { Town, Cards, Generating, Inspecting, Gathering, Miniature, Materializing, PhysicalReady, Reality, Complete };
enum class Action { Enter, Select, Add, Back, Assemble, Materialize, RevealReality, Align, Take, Pause, Reset };
struct State {
    Stage stage=Stage::Town;
    unsigned mask=0;
    int selected=-1;
    float elapsed=0;
    bool paused=false, aligned=false;
    int Count() const { int n=0;for(unsigned m=mask;m;m>>=1)n+=m&1u;return n; }
    bool Apply(Action a,int index=-1) {
        if(a==Action::Reset){*this=State{};return true;}
        if(a==Action::Pause){paused=!paused;return true;}
        if(paused)return false;
        Stage next=stage;
        switch(a){
        case Action::Enter: if(stage!=Stage::Town)return false;next=Stage::Cards;break;
        case Action::Select:
            if(stage!=Stage::Cards||index<0||index>=8)return false;
            selected=index;next=(mask&(1u<<index))?Stage::Inspecting:Stage::Generating;break;
        case Action::Add:
            if(stage!=Stage::Inspecting||selected<0||selected>=8)return false;
            mask|=1u<<selected;next=Stage::Cards;break;
        case Action::Back:
            if(stage!=Stage::Inspecting&&stage!=Stage::Generating)return false;
            next=Stage::Cards;break;
        case Action::Assemble:if(stage!=Stage::Cards||mask!=255)return false;next=Stage::Gathering;break;
        case Action::Materialize:if(stage!=Stage::Miniature)return false;next=Stage::Materializing;break;
        case Action::RevealReality:if(stage!=Stage::PhysicalReady)return false;next=Stage::Reality;aligned=false;break;
        case Action::Align:if(stage!=Stage::Reality)return false;aligned=true;return true;
        case Action::Take:if(stage!=Stage::Reality||!aligned)return false;next=Stage::Complete;break;
        default:return false;
        }
        stage=next;elapsed=0;return true;
    }
    bool Tick(float dt,bool focused) {
        if(paused||!focused||!std::isfinite(dt)||dt<=0)return false;
        elapsed+=std::min(dt,.1f);
        if(stage==Stage::Generating&&elapsed>=4.0f){stage=Stage::Inspecting;elapsed=0;return true;}
        if(stage==Stage::Gathering&&elapsed>=7.0f){stage=Stage::Miniature;elapsed=0;return true;}
        if(stage==Stage::Materializing&&elapsed>=3.0f){stage=Stage::PhysicalReady;elapsed=0;return true;}
        elapsed=std::min(elapsed,3600.f);return false;
    }
    std::string Snapshot() const {std::ostringstream s;s<<1<<' '<<int(stage)<<' '<<mask<<' '<<selected<<' '<<elapsed<<' '<<int(aligned);return s.str();}
    bool Restore(const std::string& text) {
        int version,n,idx,alignment;unsigned bits;float t;std::istringstream in(text);
        if(!(in>>version>>n>>bits>>idx>>t>>alignment)||version!=1||n<0||n>int(Stage::Complete)||bits>255||idx< -1||idx>7||!std::isfinite(t)||t<0||t>3600||(alignment!=0&&alignment!=1))return false;
        in>>std::ws;if(!in.eof())return false;
        if(n>=int(Stage::Gathering)&&bits!=255)return false;
        if((n==int(Stage::Generating)||n==int(Stage::Inspecting))&&idx<0)return false;
        if(n==int(Stage::Complete)&&!alignment)return false;
        stage=Stage(n);mask=bits;selected=idx;elapsed=t;aligned=(stage==Stage::Reality)?false:bool(alignment);paused=true;return true;
    }
};
}
