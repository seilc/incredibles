#include "xCommon.h"
#include "xFMV.h"

#include "xSndMgr.h"
#include "zGame.h"
#include "zMenu.h"

#include <bink.h>

static void DefaultFMVPauseSoundCB(bool doPause);

static F32 sFMVVolumeScale = 1.0f;
static xFMVPauseSoundCallback sxFMVPauseSoundCB = DefaultFMVPauseSoundCB;

void xFMVPauseSound(bool doPause)
{
    sxFMVPauseSoundCB(doPause);

    if (doPause)
        xSndMgrUpdate();
}

static void DefaultFMVPauseSoundCB(bool doPause)
{
#if !IN_JUL19
    if (zGameIsPaused()) {
        xSndMgrPauseSounds(xSndCat_UI, doPause);

        if (zMenuRunning()) {
            xSndMgrPauseSounds(xSndCat_MUSIC, doPause);
        }
    } else {
#endif
        xSndMgrPauseSounds(xSndCat_ALL, doPause);
#if !IN_JUL19
    }
#endif
}

S32 xFMVGetBinkCompliantVolume()
{
    S32 volume = (S32)(32768.0f * xSndMgrGetDampedVolume(xSndCat_CUTSCENE) * sFMVVolumeScale);
    return volume;
}

RwTexture* xFMVGetTexture(MOVIE* pMovie, U16 looping, U16 freezeframed, U32 startframe, U32 endframe, U32)
{
    if (!pMovie) {
        return NULL;
    }

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
    if (!pMovie->hBink) {
        return NULL;
    }
#endif

    if (endframe == 0) {
        endframe = pMovie->hBink->Frames;
    }

    if (pMovie->hBink->LastFrameNum == 0xFFFFFFFF) {
        BinkGoto(pMovie->hBink, startframe + 1, 0);
    }

    RwRaster* pBinkRaster = RwTextureGetRaster(pMovie->pBinkTexture);

    if (!BinkWait(pMovie->hBink)) {
        BinkDoFrame(pMovie->hBink);

#if IN_JUL19 || IN_SEP12 || IN_SEP13
        RwUInt8* pBits = RwRasterLock(pMovie->pBinkRaster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);

        RwInt32 format = RwRasterGetFormat(pMovie->pBinkRaster);
#else
        RwUInt8* pBits = RwRasterLock(pBinkRaster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);

        RwInt32 format = RwRasterGetFormat(pBinkRaster);
#endif
        RwInt32 pixformat = format & rwRASTERFORMATPIXELFORMATMASK;

#if IN_JUL19 || IN_SEP12 || IN_SEP13
        RwInt32 nDestPitch = RwRasterGetStride(pMovie->pBinkRaster);

        BinkCopyToBuffer(pMovie->hBink, pBits, nDestPitch, RwRasterGetHeight(pMovie->pBinkRaster), 0, 0, BINKCOPYALL | BINKSURFACE32);

        RwRasterUnlock(pMovie->pBinkRaster);
#else
        RwInt32 nDestPitch = RwRasterGetStride(pBinkRaster);

        BinkCopyToBuffer(pMovie->hBink, pBits, nDestPitch, RwRasterGetHeight(pBinkRaster), 0, 0, BINKCOPYALL | BINKSURFACE32);

        RwRasterUnlock(pBinkRaster);
#endif

        if (pMovie->hBink->Paused != freezeframed) {
            BinkPause(pMovie->hBink, freezeframed);
        }

        if (looping) {
            if (endframe == pMovie->hBink->LastFrameNum) {
                if (startframe != 0) {
                    BinkGoto(pMovie->hBink, startframe, 0);
                }
            }
            BinkNextFrame(pMovie->hBink);
            BinkWait(pMovie->hBink);
        }
        else if (endframe != pMovie->hBink->LastFrameNum) {
            BinkNextFrame(pMovie->hBink);
            BinkWait(pMovie->hBink);
        }
    }

    return pMovie->pBinkTexture;
}
