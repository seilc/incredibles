#ifndef ZRUBBLEGENERATOR_H
#define ZRUBBLEGENERATOR_H

#include "zRubbleGeneratorAsset.h"

struct RpAtomic;
struct xDestructibleAsset;
struct xModelBucket;
struct zScene;

struct zRubbleMarker
{
    xVec3 pos;

    zRubbleMarker() {}
};

class zRubbleGenerator : public xBase
{
public:
    struct ModelData
    {
        RpAtomic* file;
        xModelBucket** bucket;
        xDestructibleAsset* destructibleAsset;
    };

    static void InitDynamic(xBase& data, xDynAsset& asset, size_t asset_size);

    zRubbleGenerator(zRubbleGeneratorAsset* asset, U32);

    void Update(F32 dt);
    void HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32);
    void Reset();
    void Spawn();
    void Spawn(const zRubbleMarker& from);

    bool IsOn() const { return on; }
    U32 GetSpawnLimit() const { return asset->spawnLimit == 0 ? spawnToCount : asset->spawnLimit; }
    U32 GetFirstModel() const;

    void SignalActivated(const void*) { spawnCount++; }
    void SignalDeactivated(const void* object);

private:
    void SetupMarkers(U32 baseID, zRubbleMarker*& marker, U32& count);
    bool CheckSpawnStatus(RpAtomic* file, U32 which) const;

    const zRubbleGeneratorAsset* asset;
    ModelData* models;
    U32 spawnFromCount;
    zRubbleMarker* spawnFrom;
    U32 spawnToCount;
    zRubbleMarker* spawnTo;
    void** spawnToOccupied;
    F32 nextSpawnTime;
    S32 spawnCount;
    bool on;
    bool initialGeneration;
    U8 modelUsedSetBits;
    U32 modelUsedMask;
};

void zRubbleGeneratorSceneSetup(zScene* scene);
void zRubbleGeneratorUpdate(zScene* scene, F32 dt);
void zRubbleGeneratorRender();
void zRubbleGeneratorReset(zScene* scene);

#endif
