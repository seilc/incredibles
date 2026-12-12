#ifndef ZFMV_H
#define ZFMV_H

#include "types.h"

enum eFMVFile
{
    eFMVFile_NoMovie,
    eFMVFile_HeavyIronLOGO,
    eFMVFile_PixarLOGO,
    eFMVFile_DisneyLOGO,
    eFMVFile_NickLOGO,
    eFMVFile_THQLOGO,
    eFMVFile_AttractMode,
    eFMVFile_FMVOM01,
#if !IN_JUL19
    eFMVFile_FMVOM03,
#endif
    eFMVFile_FMVOM03a,
#if IN_JUL19
    eFMVFile_FMVOM04,
#endif
    eFMVFile_FMVLD01a,
    eFMVFile_FMVNJO2,
    eFMVFile_FMVNJ03,
    eFMVFile_FMVNI01,
    eFMVFile_FMVNI01a,
    eFMVFile_FMVCI03,
    eFMVFile_FMVCI01a,
    eFMVFile_FMVFT01,
    eFMVFile_FMVFT01a,
    eFMVFile_FMVFT02,
    eFMVFile_FMVFT02a,
    eFMVFile_FMVFT03a,
    eFMVFile_FMVFT04,
    eFMVFile_FMVFT04a,
    eFMVFile_FMVRS01,
    eFMVFile_FMVRS01a,
    eFMVFile_FMVRS02a,
    eFMVFile_FMVHS01a,
    eFMVFile_FMVHS01b,
    eFMVFile_FMVNI01b,
    eFMVFile_FMVNI03a,
    eFMVFile_FMVHS01,
    eFMVFile_CARS,
    eFMVFile_D3,
    eFMVFile_FMVLD01,
    eFMVFile_PROMO1,
    eFMVFile_PROMO2,
    eFMVFile_PROMO3,
#if IN_JUL19
    eFMVFile_PROMO4, // GUESSED NAME
    eFMVFile_PROMO5, // GUESSED NAME
    eFMVFile_PROMO6, // GUESSED NAME
#else
    eFMVFile_FMVNJ01b,
    eFMVFile_FMVNJ01,
#endif
    eFMVFileCount
};

struct zFMVFile
{
    eFMVFile fmvCode;
    const char* fileName;
#if !IN_JUL19
    U32 subtitleID;
#endif
};

#if !IN_JUL19
const zFMVFile* zFMVFileGetFile(eFMVFile fmvId);
#endif
const char* zFMVFileGetName(eFMVFile fmvId);
#if IN_JUL19
U32 zFMVPlay(const char* name, U32 buttons, F32 time, U32 uSubtitlesAID = 0, bool skippable = true,
             bool lockController = false);
#else
U32 zFMVPlay(const char* name, U32 buttons, F32 time, U32 uSubtitlesAID = 0, bool skippable = true,
             bool lockController = false, bool displayDemoBlink = false);
#endif

#endif
