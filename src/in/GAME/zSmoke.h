#ifndef ZSMOKE_H
#define ZSMOKE_H

#include "xBase.h"
#include "xColor.h"
#include "xMath2.h"
#include "xMath3.h"

struct xDynAsset;
struct RwTexture;

struct zSmokeSphereVolume
{
    xVec3 center;
    F32 radius;
    F32 size_min;
    F32 size_max;
    F32 life_min;
    F32 life_max;
    F32 vel_min;
    F32 vel_max;
    F32 growth;
    xVec3 vel_dir;
    F32 vel_dir_vary;
    F32 wind;
    xColor color_birth;
    xColor color_death;
    S32 texture_columns;
    S32 texture_rows;
};

class zSmokeEmitter : private xBase
{
public:
    struct asset_type;

    static void load(xBase& data, xDynAsset& asset, size_t asset_size);
    void load(const asset_type& a);
    void reset();
    void update(F32 dt);
    void prepare_volume(zSmokeSphereVolume& volume) const;
    RwTexture* get_texture() const;
    void create_system();
    void refresh_mat();
    static void update_all(F32 dt);
    static void cb_dispatch(xBase*, xBase* to, U32 event, const F32*, xBase*, U32);
    void debug_init() {}
    void debug_update(F32) {}

    S32 system_id;

private:
    asset_type* asset;
    xMat4x3 emit_mat;
    F32 emitted;
    S32 flags;
    xVec3 vel_dir;
    S32 max_frame;
    F32 du;
    F32 dv;
    F32 age_rate_min;
    F32 age_rate_range;
    F32 dr;
    F32 dg;
    F32 db;
    F32 da;
};

struct zSmokeGenom
{
    xVec3 loc;
    F32 size;
    F32 life;
    xVec3 vel;
    xVec2 uv[2];
    xColor color;
    F32 growth;
    F32 wind;
};

void zSmokeSceneEnter();
void zSmokeSceneExit();
void zSmokeUpdate(F32 dt);
void zSmokeEmitSphere(S32 system_id, const zSmokeSphereVolume& volume, S32 amount);

#endif
