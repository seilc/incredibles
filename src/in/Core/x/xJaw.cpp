#include "xCommon.h"
#include "xJaw.h"

#include "xRand.h"
#include "xstransvc.h"

void* xJaw_FindData(U32 soundID)
{
    S32 i;
    S32 numJawTables = xSTAssetCountByType('JAW ');
    U32 j;
    for (i = 0; i < numJawTables; i++) {
        void* data = xSTFindAssetByType('JAW ', i, NULL);
        U32 jawcount = *(U32*)data;
        xJawDataTable* tbl = (xJawDataTable*)((U8*)data + sizeof(U32));
        void* rawdata = (void*)((U8*)tbl + jawcount * sizeof(xJawDataTable));

        for (j = 0; j < jawcount; j++) {
            if (soundID == tbl[j].soundHashID) {
                return (U8*)rawdata + tbl[j].dataStart;
            }
        }
    }
    iprintf("Missing JAW data for %08X (%s)!\n", soundID, xSTAssetName(soundID));
    return NULL;
}

F32 xJaw_EvalData(void* data, F32 time)
{
    F32 lerp;
    S32 idx;
    S32 numdata = *(S32*)data;

#if GAMECUBE
    if (numdata > (U32)0xFFFF) {
        // BUG: numdata keeps the unswapped count
        U8 c;
        c = ((U8*)data)[3];
        ((U8*)data)[3] = ((U8*)data)[0];
        ((U8*)data)[0] = c;
        c = ((U8*)data)[2];
        ((U8*)data)[2] = ((U8*)data)[1];
        ((U8*)data)[1] = c;
    }
#endif

    time *= 60.0f;
    idx = std::floorf(time);
    lerp = time - std::floorf(time);
    if (idx < 0) {
        return 0.0f;
    }
    if (idx >= numdata - 1) {
        return 0.0f;
    }

    U8* jawdata = (U8*)data + sizeof(S32);
    return ((1.0f - lerp) * jawdata[idx] + lerp * jawdata[idx + 1]) / 255.0f;
}
