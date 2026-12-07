#pragma once
#include "hi3d-BdTypes.h"
#include <string>
#include <cstring>
namespace Tabletop {
// One future at a time. A newer placement supersedes all earlier poses. No waits on the render thread.
struct DeskAnchor {
 #define BD(n) PFN_xr##n n=nullptr;
 #include "hi3d-BdFunctions.inc"
 #undef BD
 PFN_xrPollFutureEXT poll=nullptr;PFN_xrCancelFutureEXT cancel=nullptr;
 XrInstance inst{};XrSession session{};XrSenseDataProviderBD provider{};XrAnchorBD anchor{},retired{};XrSpace space{};XrFutureEXT future{};enum Job{Idle,Start,Query,Create,Save,Remove} job=Idle;
 int attempts=0;XrTime retryAt=0;bool usable=false,started=false,want=false,read=false,newKey=false,newPose=false;unsigned gen=0,busyGen=0;std::string key="-",candidate;XrPosef requested{},located{};XrSpace base{};XrTime when{};
 static std::string Hex(XrUuidEXT u){std::string s;for(auto b:u.data){s+="0123456789abcdef"[b>>4];s+="0123456789abcdef"[b&15];}return s;}
 bool Init(XrInstance i,XrSession s,XrSystemId sys,std::string k){inst=i;session=s;key=k;
 #define LOAD(fn,n) if(XR_FAILED(xrGetInstanceProcAddr(i,n,reinterpret_cast<PFN_xrVoidFunction*>(&fn)))||!fn)return false;
 #define BD(n) LOAD(n,"xr" #n)
 #include "hi3d-BdFunctions.inc"
 #undef BD
 LOAD(poll,"xrPollFutureEXT") LOAD(cancel,"xrCancelFutureEXT")
 #undef LOAD
 XrSystemSpatialAnchorPropertiesBD a{XR_TYPE_SYSTEM_SPATIAL_ANCHOR_PROPERTIES_BD};XrSystemProperties props{XR_TYPE_SYSTEM_PROPERTIES,&a};usable=XR_SUCCEEDED(xrGetSystemProperties(i,sys,&props))&&a.supportsSpatialAnchor;read=key!="-";return usable;}
 void Lock(XrSpace b,XrTime t,XrPosef p){++gen;requested=p;base=b;when=t;want=true;read=false;key="-";newKey=true;}
 void DropSpace(){if(space){xrDestroySpace(space);space={};}}
 void Adopt(XrAnchorBD a){DropSpace();if(anchor){if(retired)DestroyAnchorBD(retired);retired=anchor;}anchor=a;XrAnchorSpaceCreateInfoBD ci{XR_TYPE_ANCHOR_SPACE_CREATE_INFO_BD,nullptr,a,{{0,0,0,1},{0,0,0}}};if(XR_FAILED(CreateAnchorSpaceBD(session,&ci,&space)))space={};}
 void Tick(XrSpace b,XrTime t){newPose=false;if(!usable)return;
 if(retryAt&&t>=retryAt&&!want&&key!="-"&&!space){read=true;retryAt=0;}
 if(!provider){if(!want&&!read)return;XrSenseDataProviderCreateInfoBD ci{XR_TYPE_SENSE_DATA_PROVIDER_CREATE_INFO_BD,nullptr,XR_SENSE_DATA_PROVIDER_TYPE_ANCHOR_BD};XrSenseDataProviderStartInfoBD si{XR_TYPE_SENSE_DATA_PROVIDER_START_INFO_BD};if(XR_FAILED(CreateSenseDataProviderBD(session,&ci,&provider))||XR_FAILED(StartSenseDataProviderAsyncBD(provider,&si,&future))){usable=false;return;}job=Start;}
 if(job!=Idle){XrFuturePollInfoEXT pi{XR_TYPE_FUTURE_POLL_INFO_EXT,nullptr,future};XrFuturePollResultEXT pr{XR_TYPE_FUTURE_POLL_RESULT_EXT};if(XR_FAILED(poll(inst,&pi,&pr))){usable=false;return;}if(pr.state!=XR_FUTURE_STATE_READY_EXT)return;
 auto f=future;auto j=job;future={};job=Idle;XrFutureCompletionEXT done{XR_TYPE_FUTURE_COMPLETION_EXT};
 if(j==Start){started=XR_SUCCEEDED(StartSenseDataProviderCompleteBD(session,f,&done))&&XR_SUCCEEDED(done.futureResult);if(!started){usable=false;return;}}
 if(j==Query){XrSenseDataQueryCompletionBD q{XR_TYPE_SENSE_DATA_QUERY_COMPLETION_BD};if(XR_SUCCEEDED(QuerySenseDataCompleteBD(provider,f,&q))&&XR_SUCCEEDED(q.futureResult)&&q.snapshot){XrQueriedSenseDataGetInfoBD gi{XR_TYPE_QUERIED_SENSE_DATA_GET_INFO_BD};XrSpatialEntityStateBD one{XR_TYPE_SPATIAL_ENTITY_STATE_BD};XrQueriedSenseDataBD rows{XR_TYPE_QUERIED_SENSE_DATA_BD,nullptr,1,0,&one};if(busyGen==gen&&XR_SUCCEEDED(GetQueriedSenseDataBD(q.snapshot,&gi,&rows))&&rows.stateCountOutput==1&&Hex(one.uuid)==key){XrSpatialEntityAnchorCreateInfoBD ci{XR_TYPE_SPATIAL_ENTITY_ANCHOR_CREATE_INFO_BD,nullptr,q.snapshot,one.entityId};XrAnchorBD a{};if(XR_SUCCEEDED(CreateSpatialEntityAnchorBD(provider,&ci,&a)))Adopt(a);}DestroySenseDataSnapshotBD(q.snapshot);}if(!space&&busyGen==gen&&attempts<3&&key!="-")retryAt=t+2500000000LL;}
 if(j==Create){XrSpatialAnchorCreateCompletionBD cc{XR_TYPE_SPATIAL_ANCHOR_CREATE_COMPLETION_BD};if(XR_SUCCEEDED(CreateSpatialAnchorCompleteBD(provider,f,&cc))&&XR_SUCCEEDED(cc.futureResult)){if(busyGen!=gen){DestroyAnchorBD(cc.anchor);}else{Adopt(cc.anchor);candidate=Hex(cc.uuid);XrSpatialAnchorPersistInfoBD si{XR_TYPE_SPATIAL_ANCHOR_PERSIST_INFO_BD,nullptr,XR_PERSISTENCE_LOCATION_LOCAL_BD,anchor};if(XR_SUCCEEDED(PersistSpatialAnchorAsyncBD(provider,&si,&future))){job=Save;return;}}}}
 if(j==Save){bool ok=XR_SUCCEEDED(PersistSpatialAnchorCompleteBD(provider,f,&done))&&XR_SUCCEEDED(done.futureResult);if(ok&&busyGen==gen){key=candidate;newKey=true;}if(retired){XrSpatialAnchorUnpersistInfoBD ui{XR_TYPE_SPATIAL_ANCHOR_UNPERSIST_INFO_BD,nullptr,XR_PERSISTENCE_LOCATION_LOCAL_BD,retired};if(ok&&XR_SUCCEEDED(UnpersistSpatialAnchorAsyncBD(provider,&ui,&future))){job=Remove;return;}DestroyAnchorBD(retired);retired={};}}
 if(j==Remove){UnpersistSpatialAnchorCompleteBD(provider,f,&done);DestroyAnchorBD(retired);retired={};}}
 if(want){want=false;busyGen=gen;DropSpace();XrSpatialAnchorCreateInfoBD ci{XR_TYPE_SPATIAL_ANCHOR_CREATE_INFO_BD,nullptr,base,requested,t};if(XR_SUCCEEDED(CreateSpatialAnchorAsyncBD(provider,&ci,&future)))job=Create;return;}
 if(read){++attempts;read=false;busyGen=gen;XrUuidEXT u{};for(int n=0;n<16;n++)u.data[n]=std::stoi(key.substr(2*n,2),nullptr,16);XrSenseDataFilterUuidBD filter{XR_TYPE_SENSE_DATA_FILTER_UUID_BD,nullptr,1,&u};XrSenseDataQueryInfoBD qi{XR_TYPE_SENSE_DATA_QUERY_INFO_BD,&filter};if(XR_SUCCEEDED(QuerySenseDataAsyncBD(provider,&qi,&future)))job=Query;return;}
 if(space){XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};auto flags=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_TRACKED_BIT;if(XR_SUCCEEDED(xrLocateSpace(space,b,t,&loc))&&(loc.locationFlags&flags)==flags){located=loc.pose;newPose=true;}}}
 void Close(){if(future&&cancel){XrFutureCancelInfoEXT ci{XR_TYPE_FUTURE_CANCEL_INFO_EXT,nullptr,future};cancel(inst,&ci);}DropSpace();if(retired)DestroyAnchorBD(retired);if(anchor)DestroyAnchorBD(anchor);if(provider){if(started)StopSenseDataProviderBD(provider);DestroySenseDataProviderBD(provider);}*this=DeskAnchor{};}
};}
