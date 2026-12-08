#ifndef ZPARTICLELOCATOR_H
#define ZPARTICLELOCATOR_H

#include "types.h"

struct xEnt;
struct xMat4x3;
struct xVec3;
struct zParticleAsset;

class zParticleLocator
{
public:
    struct activity_data;

    activity_data* activity;

    static void scene_enter();
    void create();
    void restart();
    bool activate(const zParticleAsset& asset, xEnt* attach_to);
    void deactivate();
    void update(F32 dt);
    void make_locations(void* data, S32 stride, S32 elements, S32 loc_offset);
    xMat4x3& get_frame() const;
    void get_center(xVec3& center) const;
    bool active() const { return activity != NULL; }
};

#endif
