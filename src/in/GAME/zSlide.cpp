#include "xCommon.h"
#include "zSlide.h"

#include "xCollide.h"
#include "xScene.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zScene.h"

static const xVec3 Y_AXIS = { 0.0f, 1.0f, 0.0f };
static F32 slidelocktimer;

namespace
{
    // GUESSED NAMES: args
    inline void zNormalizeMatrix(xMat4x3& mat)
    {
        mat.right *= 1000.0f;
        mat.up *= 1000.0f;
        mat.at *= 1000.0f;
        xVec3Normalize(&mat.right, &mat.right);
        xVec3Normalize(&mat.up, &mat.up);
        xVec3Normalize(&mat.at, &mat.at);
    }

    // GUESSED NAMES: args
    inline void zOrthoNormalizeMatrix(xMat4x3& mat)
    {
        zNormalizeMatrix(mat);
        xVec3Cross(&mat.right, &mat.up, &mat.at);
        xVec3Cross(&mat.at, &mat.right, &mat.up);
        zNormalizeMatrix(mat);
    }

    // GUESSED NAMES: args
    inline void xVec3_Reflection(xVec3& out, const xVec3& n, const xVec3& v)
    {
        out = n * -2.0f * xVec3Dot(&n, &v) + v;
    }
} // namespace

void zSlideConstraints::Init()
{
    maxSpeed = 22.0f;
    minSpeed = 2.0f;
    pushSpeed = 3.0f;
    minFwdInput = 10.0f;
    accelScale = 0.004f;
    pushAccel = 0.0f;
    wallCos = 0.707f;
    maxSlopeCos = 0.342f;
    unk1C = 3.0f;
    unk24 = 0.342f;
    unk28 = 10.0f;
    impulseScale = 0.0f;
}

// GUESSED NAMES: args, locals
bool zSlide::Move(xEnt* ent, F32 dt, zActor* actor, S32&, bool)
{
    bool hit = false;

    if (globals.player.bCheatMode) {
        return false;
    }

    xSphere sphere;
    sphere.center = ent->frame->mat.pos;
    xCollis coll;
    coll.flags = k_HIT_CALC_ALL;
    sphere.r = 0.3f;

    if (slidelocktimer) {
        slidelocktimer -= dt;
        if (slidelocktimer < 0.0f) {
            slidelocktimer = 0.0f;
        }
    }

    xSphereHitsEnv(&sphere, globals.sceneCur->env, &coll);
    if ((coll.flags & k_HIT_IT) && !slidelocktimer && actor->motion.y < 0.2f) {
        actor->state = 1;
    }

    if (actor->state == 2) {
        actor->airTime -= dt;
        ((zPlayer*)ent)->GetJump()->Update(dt);
        xVec3 motion;
        motion.x = motion.y = motion.z = 0.0f;
        actor->GetAirMotion(motion);
        ent->frame->setDpos().x = motion.x;
        ent->frame->setDpos().z = motion.z;
        ent->frame->mat.pos += ent->frame->getDpos();
        ent->frame->mode &= ~k_XENT_SET_DPOS;
        return false;
    }

    actor->accel.y = -9.8f;
    coll.flags = k_HIT_CALC_ALL;
    xVec3 nrm;
    xVec3 up;
    up.x = ent->frame->mat.up.x;
    up.y = ent->frame->mat.up.y;
    up.z = ent->frame->mat.up.z;
    xRay3 ray;
    ray.origin = ent->frame->mat.pos + up * 0.1f;
    ray.dir = -up;
    ray.min_t = 0.0f;
    ray.max_t = 2.0f;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
    xRayHitsSceneFlags(
        globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_STAT,
        k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    if (coll.flags & k_HIT_IT) {
        actor->normal.x = coll.norm.x;
        actor->normal.y = coll.norm.y;
        actor->normal.z = coll.norm.z;
        actor->state = 1;
    }

    F32 speed = xVec3Length(&actor->vel);
    if (speed > constraints.maxSpeed) {
        xVec3Normalize(&actor->vel, &actor->vel);
        actor->vel *= constraints.maxSpeed;
    }
    if (speed < constraints.minSpeed) {
        xVec3Normalize(&actor->vel, &actor->vel);
        actor->vel *= constraints.minSpeed;
    }

    if (actor->state == 1) {
        actor->GetMotion(ent->frame->setDpos());
    }

    up = ent->frame->mat.up;
    coll.flags = k_HIT_CALC_ALL;
    ray.origin = ent->frame->mat.pos + up * 0.1f;
    ray.dir = ent->frame->getDpos() + up * 0.1f;
    ray.min_t = 0.0f;
    ray.max_t = 2.0f;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
    steep = false;
    if (xVec3Dot(&actor->normal, &up) < constraints.maxSlopeCos) {
        steep = true;
    }

    xRayHitsSceneFlags(
        globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_STAT,
        k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
    if (coll.flags & k_HIT_IT) {
        nrm.x = coll.norm.x;
        nrm.y = coll.norm.y;
        nrm.z = coll.norm.z;
        xVec3Length(&nrm);
        xVec3Normalize(&nrm, &nrm);
        if (xVec3Dot(&nrm, &up) < constraints.maxSlopeCos) {
            xVec3Normalize(&ray.dir, &ray.dir);
            xVec3 refl;
            xVec3_Reflection(refl, nrm, ray.dir);
            actor->impulse = refl;
            xVec3Normalize(&actor->impulse, &actor->impulse);
            actor->impulse *= 5.0f;
            xVec3Length(&actor->vel);
            actor->vel = refl;
            xVec3Normalize(&actor->vel, &actor->vel);
            actor->vel *= 4.0f;
            actor->GetMotion(ent->frame->setDpos());
        }
    }

    xVec3 dir = actor->vel;
    xVec3Normalize(&dir, &dir);
    F32 dot = xVec3Dot(0.0f, 1.0f, 0.0f, actor->normal.x, actor->normal.y, actor->normal.z);
    if (ent->frame->getDpos().x || ent->frame->getDpos().z) {
        ent->frame->mat.at.x = ent->frame->getDpos().x;
        ent->frame->mat.at.z = ent->frame->getDpos().z;
        if (dot < 0.707f) {
            ent->frame->mat.at.y = ent->frame->getDpos().y;
            ent->frame->mat.up = actor->normal;
        } else {
            ent->frame->mat.up = Y_AXIS;
        }
        zOrthoNormalizeMatrix(ent->frame->mat);
    } else {
        zNormalizeMatrix(ent->frame->mat);
    }

    ent->frame->mat.pos += ent->frame->getDpos();
    ent->frame->mode &= ~k_XENT_SET_DPOS;

    sphere.center = ent->frame->mat.pos;
    coll.flags = k_HIT_CALC_ALL;
    sphere.r = 0.7f;
    xSphereHitsEnv(&sphere, globals.sceneCur->env, &coll);
    if (coll.flags & k_HIT_IT) {
        actor->state = 1;
        hit = true;
        nrm.x = coll.norm.x;
        nrm.y = coll.norm.y;
        nrm.z = coll.norm.z;
        ent->frame->mat.pos += coll.tohit;
        coll.flags = k_HIT_CALC_ALL;
        ray.origin = ent->frame->mat.pos + up * 0.1f;
        ray.dir = ent->frame->getDpos() - up * 0.1f;
        ray.min_t = 0.0f;
        ray.max_t = 2.0f;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
        xRayHitsSceneFlags(
            globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_STAT,
            k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
        if (!(coll.flags & k_HIT_IT)) {
            return true;
        }
        actor->lastContactNormal = actor->contactNormal;
        actor->contactNormal = nrm;
    } else {
        globals.player.SlideTrackSliding = 0;
        actor->active = false;
        actor->Init();
    }

    return hit;
}

// GUESSED NAMES: args
void zJumpOnSlide(xEnt* ent, zActor* actor)
{
    actor->state = 2;
    ent->collis->colls[0].flags &= ~k_HIT_IT;
    slidelocktimer = 0.2f;
}

// GUESSED NAMES: args, locals
void zSlide::Update(xEnt* ent, F32 x, F32 z, F32, zActor* actor)
{
    if (!steep) {
        F32 turn = -x;
        xVec3 side;
        side.x = side.y = side.z = 0.0f;
        xVec3 fwd;
        fwd.x = fwd.y = fwd.z = 0.0f;
        F32 speed = xVec3Length(&actor->vel);

        if (turn) {
            if (speed > constraints.minSpeed) {
                side = ent->frame->mat.right;
                side *= -turn * constraints.accelScale;
            }
        } else if (speed < constraints.pushSpeed) {
            if (actor->contactNormal.y || actor->contactNormal.x || actor->contactNormal.z) {
                xVec3 up;
                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                if (xVec3Dot(&up, &actor->contactNormal) < constraints.wallCos) {
                    side = ent->frame->mat.right;
                    side *= constraints.pushAccel * constraints.accelScale;
                }
            }
        }

        if (z && actor->state != 2) {
            if (std::fabsf(z) < constraints.minFwdInput) {
                z = z ? constraints.minFwdInput : -constraints.minFwdInput;
            }
            fwd = ent->frame->mat.at;
            fwd *= z * constraints.accelScale;
            if (speed < constraints.minSpeed) {
                if (xVec3Dot(
                        fwd.x, fwd.y, fwd.z, ent->frame->mat.at.x, ent->frame->mat.at.y, ent->frame->mat.at.z) < 0.0f) {
                    fwd.x = fwd.y = fwd.z = 0.0f;
                }
            }
        }

        actor->impulse += side + fwd;
        actor->impulse *= constraints.impulseScale;
        constraints.impulseScale = 1.0f;
    }
}

zSlide::zSlide()
{
    steep = false;
}
