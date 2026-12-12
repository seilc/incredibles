#include "xCommon.h"
#include "zUIMgr.h"

#include "iDraw.h"
#include "xFXHighDynamicRange.h"
#include "xFont.h"
#include "xMemory.h"
#include "xRenderState.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zHashes.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zScene.h"
#include "zUIBox.h"
#include "zUIController.h"
#if IN_JUL19
#include "zUICustomSysMessage.h"
#endif
#include "zUIImage.h"
#include "zUIModel.h"
#include "zUIMotionAsset.h"
#include "zUIMotionCmdAsset.h"
#include "zUIText.h"
#include "zUIUserString.h"

enum
{
    MAX_UI_ELEMENTS = 1024
};

namespace {

zUI* uiElements[MAX_UI_ELEMENTS];
U32 uiElementCount;
bool uiHDREnabled;
bool uiAnyActive = true;

} // namespace

void zUIMgrInit(zScene* s)
{
    uiElementCount = 0;

    zUITextInitSystem();

    zUIText* ui1 = (zUIText*)s->baseList[eBaseTypeUIText];
    for (S32 i = 0; i < s->baseCount[eBaseTypeUIText]; i++)
        uiElements[uiElementCount++] = ui1++;

    zUIImage* ui2 = (zUIImage*)s->baseList[eBaseTypeUIImage];
    for (S32 i = 0; i < s->baseCount[eBaseTypeUIImage]; i++)
        uiElements[uiElementCount++] = ui2++;

    zUIModel* ui3 = (zUIModel*)s->baseList[eBaseTypeUIModel];
    for (S32 i = 0; i < s->baseCount[eBaseTypeUIModel]; i++)
        uiElements[uiElementCount++] = ui3++;

    zUIBox* ui4 = (zUIBox*)s->baseList[eBaseTypeUIBox];
    for (S32 i = 0; i < s->baseCount[eBaseTypeUIBox]; i++)
        uiElements[uiElementCount++] = ui4++;

    zUIUserString* ui5 = (zUIUserString*)s->baseList[eBaseTypeUIUserString];
    for (S32 i = 0; i < s->baseCount[eBaseTypeUIUserString]; i++)
        uiElements[uiElementCount++] = ui5++;

    zUIController* ui7 = (zUIController*)s->baseList[eBaseTypeUIController];
    for (S32 i = 0; i < s->baseCount[eBaseTypeUIController]; i++)
        uiElements[uiElementCount++] = ui7++;

#if !IN_JUL19
    if (xSTGetLocalizationEnum() == eRegionKR) {
        S32 i = 0;
        for (;;) {
            zUIMotionAsset* asset = (zUIMotionAsset*)xSTFindAssetByType('UIM ', i++, NULL);
            if (!asset)
                break;

            zUIMotionCmdAsset* cmd = (zUIMotionCmdAsset*)(asset + 1);
            for (U32 j = 0; j < asset->cmdCount; j++) {
                switch (cmd->type) {
                case k_ZUIMOTIONCMD_MOVE:
                    cmd = xMEMADVANCE(cmd, (U32)sizeof(zUIMotionCmdMove));
                    break;
                case k_ZUIMOTIONCMD_SCALE:
                    cmd = xMEMADVANCE(cmd, (U32)sizeof(zUIMotionCmdScale));
                    break;
                case k_ZUIMOTIONCMD_ROTATE:
                    cmd = xMEMADVANCE(cmd, (U32)sizeof(zUIMotionCmdRotate));
                    break;
                case k_ZUIMOTIONCMD_OPACITY:
                    cmd = xMEMADVANCE(cmd, (U32)sizeof(zUIMotionCmdOpacity));
                    break;
                case k_ZUIMOTIONCMD_ABSOLUTE_SCALE:
                    cmd = xMEMADVANCE(cmd, (U32)sizeof(zUIMotionCmdAbsoluteScale));
                    break;
                case k_ZUIMOTIONCMD_BRIGHTNESS:
                    cmd = xMEMADVANCE(cmd, (U32)sizeof(zUIMotionCmdBrightness));
                    break;
                case k_ZUIMOTIONCMD_COLOR: {
                    zUIMotionCmdColor* color = (zUIMotionCmdColor*)cmd;
                    if ((color->startRed == 0x5F || color->startRed == 0x61) && color->startGreen == 0xC5 && color->startBlue == 0xFF)
#if IN_SEP12 || IN_SEP13
                        color->startRed = color->startGreen = color->startBlue = 0xFF;
#else
                        color->startRed = color->startGreen = color->startBlue = 0xDF;
#endif
                    if ((color->endRed == 0x5F || color->endRed == 0x61) && color->endGreen == 0xC5 && color->endBlue == 0xFF)
#if IN_SEP12 || IN_SEP13
                        color->endRed = color->endGreen = color->endBlue = 0xFF;
#else
                        color->endRed = color->endGreen = color->endBlue = 0xDF;
#endif
                    cmd = xMEMADVANCE(cmd, (U32)sizeof(zUIMotionCmdColor));
                    break;
                }
                case k_ZUIMOTIONCMD_UV_SCROLL:
                    cmd = xMEMADVANCE(cmd, (U32)sizeof(zUIMotionCmdUVScroll));
                    break;
                }
            }
        }
    }
#endif

    zUIMgrUpdateOrder();

    for (U32 i = 0; i < uiElementCount; i++)
        uiElements[i]->Setup();

    zUIMgrReset();
}

void zUIMgrReset()
{
    for (U32 i = 0; i < uiElementCount; i++)
        uiElements[i]->Reset();

    uiAnyActive = true;
}

void zUIMgrUpdate(F32 dt)
{
    if (!uiAnyActive)
        return;

    for (U32 i = 0; i < uiElementCount; i++)
        uiElements[i]->lastFocus = uiElements[i]->focus;

    uiAnyActive = false;
    for (U32 i = 0; i < uiElementCount; i++)
#if IN_JUL19
        if (xBaseIsEnabled(uiElements[i]) && (uiElements[i]->visible || uiElements[i]->focus)) {
#else
        if (xBaseIsEnabled(uiElements[i]) && (uiElements[i]->focus || uiElements[i]->visible)) {
#endif
            uiElements[i]->Update(dt);
            uiAnyActive = true;
        } else {
#if !IN_JUL19
            if (uiElements[i]->IsForcePreUpdate() && uiElements[i]->custom)
                uiElements[i]->custom->PreUpdate(dt);
#endif
        }
}

void zUIMgrRender()
{
    if (!uiAnyActive)
        return;

    zUIMgrHDRContext context;
    if (uiHDREnabled)
        zUIMgrSetHDR(context);

    zRenderState(SDRS_UI);

    for (S32 i = uiElementCount - 1; i >= 0; i--) {
        zUI* ui = uiElements[i];
#if IN_JUL19
        if (ui->visible)
            if (uiHDREnabled && (!gSysMessageManager_active || !ui->forcepreupdate))
#else
        if (ui->visible && uiElements[i]->current.color.a)
            if (uiHDREnabled)
#endif
                zUIMgrRenderElementHDR(context, ui);
            else
                ui->Render();
    }

    if (uiHDREnabled)
        zUIMgrFinishHDR(context);
}

void zUIMgrExit(zScene*)
{
    for (U32 i = 0; i < uiElementCount; i++)
        uiElements[i]->Exit();
}

namespace {

class ElementCompare
{
public:
    S32 operator()(const void* A, const void* B) const
    {
        const zUI* a = *(const zUI**)A;
        const zUI* b = *(const zUI**)B;

        if (a->z != b->z) {
            return a->z > b->z ? 1 : -1;
        } else {
            U32 akey = a->GetSortKey();
            U32 bkey = b->GetSortKey();
            return bkey - akey;
        }
    }
};

} // namespace

void zUIMgrUpdateOrder()
{
    quicksort(uiElements, uiElementCount, sizeof(zUI*), ElementCompare());
}

void zUIMgrEnableHDR(bool enabled)
{
    uiHDREnabled = enabled;
}

void zUIMgrSortList(zUI** list, S32 count)
{
    quicksort(list, count, sizeof(zUI*), ElementCompare());
}

void zUIMgrSetHDR(zUIMgrHDRContext& context)
{
    context.renderedHDR = false;
    xFXHighDynamicRangeGetConfiguration(context.oldConfiguration);
    xFXHighDynamicRangeConfiguration newConfiguration = context.oldConfiguration;
    newConfiguration.glow = 0;
    newConfiguration.darken = 0;
    newConfiguration.downsamples = 3;
    newConfiguration.overbrighten = 1.0f;
    newConfiguration.blur_faster = false;
    xFXHighDynamicRangeSetConfiguration(newConfiguration);

    xFXHighDynamicRangeStartRender();
    xRenderFixIMBegin();
}

void zUIMgrFinishHDR(zUIMgrHDRContext& context)
{
    if (context.renderedHDR) {
        RwCamera* currentCamera = RwCameraGetCurrentCamera();
        xFXHighDynamicRangeRender(currentCamera);
    }

    xRenderFixIMEnd();
    xFXHighDynamicRangeBrighten(false, true);
    xFXHighDynamicRangeSetConfiguration(context.oldConfiguration);
}

void zUIMgrRenderElementHDR(zUIMgrHDRContext& context, zUI* ui)
{
#if IN_JUL19
    if (ui->brighten && ui->current.brightness > 9) {
#else
    if (ui->brighten) {
#endif
        bool blends = ui->Blends();
        iDrawSetFBMSK(blends ? 0xFFFFFF : 0);

        xColor save = ui->current.color;
        ui->current.color.a = ui->current.color.a * ui->current.brightness / 255;

#if !IN_JUL19
        void* oldAlphaTest, *oldAlphaTestValue;
        RwRenderStateGet(rwRENDERSTATEALPHATESTFUNCTION, &oldAlphaTest);
        RwRenderStateGet(rwRENDERSTATEALPHATESTFUNCTIONREF, &oldAlphaTestValue);

        if (ui->asset->id == HASH_UIS_MAINM_FAMILY_OUTLINE) {
            RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, (void*)rwALPHATESTFUNCTIONGREATEREQUAL);
            RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void*)1);
        } else {
            RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, (void*)rwALPHATESTFUNCTIONALWAYS);
        }

        GXSetDstAlpha(GX_TRUE, ui->current.brightness);
#endif

        ui->hdrPass = true;
        ui->Render();
        ui->hdrPass = false;
        ui->current.color = save;
        iDrawSetFBMSK(0xFF000000);
        context.renderedHDR = true;

#if !IN_JUL19
        GXSetDstAlpha(GX_FALSE, 0);

        if ((S32)oldAlphaTest >= rwALPHATESTFUNCTIONNEVER)
            RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, oldAlphaTest);
        else
            RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, (void*)rwALPHATESTFUNCTIONGREATEREQUAL);
        RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, oldAlphaTestValue);
#endif

        if (!blends)
            return;
    }

    ui->Render();
}

void zUIMgrSignalActive()
{
    uiAnyActive = true;
}
