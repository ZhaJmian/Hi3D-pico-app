#pragma once
#include "hi3d-InteractionTargets.h"
namespace Tabletop {
inline const char* ScreenSizeLabel(int i){return i==0?"紧凑 80%":i==2?"宽展 120%":"标准 100%";}
template<class Add> inline void RegisterPanel(Add add){
  add("摆放到桌面",Act::Place);add("操作指南",Act::Guide);add("收起菜单",Act::Tools);add("语音：男声",Act::VoiceGuide);add("配乐：正常",Act::MusicLevel);add("音效：正常",Act::EffectsLevel);add("环境：环绕",Act::Environment);add("上一页",Act::GuidePage,-1);add("下一页",Act::GuidePage,1);add("重试载入",Act::RetryLoad);
  add("点亮灯塔",Act::Wake,Tabletop::PanelWakeIndex);add("进入赛博水世界",Act::Enter);add("游回归位",Act::Return);add("退出应用",Act::ExitApp);
  add("重试现实透视",Act::RealityRetry);
  add("去天宫看归航星图",Act::WakeStars);add("进入归航天宫",Act::StarsEnter);
  for(int i=0;i<4;++i)add(i==0?"亢金龙 · 回应":i==1?"虚日鼠 · 回应":i==2?"娄金狗 · 回应":"室火猪 · 回应",Act::StarCall,i);
  add("视角调整",Act::ViewMenu);const char* viewLabels[]{"向左旋转","向右旋转","视角上升","视角下降","平视观察","俯视观察"};
  for(int i=0;i<6;++i)add(viewLabels[i],Act::ViewStep,i);
  for(int i=0;i<SceneSize::Count;++i)add(ScreenSizeLabel(i),Act::SceneSize,i);
  add("重新聚焦场景",Act::Recenter);add("继续体验",Act::Pause);add("重新体验",Act::Reset);add("确认执行",Act::Confirm);add("返回",Act::Cancel);
  add("切换场景",Act::SceneMenu);add("返回小镇",Act::TownBack);add("返回上一个场景",Act::PreviousScene);
  add("奇幻小镇",Act::SceneDestination,0);add("赛博水世界",Act::SceneDestination,1);add("归航天宫",Act::SceneDestination,2);
}
}
