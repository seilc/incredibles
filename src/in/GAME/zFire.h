#ifndef ZFIRE_H
#define ZFIRE_H

#include "xBound.h"
#include "xSnd.h"
#include "xSpacePartitionTree.h"

struct xEnt;

namespace xScreenWarp {
struct warper;
}

struct zFlame;

enum
{
    MAX_NEARBY = 6
};

// zFire::spawn_data::flags, zFlame::flags
// GUESSED NAMES
#define k_ZFIRE_GROUND 0x1
#define k_ZFIRE_ALLOW_OVERLAP 0x2
#define k_ZFIRE_PERSISTENT 0x4
#define k_ZFIRE_INFINITE_FUEL 0x8
#define k_ZFIRE_SPAWN_BLAST 0x20
#define k_ZFIRE_REFUEL_NEARBY 0x40
#define k_ZFIRE_NO_WARP 0x80
#if IN_JUL19
#define k_ZFIRE_DYING 0x100 // GUESSED NAME
#else
// GUESSED NAMES
#define k_ZFIRE_CHECK_DESTRUCTIBLES 0x100
#define k_ZFIRE_PLAY_SOUND 0x200
#define k_ZFIRE_OVERLAP_CIRCLE 0x400
#define k_ZFIRE_DYING 0x800
#endif

namespace zFire {

struct property_set
{
    F32 damage;
    F32 knockback;
#if !IN_JUL19
    xSndGroupHandle sound_group;
#endif
};

struct spawn_data
{
    U32 flags;
    xVec3 loc;
    xVec3 up;
    F32 radius;
    F32 fuel;
    F32 heat;
    F32 heat_absorb;
    xEnt* driver;
    const property_set* props;
};

struct handle
{
    xSpacePartitionTree2D::entry_data* node;

    bool valid() const { return node != NULL; }
    zFlame& operator*() const { return *(zFlame*)node->value; }
    handle& invalidate() { node = NULL; return *this; }
};

extern bool _enabled;

void scene_enter();
void scene_exit();
void setup();
void reset();
void update(F32 dt);
void pre_render();
void render();
#if IN_JUL19
handle emit(const spawn_data& params);
#else
handle emit(const spawn_data& params, bool* success = NULL);
#endif
void emit_sphere(const spawn_data& params, const xVec3& center, F32 radius);
void destroy(handle h);
U32 find_in_sphere(zFlame** found, U32 max_found, const xVec3& loc, F32 r);
#if !IN_JUL19
U32 find_in_circle(zFlame** found, U32 max_found, F32 x, F32 z, F32 r);
#endif

inline bool enabled() { return _enabled; }

}

struct zFlame
{
    S32 flags;
    F32 radius;
    F32 fuel;
    F32 heat;
    xMat4x3 mat;
    F32 heat_absorb;
    F32 heat_nearby;
    F32 effects_heat;
    F32 alpha;
    xVec2 scale;
    F32 smoke_emitted;
    F32 wisps_emitted;
    xScreenWarp::warper* warp;
    const zFire::property_set* props;
    zFire::handle h;
    U8 nearby_size;
    U8 pad1;
    U8 face_frame;
    U8 floor_frame;
    zFlame* nearby[MAX_NEARBY];
#if IN_JUL19
    U32 pad2;
    U32 pad3;
#else
    iSndHandle sound;
    S8 face_flip;
    S8 floor_flip;
    U8 pad2;
    U8 pad3;
#endif

#if IN_JUL19
    F32 get_damage() const { return props->damage; }
#else
    F32 get_damage() const;
#endif
    bool hits_bound(const xBound& bound) const { return xSphereHitsBound(mat.pos, radius, bound); }
    F32 get_knockback() const { return props->knockback; }
    void get_bound(xBound& bound) const { xBoundFromSphere(bound, mat.pos, radius); }
    void refuel(F32 fuel, S32 flags);
    void update(F32 dt, F32 heat_decay);
    void update_effects(F32 dt);
    bool create(const zFire::spawn_data& info);
    void destroy();
    F32 absorb_heat(F32 dh);
    void emit_smoke(F32 dheat, F32 dt);
    void unlink_nearby();
    void relink_nearby(zFlame* old_addr);
    void refresh_nearby();
    bool ready_to_die() const
    {
        return (flags & (k_ZFIRE_DYING | k_ZFIRE_PERSISTENT)) == k_ZFIRE_DYING && effects_heat <= 0.0f;
    }
};

#endif
