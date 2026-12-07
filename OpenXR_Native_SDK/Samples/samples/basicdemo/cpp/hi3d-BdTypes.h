// OpenXR SDK declarations, Copyright The Khronos Group Inc. SPDX-License-Identifier: Apache-2.0 OR MIT
#pragma once
#include <openxr/openxr.h>
#ifndef XR_BD_spatial_anchor
XR_DEFINE_ATOM(XrSpatialEntityIdBD)
XR_DEFINE_HANDLE(XrSenseDataProviderBD)
XR_DEFINE_HANDLE(XrSenseDataSnapshotBD)
XR_DEFINE_HANDLE(XrAnchorBD)
typedef enum XrSenseDataProviderTypeBD {
    XR_SENSE_DATA_PROVIDER_TYPE_ANCHOR_BD = 1000390000,
    XR_SENSE_DATA_PROVIDER_TYPE_SCENE_BD = 1000392000,
    XR_SENSE_DATA_PROVIDER_TYPE_MESH_BD = 1000393000,
    XR_SENSE_DATA_PROVIDER_TYPE_PLANE_BD = 1000396000,
    XR_SENSE_DATA_PROVIDER_TYPE_LIGHT_ESTIMATION_BD = 1000397000,
    XR_SENSE_DATA_PROVIDER_TYPE_DYNAMIC_OBJECT_BD = 1000746000,
    XR_SENSE_DATA_PROVIDER_TYPE_MAX_ENUM_BD = 0x7FFFFFFF
} XrSenseDataProviderTypeBD;
typedef enum XrPersistenceLocationBD {
    XR_PERSISTENCE_LOCATION_LOCAL_BD = 0,
    XR_PERSISTENCE_LOCATION_MAX_ENUM_BD = 0x7FFFFFFF
} XrPersistenceLocationBD;
typedef struct XrSystemSpatialAnchorPropertiesBD {
    XrStructureType       type;
    void* XR_MAY_ALIAS    next;
    XrBool32              supportsSpatialAnchor;
} XrSystemSpatialAnchorPropertiesBD;
typedef struct XrSenseDataProviderCreateInfoBD {
    XrStructureType              type;
    const void* XR_MAY_ALIAS     next;
    XrSenseDataProviderTypeBD    providerType;
} XrSenseDataProviderCreateInfoBD;
typedef struct XrSenseDataProviderStartInfoBD {
    XrStructureType             type;
    const void* XR_MAY_ALIAS    next;
} XrSenseDataProviderStartInfoBD;
typedef struct XrSenseDataQueryInfoBD {
    XrStructureType             type;
    const void* XR_MAY_ALIAS    next;
} XrSenseDataQueryInfoBD;
typedef struct XrSenseDataQueryCompletionBD {
    XrStructureType          type;
    void* XR_MAY_ALIAS       next;
    XrResult                 futureResult;
    XrSenseDataSnapshotBD    snapshot;
} XrSenseDataQueryCompletionBD;
typedef struct XrQueriedSenseDataGetInfoBD {
    XrStructureType             type;
    const void* XR_MAY_ALIAS    next;
} XrQueriedSenseDataGetInfoBD;
typedef struct XrSpatialEntityStateBD {
    XrStructureType        type;
    void* XR_MAY_ALIAS     next;
    XrSpatialEntityIdBD    entityId;
    XrTime                 lastUpdateTime;
    XrUuidEXT              uuid;
} XrSpatialEntityStateBD;
typedef struct XrQueriedSenseDataBD {
    XrStructureType            type;
    void* XR_MAY_ALIAS         next;
    uint32_t                   stateCapacityInput;
    uint32_t                   stateCountOutput;
    XrSpatialEntityStateBD*    states;
} XrQueriedSenseDataBD;
typedef struct XrSenseDataFilterUuidBD {
    XrStructureType             type;
    const void* XR_MAY_ALIAS    next;
    uint32_t                    uuidCount;
    const XrUuidEXT*            uuids;
} XrSenseDataFilterUuidBD;
typedef struct XrSpatialEntityAnchorCreateInfoBD {
    XrStructureType             type;
    const void* XR_MAY_ALIAS    next;
    XrSenseDataSnapshotBD       snapshot;
    XrSpatialEntityIdBD         entityId;
} XrSpatialEntityAnchorCreateInfoBD;
typedef struct XrAnchorSpaceCreateInfoBD {
    XrStructureType             type;
    const void* XR_MAY_ALIAS    next;
    XrAnchorBD                  anchor;
    XrPosef                     poseInAnchorSpace;
} XrAnchorSpaceCreateInfoBD;
typedef struct XrSpatialAnchorCreateInfoBD {
    XrStructureType             type;
    const void* XR_MAY_ALIAS    next;
    XrSpace                     space;
    XrPosef                     pose;
    XrTime                      time;
} XrSpatialAnchorCreateInfoBD;
typedef struct XrSpatialAnchorCreateCompletionBD {
    XrStructureType       type;
    void* XR_MAY_ALIAS    next;
    XrResult              futureResult;
    XrUuidEXT             uuid;
    XrAnchorBD            anchor;
} XrSpatialAnchorCreateCompletionBD;
typedef struct XrSpatialAnchorPersistInfoBD {
    XrStructureType             type;
    const void* XR_MAY_ALIAS    next;
    XrPersistenceLocationBD     location;
    XrAnchorBD                  anchor;
} XrSpatialAnchorPersistInfoBD;
typedef struct XrSpatialAnchorUnpersistInfoBD {
    XrStructureType             type;
    const void* XR_MAY_ALIAS    next;
    XrPersistenceLocationBD     location;
    XrAnchorBD                  anchor;
} XrSpatialAnchorUnpersistInfoBD;
typedef XrResult (XRAPI_PTR *PFN_xrCreateSenseDataProviderBD)(XrSession session, const XrSenseDataProviderCreateInfoBD* createInfo, XrSenseDataProviderBD* provider);
typedef XrResult (XRAPI_PTR *PFN_xrStartSenseDataProviderAsyncBD)(XrSenseDataProviderBD provider, const XrSenseDataProviderStartInfoBD* startInfo, XrFutureEXT* future);
typedef XrResult (XRAPI_PTR *PFN_xrStartSenseDataProviderCompleteBD)(XrSession session, XrFutureEXT future, XrFutureCompletionEXT* completion);
typedef XrResult (XRAPI_PTR *PFN_xrStopSenseDataProviderBD)(XrSenseDataProviderBD provider);
typedef XrResult (XRAPI_PTR *PFN_xrDestroySenseDataProviderBD)(XrSenseDataProviderBD provider);
typedef XrResult (XRAPI_PTR *PFN_xrQuerySenseDataAsyncBD)(XrSenseDataProviderBD provider, const XrSenseDataQueryInfoBD* queryInfo, XrFutureEXT* future);
typedef XrResult (XRAPI_PTR *PFN_xrQuerySenseDataCompleteBD)(XrSenseDataProviderBD provider, XrFutureEXT future, XrSenseDataQueryCompletionBD* completion);
typedef XrResult (XRAPI_PTR *PFN_xrGetQueriedSenseDataBD)(XrSenseDataSnapshotBD snapshot, XrQueriedSenseDataGetInfoBD* getInfo, XrQueriedSenseDataBD* queriedSenseData);
typedef XrResult (XRAPI_PTR *PFN_xrDestroySenseDataSnapshotBD)(XrSenseDataSnapshotBD snapshot);
typedef XrResult (XRAPI_PTR *PFN_xrCreateSpatialEntityAnchorBD)(XrSenseDataProviderBD provider, const XrSpatialEntityAnchorCreateInfoBD* createInfo, XrAnchorBD* anchor);
typedef XrResult (XRAPI_PTR *PFN_xrDestroyAnchorBD)(XrAnchorBD anchor);
typedef XrResult (XRAPI_PTR *PFN_xrCreateAnchorSpaceBD)(XrSession session, const XrAnchorSpaceCreateInfoBD* createInfo, XrSpace* space);
typedef XrResult (XRAPI_PTR *PFN_xrCreateSpatialAnchorAsyncBD)(XrSenseDataProviderBD provider, const XrSpatialAnchorCreateInfoBD* info, XrFutureEXT* future);
typedef XrResult (XRAPI_PTR *PFN_xrCreateSpatialAnchorCompleteBD)(XrSenseDataProviderBD provider, XrFutureEXT future, XrSpatialAnchorCreateCompletionBD* completion);
typedef XrResult (XRAPI_PTR *PFN_xrPersistSpatialAnchorAsyncBD)(XrSenseDataProviderBD provider, const XrSpatialAnchorPersistInfoBD* info, XrFutureEXT* future);
typedef XrResult (XRAPI_PTR *PFN_xrPersistSpatialAnchorCompleteBD)(XrSenseDataProviderBD provider, XrFutureEXT future, XrFutureCompletionEXT* completion);
typedef XrResult (XRAPI_PTR *PFN_xrUnpersistSpatialAnchorAsyncBD)(XrSenseDataProviderBD provider, const XrSpatialAnchorUnpersistInfoBD* info, XrFutureEXT* future);
typedef XrResult (XRAPI_PTR *PFN_xrUnpersistSpatialAnchorCompleteBD)(XrSenseDataProviderBD provider, XrFutureEXT future, XrFutureCompletionEXT* completion);
constexpr XrStructureType XR_TYPE_SYSTEM_SPATIAL_SENSING_PROPERTIES_BD=static_cast<XrStructureType>(1000389000);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_COMPONENT_GET_INFO_BD=static_cast<XrStructureType>(1000389001);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_LOCATION_GET_INFO_BD=static_cast<XrStructureType>(1000389002);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_COMPONENT_DATA_LOCATION_BD=static_cast<XrStructureType>(1000389003);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_COMPONENT_DATA_SEMANTIC_BD=static_cast<XrStructureType>(1000389004);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_COMPONENT_DATA_BOUNDING_BOX_2D_BD=static_cast<XrStructureType>(1000389005);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_COMPONENT_DATA_POLYGON_BD=static_cast<XrStructureType>(1000389006);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_COMPONENT_DATA_BOUNDING_BOX_3D_BD=static_cast<XrStructureType>(1000389007);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_COMPONENT_DATA_TRIANGLE_MESH_BD=static_cast<XrStructureType>(1000389008);
constexpr XrStructureType XR_TYPE_SENSE_DATA_PROVIDER_CREATE_INFO_BD=static_cast<XrStructureType>(1000389009);
constexpr XrStructureType XR_TYPE_SENSE_DATA_PROVIDER_START_INFO_BD=static_cast<XrStructureType>(1000389010);
constexpr XrStructureType XR_TYPE_EVENT_DATA_SENSE_DATA_PROVIDER_STATE_CHANGED_BD=static_cast<XrStructureType>(1000389011);
constexpr XrStructureType XR_TYPE_EVENT_DATA_SENSE_DATA_UPDATED_BD=static_cast<XrStructureType>(1000389012);
constexpr XrStructureType XR_TYPE_SENSE_DATA_QUERY_INFO_BD=static_cast<XrStructureType>(1000389013);
constexpr XrStructureType XR_TYPE_SENSE_DATA_QUERY_COMPLETION_BD=static_cast<XrStructureType>(1000389014);
constexpr XrStructureType XR_TYPE_SENSE_DATA_FILTER_UUID_BD=static_cast<XrStructureType>(1000389015);
constexpr XrStructureType XR_TYPE_SENSE_DATA_FILTER_SEMANTIC_BD=static_cast<XrStructureType>(1000389016);
constexpr XrStructureType XR_TYPE_QUERIED_SENSE_DATA_GET_INFO_BD=static_cast<XrStructureType>(1000389017);
constexpr XrStructureType XR_TYPE_QUERIED_SENSE_DATA_BD=static_cast<XrStructureType>(1000389018);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_STATE_BD=static_cast<XrStructureType>(1000389019);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_ANCHOR_CREATE_INFO_BD=static_cast<XrStructureType>(1000389020);
constexpr XrStructureType XR_TYPE_ANCHOR_SPACE_CREATE_INFO_BD=static_cast<XrStructureType>(1000389021);
constexpr XrStructureType XR_TYPE_SPATIAL_ENTITY_COMPONENT_DATA_SPHERE_BD=static_cast<XrStructureType>(1000389022);
constexpr XrStructureType XR_TYPE_SYSTEM_SPATIAL_ANCHOR_PROPERTIES_BD=static_cast<XrStructureType>(1000390000);
constexpr XrStructureType XR_TYPE_SPATIAL_ANCHOR_CREATE_INFO_BD=static_cast<XrStructureType>(1000390001);
constexpr XrStructureType XR_TYPE_SPATIAL_ANCHOR_CREATE_COMPLETION_BD=static_cast<XrStructureType>(1000390002);
constexpr XrStructureType XR_TYPE_SPATIAL_ANCHOR_PERSIST_INFO_BD=static_cast<XrStructureType>(1000390003);
constexpr XrStructureType XR_TYPE_SPATIAL_ANCHOR_UNPERSIST_INFO_BD=static_cast<XrStructureType>(1000390004);
#endif
