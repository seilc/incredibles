#ifndef ZPICKUP_H
#define ZPICKUP_H

#include "xBase.h"
#include "xDynAsset.h"
#include "xTableAsset.h"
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

    struct Table : xTableAsset
    {
        enum { VERSION = 3 };

        TableEntry entries[];
    };

    struct InstanceAsset : xDynAsset
    {
        enum { VERSION = 1 };

        static const char* type_name() { return "game_object:IN_Pickup"; }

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
    static TableEntry* FindTableEntry(U32 typeHash);
    static bool SpawnExtra(U32 type, const xVec3& loc);
    static void SetupExtras();
    static void ResetExtras();
    static void UpdateExtras(F32);
    static bool DistanceCull(xVec3& pos, F32& distanceFadeAlpha);
    static zPickup* PickupsBegin();
    static zPickup* PickupsEnd();

    void Init(InstanceAsset& asset_);
    void Reset();
    void EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32);
    bool IsNearPlayer(F32 range) const;
    bool CanBeUsed() const;
    void BeUsed();
    void BeGrabbed();
    void Update(F32 dt);
    void UpdateFX(F32);
    void Render();
    void FlyToInterface(F32 dt);
    void DestroyExtra();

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
    static Table* table;
    static zPickup* extras;
    static InstanceAsset* extra_assets;
    static S32 extras_used;
    static S32 extras_max;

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

void zPickupEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

#endif
