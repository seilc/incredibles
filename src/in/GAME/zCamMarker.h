#ifndef ZCAMMARKER_H
#define ZCAMMARKER_H

#include "xBase.h"
#include "zStaticCameraAsset.h"

struct xCamAsset;
struct xSerial;

struct zCamMarker : xBase
{
    xCamAsset* asset;
};

struct zStaticCameraObject : xBase
{
    zStaticCameraAsset* asset;
};

void zCamMarkerSceneEnter();
void zCamMarkerReset();
void zCamMarkerInit(xBase* b, xCamAsset* asset);
void zCamMarkerSave(zCamMarker* m, xSerial* s);
void zCamMarkerLoad(zCamMarker* m, xSerial* s);
void zCamMarkerEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32);
void zStaticCameraAsset_Init(xBase& data, xDynAsset& asset, size_t);
void zStaticCameraAsset_Init(zStaticCameraObject* object, zStaticCameraAsset* asset);
void zStaticCameraAsset_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase* toParamWidget, U32);

#endif
