#ifndef ZCOMBO_H
#define ZCOMBO_H

#include "types.h"

enum zComboType
{
    eComboType_NonDecreasing,
    eComboType_StandHit,
    eComboType_CrouchHit,
    eComboType_JumpHit,
    eComboType_StandFierceHit,
    eComboType_RunFierceHit,
    eComboType_CrouchFierceHit,
    eComboType_JumpFierceHit,
    eComboType_Throw,
    eComboType_CrouchRoll,
    eComboType_StretchHit,
    eComboType_Count,
    eComboType_ForceSizeInt = FORCEENUMSIZEINT
};

struct xIniFile;
struct xTextAsset;

struct zComboReward
{
    S32 numHits;
    S32 powerMult;
    U32 textAssetID;
    xTextAsset* textAsset;
#if !IN_JUL19
    F32 minScale;
    F32 maxScale;
#endif
};

extern zComboReward* comboReward;

void zCombo_ParseINI(xIniFile* ini);
void zCombo_Setup();
void zCombo_Add(F32 points, zComboType type);
S32 zCombo_GetPowerMult();
void zCombo_Paused();
void zCombo_Update(F32 dt);

#endif
