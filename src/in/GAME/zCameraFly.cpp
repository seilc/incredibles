#include "xCommon.h"
#include "zCameraFly.h"

#include "zEvent.h"

U32 zcam_flyasset_current;

void zCameraFly_Init(xBase& data, xDynAsset& asset, size_t)
{
    zCameraFly_Init((zCameraFly*)&data, (CameraFly_asset*)&asset);
}

void zCameraFly_Init(zCameraFly* fly, CameraFly_asset* asset)
{
    xBaseInit(fly, asset);

    fly->casset = asset;
    fly->eventFunc = zCameraFlyEventCB;

    if (fly->linkCount > 0)
        fly->link = (xLinkAsset*)(asset + 1);
    else
        fly->link = NULL;
}

void zCameraFly_Setup(zCameraFly* fly)
{
    fly->baseFlags |= k_XBASE_IS_PERSISTENT;
}

void zCameraFly_Update(xBase*, xScene*, F32)
{
}

void zCameraFly_Save(zCameraFly* fly, xSerial* s)
{
    xBaseSave(fly, s);
}

void zCameraFly_Load(zCameraFly* fly, xSerial* s)
{
    xBaseLoad(fly, s);
}

void zCameraFlyEventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zCameraFly* fly = (zCameraFly*)to;

    switch (toEvent) {
    case eEventEnable:
        xBaseEnable(fly);
        break;
    case eEventDisable:
        xBaseDisable(fly);
        break;
    case eEventRun:
        break;
    case eEventStop:
        break;
    case eEventSceneBegin:
        break;
    }
}
