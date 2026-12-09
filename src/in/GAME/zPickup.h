#ifndef ZPICKUP_H
#define ZPICKUP_H

#include "xBase.h"
#include "xDynAsset.h"
#include "xVec3.h"
#include "xModel.h"
#include "xSnd.h"

struct xShadowSimpleCache;

class zPickup : public xBase
{
public:
    enum eState
    {
        eOff,
        eResting,
        eFlyingToPlayer,
        eFlyingToInterface
    };

    struct TableEntry
    {
        U32 typeHash;
        U32 modelID;
        U32 pulseModelID;
        F32 pulseTime;
        F32 pulseAddScale;
        F32 pulseMoveDown;
        F32 red;
        F32 green;
        F32 blue;
        U32 color;
        union
        {
            U32 flyingSoundGroupID;
            xSndGroupHandle flyingSoundGroupHandle;
        };
        union
        {
            U32 usedSoundGroupID;
            xSndGroupHandle usedSoundGroupHandle;
        };
        union
        {
            U32 cantUseSoundGroupID;
            xSndGroupHandle cantUseSoundGroupHandle;
        };
        U8 healthGain;
        U8 powerGain;
        U8 saveFlag;
        S8 bInitialized;
    };

    struct InstanceAsset : xDynAsset
    {
        U32 typeHash;
        xVec3 pos;
    };

    static void SceneSetup();
    static void ResetAll();
    static void InitDynamic(xBase& obj, xDynAsset& asset, size_t asset_size);
    static void TryBeGrabbedAll();
    static void RenderAll();
    static void UpdateFlyToInterfaceAll(F32 dt);
    static void UpdateAll(F32 dt);
    static bool SpawnExtra(U32 type, const xVec3& loc);

    const xVec3& Pos() const
    {
        return !model ? xVec3::m_Null : (const xVec3&)model->Mat->pos;
    }

    xVec3& Pos()
    {
        static xVec3 null_xvec3 = { 0.0f, 0.0f, 0.0f };
        return !model ? null_xvec3 : (xVec3&)model->Mat->pos;
    }

    static void GetExtra(S32 index, U8& health, U8& power)
    {
        const TableEntry* tableEntry = extras[index].tableEntry;
        health = tableEntry->healthGain;
        power = tableEntry->powerGain;
    }

    static S32 ExtrasUsed() { return extras_used; }

private:
    static zPickup* extras;
    static S32 extras_used;

    TableEntry* tableEntry;
    InstanceAsset* asset;
    F32 glow_time;
    eState state;
    xModelInstance* model;
    xModelInstance* effect_model;
    void* fx;
    xVec3 grabPos;
    F32 timer;
    xShadowSimpleCache* simpShadow;
};

#endif
