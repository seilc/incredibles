#ifndef ZSPLASH_H
#define ZSPLASH_H

#include "xColor.h"
#include "xMath3.h"

struct SwimEmitter
{
    F32 emit_time;
    F32 emit_end;
    F32 emitted;
    F32 rate;
    F32 radius;
    F32 vel_min;
    F32 vel_delta;
    F32 vel_angle;
    F32 size_min;
    F32 size_delta;
    F32 size_scale;
    F32 age_rate_min;
    F32 age_rate_delta;
    F32 y_accel;
    xColor color;
    F32 age_rate;
};

void zEmitSwimRings(F32& emitted, xVec3& pos, F32 speed, F32 dt);
#if !IN_JUL19
void zEmitSwimRings(F32& emitted, xVec3& pos, const xVec3& velocity, F32 speed, F32 dt);
#endif
void zEmitSwimRings(F32& emitted, const xVec3& pos, const xVec3& velocity, F32 dt, F32 rate);
void zEmitSwimSplashes(SwimEmitter& emitter, F32& emitted, xVec3& pos, F32, F32 dt);
void zEmitSwimDrips(SwimEmitter& emitter, F32& emitted, xVec3& pos, F32, F32 dt);
void zSplashStartup();
void zSplashSceneEnter();
void zSplashSceneExit();
void zSplashUpdate(F32 dt);
void zSplashRender();
S32 zSplashFindType(const char* name);
void zSplashEmit(S32 type, const xVec3& loc);

#endif
