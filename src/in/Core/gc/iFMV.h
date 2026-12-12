#ifndef IFMV_H
#define IFMV_H

#include "xpkrsvc.h"
#include <rwcore.h>
#include <dolphin.h>

struct BINK;

struct MOVIE
{
#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
    U32 aid;
#endif
    BINK* hBink;
    DVDFileInfo file;
#if IN_JUL19 || IN_SEP12 || IN_SEP13
    RwRaster* pBinkRaster;
#endif
    RwTexture* pBinkTexture;
#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
    U32 uMovieOffsetBytes;
    U32 movie_is_suspended : 1;
    U32 other_movie_flags : 7;
    U32 disk_open_frame : 24;
#endif
};

bool iFMVSystemInit();
void iFMVScenePostInit();
void iFMVSceneExit();
MOVIE* iFMVOpen(PKRAssetTOCInfo& rAssetInfo);
void iFMVClose(MOVIE*& pMovie);
#if IN_JUL19
U32 iFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable, bool lockController);
#else
U32 iFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable, bool lockController, bool displayDemoBlink);
#endif
void iFMVSuspend();
void iFMVResume();
void iFMVResetCallback();
void iFMVKill();

#endif
