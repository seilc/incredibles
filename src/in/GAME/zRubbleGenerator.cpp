#include "xCommon.h"
#include "zRubbleGenerator.h"

#include "xBound.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xFont.h"
#include "xGrid.h"
#include "xGroup.h"
#include "xHud.h"
#include "xMath.h"
#include "xMemory.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xNavigationMeshAsset.h"
#include "xQuickCull.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zDestructible.h"
#include "zEntSimpleObj.h"
#include "zEnv.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zNPCBotLeap.h"
#include "zOtherAsset.h"
#include "zScene.h"
#include "zThrowableSystem.h"

#define zRubble_MAX_RUBBLES 64 // GUESSED NAME
#define zRubble_MAX_DESTRUCT_STATES 3

namespace
{
    struct FakeSimpleObjectAsset : xEntAsset
    {
        xSimpleObjAsset simp;
    };

    class zRubble : public zEntSimpleObj
    {
    public:
        enum MotionState
        {
            MS_INFLIGHT,
            MS_SETTLING,
            MS_SETTLED
        };

        zRubble() {}

        bool IsActive() const { return active; }

        void Init(U32 index, U32 randomModelID);
        void Activate(const xVec3& source, const xVec3& target, F32 velocity, U32 rotations,
                      const zRubbleGenerator::ModelData& data, U32 modelID, zRubbleGenerator* par,
                      zRubbleLandType landEffect, xSndGroupHandle theLandSoundGroup);
        void Update(F32 dt);
        void Reset();

    private:
        static void StaticBoundsUpdate(xEnt* ent, xVec3* pos);

        void BoundsUpdate(const xVec3& pos);
        void DeallocateDestructible();
        void DestructibleInit(xDestructibleAsset* d_asset);

        bool active;
        MotionState motionState;
        xVec3 source;
        xVec3 target;
        xVec3 velocity;
        F32 velocityY;
        F32 velocityXZ;
        F32 rotationalVelocity;
        F32 time;
        F32 maxTime;
        bool linearSolution;
        zRubbleGenerator* parent;
        zRubbleLandType landEffectType;
        struct
        {
            F32 emitRemaining;
        } dustEffect;
        xSndGroupHandle landSoundGroup;
        struct
        {
            zDestructible destructible;
            zDestructibleState states[zRubble_MAX_DESTRUCT_STATES];
        } destructData;
    };

    class HitCallback
    {
    public:
        HitCallback(const xSphere* sphere, bool* hit) : sphere(sphere), hit(hit) {}

        bool operator()(const xEnt& ent)
        {
            if (xSphereHitsBound(*sphere, ent.bound)) {
                *hit = true;
                return false;
            }
            return true;
        }

    private:
        const xSphere* sphere;
        bool* hit;
    };

    zNPC::light_dust::config landDustConfig;
    S32 numActiveGenerators;
    S32 numActiveRubble;
    zRubble* rubble;
    U32 rubbleCount;

    void RubbleEventWrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                            U32 toParamWidgetID)
    {
        ((zRubbleGenerator*)to)->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
    }
} // namespace

void zRubble::StaticBoundsUpdate(xEnt* ent, xVec3* pos)
{
    ((zRubble*)ent)->BoundsUpdate(*pos);
}

void zRubble::Init(U32 index, U32 randomModelID)
{
    static FakeSimpleObjectAsset fakeAsset;

    active = false;
    motionState = MS_INFLIGHT;

    xMemorySetV32A32(&fakeAsset, 0, sizeof(fakeAsset));

    fakeAsset.id = HASH_RUBBLE_ + index;
    fakeAsset.baseType = eBaseTypeStatic;
    fakeAsset.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VISIBLE_IN_CUTSCENES;
    fakeAsset.flags = k_XENT_NO_SHADOW;
    fakeAsset.moreFlags = k_MORE_FLAGS_MODEL_COLL;
    fakeAsset.redMult = 1.0f;
    fakeAsset.greenMult = 1.0f;
    fakeAsset.blueMult = 1.0f;
    fakeAsset.scale.assign(1.0f);
    fakeAsset.seeThru = 1.0f;
    fakeAsset.modelInfoID = randomModelID;
    fakeAsset.simp.collType = k_XENT_COLLTYPE_DYN;

    zEntSimpleObj_Init(this, &fakeAsset, false, false);
    zEntSimpleObj_Setup(this);

    bound.type = k_XBOUNDTYPE_SPHERE;
    bupdate = StaticBoundsUpdate;
}

void zRubble::DeallocateDestructible()
{
    for (S32 i = 0; i < (S32)destructible->nstates; i++) {
        xModelInstanceFree(destructible->dstates[i].model);
    }
    destructible = NULL;
}

void zRubble::DestructibleInit(xDestructibleAsset* d_asset)
{
    if (destructible) {
        DeallocateDestructible();
    }

    destructible = &destructData.destructible;
    destructible->asset = d_asset;
    xDestructibleAssetState* d_states = (xDestructibleAssetState*)&d_asset->states;

    destructible->dstates = destructData.states;

    U32 i = 0;
    for (i = 0; i < d_asset->nstates; i++) {
        xDestructibleAssetAttachedAnimList* ds_state_anim_list =
            (xDestructibleAssetAttachedAnimList*)&d_states->animlist;
        destructible->dstates[i].animList = NULL;

        RpAtomic* imodel = (RpAtomic*)xSTFindAsset(d_states->modelID);
        if (!imodel) {
            imodel = (RpAtomic*)xSTFindAsset(xStrHashCat(d_states->modelID, ".dff"));
        }

        destructible->dstates[i].model = xEntLoadModel(NULL, imodel);

        xDestructibleAssetNextState(d_states, ds_state_anim_list);
    }

    zDestructibleAsset_Reset(destructible, this);
}

void zRubble::Activate(const xVec3& source, const xVec3& target, F32 velocity, U32 rotations,
                       const zRubbleGenerator::ModelData& data, U32 modelID, zRubbleGenerator* par,
                       zRubbleLandType landEffect, xSndGroupHandle theLandSoundGroup)
{
    landSoundGroup = theLandSoundGroup;
    moreFlags &= (U16)~k_MORE_FLAGS_THROWABLE;
    active = true;
    motionState = MS_INFLIGHT;
    parent = par;
    parent->SignalActivated(this);
    landEffectType = landEffect;
    switch (landEffectType) {
    case ezRubbleLandType_None:
        break;
    case ezRubbleLandType_Dust:
        dustEffect.emitRemaining = 0.0f;
        break;
    }

    xBoundFromSphere(bound, *(xSphere*)&data.file->boundingSphere);

    model->Data = data.file;
    model->modelID = modelID;
    asset->modelInfoID = modelID;
    model->Bucket = data.bucket;

    xMat3x3Identity((xMat3x3*)model->Mat);
    xVec3Copy((xVec3*)&model->Mat->pos, &source);

#if !IN_JUL19
    xEntEnable(this);
#endif

    DestructibleInit(data.destructibleAsset);
#if !IN_JUL19
    destructible->base_model = model;
    destructible->base_collision = collModel;
#endif

    zEnv* zen = globals.sceneCur->zen;
    xEnvAsset* easset = zen->easset;
    xLightKit* objLightKit = NULL;
    if (easset->objectLightKit) {
        objLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
        xModelSetLightKit(model, objLightKit);
    }

    xGridAdd(&colls_grid, this);
    xEntShow(this);

    xVec3Copy(&this->source, &source);
    this->source.y += bound.sph.r;
    xVec3Copy(&this->target, &target);
    this->target.y += bound.sph.r;
    xVec3Copy(&bound.sph.center, &this->source);

    F32 angle;
    linearSolution = !zThrowableSystemCalcTrajectory(this, &this->target, velocity, 25.0f, &angle, &maxTime);
    if (linearSolution) {
        xVec3Sub(&this->velocity, &this->target, &this->source);
        F32 dist = xVec3Length(&this->velocity);
        xVec3SMul(&this->velocity, &this->velocity, 1.0f / dist);
        xVec3SMul(&this->velocity, &this->velocity, velocity);
        maxTime = dist / velocity;
    } else {
        xVec3Sub(&this->velocity, &this->target, &this->source);
        this->velocity.y = 0.0f;
        xVec3SMul(&this->velocity, &this->velocity, 1.0f / xVec3Length(&this->velocity));
        F32 vxz = velocity * icos(angle);
        this->velocity.x *= vxz;
        this->velocity.y = velocity * isin(angle);
        this->velocity.z *= vxz;
    }

    rotationalVelocity = 2.0f * M_PI * (rotations - 0.2f * xurand()) / maxTime;
    time = 0.0f;

    chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;

    penby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
    numActiveRubble++;
}

void zRubble::BoundsUpdate(const xVec3& pos)
{
    bound.sph.center = pos;
    xVec3AddScaled(&bound.sph.center, (xVec3*)&model->Mat->up, bound.sph.r);
}

void zRubble::Update(F32 dt)
{
    if (!xEntIsVisible(this)) {
        xGridRemove(&gridb);
        active = false;
        parent->SignalDeactivated(this);
        numActiveRubble--;
        return;
    }

    BoundsUpdate(*(xVec3*)&model->Mat->pos);

    time += dt;

    xVec3 rotationAxis;
    xVec3Cross(rotationAxis, xVec3::m_UnitAxisY, velocity.normal());
    rotationAxis.normalize();

    switch (motionState) {
    case MS_INFLIGHT: {
        xMat3x3Rot((xMat3x3*)model->Mat, &rotationAxis, rotationalVelocity * MIN(time, maxTime));

        xVec3 offset;
        xVec3ScaleC(offset, *(xVec3*)&model->Mat->up, -bound.sph.r);

        if (time > maxTime) {
            *(xVec3*)&model->Mat->pos = target;
            time = 0.0f;
            motionState = MS_SETTLING;
        } else {
            xVec3 pos = velocity * time + source;
            if (!linearSolution) {
                pos.y -= 12.5f * time * time;
            }
            *(xVec3*)&model->Mat->pos = pos;
        }

        xVec3AddTo((xVec3*)&model->Mat->pos, &offset);
        break;
    }
    case MS_SETTLING: {
        F32 rotation = rotationalVelocity * (maxTime + time);
        if (std::ceilf(rotationalVelocity * maxTime / (2.0f * M_PI)) - rotation / (2.0f * M_PI) <= 0.0f) {
            rotation = 0.0f;
            motionState = MS_SETTLED;
            moreFlags |= k_MORE_FLAGS_THROWABLE;
            xSndMgrPlay(landSoundGroup, 0, NULL);
        }

        xMat3x3Rot((xMat3x3*)model->Mat, &rotationAxis, rotation);

        xVec3 offset;
        xVec3ScaleC(offset, *(xVec3*)&model->Mat->up, -bound.sph.r);
        xVec3Add((xVec3*)&model->Mat->pos, &target, &offset);
    }
    case MS_SETTLED:
        switch (landEffectType) {
        case ezRubbleLandType_None:
            break;
        case ezRubbleLandType_Dust:
            if (time < 0.1f) {
                zNPC::light_dust::emit(*(xVec3*)&model->Mat->pos, xVec3::m_UnitAxisY, dustEffect.emitRemaining,
                                       xVec3::m_Null, dt, &landDustConfig);
            }
            break;
        }
        break;
    }

    xQuickCullForBound(&bound.qcd, &bound);

    zGridUpdateEnt(this);
}

void zRubble::Reset()
{
    xEntReset(this);
    xEntHide(this);
    xGridRemove(&gridb);
    active = false;
    if (parent) {
        parent->SignalDeactivated(this);
    }
}

void zRubbleGenerator::InitDynamic(xBase& data, xDynAsset& asset, size_t asset_size)
{
    new (&data) zRubbleGenerator((zRubbleGeneratorAsset*)&asset, asset_size);
}

zRubbleGenerator::zRubbleGenerator(zRubbleGeneratorAsset* asset, U32) : asset(asset)
{
    xBaseInit(this, asset);

    models = new (eMemStaticType_0, 0) ModelData[asset->modelCount];
    const U32* modelIDs = (const U32*)xMEMADVANCE(asset, asset->modelOffset + (U32)sizeof(xDynAsset));
    for (U32 i = 0; i < asset->modelCount; i++) {
        models[i].file = (RpAtomic*)xSTFindAsset(modelIDs[i]);
        models[i].bucket = xModelBucket_GetBuckets(models[i].file);
        models[i].destructibleAsset = (xDestructibleAsset*)xSTFindAsset(xStrHashCat(modelIDs[i], "_destruct"));
    }

    SetupMarkers(asset->spawnFrom, spawnFrom, spawnFromCount);
    SetupMarkers(asset->spawnTo, spawnTo, spawnToCount);
    spawnToOccupied = new (eMemStaticType_0, 0) void*[spawnToCount];
    for (U32 i = 0; i < spawnToCount; i++) {
        spawnToOccupied[i] = NULL;
    }

    eventFunc = RubbleEventWrapper;

    link = (xLinkAsset*)xMEMADVANCE(modelIDs, asset->modelCount * (U32)sizeof(U32));

    asset->launchSoundGroup = xSndMgrGetSoundGroup(asset->launchSoundGroupId);
    asset->landSoundGroup = xSndMgrGetSoundGroup(asset->landSoundGroupId);

    Reset();
}

void zRubbleGenerator::Update(F32 dt)
{
    if (!initialGeneration) {
        if (asset->flags & k_ZRUBBLEGENERATORASSET_INITIAL_GENERATION) {
            for (S32 i = 0; i < (S32)GetSpawnLimit(); i++) {
                Spawn();
            }
        }
        initialGeneration = true;
    }

    if (asset->spawnRate > 0.0f) {
        if (asset->spawnLimit == 0 || spawnCount < (S32)asset->spawnLimit) {
            nextSpawnTime -= dt;
            while (nextSpawnTime < 0.0f && (asset->spawnLimit == 0 || spawnCount < (S32)asset->spawnLimit)) {
                Spawn();
                nextSpawnTime += asset->spawnRate;
            }
        } else {
            nextSpawnTime = asset->spawnRate;
        }
    }
}

void zRubbleGenerator::HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventReset:
        Reset();
        break;
    case eEventOn:
        if (!on) {
            on = true;
            numActiveGenerators++;
        }
        break;
    case eEventOff:
        if (on) {
            on = false;
            numActiveGenerators--;
        }
        break;
    case eEventSpawn:
        if (on)
            Spawn();
        break;
    }
}

void zRubbleGenerator::Reset()
{
    on = asset->flags & k_ZRUBBLEGENERATORASSET_START_ON;
    if (on)
        numActiveGenerators++;
    initialGeneration = false;
    nextSpawnTime = asset->spawnRate;
    spawnCount = 0;
    modelUsedSetBits = 0;
    modelUsedMask = 0;
}

void zRubbleGenerator::Spawn()
{
    if (spawnFromCount)
        Spawn(spawnFrom[xrand_RandomInt32() % spawnFromCount]);
}

void zRubbleGenerator::Spawn(const zRubbleMarker& from)
{
    if (spawnToCount == 0) {
        return;
    }

    U32 spawnStatus[32], spawnStatusCount = 0;
    for (U32 i = 0; i < spawnToCount; i++) {
        if (!spawnToOccupied[i]) {
            spawnStatus[spawnStatusCount++] = i;
            // BUG: > instead of >=, writes spawnStatus[32]
            if (spawnStatusCount > 32)
                break;
        }
    }

    if (spawnStatusCount == 0) {
        return;
    }

    U32 modelIndex =
        xrand_RandomChoice(modelUsedMask, modelUsedSetBits, asset->modelCount, (xRandomChoiceRule)asset->repeatType);

    const ModelData& data = models[modelIndex];

    U32 spawnToIndex;
    while (true) {
        if (spawnStatusCount == 0) {
            return;
        }

        spawnToIndex = xrand_RandomInt32() % spawnStatusCount;
        if (CheckSpawnStatus(data.file, spawnStatus[spawnToIndex])) {
            spawnToIndex = spawnStatus[spawnToIndex];
            break;
        }

        for (U32 i = spawnToIndex; i < spawnStatusCount - 1; i++) {
            spawnStatus[i] = spawnStatus[i + 1];
        }
        spawnStatusCount--;
    }

    const zRubbleMarker& to = spawnTo[spawnToIndex];

    for (S32 i = 0; i < (S32)rubbleCount; i++) {
        if (!rubble[i].IsActive()) {
            const U32* modelIDs = (const U32*)xMEMADVANCE(asset, asset->modelOffset + (U32)sizeof(xDynAsset));
            F32 velocity = xrand_RandomFloatRange(asset->minVelocity, asset->maxVelocity);
            U32 rotations = asset->minRotations + xrand_RandomChoice(asset->maxRotations - asset->minRotations + 1);
            rubble[i].Activate(from.pos, to.pos, velocity, rotations, data, modelIDs[modelIndex], this,
                               asset->landEffectType, asset->landSoundGroup);
            spawnToOccupied[spawnToIndex] = &rubble[i];
            zEntEvent(this, this, eEventSpawned);
            xSndMgrPlay(asset->launchSoundGroup, 0, NULL);
            break;
        }
    }
}

void zRubbleGenerator::SignalDeactivated(const void* object)
{
    for (U32 i = 0; i < spawnToCount; i++)
        if (spawnToOccupied[i] == object) {
            spawnToOccupied[i] = NULL;
            break;
        }
}

U32 zRubbleGenerator::GetFirstModel() const
{
    if (asset->modelCount == 0)
        return 0;
    const U32* modelIDs = (const U32*)xMEMADVANCE(asset, asset->modelOffset + (U32)sizeof(xDynAsset));
    return modelIDs[0];
}

void zRubbleGenerator::SetupMarkers(U32 baseID, zRubbleMarker*& marker, U32& count)
{
    xBase* b = zSceneFindObject(baseID);
    if (b && b->baseType == eBaseTypeGroup) {
        xGroup* group = (xGroup*)b;
        count = xGroupGetCount(group);
        marker = new (eMemStaticType_0, 0) zRubbleMarker[count];
        for (U32 i = 0; i < count; i++) {
            U32 size;
            void* asset = xSTFindAsset(xGroupGetItem(group, i), &size);
            if (asset && size == sizeof(xVec3)) {
                marker[i].pos = *(xVec3*)asset;
            }
            else if (asset && size == sizeof(pointer_asset)) {
                marker[i].pos = ((pointer_asset*)asset)->loc;
            }
        }
    } else {
        U32 size;
        void* asset = xSTFindAsset(baseID, &size);
        if (asset && size == sizeof(xVec3)) {
            count = 1;
            marker = new (eMemStaticType_0, 0) zRubbleMarker[1];
            marker->pos = *(xVec3*)asset;
        }
        else if (asset && size == sizeof(pointer_asset)) {
            count = 1;
            marker = new (eMemStaticType_0, 0) zRubbleMarker[1];
            marker->pos = ((pointer_asset*)asset)->loc;
        }
    }
}

bool zRubbleGenerator::CheckSpawnStatus(RpAtomic* file, U32 which) const
{
    if (!file) {
        return false;
    }

    xSphere sphere;
    sphere.center = spawnTo[which].pos;
    sphere.center.y += file->boundingSphere.radius;
    sphere.r = file->boundingSphere.radius;

    xBound bound;
    xBoundFromSphere(bound, sphere);

    bool hit = false;
    HitCallback cb(&sphere, &hit);
    xGridCheckBound(colls_grid, bound, bound.qcd, cb);
    if (hit) {
        return false;
    }

    xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
    if (hit) {
        return false;
    }

    xGridCheckBound(npcs_grid, bound, bound.qcd, cb);
    if (hit) {
        return false;
    }

    return true;
}

void zRubbleGeneratorSceneSetup(zScene* scene)
{
    numActiveGenerators = 0;
    rubbleCount = 0;

    if (scene->baseCount[eBaseTypeRubbleGenerator] == 0) {
        return;
    }

    U32 randomModelID = 0;
    zRubbleGenerator* current = (zRubbleGenerator*)scene->baseList[eBaseTypeRubbleGenerator];
    zRubbleGenerator* last = current + scene->baseCount[eBaseTypeRubbleGenerator];
    while (current < last) {
        if (current->IsOn())
            numActiveGenerators++;
        if (randomModelID == 0)
            randomModelID = current->GetFirstModel();
        rubbleCount += current->GetSpawnLimit();
        current++;
    }

    if (rubbleCount > zRubble_MAX_RUBBLES) {
        rubbleCount = zRubble_MAX_RUBBLES;
    }

    rubble = new (eMemStaticType_0, 0) zRubble[rubbleCount];
    for (U32 i = 0; i < rubbleCount; i++) {
        rubble[i].Init(i, randomModelID);
    }
    numActiveRubble = 0;

    zNPC::light_dust::setup();
    landDustConfig = zNPC::light_dust::default_config;

    landDustConfig.emit_rate = 300.0f;
    landDustConfig.min_life = 0.5f;
    landDustConfig.size_delta = 0.5f;
    landDustConfig.slow = 70.0f;
    landDustConfig.velocity_min = 10.0f;
    landDustConfig.velocity_max = 10.0f;
}

void zRubbleGeneratorUpdate(zScene* scene, F32 dt)
{
    if (numActiveGenerators > 0) {
        zRubbleGenerator* current = (zRubbleGenerator*)scene->baseList[eBaseTypeRubbleGenerator];
        zRubbleGenerator* last = current + scene->baseCount[eBaseTypeRubbleGenerator];
        while (current < last) {
            if (current->IsOn())
                current->Update(dt);
            current++;
        }
    }

    if (numActiveRubble > 0) {
        for (U32 i = 0; i < rubbleCount; i++) {
            if (rubble[i].IsActive())
                rubble[i].Update(dt);
        }
    }
}

void zRubbleGeneratorRender()
{
    if (numActiveRubble > 0) {
        for (U32 i = 0; i < rubbleCount; i++) {
            if (rubble[i].IsActive()) {
                xEntRender(&rubble[i]);
            }
        }
    }
}

void zRubbleGeneratorReset(zScene* scene)
{
    numActiveRubble = 0;
    for (U32 i = 0; i < rubbleCount; i++) {
        rubble[i].Reset();
    }

    numActiveGenerators = 0;
    zRubbleGenerator* current = (zRubbleGenerator*)scene->baseList[eBaseTypeRubbleGenerator];
    zRubbleGenerator* last = current + scene->baseCount[eBaseTypeRubbleGenerator];
    while (current < last) {
        current->Reset();
        current++;
    }
}
