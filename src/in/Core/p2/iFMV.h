#ifndef IFMV_H
#define IFMV_H

#include "xpkrsvc.h"
#include "xFile.h"

#include <rwcore.h>

struct BINK;

struct MOVIE
{
    BINK* hBink;
    RwRaster* pBinkRaster;
    S32 asyncReadKey;
    RwTexture* pBinkTexture;
    U8* pPreBuffer;
    U8* pPreBufferAligned;
    U32 PreBufferSize;
    S32 FileOffset;
    xFile* pFile;
};

bool iFMVSystemInit();
MOVIE* iFMVOpen(PKRAssetTOCInfo& rAssetInfo);
void iFMVClose(MOVIE*& pMovie);
U32 iFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable, bool lockController);

#endif
