#include "xCommon.h"
#include "zUIModel.h"

#include "containers.h"
#include "xAnim.h"
#include "xEnt.h"
#include "xEvent.h"
#include "xFont.h"
#include "xMath2.h"
#include "xModel.h"
#include "xScene.h"
#include "xstransvc.h"
#include "xSurface.h"
#include "zAnimList.h"
#include "zEnt.h"
#include "zGlobals.h"
#include "zScene.h"

#include <new>

void zUIModel::DoInit()
{
    zUI::DoInit();
    if (linkCount) {
        link = (xLinkAsset*)(GetAsset() + 1);
    }

#if IN_JUL19
    const zUIModelAsset* asset = GetAsset();

    atbl = NULL;

    RpAtomic* imodel = (RpAtomic*)xSTFindAsset(asset->model);
    if (imodel) {
        model = xModelInstanceAlloc(imodel, this, 0);

        while (imodel = iModelFile_RWMultiAtomic(imodel))
            xModelInstanceAttach(xModelInstanceAlloc(imodel, this, ModelInstance_ShareSkeleton), model);

        if (asset->animationList && zAnimListGetNumUsed(asset->animationList) > 0) {
            atbl = zAnimListGetTable(asset->animationList);
            xAnimPoolAlloc(&globals.sceneCur->mempool, this, atbl, model);

            xAnimState* state = xAnimTableGetState(atbl, "idle");
            if (state) {
                xAnimPlaySetState(model->Anim->Single, state);
            }
        }

        if (asset->surface) {
            xSurface* surf = (xSurface*)xSceneResolvID(g_xSceneCur, asset->surface);
            if (surf) {
                surf->type = 3;

                xModelInstance* minst = model;
                while (minst) {
                    minst->Surf = surf;
                    minst = minst->Next;
                }
            }
        }
    } else
        model = NULL;
#else
    InitModel();
#endif
}

#if !IN_JUL19
void zUIModel::InitModel()
{
    const zUIModelAsset* asset = GetAsset();

    if (model) {
        return;
    }

    atbl = NULL;

    if (!asset->model) {
        model = NULL;
        return;
    }

    RpAtomic* imodel = (RpAtomic*)xSTFindAsset(asset->model);
    if (imodel) {
        model = xModelInstanceAlloc(imodel, this, 0);

        while (imodel = iModelFile_RWMultiAtomic(imodel))
            xModelInstanceAttach(xModelInstanceAlloc(imodel, this, ModelInstance_ShareSkeleton), model);

        if (asset->animationList && zAnimListGetNumUsed(asset->animationList) > 0) {
            atbl = zAnimListGetTable(asset->animationList);
            xAnimPoolAlloc(&globals.sceneCur->mempool, this, atbl, model);

            xAnimState* state = xAnimTableGetState(atbl, "idle");
            if (state) {
                xAnimPlaySetState(model->Anim->Single, state);
            }
        }

        if (asset->surface) {
            xSurface* surf = (xSurface*)xSceneResolvID(g_xSceneCur, asset->surface);
            if (surf) {
                surf->type = 3;

                xModelInstance* minst = model;
                while (minst) {
                    minst->Surf = surf;
                    minst = minst->Next;
                }
            }
        }
    } else
        model = NULL;
}
#endif

void zUIModel::DoReset()
{
    zUI::DoReset();
}

void zUIModel::DoRender() const
{
    if (!model) {
        return;
    }

    static xVec3 from = { 0.0f, 0.0f, 1.0f };
    static xVec3 to = { 0.0f, 0.0f, 0.0f };

    basic_rect<F32> r = {
        current.x * (1.0f / SCREEN_WIDTH), current.y * (1.0f / SCREEN_HEIGHT),
        current.width * (1.0f / SCREEN_WIDTH), current.height * (1.0f / SCREEN_HEIGHT)
    };

    if (r.w <= 0.0f || r.h <= 0.0f) return;

    xModelSetMaterialAlpha(model, current.color.a);

    U32 srcblend = (model->Pipe.Flags >> eSRCBLEND_SHIFT) & 0xf;
    U32 destblend = (model->Pipe.Flags >> eDESTBLEND_SHIFT) & 0xf;

    srcblend = !srcblend ? rwBLENDSRCALPHA : srcblend;
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)srcblend);

    destblend = !destblend ? rwBLENDINVSRCALPHA : destblend;
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)destblend);

    if ((model->Pipe.Flags & eZBUFFER_MASK) == ePIPEZBUFFER_DISABLE) {
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
    } else {
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
    }

    xEntSetupPipeline(model);

    model->Scale.assign(1.0f, 1.0f, 1.0f);

    xModelRender2D(*model, r, from, to);

    xEntRestorePipeline(model);

    if ((model->Pipe.Flags & eZBUFFER_MASK) == ePIPEZBUFFER_DISABLE) {
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
    }

#if !IN_JUL19
    xModelSetMaterialAlpha(model, 255);
#endif
}

void zUIModel::DoUpdate(F32 dt)
{
    zUI::DoUpdate(dt);

#if !IN_JUL19
    if (model) {
#endif
        xModelUpdate(model, dt);
        xModelEval(model);
#if !IN_JUL19
    }
#endif
}

void zUIModel::DoExit()
{
    zUI::DoExit();
    if (model) {
        xModelInstanceFree(model);
        model = NULL;
        surf = NULL;
    }
}

void zUIModel::DoHandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventAnimPlay:
    case eEventAnimPlayLoop:
    case eEventAnimStop:
    case eEventAnimPause:
    case eEventAnimResume:
    case eEventAnimTogglePause:
    case eEventAnimPlayRandom:
    case eEventAnimPlayMaybe:
        zEntAnimEventCore(model, atbl, toEvent, toParam, NULL);
        break;

    case eEventUIResetMotion:
        zUI::DoHandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        if (model->Anim && model->Anim->Single->State)
            xAnimPlaySetState(model->Anim->Single, model->Anim->Single->State);
        break;

    default:
        zUI::DoHandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        break;
    }
}

void zUIModel_Init(xBase& data, xDynAsset& asset, size_t)
{
    zUIModel_Init((zUIModel*)&data, (zUIModelAsset*)&asset);
}

void zUIModel_Init(zUIModel* model, zUIModelAsset* asset)
{
    new (model) zUIModel();
    zUI_Init(model, asset);
}
