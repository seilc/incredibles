#ifndef XCUTSCENEMGRASSET_H
#define XCUTSCENEMGRASSET_H

#include "xBaseAsset.h"

#define XCUTSCENEMGR_MAX_EMITTERS 15 // GUESSED NAME

struct xCutsceneMgrAsset : xBaseAsset
{
    U32 cutsceneAssetID;
    U32 flags;
    F32 interpSpeed;
    U32 uSubtitlesID;
    F32 startTime[XCUTSCENEMGR_MAX_EMITTERS];
    F32 endTime[XCUTSCENEMGR_MAX_EMITTERS];
    U32 emitID[XCUTSCENEMGR_MAX_EMITTERS];
};

#endif
