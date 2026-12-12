#include "xCommon.h"
#include "zUIImage.h"

#include "containers.h"
#include "xCam.h"
#include "xEvent.h"
#include "xFont.h"
#include "xstransvc.h"
#include "zGlobals.h"

#include <new>

void zUIImage::SetTexture(U32 id, bool clearPrev)
{
    if (!id) {
        texture = xTextureHandle();
#if !IN_JUL19
        currentID = 0;
#endif
        return;
    }

#if !IN_JUL19
    if (currentID != id) {
#endif
        PKRAssetTOCInfo info;
        bool isMovie = xSTGetAssetInfo(id, &info) && info.typeref->typetag == 'BINK';
        if (isMovie) {
            PlayMovie(id, true, false, 0, 0);
        } else {
            texture.Reference(id, clearPrev);
        }

#if !IN_JUL19
        currentID = id;
    }
#endif
}

void zUIImage::DoInit()
{
    zUI::DoInit();
    link = (xLinkAsset*)(GetAsset() + 1);
}

void zUIImage::DoReset()
{
    zUI::DoReset();
#if !IN_JUL19
    currentID = 0;
#endif
    SetTexture(GetAsset()->image);
}

void zUIImage::DoResetMotion()
{
    zUI::DoResetMotion();
    currentImage.rotation = GetAsset()->rotation;
    currentImage.offsetU = 0.0f;
    currentImage.offsetV = 0.0f;
}

void zUIImage::DoHandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventUIChangeTexture:
    {
        RwTexture* pTexture = (RwTexture*)toParamWidget;
        if (pTexture) {
            texture.Reference(pTexture);
        } else {
            SetTexture(toParamWidgetID, toParam[0] != 0.0f);
        }
        break;
    }
    case eEventPlayMovie:
        PlayMovie(toParamWidgetID, toParam[0] != 0.0f, toParam[1] != 0.0f, toParam[2], toParam[3]);
        break;

#if !IN_JUL19
    case eEventUISetBoxMapping:
    {
        F32 u0 = toParam[0], v0 = toParam[1], u1 = toParam[2], v1 = toParam[3];

        zUIImageAsset* pAsset = (zUIImageAsset*)asset;
        pAsset->u1 = u0;
        pAsset->v1 = v0;
        pAsset->u2 = u1;
        pAsset->v2 = v0;
        pAsset->u3 = u0;
        pAsset->v3 = v1;
        pAsset->u4 = u1;
        pAsset->v4 = v1;
        break;
    }
#endif
    default:
        zUI::DoHandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        break;
    }
}

void zUIImage::PlayMovie(U32 id, bool loop, bool stopFrame, U32 startFrame, U32 endFrame)
{
#if !IN_JUL19
    if (globals.demoType == zDT_PUBLICITY)
        return;

    if (currentID == id)
        return;

    currentID = id;
#endif
    texture.PlayMovie(id, loop, stopFrame, startFrame, endFrame);
}

void zUIImage::StopMovie()
{
    texture.StopMovie();
#if !IN_JUL19
    currentID = 0;
#endif
}

void zUIImage::DoRender() const
{
    RwTexture* pTexture = texture.GetTexture();
    if (!pTexture) {
        return;
    }

    RwRaster* raster = RwTextureGetRaster(pTexture);
    bool bBlendROP = !texture.IsMoviePlaying() && (GetAsset()->iflags & 0x2);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    void* oldAlphaFunction = NULL;
    RwIm2DVertex vertex[4];

    if (bBlendROP) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
    } else {
        RwRenderStateGet(rwRENDERSTATEALPHATESTFUNCTION, &oldAlphaFunction);
        RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, (void*)rwALPHATESTFUNCTIONALWAYS);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
    }

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);

    static void* modeTranslate[] = {
        (void*)rwTEXTUREADDRESSWRAP,
        (void*)rwTEXTUREADDRESSCLAMP,
        (void*)rwTEXTUREADDRESSMIRROR,
    };
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSU, modeTranslate[GetAsset()->addressModeU]);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, modeTranslate[GetAsset()->addressModeV]);

    const zUIImageAsset* asset = GetAsset();

    F32 x1 = current.x;
    F32 y1 = current.y;
    F32 x2 = current.x + current.width;
#if IN_JUL19
    F32 y2 = current.y + current.height;
#else
    F32 y2 = y1 + current.height;
#endif

    F32 ulx, uly, urx, ury, llx, lly, lrx, lry;

    if (currentImage.rotation != 0.0f) {
        F32 rotation;
        if (currentImage.rotation > 0.0f)
            rotation = currentImage.rotation - (S32)currentImage.rotation / 360 * 360;
        else
            rotation = 360.0f + (currentImage.rotation - (S32)currentImage.rotation / 360 * 360);
        rotation = DEG2RAD(360.0f - rotation);

        F32 offx = (x1 + x2) / 2.0f;
        F32 offy = (y1 + y2) / 2.0f;

        x1 -= offx;
        x2 -= offx;
        y1 -= offy;
        y2 -= offy;

        F32 sinA = isin(rotation);
        F32 cosA = icos(rotation);

        ulx = offx + (x1 * cosA + y1 * sinA);
        uly = offy + (-x1 * sinA + y1 * cosA);

        urx = offx + (x2 * cosA + y1 * sinA);
        ury = offy + (-x2 * sinA + y1 * cosA);

        llx = offx + (x1 * cosA + y2 * sinA);
        lly = offy + (-x1 * sinA + y2 * cosA);

        lrx = offx + (x2 * cosA + y2 * sinA);
        lry = offy + (-x2 * sinA + y2 * cosA);
    } else {
        ulx = x1;
        uly = y1;

        urx = x2;
        ury = y1;

        llx = x1;
        lly = y2;

        lrx = x2;
        lry = y2;
    }

    ulx = 1.0f / SCREEN_WIDTH * (ulx * FB_XRES);
    uly = 1.0f / SCREEN_HEIGHT * (uly * FB_YRES);
    urx = 1.0f / SCREEN_WIDTH * (urx * FB_XRES);
    ury = 1.0f / SCREEN_HEIGHT * (ury * FB_YRES);
    llx = 1.0f / SCREEN_WIDTH * (llx * FB_XRES);
    lly = 1.0f / SCREEN_HEIGHT * (lly * FB_YRES);
    lrx = 1.0f / SCREEN_WIDTH * (lrx * FB_XRES);
    lry = 1.0f / SCREEN_HEIGHT * (lry * FB_YRES);

    const xColor* color = &current.color;

    RwReal z = RwIm2DGetNearScreenZ();
    if (xabs(z) <= EPSILON) {
        z = (z >= 0.0f) ? EPSILON : -EPSILON;
    }

    F32 u1, v1, u2, v2, u3, v3, u4, v4;

    if ((asset->iflags & 0x1) && raster) {
        F32 texwidth = RwRasterGetWidth(raster);
        F32 texheight = RwRasterGetHeight(raster);
        u1 = 0.0f;
        v1 = 0.0f;
        u2 = asset->width / texwidth;
        v2 = 0.0f;
        u3 = 0.0f;
        v3 = asset->height / texheight;
        u4 = asset->width / texwidth;
        v4 = asset->height / texheight;
    } else {
        u1 = asset->u1;
        v1 = asset->v1;
        u2 = asset->u2;
        v2 = asset->v2;
        u3 = asset->u3;
        v3 = asset->v3;
        u4 = asset->u4;
        v4 = asset->v4;
    }

    if (currentImage.offsetU != 0.0f) {
        u1 += currentImage.offsetU;
        u2 += currentImage.offsetU;
        u3 += currentImage.offsetU;
        u4 += currentImage.offsetU;
    }

    if (currentImage.offsetV != 0.0f) {
        v1 += currentImage.offsetV;
        v2 += currentImage.offsetV;
        v3 += currentImage.offsetV;
        v4 += currentImage.offsetV;
    }

    RwCamera* camera = !globals.screen ? RwCameraGetCurrentCamera() : globals.screen->icam;
    RwReal cz = RwCameraGetNearClipPlane(camera);
    RwReal cooz = 1.0f / z;
    F32 offset_x = 0.0f;
    F32 offset_y = 0.0f;
    F32 offset_cx = 0.0f;
    F32 offset_cy = 0.0f;
    F32 x_sign = 1.0f;
    F32 y_sign = 1.0f;
    F32 g_center_x = 1000.0f;
    F32 g_center_y = 1000.0f;

    RwIm2DVertexSetScreenX(&vertex[0], ulx + offset_x + x_sign * offset_cx);
    RwIm2DVertexSetScreenY(&vertex[0], uly + offset_y + y_sign * offset_cy);
    RwIm2DVertexSetScreenZ(&vertex[0], z);
    RwIm2DVertexSetCameraZ(&vertex[0], cz);
    RwIm2DVertexSetRecipCameraZ(&vertex[0], cooz);
    RwIm2DVertexSetU(&vertex[0], u1, cooz);
    RwIm2DVertexSetV(&vertex[0], v1, cooz);
    RwIm2DVertexSetIntRGBA(&vertex[0], color->r * asset->color1.r / 255, color->g * asset->color1.g / 255, color->b * asset->color1.b / 255, color->a * asset->color1.a / 255);

    x_sign = (llx < g_center_x) ? 1.0f : -1.0f;
    y_sign = (lly < g_center_y) ? 1.0f : -1.0f;

    RwIm2DVertexSetScreenX(&vertex[1], llx + offset_x + x_sign * offset_cx);
    RwIm2DVertexSetScreenY(&vertex[1], lly - offset_y + y_sign * offset_cy);
    RwIm2DVertexSetScreenZ(&vertex[1], z);
    RwIm2DVertexSetCameraZ(&vertex[1], cz);
    RwIm2DVertexSetRecipCameraZ(&vertex[1], cooz);
    RwIm2DVertexSetU(&vertex[1], u3, cooz);
    RwIm2DVertexSetV(&vertex[1], v3, cooz);
    RwIm2DVertexSetIntRGBA(&vertex[1], color->r * asset->color3.r / 255, color->g * asset->color3.g / 255, color->b * asset->color3.b / 255, color->a * asset->color3.a / 255);

    x_sign = (urx < g_center_x) ? 1.0f : -1.0f;
    y_sign = (ury < g_center_y) ? 1.0f : -1.0f;

    RwIm2DVertexSetScreenX(&vertex[2], urx - offset_x + x_sign * offset_cx);
    RwIm2DVertexSetScreenY(&vertex[2], ury + offset_y + y_sign * offset_cy);
    RwIm2DVertexSetScreenZ(&vertex[2], z);
    RwIm2DVertexSetCameraZ(&vertex[2], cz);
    RwIm2DVertexSetRecipCameraZ(&vertex[2], cooz);
    RwIm2DVertexSetU(&vertex[2], u2, cooz);
    RwIm2DVertexSetV(&vertex[2], v2, cooz);
    RwIm2DVertexSetIntRGBA(&vertex[2], color->r * asset->color2.r / 255, color->g * asset->color2.g / 255, color->b * asset->color2.b / 255, color->a * asset->color2.a / 255);

    x_sign = (lrx < g_center_x) ? 1.0f : -1.0f;
    y_sign = (lry < g_center_y) ? 1.0f : -1.0f;

    RwIm2DVertexSetScreenX(&vertex[3], lrx - offset_x + x_sign * offset_cx);
    RwIm2DVertexSetScreenY(&vertex[3], lry - offset_y + y_sign * offset_cy);
    RwIm2DVertexSetScreenZ(&vertex[3], z);
    RwIm2DVertexSetCameraZ(&vertex[3], cz);
    RwIm2DVertexSetRecipCameraZ(&vertex[3], cooz);
    RwIm2DVertexSetU(&vertex[3], u4, cooz);
    RwIm2DVertexSetV(&vertex[3], v4, cooz);
    RwIm2DVertexSetIntRGBA(&vertex[3], color->r * asset->color4.r / 255, color->g * asset->color4.g / 255, color->b * asset->color4.b / 255, color->a * asset->color4.a / 255);

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertex, 4);

    if (!bBlendROP) {
#if IN_JUL19
        if (oldAlphaFunction)
            RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, oldAlphaFunction);
#else
        if (!oldAlphaFunction)
            RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, (void*)rwALPHATESTFUNCTIONGREATEREQUAL);
        else
            RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, oldAlphaFunction);
#endif
    }
}

void zUIImage::DoInitMotion()
{
    zUI::DoInitMotion();
    startMovementImage = currentImage;
}

void zUIImage::DoApplyMotionFrame(const zUIMotionFrame* frame)
{
    zUI::DoApplyMotionFrame(frame);
    currentImage.rotation = startMovementImage.rotation + frame->rotation;
    currentImage.offsetU = startMovementImage.offsetU + frame->offsetU;
    if (GetAsset()->addressModeU != 1) {
        if (currentImage.offsetU >= 1.0f)
            currentImage.offsetU -= (S32)currentImage.offsetU;
        else if (currentImage.offsetU < 0.0f)
            currentImage.offsetU += 1 - (S32)currentImage.offsetU;
    }

    currentImage.offsetV = startMovementImage.offsetV + frame->offsetV;
    if (GetAsset()->addressModeV != 1) {
        // BUG: truncates offsetU instead of offsetV
        if (currentImage.offsetV >= 1.0f)
            currentImage.offsetV -= (S32)currentImage.offsetU;
        else if (currentImage.offsetV < 0.0f)
            currentImage.offsetV += 1 - (S32)currentImage.offsetU;
    }
}

void zUIImage::Visible()
{
    zUI::Visible();
}

void zUIImage::Invisible()
{
    if (texture.IsMoviePlaying()) {
        texture.Reference((RwTexture*)NULL);
#if !IN_JUL19
        currentID = 0;
#endif
    }

    zUI::Invisible();
}

bool zUIImage::Blends() const
{
    return GetAsset()->iflags & 0x2;
}

void zUIImage_Init(xBase& data, xDynAsset& asset, size_t)
{
    zUIImage_Init((zUIImage*)&data, (zUIImageAsset*)&asset);
}

void zUIImage_Init(zUIImage* image, zUIImageAsset* asset)
{
    new (image) zUIImage();
    zUI_Init(image, asset);
}
