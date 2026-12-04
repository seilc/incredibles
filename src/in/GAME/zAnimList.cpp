#include "xCommon.h"
#include "zAnimList.h"

#include "xAnim.h"
#include "xstransvc.h"
#include "zAnimListAsset.h"

static S32 nals;
static U32* aids;
static xAnimTable** atbls;
static S32* anused;

static char* astnames[20] = {
    "stop0", "stop1", "stop2", "stop3", "stop4", "stop5", "stop6", "stop7", "stop8", "stop9",
    "loop0", "loop1", "loop2", "loop3", "loop4", "loop5", "loop6", "loop7", "loop8", "loop9"
};

static U32 AlwaysConditional(xAnimTransition*, xAnimSingle*, void*) { return TRUE; }

void zAnimListInit()
{
    nals = xSTAssetCountByType('ALST');

    if (nals) {
        aids = (U32*)xMEMALLOC(nals * sizeof(U32), 0);
        atbls = (xAnimTable**)xMEMALLOC(nals * sizeof(xAnimTable*), 0);
        anused = (S32*)xMEMALLOC(nals * sizeof(S32), 0);

        for (S32 i = 0; i < nals; i++) {
            U32 size;
            zAnimListAsset* zala = (zAnimListAsset*)xSTFindAssetByType('ALST', i, &size);

            PKRAssetTOCInfo ainfo;
            xSTGetAssetInfoByType('ALST', i, &ainfo);

            xAnimTable* atbl = xAnimTableNew("");

            aids[i] = ainfo.aid;
            atbls[i] = atbl;
            anused[i] = 0;

            void* buf = zala->ids[0] == 0 ? NULL : xSTFindAsset(zala->ids[0], &size);
            if (buf) {
                xAnimFile* afile = xAnimFileNew(buf, "");

                xAnimTableNewState(atbl, "idle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
                xAnimTableAddFile(atbl, afile, "idle");

                anused[i]++;
            }
            S32 idle_exists = (S32)buf;

            for (S32 j = 1; j < ZANIMLIST_NUM; j++) {
                if (zala->ids[j]) {
                    buf = xSTFindAsset(zala->ids[j], &size);
                    if (buf) {
                        xAnimFile* afile = xAnimFileNew(buf, "");

                        if (idle_exists) {
                            xAnimTableNewState(atbl, astnames[j], AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
                            xAnimTable* table = atbl;
                            xAnimTableNewTransition(table, astnames[j], "idle", AlwaysConditional, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.0f);
                        } else {
                            xAnimTableNewState(atbl, astnames[j], AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
                        }

                        xAnimTableAddFile(atbl, afile, astnames[j]);

                        xAnimTableNewState(atbl, astnames[j + ZANIMLIST_NUM], AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
                        xAnimTableAddFile(atbl, afile, astnames[j + ZANIMLIST_NUM]);

                        anused[i]++;
                    }
                }
            }
        }
    }
}

void zAnimListExit()
{
    nals = 0;
    aids = NULL;
    atbls = NULL;
    anused = NULL;
}

xAnimTable* zAnimListGetTable(U32 id)
{
    for (S32 i = 0; i < nals; i++) {
        if (id == aids[i]) {
            return atbls[i];
        }
    }
    return NULL;
}

S32 zAnimListGetNumUsed(U32 id)
{
    for (S32 i = 0; i < nals; i++) {
        if (id == aids[i]) {
            return anused[i];
        }
    }
    return 0;
}
