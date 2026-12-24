#ifndef ZREACTIVEANIMATION_H
#define ZREACTIVEANIMATION_H

#include "zBase.h"
#include "zEntSimpleObj.h"
#include "zHitParameters.h"

// zReactiveAnimationData::kill_flags
// GUESSED NAMES
#define k_ZREACTIVE_KILL_LOD 0x1
#define k_ZREACTIVE_KILL_NO_IDLE 0x2
#define k_ZREACTIVE_KILL_BURNT 0x4
#define k_ZREACTIVE_KILL_DEACTIVATED 0x8

inline bool zReactiveIsReactive(zEntSimpleObj& ent)
{
    return (ent.sflags & 0x200) != 0;
}
inline bool zReactiveIsReactive(xEnt& ent)
{
    if (ent.baseType != eBaseTypeStatic)
        return false;
    zEntSimpleObj& simp = (zEntSimpleObj&)ent;
    return (simp.sflags & 0x200) != 0;
}

void zReactiveSceneEnter();
void zReactiveReset();
void zReactiveUpdate(F32 dt);
void zReactiveRender();
S32 zReactiveHitTestBound(zEntSimpleObj** hits, S32 max_hits, const xBound& bound);
S32 zReactiveHitTestSphere(zEntSimpleObj** hits, S32 max_hits, const xSphere& sphere);
S32 zReactiveHitTestRay(zEntSimpleObj** hits, S32 max_hits, const xRay3& ray);
bool zReactiveMoveThrough(zEntSimpleObj& ent, F32 speed);
void zReactiveDamage(zEntSimpleObj& ent, zHitSource hs, F32 damage);
void zReactiveAffectArea(const xSphere& sphere, F32 max_dist);
void zReactiveDeactivate(zEntSimpleObj& ent, bool immediate = true);
bool zReactiveSelectLOD(zEntSimpleObj& ent, F32 dist2);
S32 zReactiveCountExtraModels(zEntSimpleObj** ents, U32 size);
bool zReactiveNeedExtraModel(zEntSimpleObj& ent);
void zReactivePreBucket(zEntSimpleObj& ent);
void zReactiveAddExtraSimpleMgr(zEntSimpleObj& ent, zSimpleMgr* smgr);
#endif
