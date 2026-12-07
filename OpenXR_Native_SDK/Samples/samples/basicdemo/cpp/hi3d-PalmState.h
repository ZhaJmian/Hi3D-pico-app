#pragma once
#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>

// Platform-independent interaction rules. Rendering never advances a user decision.
namespace Palm {
enum class Stage { Ready, Held, PortalOpen, Shaping, Resonance, Frozen, Result };
enum class Action { Hold, Open, Less, More, TurnLeft, TurnRight, Undo, Dock, Bud, Crown, Ring, Freeze, Save, Pause, Reset };
struct State {
    Stage stage{Stage::Ready};
    bool paused{false}, saved{false}, changed{false};
    float opening{0}, twist{0}, elapsed{0}, stable{0}, previousOpening{0}, previousTwist{0};
    int form{1};
    std::string session;
    static float Clamp(float v) { return std::max(0.f,std::min(1.f,v)); }
    bool Editable() const { return stage==Stage::PortalOpen || stage==Stage::Shaping; }
    bool Apply(Action a) {
        changed=false;
        if(a==Action::Pause) { paused=!paused; return changed=true; }
        if(a==Action::Reset) { const auto old=session; *this=State{};session=old;return changed=true; }
        if(paused) return false;
        switch(a) {
        case Action::Hold: if(stage==Stage::Ready) stage=Stage::Held; else return false; break;
        case Action::Open: if(stage!=Stage::Held) return false;stage=Stage::PortalOpen;elapsed=0;opening=0.25f;break;
        case Action::Less: if(!Editable()) return false; return Shape(opening-0.1f,twist);
        case Action::More: if(!Editable()) return false; return Shape(opening+0.1f,twist);
        case Action::TurnLeft: if(!Editable()) return false;return Shape(opening,twist-0.15f);
        case Action::TurnRight: if(!Editable()) return false;return Shape(opening,twist+0.15f);
        case Action::Undo: if(!Editable()) return false; {float o=opening,t=twist;opening=previousOpening;twist=previousTwist;previousOpening=o;previousTwist=t;stable=0;}break;
        case Action::Dock: if(stage!=Stage::Shaping || stable<0.8f) return false; stage=Stage::Resonance;elapsed=0;break;
        case Action::Bud: case Action::Crown: case Action::Ring:
            if(stage!=Stage::Resonance || elapsed<8.f) return false;
            form=a==Action::Bud?0:a==Action::Crown?1:2;break;
        case Action::Freeze:
            if(stage!=Stage::Resonance || elapsed<8.f) return false;
            stage=Stage::Frozen;opening=form==0?0.f:form==1?0.6f:1.f;twist=0;elapsed=0;break;
        case Action::Save: if(stage!=Stage::Frozen || saved) return false;stage=Stage::Result;saved=true;break;
        default: return false;
        }
        return changed=true;
    }
    bool Shape(float o,float t,bool remember=true) {
        if(paused || !Editable() || !std::isfinite(o) || !std::isfinite(t)) return false;
        o=Clamp(o);t=std::max(-3.141593f,std::min(3.141593f,t));
        if(std::abs(o-opening)<0.0005f && std::abs(t-twist)<0.0005f)return false;
        if(remember){previousOpening=opening;previousTwist=twist;}opening=o;twist=t;stable=0;changed=true;return true;
    }
    void Tick(float dt,bool focused=true) {
        changed=false;if(paused||!focused||!std::isfinite(dt))return;
        dt=std::max(0.f,std::min(0.05f,dt));elapsed+=dt;
        if(stage==Stage::PortalOpen && elapsed>=6.f){stage=Stage::Shaping;elapsed=0;changed=true;}
        if(stage==Stage::Shaping)stable=std::min(10.f,stable+dt);
    }
    std::string Snapshot() const {
        std::ostringstream s;s<<"PALM1 "<<int(stage)<<' '<<opening<<' '<<twist<<' '<<elapsed<<' '<<stable<<' '<<form<<' '<<saved<<' '<<session;return s.str();
    }
    bool Restore(const std::string& text) {
        State x;std::string version;int stageValue=0;std::istringstream in(text);
        if(!(in>>version>>stageValue>>x.opening>>x.twist>>x.elapsed>>x.stable>>x.form>>x.saved>>x.session))return false;
        if(version!="PALM1"||stageValue<0||stageValue>6||!std::isfinite(x.opening)||!std::isfinite(x.twist)||!std::isfinite(x.elapsed)||!std::isfinite(x.stable)||x.opening<0||x.opening>1||std::abs(x.twist)>3.15f||x.elapsed<0||x.stable<0||x.form<0||x.form>2||x.session.find_first_not_of("0123456789-")!=std::string::npos)return false;
        x.stage=static_cast<Stage>(stageValue);if(x.saved!=(x.stage==Stage::Result))return false;
        x.previousOpening=x.opening;x.previousTwist=x.twist;x.paused=true;*this=x;return true;
    }
};
}
