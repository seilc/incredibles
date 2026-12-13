#ifndef ZFLAMEEMITTER_H
#define ZFLAMEEMITTER_H

#include "xBase.h"
#include "zFire.h"

struct xDynAsset;

struct zFlameEmitter : public xBase
{
    struct asset_type;

    // flags
    enum
    {
        FLAG_ON = 0x2 // GUESSED NAME
    };

    const asset_type* asset;
    xMat4x3 mat;

    void load(const asset_type& a);
    void reset();
    void hide();
    void show();
    void spawn();
    void kill(F32);
    void update(F32 dt);
    void render();
    static void load(xBase& data, xDynAsset& asset, size_t asset_size);
    void get_bounding_box(xBox& box) const;
    static void scene_enter();
    static void scene_exit();
    static void setup_all();
    static void update_all(F32 dt);
    static void render_all();
    static void fire_reset();
    void refresh_mat();
    void refresh_properties();
    void setup();
    void destroy();
    void create_flames(S32 flags);
    void destroy_flames();
    void dump_flames();
    static void cb_dispatch(xBase*, xBase* to, U32 event, const F32* argf, xBase*, U32);
    void debug_init() {}
    void debug_render() {}

private:
    S32 flags;
    zFire::handle* flames;
    zFire::property_set props;
#if IN_JUL19
    U32 flames_size;
#else
    S32 flames_size;
#endif
#if !IN_JUL19
    S32 flames_allocated;
#endif
    F32 oscil;
};

#endif
