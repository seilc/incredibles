#ifndef ZBULLETTIME_H
#define ZBULLETTIME_H

#include "zQuaternion.h"

struct xBase;
struct xDynAsset;
struct xMat4x3;

template <class T, void (*F)(T*, const T*, const T*, F32)>
static void CoreInterpolate(T* r, const T* f1, const T* f2, F32 t)
{
    F(r, f1, f2, t);
}

void zBulletTime_Init();
F32 zBulletTime_GetOriginalTimer();
void zBulletTime_SetTimer(F32 value);
void zBulletTime_Activate(bool use_camera, bool force_mode);
F32 zBulletTime_GetScale();
bool zBulletTime_IsActive();
void zBulletTime_Stop();
F32 zBulletTime_Update(F32 dt);
void zBulletTimeAsset_Init(xBase& data, xDynAsset& asset, size_t);
void zNormalizeMatrix(xMat4x3& mat);
void zOrthoNormalizeMatrix(xMat4x3& mat);

#endif
