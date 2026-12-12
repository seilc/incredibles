#include "xCommon.h"
#include "iFMV.h"

#include "xCam.h"
#include "xColor.h"
#include "xFile.h"
#include "xFMV.h"
#include "xGlobals.h"
#include "xPad.h"
#include "xstransvc.h"
#include "xSubTitles.h"
#include "xTRC.h"
#include "iARAMTmp.h"
#include "iCamera.h"
#include "iDebug.h"
#include "iFile.h"
#include "iPad.h"
#include "iSystem.h"
#include "iTime.h"
#include "iTRC.h"
#include "zGame.h"
#include "zGameState.h"

#include <bink.h>
#include <rwcore.h>
#include <dolphin.h>
#include <cstring>

#if IN_JUL19
static U32 iFMVPlay(const char* filename, U32 buttons, F32, U32 uSubtitlesAID, bool skippable, bool lockController, S32 uAudioTrack);
#else
static U32 iFMVPlay(const char* filename, U32 buttons, F32, U32 uSubtitlesAID, bool skippable, bool lockController, bool displayDemoBlink, S32 uAudioTrack);
#endif

inline S32 NextPow2(S32 in)
{
    S32 ret = 1;
    while (ret < in)
        ret <<= 1;
    return ret;
}

#if !IN_JUL19
BINK* hBinkCurrMovie;
#endif
static bool sARAMtmp;
#if !IN_JUL19
static U32 amt;
#endif

#if IN_JUL19 || IN_SEP12 || IN_SEP13
static void* _MovieAlloc(U32 uNumBytes)
#else
static void* BigMovieAlloc(U32 uNumBytes)
#endif
{
    void* addr;

    if (sARAMtmp) {
#if IN_JUL19
        addr = iARAMTmpMalloc(uNumBytes);
#else
        if (uNumBytes <= amt) {
            addr = iARAMTmpMalloc('ANIM', uNumBytes);
            if ((U32)addr == 0xBEEEEEEF)
                addr = RwMalloc(uNumBytes, rwMEMHINTDUR_NADURATION);
            else
                amt -= uNumBytes;
        } else
            addr = RwMalloc(uNumBytes, rwMEMHINTDUR_NADURATION);
#endif
    } else {
        addr = RwMalloc(uNumBytes, rwMEMHINTDUR_NADURATION);
    }

    return addr;
}

#if IN_JUL19 || IN_SEP12 || IN_SEP13
static void _MovieFree(void* pMemToFree)
#else
static void BigMovieFree(void* pMemToFree)
#endif
{
#if IN_JUL19
    if (sARAMtmp) {
        iARAMTmpFree(pMemToFree);
#else
    if (iARAMTmpInARAMTemp('ANIM', pMemToFree)) {
        iARAMTmpFree('ANIM', pMemToFree);
#endif
    } else {
        RwFree(pMemToFree);
    }
}

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
static void* LilMovieAlloc(U32 uNumBytes)
{
    void* addr = RwMalloc(uNumBytes, rwMEMHINTDUR_NADURATION);
    return addr;
}

static void LilMovieFree(void* pMemToFree)
{
    RwFree(pMemToFree);
}
#endif

bool iFMVSystemInit()
{
    return true;
}

static BINK* iFMVOpen(const char* fullFile, U32 uBinkFlags)
{
    RADARAMCALLBACKS OurGCCallbacks;
    OurGCCallbacks.aram_malloc = iSystemARAMAlloc;
    OurGCCallbacks.aram_free = iSystemARAMFree;
    BinkSoundUseAX(&OurGCCallbacks);

#if !IN_JUL19
    iTRCDisk::SetMovieResetCallBack(iFMVResetCallback);
    iTRCDisk::EnableMovieResetCallBack(true);
#endif

#if IN_JUL19 || IN_SEP12 || IN_SEP13
    BinkSetMemory(_MovieAlloc, _MovieFree);
#else
    BinkSetMemory(BigMovieAlloc, BigMovieFree);
#endif

    BINK* hBinkMovie = NULL;
    if (!iFileExists(fullFile, 0)) {
        return hBinkMovie;
    }

#if !IN_JUL19
    S32 numRetries = 0;
#endif
    do {
        if (iTRCDisk::IsDiskIDed()) {
#if IN_JUL19
            if (gGameMode == eGameMode_Game) {
#else
            if ((gGameMode == eGameMode_Game || gGameMode == eGameMode_Pause) && !sARAMtmp) {
#endif
                sARAMtmp = true;
#if IN_JUL19
                if (iARAMTmpBegin('ANIM', 0x280000) < 0x280000) {
                    sARAMtmp = false;
                    iARAMTmpEnd();
                }
#else
                amt = iARAMTmpBegin('ANIM', 0x280000, true);
#endif
            }

            hBinkMovie = BinkOpen(fullFile, uBinkFlags);
            if (!hBinkMovie) {
                iprintf("BinkOpen failed:  %s\n", BinkGetError());
            }
        }

        if (iTRC_CHECK()) {
#if IN_JUL19
            break;
#else
            numRetries++;
            if (hBinkMovie) {
                BinkClose(hBinkMovie);
                hBinkMovie = NULL;
            }
            continue;
#endif
        }

        if (!hBinkMovie) {
#if !IN_JUL19
            numRetries++;
#endif
            xFile tfile;
            iFileOpen(fullFile, 0, &tfile);
            DVDSeekAsyncPrio(&tfile.ps.file, 0, NULL, 2);
#if IN_JUL19
            if (iTRC_CHECK()) {
                DVDCancel(&tfile.ps.file.cb);
                break;
            }
#else
            iTRC_CHECK();
#endif
            DVDCancel(&tfile.ps.file.cb);
#if !IN_JUL19
            iFileClose(&tfile);
#endif
        }
#if IN_JUL19
    } while (!hBinkMovie);
#else
    } while (!hBinkMovie && numRetries < 3);
#endif

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
    xRegion reg = xSTGetLocalizationEnum();
#if FRENCH
    if ((reg == eRegionFR || reg == eRegionDE || reg == eRegionNL) && hBinkMovie->Frames == 0x512) {
#else
    // BUG: always true, || instead of &&
    if (reg > eRegionUS && reg < eRegionUK && (reg != eRegionJP || reg != eRegionKR) && hBinkMovie->Frames == 0x511) {
#endif
        if (strstr(fullFile, "FMVOM01.")) {
            hBinkMovie->Frames = 0x50E;
        }
    }

    if (strstr(fullFile, "PROMO2.") && reg == eRegionJP) {
        BinkGoto(hBinkMovie, 60, 0);
    }
#endif

    return hBinkMovie;
}

static void iFMVClose(BINK* hMovie)
{
    BinkClose(hMovie);

#if !IN_JUL19
    iTRCDisk::SetMovieResetCallBack(NULL);
    iTRCDisk::EnableMovieResetCallBack(false);
#endif

    if (sARAMtmp) {
        sARAMtmp = false;
#if IN_JUL19
        iARAMTmpEnd();
#else
        iARAMTmpEnd('ANIM', true);
#endif
    }
}

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
static MOVIE* movie_array;
static S32 movie_asset_count;

void iFMVScenePostInit()
{
    movie_asset_count = xSTAssetCountByType('BINK');
    movie_array = (MOVIE*)xMEMALLOC(movie_asset_count * sizeof(MOVIE), 0);
    memset(movie_array, 0, movie_asset_count * sizeof(MOVIE));

    PKRAssetTOCInfo temp_asset_info;
    for (S32 i = 0; i < movie_asset_count; i++) {
        xSTGetAssetInfoByType('BINK', i, &temp_asset_info);
        const char* hipname = xST_xAssetID_HIPFullPath(temp_asset_info.aid);
        char fullname[255];
        iFileFullPath(hipname, fullname);

        S32 bFileOpenOk = DVDOpen(fullname, &movie_array[i].file);
        if (!bFileOpenOk) {
            continue;
        }
        movie_array[i].aid = temp_asset_info.aid;
    }
}

void iFMVSceneExit()
{
    for (S32 i = 0; i < movie_asset_count; i++) {
        DVDClose(&movie_array[i].file);
    }
    movie_asset_count = 0;
    movie_array = NULL;
}
#endif

MOVIE* iFMVOpen(PKRAssetTOCInfo& rAssetInfo)
{
    RADARAMCALLBACKS OurGCCallbacks;
    OurGCCallbacks.aram_malloc = iSystemARAMAlloc;
    OurGCCallbacks.aram_free = iSystemARAMFree;
    BinkSoundUseAX(&OurGCCallbacks);

#if !IN_JUL19
    iTRCDisk::SetMovieResetCallBack(iFMVResetCallback);
    iTRCDisk::EnableMovieResetCallBack(true);
#endif

#if IN_JUL19 || IN_SEP12 || IN_SEP13
    BinkSetMemory(_MovieAlloc, _MovieFree);

    MOVIE* pMovie = (MOVIE*)_MovieAlloc(sizeof(MOVIE));
    const char* pFilename = xST_xAssetID_HIPFullPath(rAssetInfo.aid);
    char fullname[255];
    iFileFullPath(pFilename, fullname);

    S32 file_ok = DVDFastOpen(DVDConvertPathToEntrynum(fullname), &pMovie->file);
    if (!file_ok) {
        iFMVClose(pMovie);
    }

    pMovie->file.cb.userData = (void*)(rAssetInfo.sector * iFileGetSectorSize(XFILE_DRIVE_CDVD) + rAssetInfo.plus_offset);
#else
    BinkSetMemory(LilMovieAlloc, LilMovieFree);

    MOVIE* pMovie = NULL;
    for (S32 i = 0; i < movie_asset_count; i++) {
        if (rAssetInfo.aid == movie_array[i].aid) {
            pMovie = &movie_array[i];
            break;
        }
    }

    if (!pMovie) {
        iFMVClose(pMovie);
    }

    pMovie->uMovieOffsetBytes = rAssetInfo.sector * iFileGetSectorSize(XFILE_DRIVE_CDVD) + rAssetInfo.plus_offset;
    pMovie->file.cb.userData = (void*)pMovie->uMovieOffsetBytes;
    pMovie->pBinkTexture = NULL;
#endif
    pMovie->hBink = BinkOpen((const char*)&pMovie->file, BINKFILEHANDLE | BINKNOFILLIOBUF);
#if !IN_JUL19
    if (!pMovie->hBink) {
        iFMVClose(pMovie);
    } else {
#endif
        S32 width = NextPow2(pMovie->hBink->Width);
        S32 height = NextPow2(pMovie->hBink->Height);
#if IN_JUL19 || IN_SEP12 || IN_SEP13
        pMovie->pBinkRaster = RwRasterCreate(width, height, 32, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);
        if (!pMovie->pBinkRaster) {
#else
        RwRaster* pBinkRaster = RwRasterCreate(width, height, 32, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);
        if (!pBinkRaster) {
#endif
            iFMVClose(pMovie);
        } else {
#if IN_JUL19 || IN_SEP12 || IN_SEP13
            RwRasterPushContext(pMovie->pBinkRaster);
#else
            RwRasterPushContext(pBinkRaster);
#endif
            RwRasterClear(*(RwInt32*)&g_BLACK);
            RwRasterPopContext();

#if IN_JUL19 || IN_SEP12 || IN_SEP13
            pMovie->pBinkTexture = RwTextureCreate(pMovie->pBinkRaster);
#else
            pMovie->pBinkTexture = RwTextureCreate(pBinkRaster);
#endif
            if (!pMovie->pBinkTexture) {
                iFMVClose(pMovie);
            }
        }
#if !IN_JUL19
    }
#endif

#if IN_SEP12 || IN_SEP13
    xRegion reg = xSTGetLocalizationEnum();
    // BUG: always true, || instead of &&
    if (pMovie && std::strstr(fullname, "FMVOM01.") && reg > eRegionUS && reg < eRegionUK && (reg != eRegionJP || reg != eRegionKR) && pMovie->hBink->Frames == 0x511) {
        pMovie->hBink->Frames = 0x50E;
    }
#endif

    return pMovie;
}

void iFMVClose(MOVIE*& pMovie)
{
#if !IN_JUL19
    iTRCDisk::SetMovieResetCallBack(NULL);
    iTRCDisk::EnableMovieResetCallBack(false);

    if (pMovie->pBinkTexture) {
#endif
        RwTextureDestroy(pMovie->pBinkTexture);
#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
        pMovie->pBinkTexture = NULL;
#endif
#if !IN_JUL19
    }
#endif

    BinkClose(pMovie->hBink);
#if IN_JUL19 || IN_SEP12 || IN_SEP13
    DVDClose(&pMovie->file);
    _MovieFree(pMovie);
#else
    pMovie->hBink = NULL;
#endif
    pMovie = NULL;
}

#if IN_JUL19
U32 iFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable, bool lockController)
#else
U32 iFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable, bool lockController, bool displayDemoBlink)
#endif
{
    char fullname[64];
    char BIK[5] = ".BIK";

    if (IsPS2Demo()) {
        strcpy(fullname, xglobals->PS2demo->subdir);
        strcat(fullname, "\\");
        strcat(fullname, filename);
        strcat(fullname, BIK);
    } else {
        strcpy(fullname, filename);
        strcat(fullname, BIK);
    }

    if (!iFileExists(fullname, 0)) {
        return 1;
    }

    xFMVPauseSound(true);

    eGameOstrich old = zGameGetOstrich();
    zGameSetOstrich(eGameOstrich_PlayingMovie);

    xRegion localRegion = xSTGetLocalizationEnum();
#if IN_JUL19
    U32 ret = iFMVPlay(fullname, buttons, time, uSubtitlesAID, skippable, lockController, localRegion);
#else
    U32 ret = iFMVPlay(fullname, buttons, time, uSubtitlesAID, skippable, lockController, displayDemoBlink, localRegion);
#endif

    zGameSetOstrich(old);

    xFMVPauseSound(false);
    return ret;
}

#if !IN_JUL19
void iFMVSuspend()
{
    if (hBinkCurrMovie) {
        BinkPause(hBinkCurrMovie, 1);
    }

#if !IN_SEP12 && !IN_SEP13
    for (S32 i = 0; i < movie_asset_count; i++) {
        if (movie_array[i].hBink && !movie_array[i].movie_is_suspended) {
            movie_array[i].disk_open_frame = movie_array[i].hBink->LastFrameNum;
            BinkPause(movie_array[i].hBink, 1);
            movie_array[i].movie_is_suspended = 1;
        }
    }
#endif
}

void iFMVResume()
{
#if IN_SEP12 || IN_SEP13
    if (hBinkCurrMovie) {
        BinkPause(hBinkCurrMovie, 0);
    }
#else
    for (S32 i = 0; i < movie_asset_count; i++) {
        if (movie_array[i].movie_is_suspended) {
            movie_array[i].file.cb.userData = (void*)movie_array[i].uMovieOffsetBytes;
            BinkClose(movie_array[i].hBink);
            movie_array[i].hBink = NULL;

            BINK* hBink = BinkOpen((const char*)&movie_array[i].file, BINKFILEHANDLE | BINKNOFILLIOBUF);
            if (hBink) {
                BinkGoto(hBink, movie_array[i].disk_open_frame, 0);
                movie_array[i].hBink = hBink;
                movie_array[i].movie_is_suspended = 0;
            }
        }
    }
#endif
}
#endif

#if IN_JUL19
static U32 iFMVPlay(const char* filename, U32 buttons, F32, U32 uSubtitlesAID, bool skippable, bool lockController, S32 uAudioTrack)
#else
static U32 iFMVPlay(const char* filename, U32 buttons, F32, U32 uSubtitlesAID, bool skippable, bool lockController, bool displayDemoBlink, S32 uAudioTrack)
#endif
{
    iPadStopRumble(xglobals->pad0);

    if (skippable) {
        buttons |= k_XPAD_B | k_XPAD_SELECT;
    }

    char fullFile[256];
    U32 uBinkFlags = 0;
    if (!filename) {
        return 1;
    }
    iFileFullPath(filename, fullFile);

    uBinkFlags = 0;
    BinkSetSoundTrack(1, (U32*)&uAudioTrack);
    uBinkFlags |= BINKSNDTRACK;

    BINK* hBinkMovie = iFMVOpen(fullFile, uBinkFlags);
    if (!hBinkMovie) {
        iTime delay = iTimeGet();
        iTime now = iTimeGet();
        while (delay + 200 > now)
            now = iTimeGet();

#if !IN_JUL19
        if (sARAMtmp) {
            sARAMtmp = false;
            iARAMTmpEnd('ANIM', true);
        }
#endif

        return 1;
    }

    bool bTrackFound = false;
    for (S32 track = 0; track < hBinkMovie->NumTracks; track++) {
        if (uAudioTrack == hBinkMovie->trackIDs[track]) {
            bTrackFound = true;
            break;
        }
    }

    if (!bTrackFound) {
        iFMVClose(hBinkMovie);

        hBinkMovie = iFMVOpen(fullFile, uBinkFlags & ~BINKSNDTRACK);
#if !IN_JUL19
        uAudioTrack = BinkGetTrackID(hBinkMovie, 0);
#endif
    }

#if !IN_JUL19
    BinkSetVolume(hBinkMovie, uAudioTrack, xFMVGetBinkCompliantVolume());
#endif

    RwRaster* pCamRaster = RwCameraGetRaster(xglobals->screen->icam);
    RwInt32 iBackBufWidth = RwRasterGetWidth(pCamRaster);
    RwInt32 iBackBufHeight = RwRasterGetHeight(pCamRaster);
#if IN_JUL19 || IN_SEP12 || IN_SEP13
    S32 iSafeWidth = iBackBufWidth;
    S32 iSafeHeight = iBackBufHeight;
#else
    S32 iSafeWidth = iBackBufWidth * 1.0f;
    S32 iSafeHeight = iBackBufHeight * 1.0f;
#endif
    iSafeWidth = (iSafeWidth + 3) & ~3;
    iSafeHeight = (iSafeHeight + 3) & ~3;

#if IN_JUL19 || IN_SEP12 || IN_SEP13
    if ((S32)hBinkMovie->Width > iSafeWidth || (S32)hBinkMovie->Height > iSafeHeight) {
        return 1;
    }

    S32 iHorizPad = iBackBufWidth - (S32)hBinkMovie->Width;
    S32 iVertPad = iBackBufHeight - (S32)hBinkMovie->Height;
    RwRect MovieRect;
#else
    RwRect MovieRect = { 0, 0, hBinkMovie->Width, hBinkMovie->Height };
    F32 aspect_ratio_mult = 1.0f;
#if PAL && !FRENCH
    if (xStristr(filename, "PROMO2.")) {
        aspect_ratio_mult = 0.75f;
    }
#endif

    if (MovieRect.w > iSafeWidth) {
        MovieRect.h = (F32)MovieRect.h * iSafeWidth / MovieRect.w;
        MovieRect.w = iSafeWidth;
    }

    if (MovieRect.h > iSafeHeight) {
        MovieRect.w = (F32)MovieRect.w * iSafeHeight / MovieRect.h;
        MovieRect.h = iSafeHeight;
    }

    MovieRect.h = MovieRect.h * aspect_ratio_mult;
    if (MovieRect.h > iSafeHeight) {
        MovieRect.w = (F32)MovieRect.w * iSafeHeight / MovieRect.h;
        MovieRect.h = iSafeHeight;
    }

    S32 iHorizPad = iBackBufWidth - MovieRect.w;
    S32 iVertPad = iBackBufHeight - MovieRect.h;
    if (iHorizPad < 0)
        iHorizPad = 0;
    if (iVertPad < 0)
        iVertPad = 0;
#endif
    MovieRect.x = iHorizPad / 2;
    MovieRect.y = iVertPad / 2;
#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13 && PAL && !FRENCH
    if (strstr(filename, "PROMO2")) {
        MovieRect.y = 0;
    }
#endif

    S32 controllerStart = lockController ? xglobals->currentActivePad : 0;
    S32 controllerEnd = xglobals->currentActivePad + 1;

    iTime fmvAbortDelay = iTimeGet();
    bool aborted = false;

    iTime dwTimeStart = iTimeGet();
    iTime dwTimeNow = iTimeGet();

    void* xfbDisp, *xfbCopy;
    RwGameCubeGetXFBs(&xfbDisp, &xfbCopy);

    S32 iBinkMovieHalfHeight = (S32)hBinkMovie->Height / 2;
#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13 && !(PAL && !FRENCH)
    if (iBinkMovieHalfHeight & 1) {
        iBinkMovieHalfHeight++;
    }
#endif

    RwRaster* pBinkRaster = RwRasterCreate(hBinkMovie->Width, iBinkMovieHalfHeight, 32, rwRASTERTYPENORMAL | rwRASTERFORMAT888 | rwRASTERDONTALLOCATE);
    RwGameCubeRasterExtension* pRasterExt = RwGameCubeRasterGetExtension(pBinkRaster);

#if !IN_JUL19
    hBinkCurrMovie = hBinkMovie;
    bool waiting = false;
#endif

    while (hBinkMovie->FrameNum != hBinkMovie->Frames && !aborted) {
        if (iTRC_CHECK()) {
#if IN_JUL19
            iTRCDisk::DisplayErrorMessage();
#elif !IN_SEP12 && !IN_SEP13
            RwGameCubeGetXFBs(&xfbDisp, &xfbCopy);
            VISetBlack(TRUE);

            VISetNextFrameBuffer(xfbDisp);

            VIFlush();
            VISetBlack(FALSE);
#endif

            break;
        }

#if IN_JUL19
        if (!BinkWait(hBinkMovie)) {
#else
        if (!waiting) {
#endif
            dwTimeNow = iTimeGet();
            if (fmvAbortDelay + 2000.0f <= dwTimeNow && skippable) {
                for (S32 i = controllerStart; i < controllerEnd; i++) {
                    xPad* pad = &mPad[i];
#if IN_JUL19
                    pad->on = 0;
                    pad->pressed = 0;
                    pad->released = 0;
#endif
                    xPadUpdate(i, 0.0f);

                    if ((pad->pressed & buttons) && (gTrcPad[0].state == TRC_PadInserted || !lockController)) {
#if IN_JUL19
                        pad->on = 0;
                        pad->pressed = 0;
                        pad->released = 0;
#endif
                        aborted = true;
                        break;
                    }
                }
            }

#if !IN_JUL19
            if (gSoak) {
                F32 time = hBinkMovie->FrameNum / ((F32)hBinkMovie->FrameRate / hBinkMovie->FrameRateDiv);
                if (time > 2.0f) {
                    aborted = true;
                }
            }
#endif

            S32 oneIfSkip = BinkDoFrame(hBinkMovie);

            RwRasterPushContext(pCamRaster);
#if IN_JUL19
            RwRasterClear(0xFF000000);
#endif

            RwGameCubeGetXFBs(&xfbDisp, &xfbCopy);
            pRasterExt->pixels = (RwUInt8*)xfbCopy;

            U8* pBits = RwRasterLock(pBinkRaster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);

            oneIfSkip = BinkCopyToBufferRect(hBinkMovie, pBits, RwRasterGetStride(pBinkRaster), iBinkMovieHalfHeight, 0, 0, 0, 0, RwRasterGetWidth(pBinkRaster), iBinkMovieHalfHeight, BINKCOPYALL | BINKSURFACE32);

            RwRasterUnlock(pBinkRaster);

#if !IN_JUL19
            if (oneIfSkip == 0) {
                RwRasterClear(0xFF000000);
#endif
                RwRasterRenderFast(pBinkRaster, MovieRect.x, MovieRect.y);

                pBits = RwRasterLock(pBinkRaster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);

#if IN_JUL19
                BinkCopyToBufferRect(hBinkMovie, pBits, RwRasterGetStride(pBinkRaster), iBinkMovieHalfHeight, 0, 0, 0, iBinkMovieHalfHeight, RwRasterGetWidth(pBinkRaster), iBinkMovieHalfHeight, BINKCOPYALL | BINKSURFACE32);
#elif IN_SEP12 || IN_SEP13 || (PAL && !FRENCH)
                BinkCopyToBufferRect(hBinkMovie, pBits, RwRasterGetStride(pBinkRaster), iBinkMovieHalfHeight, 0, 0, 0, iBinkMovieHalfHeight, RwRasterGetWidth(pBinkRaster), iBinkMovieHalfHeight, BINKCOPYALL | BINKNOSKIP | BINKSURFACE32);
#else
                BinkCopyToBufferRect(hBinkMovie, pBits, RwRasterGetStride(pBinkRaster), iBinkMovieHalfHeight, 0, 0, 0, hBinkMovie->Height - iBinkMovieHalfHeight, RwRasterGetWidth(pBinkRaster), iBinkMovieHalfHeight, BINKCOPYALL | BINKNOSKIP | BINKSURFACE32);
#endif

                RwRasterUnlock(pBinkRaster);
                RwRasterRenderFast(pBinkRaster, MovieRect.x, MovieRect.y + iBinkMovieHalfHeight);
#if !IN_JUL19
            }
#endif

            RwRasterPopContext();

            pRasterExt->pixels = NULL;
#if IN_JUL19
            if (uSubtitlesAID) {
#else
            if (uSubtitlesAID || displayDemoBlink) {
#endif
                xglobals->screen->begin_render(false);
                F32 fTime = (F32)(hBinkMovie->FrameNum * hBinkMovie->FrameRateDiv) / hBinkMovie->FrameRate;
                xSubTitlesRender(uSubtitlesAID, fTime);
#if !IN_JUL19
                if (displayDemoBlink)
                    zGameDemoText(fTime);
#endif
                xglobals->screen->end_render();
            }

            iCameraShowRaster(xglobals->screen->icam);

            if (hBinkMovie->FrameNum != hBinkMovie->Frames) {
                BinkNextFrame(hBinkMovie);
            }
        }

#if !IN_JUL19
        waiting = BinkWait(hBinkMovie);
#endif
    }

    RwRasterDestroy(pBinkRaster);

    iFMVClose(hBinkMovie);
#if !IN_JUL19
    hBinkCurrMovie = NULL;
#endif

    return 0;
}

void iFMVResetCallback()
{
    iTRC_CHECK();

    OSSetResetCallback(iFMVResetCallback);
}

#if !IN_JUL19
void iFMVKill()
{
#if IN_SEP12 || IN_SEP13
    if (hBinkCurrMovie) {
        BinkClose(hBinkCurrMovie);

        iTRCDisk::SetMovieResetCallBack(NULL);
        iTRCDisk::EnableMovieResetCallBack(false);

        if (sARAMtmp) {
            sARAMtmp = false;
            iARAMTmpEnd('ANIM', false);
        }

        hBinkCurrMovie = NULL;
    }
#else
    for (S32 i = 0; i < movie_asset_count; i++) {
        if (movie_array[i].hBink) {
            BinkClose(movie_array[i].hBink);
            movie_array[i].hBink = NULL;
        }
    }

    if (hBinkCurrMovie) {
        BinkClose(hBinkCurrMovie);
        hBinkCurrMovie = NULL;
    }

    iTRCDisk::SetMovieResetCallBack(NULL);
    iTRCDisk::EnableMovieResetCallBack(false);

    if (sARAMtmp) {
        sARAMtmp = false;
        iARAMTmpEnd('ANIM', false);
    }
#endif
}
#endif
