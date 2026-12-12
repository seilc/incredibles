#ifndef ZSPARKEMITTER_H
#define ZSPARKEMITTER_H

#include "xBase.h"
#include "xVec3.h"
#include "zSparkEmitterAsset.h"

struct xDynAsset;
struct xEnt;
struct zScene;

class zSparkEmitter : public xBase
{
public:
    static void Load(xBase& data, xDynAsset& asset, size_t asset_size);
    void Load(zSparkEmitterAsset* asset);
    void Update(F32 dt);
    void Reset();
    static void Event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                      U32 toParamWidgetID);
    void Event(xBase*, U32 toEvent, const F32*, xBase*, U32);

private:
    zSparkEmitterAsset* asset;
    xEnt* track_entity;
    xVec3 emit_dir;
    F32 time_until_emit;
#if IN_JUL19
    bool is_on : 1;
    bool should_look_for_track : 1;
#else
    bool is_on;
    bool is_active;
    bool should_look_for_track;
#endif
};

void zSparkSceneEnter();
void zSparkSceneExit();
void zSparkUpdate(zScene* scene, F32 dt);

#endif
