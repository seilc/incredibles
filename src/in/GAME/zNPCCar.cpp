#include "xCommon.h"
#include "zNPCCar.h"

#if IN_JUL19
#include "xCollideSweptSphere.h"
#endif
#include "xDecal.h"
#include "xEvent.h"
#include "xGrid.h"
#include "xIm3DHelper.h"
#include "xQuickCull.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xString.h"
#include "zCombat.h"
#include "zDashPlayer.h"
#include "zGrid.h"
#include "xGlobals.h"
#include "zMain.h"
#include "zRocket.h"

#include <stdio.h>
#include <string.h>

namespace
{
    char* brakeTextureName = "brake_light";

    // UNUSED: needed to match (speculative code)
    char* swerveTypeStrings[4] = { "None", "Left", "Right", "Random" };
} // namespace

namespace zNPC
{
#if IN_JUL19
    xIm3DHelperQuadBuffer BrakeLights::quadBuffer;
#else
    static xIm3DHelperQuadBuffer quadBuffer;
#endif
    xResponseCurve CarStop::curve;
    static const xColor brake_color = { 255, 255, 255, 128 };
    static z::smoke_trail::smoke_config smoke_config;

    struct car_collide_callback
    {
        car* pCar;

        car_collide_callback(car* pCar) : pCar(pCar)
        {
        }

        bool operator()(xEnt& ent);
    };

    bool car_collide_callback::operator()(xEnt& ent)
    {
        if (!(ent.chkby & k_XENT_COLLTYPE_NPC)) {
            return true;
        }

        if (&ent == pCar) {
            return true;
        }

        xCollis coll;
        xBoundHitsBound(&ent.bound, &pCar->bound, &coll);
        if (coll.flags & k_HIT_IT) {
            zCombatDamageInfo damageInfo;
            damageInfo.from = &ent;
            damageInfo.hitLocation = coll.tohit + ent.frame->mat.pos;
            damageInfo.knockback = coll.norm;
            damageInfo.source = zHS_GENERAL;
            damageInfo.target = zHT_GENERAL;
            damageInfo.damage = 0;
            zCombatDamage(pCar, damageInfo);
            damageInfo.from = pCar;
            zCombatDamage(&ent, damageInfo);
            pCar->frame->mat = pCar->frame->oldmat;
        }

        return true;
    }

    void BrakeLights::update(F32)
    {
        slowing = false;

        xVec2 view_dir = { -owner->frame->mat.at.x, -owner->frame->mat.at.z };
        view_dir.normalize();

        if (owner->get_target_dist() < 30.0f && owner->get_target_dir_2d().dot(view_dir) > 0.0f) {
            for (S32 i = 0; i < lightCount; i++) {
                xVec3 halfWidthVec;
                xVec3ScaleC(halfWidthVec, owner->frame->mat.right, halfWidth);
                xVec3 halfHeightVec;
                xVec3ScaleC(halfHeightVec, owner->frame->mat.up, halfHeight);
                xVec3 pos;
                xMat4x3Toworld(&pos, &owner->frame->mat, &lightOffset[i]);
                xVec3AddTo(pos, owner->frame->dpos);
                quadBuffer.add(pos, halfWidthVec, halfHeightVec, brake_color);
            }
        }
    }

#define MAX_BRAKE_QUADS 16

    void BrakeLights::setup()
    {
        slowing = false;
        owner->get_parameter("BrakeLightCount", &lightCount, MAX_BRAKE_LIGHTS);
        owner->get_parameter("BrakeLightWidth", &halfWidth, 0.25f);
        owner->get_parameter("BrakeLightHeight", &halfHeight, 0.25f);
        halfWidth *= 0.5f;
        halfHeight *= 0.5f;

        for (S32 i = 0; i < lightCount; i++) {
            char buffer[64];
            sprintf(buffer, "BrakeLightOffset%02i", i + 1);
            owner->get_parameter(buffer, &lightOffset[i], xVec3::m_Null);
        }

        if (!quadBuffer.created()) {
            quadBuffer.create(MAX_BRAKE_QUADS, brakeTextureName, true);
        }
    }

    void BrakeLights::exit()
    {
        if (quadBuffer.created()) {
            quadBuffer.destroy();
        }
    }

    bool BrakeLights::runnable(F32)
    {
        return xEntIsVisible(owner) && !(owner->model->Flags & ModelInstance_NoRender) && slowing && lightCount > 0;
    }

    void BrakeLights::render_extra()
    {
        quadBuffer.render();
    }

    void CarStop::reset()
    {
        timer = 0.0f;
        isStopped = false;
    }

    bool CarStop::runnable(F32 dt)
    {
        timer -= dt;
        return isStopped || timer > 0.0f;
    }

    void CarStop::update(F32)
    {
    }

    bool CarStop::damage(zCombatDamageInfo& damageInfo)
    {
        if (timer <= 0.0f) {
#if IN_JUL19
            if (damageInfo.from->baseType == eBaseTypeNPC) {
                // BUG: tests the brakes group
                if (brakesNoiseGroup != ISND_INVALID_SND_GROUP_HANDLE) {
#else
            if (damageInfo.from->baseType == eBaseTypeNPC || damageInfo.from->baseType == eBaseTypePlayer) {
                if (crashNoiseGroup != ISND_INVALID_SND_GROUP_HANDLE) {
#endif
                    xSndMgrPlay(crashNoiseGroup, xSnd_UNIQUE, NULL, NULL, owner);
                }
            } else {
                if (brakesNoiseGroup != ISND_INVALID_SND_GROUP_HANDLE) {
                    xSndMgrPlay(brakesNoiseGroup, xSnd_FOLLOW, NULL, NULL, owner);
                }
            }

            if (damageInfo.knockback.dot(owner->frame->mat.at) < 0.0f) {
                isStopped = true;
            }
        }

        return true;
    }

    void CarStop::exit_state()
    {
        F32 params[4] = { oldSpeed, 10.0f, 0.0f, 0.0f };
        zEntEvent(owner, owner, eEventAccelerate, params);
    }

    void CarStop::enter_state(const behavior_implementation<common>*)
    {
        isStopped = false;
        timer = 5.0f;
        oldSpeed = pCar->GetSpeed();
        pCar->SetSpeed(0.0f);

        xVec3 pos;
        (RwV3d&)pos = owner->model->Mat[3].pos;
        pos.y = 0.0f;
        xMat4x3Toworld(&pos, (xMat4x3*)owner->model->Mat, &pos);
        emitSurfaceDecal(pos);

        (RwV3d&)pos = owner->model->Mat[4].pos;
        pos.y = 0.0f;
        xMat4x3Toworld(&pos, (xMat4x3*)owner->model->Mat, &pos);
        emitSurfaceDecal(pos);
    }

    void CarStop::setup()
    {
        static const xDecal::curve_node decalCurve[3] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
            { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
            { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
        };

        curve.reset(sizeof(xDecal::animix) / sizeof(F32), decalCurve, ARRAY_LENGTH(decalCurve));
        owner->get_parameter("TireStreakXSize", &xSize, 0.5f);
        owner->get_parameter("TireStreakYSize", &ySize, 10.0f);

        const char* tireTextureName;
        owner->get_parameter("StreakTexture", &tireTextureName, "tire_streak");
        streakTexture = (RwTexture*)xSTFindAsset(xStrHash(tireTextureName));

        const char* soundGroupName;
        owner->get_parameter("SlamBrakesSoundGroup", &soundGroupName, "SLABRAKES");
        brakesNoiseGroup = xSndMgrGetSoundGroup(xStrHash(soundGroupName));
        owner->get_parameter("CrashSoundGroup", &soundGroupName, "CAR_CRASH");
        crashNoiseGroup = xSndMgrGetSoundGroup(xStrHash(soundGroupName));
    }

    void CarStop::emitSurfaceDecal(const xVec3& loc)
    {
        if (streakTexture) {
            xMat4x3 mat;
            mat.at = -owner->frame->mat.up;
            mat.up = owner->frame->mat.at;
            mat.right = owner->frame->mat.right;
            mat.pos = loc - mat.at * 1.0f;
            mat.pos -= mat.up * 0.5f * ySize;

            xDecal::emit_context ec;
            memset(&ec, 0, sizeof(ec));
            ec.blend_mode = xDecal::BLEND_MODE_AVERAGE;
            ec.curve = &curve;
            ec.life = 60.0f;
            ec.max_dist = 2.0f;
            ec.size.x = xSize;
            ec.size.y = ySize;
            ec.texture = streakTexture;
            ec.uv[0].x = 0.0f;
            ec.uv[0].y = 0.0f;
            ec.uv[1].x = 1.0f;
            ec.uv[1].y = 1.0f;
            xDecal::emit_env(ec, mat);
        }
    }

    CarDrive::CarDrive()
    {
    }

    void CarDrive::setup()
    {
        follow_movepoints::setup();
    }

    void CarDrive::reset()
    {
        follow_movepoints::reset();
        owner->frame->oldmat.pos = owner->frame->mat.pos;
        at_end = false;
    }

    bool CarDrive::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventCarStop:
            F32 params[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            return owner->system_event(owner, owner, eEventAccelerate, params, NULL, 0);
        }

        return follow_movepoints::system_event(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
    }

    void CarDrive::update(F32 dt)
    {
        if (!follow_movepoints::runnable(dt)) {
            at_end = true;
        } else {
            follow_movepoints::update(dt);
        }
    }

    void CarDrive::enter_state(const behavior_implementation<common>*)
    {
        set_state("Idle01", 0.15f, NULL);
    }

    car::car()
    {
        add_behavior(&carBrakeLightsState, -1);
        add_behavior(&carDriveState, -1);
        add_behavior(&carStopState, -1);
        add_behavior(&carFollowSplinePathState, -1);
    }

    void car::scene_setup()
    {
        common::scene_setup();
    }

    void car::setup()
    {
        emit_remaining = 0.0f;
        has_started = false;
        prevDriving = false;
        pitchModifier = 0.0f;
        prevSpeed = 0.0f;
        carStopState.pCar = this;
        get_parameter("CarSpeed", &initialSpeed, 20.0f);

        z::smoke_trail::setup();
        smoke_config = z::smoke_trail::default_config;
        smoke_config.distance_emit = false;
        smoke_config.SMOKE_ALPHA_DELTA = -0.4f;
        smoke_config.SMOKE_COLOR = 0.9f;
        smoke_config.SMOKE_EMIT_RATE = 50.0f;
        smoke_config.SMOKE_ROTATION_DELTA_MAX = 4.0f;
        smoke_config.SMOKE_ROTATION_DELTA_MIN = -4.0f;
        smoke_config.SMOKE_VELOCITY.y = 1.5f;
        smoke_config.START_ALPHA = 0.3f;

        get_parameter("ExhaustPosition", &exhaustPos, xVec3::m_Null);
        get_parameter("ExhaustIntensityFactor", &intensityFactor, 0.5f);
        get_parameter("ActivateRadius", &active_radius, 0.0f);
        get_parameter("InnerSlowRadius", &inner_slow_radius, 1000.0f);
        get_parameter("OuterSlowRadius", &outer_slow_radius, 1000.0f);
        get_parameter("2ndCollisionSphereOffset", &collisionSphere.center, xVec3::m_Null);
        get_parameter("2ndCollisionSphereRadius", &collisionSphere.r, 1.0f);

        const char* soundGroupName;
        get_parameter("EngineSoundGroup", &soundGroupName, "ENGINE");
        engineNoiseGroup = xSndMgrGetSoundGroup(xStrHash(soundGroupName));
        get_parameter("GearShiftSoundGroup", &soundGroupName, "GEAR_SHIFT");
        gearShiftNoiseGroup = xSndMgrGetSoundGroup(xStrHash(soundGroupName));

        chkby |= k_XENT_COLLTYPE_NPC;
        common::setup();
        move_speed = 0.0f;
        carFollowSplinePathState.freeze();
    }

    void car::add_states(xAnimTable* pTable)
    {
        xAnimTableNewState(pTable, "Idle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, this, NULL);
        common::add_states(pTable);
    }

    void car::reset()
    {
        emit_remaining = 0.0f;
        prevSpeed = 0.0f;
        has_started = false;
        prevDriving = false;
        pitchModifier = 0.0f;
        common::reset();
        move_speed = 0.0f;
        carFollowSplinePathState.freeze();
    }

    void car::move()
    {
        xVec3 pos;
        xMat4x3Toworld(&pos, &frame->mat, &collisionSphere.center);

#if IN_JUL19
        if (frame->getDpos().length2() > 0.0f && (ZPLAYER->frame->mat.pos - pos).length2() < xsqr(3.0f)) {
            const xSphere* spheres[zPlayer::MAX_EXTRA_SPHERES + 1]; // GUESSED NAME
            S32 count = ZPLAYER->GetCollisionSpheres(spheres); // GUESSED NAME
            bool hit = false; // GUESSED NAME
            for (S32 i = 0; i < count; i++) {
                xSphereHitsSphere(pos, collisionSphere.r, spheres[i]->center, spheres[i]->r);
            }

            xSweptSphere sws; // GUESSED NAME
            xVec3 end = pos + frame->getDpos(); // GUESSED NAME
            xSweptSpherePrepare(&sws, &pos, &end, collisionSphere.r, false);
            for (S32 i = 0; i < count && !hit; i++) {
                hit = xSweptSphereToSphere(&sws, spheres[i]) != 0;
            }

            if (hit) {
#else
        xVec3 delta = frame->mat.pos - frame->oldmat.pos;
        delta.length();

        xCollis coll;
        coll.flags = k_HIT_CALC_DEPEN;
        xBoundHitsBound(&bound, &ZPLAYER->bound, &coll);
        if ((coll.flags & k_HIT_IT) && coll.depen.length2() > 0.01f) {
#endif
            zCombatDamageInfo damageInfo;
            damageInfo.from = ZPLAYER;
            damageInfo.damage = 0;
            damageInfo.hitLocation = 1.0f;
            damageInfo.knockback = frame->mat.pos - ZPLAYER->frame->mat.pos;
            frame->setDpos().assign(0.0f);
            damageInfo.knockback.y = 0.0f;
            damageInfo.knockback.safe_normalize(xVec3::m_UnitAxisX);
            damage(damageInfo);
            damageInfo.knockback *= -20.0f;
            damageInfo.from = this;
            zCombatDamage(ZPLAYER, damageInfo);
        }
#if IN_JUL19
        }
#endif
    }

    void car::update_npc(F32 dt)
    {
        if (carDriveState.at_end_of_movepoints() && carFollowSplinePathState.is_frozen()) {
            carFollowSplinePathState.unfreeze(initialSpeed);
        }

        emitExhaust(dt);

        if (has_started && move_speed > 0.0f) {
            F32 delta = outer_slow_radius - inner_slow_radius < EPSILON ? EPSILON : outer_slow_radius - inner_slow_radius;
            F32 u = 1.0f - CLAMP((get_target_dist() - inner_slow_radius) / delta, 0.0f, 1.0f);
            F32 s = CLAMP(((zDash::player*)ZPLAYER)->get_speed() / move_speed, 0.0f, 1.0f);
            u = s + u * (1.0f - s);
            SetSpeed(move_speed * u);
            carFollowSplinePathState.set_speed(move_speed * u);
        }

        common::update_npc(dt);

        bool isDriving = driving();
        F32 speed = (frame->mat.pos - frame->oldmat.pos).length() / dt;
        model->Anim->Single->State->Speed = speed / (1.8f * M_PI);

        if (!prevDriving && isDriving) {
            prevDriving = true;
            engineNoise = xSndMgrPlay(engineNoiseGroup, xSnd_FOLLOW | xSnd_DOPPLER, NULL, NULL, this);
        } else if (prevDriving && !isDriving) {
            prevDriving = false;
            xSndMgrStop(engineNoise);
        }

        if (isDriving) {
            F32 newPitchModifier = 0.0f;
            if (speed > prevSpeed) {
                prevSpeed = speed;
                newPitchModifier = 10.0f * dt + pitchModifier;
                if (newPitchModifier >= 20.0f) {
                    newPitchModifier = 0.0f;
                    if (gearShiftNoiseGroup != ISND_INVALID_SND_GROUP_HANDLE) {
                        xSndMgrPlay(gearShiftNoiseGroup, xSnd_FOLLOW, NULL, NULL, this);
                    }
                }
            } else if (speed < 0.95f * prevSpeed) {
                carBrakeLightsState.slowing_down();
            }

            if (newPitchModifier != pitchModifier) {
                xSndMgrSetPitch(engineNoise, newPitchModifier);
                pitchModifier = newPitchModifier;
            }
        } else {
            pitchModifier = 0.0f;
        }

        xQuickCullForBound(&bound.qcd, &bound);
        car_collide_callback cb(this);
        xGridCheckBound(npcs_grid, bound, bound.qcd, cb);
    }

    bool car::system_event(xBase* pFrom, xBase* pTo, U32 toEvent, const F32* toParam, xBase* to_parawidget,
                           U32 to_parawidget_id)
    {
        switch (toEvent) {
        case eEventCarStart:
            if (xfeq0(toParam[0])) {
                move_speed = initialSpeed;
                SetSpeed(initialSpeed);
                if (movepoint == NULL) {
                    carFollowSplinePathState.unfreeze(initialSpeed);
                }
            } else {
                move_speed = toParam[0];
                SetSpeed(toParam[0]);
                if (movepoint == NULL) {
                    carFollowSplinePathState.unfreeze(toParam[0]);
                }
            }
            has_started = true;
            break;
        case eEventCarStop:
            carFollowSplinePathState.freeze();
            break;
        }

        return common::system_event(pFrom, pTo, toEvent, toParam, to_parawidget, to_parawidget_id);
    }

    void car::damage(const zCombatDamageInfo& damageInfo)
    {
        if (damageInfo.knockback.dot(frame->mat.at) < 0.0f) {
            carFollowSplinePathState.freeze();
        }

        common::damage(damageInfo);
    }

    void car::emitExhaust(F32 dt)
    {
        if (get_target_dist() > 30.0f) {
            return;
        }

        xVec3 pos;
        xMat4x3Toworld(&pos, (xMat4x3*)model->Mat, &exhaustPos);
        xVec3 vel = frame->mat.pos - frame->oldmat.pos;
        vel /= dt;
        z::smoke_trail::emit(emit_remaining, pos, vel, dt, &smoke_config);
    }
} // namespace zNPC
