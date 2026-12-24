#include "xCommon.h"
#include "zBulletTime.h"

#include "xCam.h"
#include "xEnt.h"
#include "xRand.h"
#include "xScrFx.h"
#include "zBulletTimeAsset.h"
#include "zCam.h"
#include "zGlobals.h"
#include "zMain.h"

#define MAX_SNAPSHOTS 12 // GUESSED NAME

enum zFilterType
{
    ezFILTER_TYPE_QUATERNION,
    ezFILTER_TYPE_LINEAR
};

enum zCameraType
{
    ezCAMERA_TYPE_FILTER,
    ezCAMERA_TYPE_STATIC
};

class zTimeHandler
{
public:
    F32 elapsed;
    F32 period;
    F32 invperiod;
    bool active;

    void update(F32 dt);
    void init();

    F32 getTime() const
    {
        return elapsed * invperiod;
    }

    void setPeriod(F32 value)
    {
        period = value;
        invperiod = 1.0f / value;
    }

    void setActive(bool value)
    {
        active = value;
    }

    bool isActive() const
    {
        return active;
    }
};

template <class T>
class zFilterAbstract : public zTimeHandler
{
public:
    virtual void interpolate(T* v) = 0;
};

class zQuaternionFilter : public zFilterAbstract<zQuat>
{
public:
    zQuat q1;
    zQuat q2;

    void interpolate(zQuat* q);
    void init();
    void update(F32 dt, xVec3* v);
    void activate(F32 x, F32 y, F32 z, xVec3* v);
};

class zLinearFilter : public zFilterAbstract<xVec3>
{
public:
    xVec3 v1;
    xVec3 v2;

    void interpolate(xVec3* v);
    void init();
    void activate(F32 x, F32 y, F32 z, xVec3* v);
};

class zBulletTimeCamera : public xCam
{
public:
    zQuaternionFilter qfilter;
    zLinearFilter lfilter;
    zFilterType type;
    xVec3 _eye;
    xVec3 _at;
    xVec3 _up;
    xVec3 _pos;
    F32 len;
    en_BULLET_TIME_CAMERA_FLAGS cam_flags;
    xVec3 cam_pos;

    void create();
    void start();
    void update(xScene& scene, F32 dt);
    void activate(zFilterType value);
};

class zBulletTimeObject
{
public:
    zBulletTimeAsset* asset;
    F32 timer;
    F32 scale;
    U32 counter;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    F32 elapsed; // GUESSED NAME
#endif
    bool active;
    bool use_snapshots;

    void init();
    void update(F32 dt);
};

class zSnapshot : public zTimeHandler
{
public:
    bool started;

    void init();
    void setStarted(bool value);
};

class zSnapshots
{
public:
    zSnapshot shots[MAX_SNAPSHOTS];
    S32 shot_idx;

    void init();
    void update(F32 dt);
};

namespace
{
F32 zBULLET_TIME_CAMERA_TIMER = 1.2f;
#if IN_JUL19
F32 zBULLET_TIME_DEFAULT_ANGLE = 180.0f;
F32 zBULLET_TIME_ACTIVE_ANGLE = 360.0f;
#else
F32 zBULLET_TIME_DEFAULT_ANGLE;
F32 zBULLET_TIME_ACTIVE_ANGLE;
#endif
F32 zBULLET_TIME_CAMERA_ORIGIN_OFFSET = 2.2f;
F32 CONST_DEG_TO_RAD = (22.0f / 7.0f) / 180.0f;
zCameraType zCAMERA_TYPE;
F32 zSNAPSHOT_TIMER = 0.8f;
bool bt_was_active = true;
} // namespace

bool zBULLET_TIME_CAMERA = true;
bool zBULLET_TIME = true;
zBulletTimeObject btObj;
zBulletTimeCamera* btCam;
zSnapshots snapshotObj;

namespace
{
F32 filter_angle[3] = { 0.0f, 0.0f, 0.0f };
U32 filters_count;
U32 temp_count;

void zFilterAnglesSet(F32 start_angle)
{
    temp_count = 0;
    filters_count = 0;
    if (start_angle <= 540.0f) {
        if (start_angle <= 360.0f) {
            if (start_angle <= 180.0f) {
                filter_angle[0] = start_angle;
                filters_count = 1;
            } else {
                filter_angle[0] = 180.0f;
                filter_angle[1] = start_angle - filter_angle[0];
                filters_count = 2;
            }
        } else {
            filter_angle[0] = filter_angle[1] = 180.0f;
            filter_angle[2] = start_angle - (filter_angle[0] + filter_angle[1]);
            filters_count = 3;
        }
    } else {
        filter_angle[0] = zBULLET_TIME_DEFAULT_ANGLE;
        filters_count = 1;
    }
}
} // namespace

void zBulletTime_Init()
{
    btObj.init();
    btCam = new (eMemStaticType_0, 0) zBulletTimeCamera;
    btCam->create();
}

F32 zBulletTime_GetOriginalTimer()
{
    return btObj.asset->originaltimer;
}

void zBulletTime_SetTimer(F32 value)
{
    btObj.timer = value;
}

#if IN_JUL19
void zBulletTime_SetCameraFlags(en_BULLET_TIME_CAMERA_FLAGS flags)
{
    btCam->cam_flags = flags;
}
#endif

#if IN_JUL19 || IN_AUG05 || IN_AUG10
void zBulletTime_Activate(bool use_camera)
#else
void zBulletTime_Activate(bool use_camera, bool force_mode)
#endif
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (globals.sceneCur->sceneID == IDTAG('B','M','0','1')) {
        return;
    }
#endif
    if (xCameraFXAnyActive()) {
        return;
    }
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (!force_mode) {
        if (btObj.elapsed < 60.0f) {
            return;
        }
        if (xurand() > 0.2f) {
            return;
        }
    }
#endif
    if (!btObj.active) {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        btObj.elapsed = 0.0f;
#endif
        btObj.counter++;
#if IN_JUL19
        if (btObj.asset->frequency && btObj.asset->frequency < 1.0f) {
            U32 interval = 1.0f / btObj.asset->frequency;
            if (btObj.counter != 1) {
                if (btObj.counter >= interval) {
                    btObj.counter = 0;
                }
                return;
            }
        } else {
            if (!btObj.asset->frequency) {
                return;
            }
            btObj.counter = 0;
        }
#endif
        btObj.active = true;
        zBULLET_TIME_CAMERA = use_camera;
        zFilterAnglesSet(zBULLET_TIME_ACTIVE_ANGLE);
        if (btObj.use_snapshots)
            snapshotObj.init();
    }
}

F32 zBulletTime_GetScale()
{
    return btObj.scale;
}

bool zBulletTime_IsActive()
{
    return btObj.active;
}

void zBulletTime_Stop()
{
    if (zBulletTime_IsActive()) {
        btObj.active = false;
        bt_was_active = true;
        if (zBULLET_TIME_CAMERA) {
            switch (zCAMERA_TYPE) {
            case ezCAMERA_TYPE_FILTER:
                zCamRemove(*btCam, false);
                break;
            }
        }
    }
}

F32 zBulletTime_Update(F32 dt)
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (globals.sceneCur->sceneID == IDTAG('B','M','0','1')) {
        return dt;
    }
    btObj.elapsed += dt;
#endif
    if (zBULLET_TIME) {
        if (bt_was_active && btObj.active) {
            bt_was_active = false;
            if (zBULLET_TIME_CAMERA) {
                switch (zCAMERA_TYPE) {
                case ezCAMERA_TYPE_FILTER:
                    zCamAdd(*btCam, false);
                    btCam->activate(ezFILTER_TYPE_QUATERNION);
                    break;
                }
            }
        }
        btObj.update(dt);
        if (btObj.active) {
            dt /= btObj.scale;
        }
        if (!bt_was_active && !btObj.active) {
            bt_was_active = true;
            if (zBULLET_TIME_CAMERA) {
                switch (zCAMERA_TYPE) {
                case ezCAMERA_TYPE_FILTER:
                    zCamRemove(*btCam, false);
                    break;
                }
            }
        }
    }
    return dt;
}

void zTimeHandler::update(F32 dt)
{
    elapsed += dt;
    if (elapsed > period) {
        elapsed = 0.0f;
        active = false;
    }
}

void zTimeHandler::init()
{
    active = false;
    elapsed = 0.0f;
    period = 0.0f;
}

void zQuaternionFilter::interpolate(zQuat* q)
{
    CoreInterpolate<zQuat, QSlerp>(q, &q1, &q2, getTime());
}

void zQuaternionFilter::init()
{
    zTimeHandler::init();
    q1.Identity();
    q2.Identity();
}

void zQuaternionFilter::update(F32 dt, xVec3* v)
{
    zQuat q;
    interpolate(&q);
    q.Normalize();
    v->x = q.x;
    v->y = q.y;
    v->z = q.z;
    zTimeHandler::update(dt);
}

void zQuaternionFilter::activate(F32 x, F32, F32 z, xVec3* v)
{
    F32 angle = CONST_DEG_TO_RAD * filter_angle[temp_count];
    init();
    setActive(true);
    setPeriod(zBULLET_TIME_CAMERA_TIMER);
    zQuat q(0.0f, x, 0.0f, z);
    q.Normalize();
    q1 = q;
    QRotationOperator(q2, q, zQuat(*v, angle));
}

void zLinearFilter::interpolate(xVec3*)
{
}

void zLinearFilter::init()
{
    zTimeHandler::init();
    v1.x = v1.y = v1.z = 0.0f;
    v2.x = v2.y = v2.z = 0.0f;
}

void zLinearFilter::activate(F32, F32, F32, xVec3*)
{
    init();
    setActive(true);
    setPeriod(zBULLET_TIME_CAMERA_TIMER);
}

void zBulletTimeAsset_Init(xBase& data, xDynAsset& asset, size_t)
{
    xBaseInit(&data, &asset);
    btObj.asset = (zBulletTimeAsset*)&asset;
}

void zBulletTimeObject::init()
{
    timer = asset->originaltimer;
    scale = asset->originalscale;
    counter = 0;
    use_snapshots = false;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    elapsed = 0.0f;
#endif
}

void zBulletTimeObject::update(F32 dt)
{
    if (active) {
        if (use_snapshots) {
            snapshotObj.update(dt);
        }
        if (timer > 0.0f) {
            timer -= dt / scale;
            if (timer < asset->fadeout && temp_count == filters_count - 1) {
                scale = 1.0f - (1.0f - asset->originalscale) * (timer / asset->fadeout);
            }
            if (timer <= 0.0f) {
                if (++temp_count == filters_count) {
                    scale = asset->originalscale;
                    active = false;
                    timer = 0.0f;
                } else {
                    btCam->activate(ezFILTER_TYPE_QUATERNION);
                    zBulletTime_SetTimer(zBulletTime_GetOriginalTimer());
                }
            }
        }
    }
}

void zNormalizeMatrix(xMat4x3& mat)
{
    xVec3Normalize(&mat.right, &mat.right);
    xVec3Normalize(&mat.up, &mat.up);
    xVec3Normalize(&mat.at, &mat.at);
}

void zOrthoNormalizeMatrix(xMat4x3& mat)
{
    xVec3Cross(&mat.right, &mat.up, &mat.at);
    xVec3Cross(&mat.at, &mat.right, &mat.up);
    zNormalizeMatrix(mat);
}

void zBulletTimeCamera::create()
{
    xCam::create();
    coord_type = XCAM_COORD_CART;
    orient_type = XCAM_ORIENT_QUAT;
    cfg_common.priority = 128;
    cfg_common.blend_time = 0.1f;
    cam_flags = en_BULLET_TIME_CAM_FOLLOW_PLAYER;
}

void zBulletTimeCamera::start()
{
    xCam::start();
}

void zBulletTimeCamera::update(xScene&, F32 dt)
{
    switch (type) {
    case ezFILTER_TYPE_QUATERNION:
        if (qfilter.isActive()) {
            qfilter.update(dt, &_eye);
            _eye *= len;
            mat.at = _eye;
            mat.up = _up;
            zOrthoNormalizeMatrix(mat);
            xVec3* p_pos;
            if (cam_flags & en_BULLET_TIME_CAM_FOLLOW_PLAYER) {
                p_pos = &xEntGetFrame(ZPLAYER)->pos;
            } else if (cam_flags & en_BULLET_TIME_CAM_FREEZE) {
                p_pos = &_pos;
            } else {
                return;
            }
            coord.cart = *p_pos - _eye;
            coord.cart.y = p_pos->y + zBULLET_TIME_CAMERA_ORIGIN_OFFSET;
            mat.pos = coord.cart;
            xQuatFromMat(&orient.quat, &mat);
        }
        break;
    case ezFILTER_TYPE_LINEAR:
        break;
    }
}

void zBulletTimeCamera::activate(zFilterType value)
{
    type = value;
    xMat4x3* c_mat = &zCamGetMatrix();
    xMat4x3* p_mat = xEntGetFrame(ZPLAYER);
    _pos = p_mat->pos;
    _up = p_mat->up;
    _at = p_mat->pos;
    _eye = c_mat->pos;
    len = xVec3Length(_at.x - _eye.x, _at.y - _eye.y, _at.z - _eye.z);
    switch (type) {
    case ezFILTER_TYPE_QUATERNION:
        qfilter.activate(_at.x - _eye.x, 0.0f, _at.z - _eye.z, &_up);
        break;
    case ezFILTER_TYPE_LINEAR:
        lfilter.activate(_at.x - _eye.x, 0.0f, _at.z - _eye.z, &_up);
        break;
    }
}

void zSnapshot::init()
{
    zTimeHandler::init();
    started = false;
}

void zSnapshot::setStarted(bool value)
{
    started = value;
}

void zSnapshots::init()
{
    shot_idx = 0;
    for (S32 i = 0; i < MAX_SNAPSHOTS; i++) {
        shots[i].init();
    }
}

void zSnapshots::update(F32 dt)
{
    zSnapshot* shot = &shots[shot_idx];
    shot->update(dt);
    if (!shot->isActive()) {
        shot_idx++;
        shot = &shots[shot_idx];
        shot->setStarted(false);
        shot->setActive(true);
        shot->setPeriod(zSNAPSHOT_TIMER);
    }
}
