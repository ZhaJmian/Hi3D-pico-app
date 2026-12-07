#pragma once
#include "hi3d-Interaction.h"
namespace Tabletop {
inline Control DeskLayout(UiContext ctx,Act a,int index,int page,bool moving,bool placed,bool pinned){auto control=Layout(ctx,a,index);bool& show=control.visible;auto& rect=control.rect;auto p=ctx.state.phase;
   if(!ctx.confirmation){if(moving||page>=0){show=a==Act::Cancel||(moving&&a==Act::Recenter)||(page>=0&&a==Act::GuidePage&&page+index>=0&&page+index<4);rect=a==Act::Cancel?Tabletop::UiRect{24,490,752,70}:(moving?UiRect{24,370,752,64}:Tabletop::GridCell(index<0?0:1,370));}else{
    if(a==Act::Guide){show=!ctx.view;rect={404,490,372,64};}if(a==Act::Place){show=!ctx.view&&placed&&!ctx.state.aligned&&p!=Phase::Taken;rect={24,490,372,64};}
    if(a==Act::Reset&&show&&!ctx.state.paused){show=p==Phase::Complete;rect={24,400,752,62};}if(ctx.failed&&!ctx.ready&&!ctx.view&&a==Act::RetryLoad){show=!ctx.state.paused;rect=Tabletop::ActionRect;}if(ctx.failed&&!ctx.ready&&a==Act::Reset&&!ctx.state.paused)show=false;
    if(a==Act::ViewStep&&pinned&&index>=2)show=false;
   }}
return control;}
}
