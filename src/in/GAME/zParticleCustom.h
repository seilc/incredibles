#ifndef ZPARTICLECUSTOM_H
#define ZPARTICLECUSTOM_H

#include "xVec3.h"

void zParticleCustomEmitSpark(const xVec3* loc, const xVec3* vel, S32 amount, F32 life_min, F32 life_range,
                              F32 size_min, F32 size_range, F32 dt);
void zParticleCustomEmitGlint(const xVec3* loc, const xVec3* vel, const F32* length_vel, S32 amount, F32 life_min,
                              F32 life_range, F32 width_min, F32 width_range, F32 length_min, F32 length_range,
                              F32 length_clamp_min, F32 length_clamp_range, F32 dt);
void zParticleCustomEmitPebble(const xVec3* loc, const xVec3* vel, S32 amount, F32 plane_y, F32 size_min,
                               F32 size_range, F32 dt);
void zParticleCustomEmitDust(const xVec3* loc, const xVec3* vel, S32 amount, F32 alpha, F32 life_min, F32 life_range,
                             F32 size_min, F32 size_range, F32 scale_yoffset, F32 dt);
void zParticleCustomEmitFireSmoke(const xVec3* loc, const xVec3* vel, S32 amount, F32 life_min, F32 life_range,
                                  F32 size_min, F32 size_range, F32 dt);
void zParticleCustomSceneEnter();
void zParticleCustomUpdate(F32 dt);

#endif
