#ifndef ZSPOTLIGHT_H
#define ZSPOTLIGHT_H

#include "xBase.h"
#include "xColor.h"
#include "xDynAsset.h"
#include "xMath3.h"

struct xEnt;
struct RwRaster;
struct RpAtomic;

struct zSpotlightAsset : xDynAsset
{
    static const char* type_name() { return "Effect:spotlight"; }

    enum { VERSION = 2 };

    // flags
    enum
    {
        FLAG_ON = 0x1,
        FLAG_DETECT_PLAYER = 0x2,
        FLAG_ROTATE_ATTACH_TO = 0x4
    };

    U32 flags;
    U32 attach_to;
    U32 target;
    U8 attach_bone;
    U8 target_bone;
    U8 pad1;
    U8 pad2;
    F32 radius;
    F32 view_angle;
    F32 max_dist;
    struct
    {
        xColor color;
    } light;
    struct
    {
        xColor color;
    } aura;
    struct
    {
        U32 texture;
        xColor color;
        F32 size_min;
        F32 size_max;
        U8 glow_min;
        U8 glow_max;
        U8 pad1;
        U8 pad2;
    } flare;
};

// zSpotlight::flags
// GUESSED NAMES
#define k_ZSPOTLIGHT_INSIDE_PLAYER 0x2
#define k_ZSPOTLIGHT_CULLED 0x100

struct zSpotlight : xBase
{
    typedef zSpotlightAsset asset_type;

    class light_volume_type;

    static void scene_enter();
    static void scene_exit();
    static void setup_all();
    static void update_all(F32 dt);
    static void reset_all();
    static void early_render();
    static void render_all();
    static void load(xBase& data, xDynAsset& asset, size_t asset_size);
    void refresh_light_volume();
    void load(const asset_type& a, bool);
    void setup();
    void reset();
    void update(F32 dt);
    void activate();
    void deactivate();
    void reload_asset();
    void load_attach_to(U32 id);
    void load_target(U32 id);
    void load_textures();
    void update_position(F32);
    void add_flare();
    void add_aura();
    void render_setup();
    void render_aura();
    void dispatch(xBase*, U32 event, const F32*, xBase*, U32);
    static void cb_dispatch(xBase* from, xBase* to, U32 event, const F32* argf, xBase* argw, U32 argwi);
    static void render_flares();
    static void render_auras();
    void debug_init() {}

    asset_type* asset;
    S32 flags;

private:
    xEnt* attach_ent;
    xEnt* target_ent;
    xVec3 target_loc;
    xMat4x3 mat;
    xMat4x3 volumeMat;
    F32 volumeScale;
    F32 target_dist;
    F32 slope;
    F32 view_cos;
    xVec3 end_loc;
    F32 end_radius;
    RwRaster* raster_flare;
    RpAtomic* aura_atomic;
    light_volume_type* light_volume;
};

#endif
