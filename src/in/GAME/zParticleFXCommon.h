#ifndef ZPARTICLEFXCOMMON_H
#define ZPARTICLEFXCOMMON_H

#include "types.h"

struct xVec3;

void zParticleFXCommon_EmitSparks(F32 num_particles, const xVec3& pos, const xVec3& normal, F32 vel_min, F32 vel_vary,
                                  F32 gravity, F32 angle, F32 life_min, F32 life_vary);

#endif
