#include "xCommon.h"
#include "zCineFXShared.h"
#include "zGlobals.h"

void zCinFX_CycleOnce_Upd(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= 0x2;
        return;
    }

    if (!(fxrec->flg_stat & 0x4)) {
        fxrec->flg_stat |= 0x2;
    }

    return;
}
