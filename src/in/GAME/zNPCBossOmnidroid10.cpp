#include "xCommon.h"
#include "zNPCBossOmnidroid10.h"

#include "xCollideFast.h"
#include "xCollideSphereBox.h"
#include "xCollideSweptSphere.h"
#include "xDraw.h"
#include "xIm3DHelper.h"
#include "xEvent.h"
#include "xMath.h"
#include "xRand.h"
#include "xRumbleManager.h"
#include "xShadow.h"
#include "xstransvc.h"
#include "zBomb.h"
#include "zCam.h"
#include "zCamPlayer.h"
#include "zCommonPlayer.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zHudBossMeter.h"
#include "zHudFamilyMeter.h"
#include "zInteraction.h"
#include "zLight.h"
#include "zMain.h"
#include "zMrIncrediblePlayer.h"
#include "zNPCPlayers.h"
#include "zOtherAsset.h"
#include "zPlayer.h"
#include "zReticle.h"
#include "zScene.h"
#include "zShrapnelAsset.h"
#include "zShrapnelEmitter.h"
#include "zTurret.h"
#include "zTurretAsset.h"
#include "zUIIncredibles.h"

#include "iModel.h"

#include "decomp.h"

namespace zNPC
{
    namespace
    {
        const xVec3 kThrowOffset = { 0.0f, 0.0f, -5.0f };
        const xVec3 kBoxOffset = { 3.0f, 3.0f, 3.0f };
        const xBox kLegBox = { { 1.0f, 1.0f, 4.0f }, { -1.0f, -1.0f, -2.0f } };
#if IN_JUL19
        const xBox kArmCollisionBox = { { 1.0f, 1.0f, 4.0f }, { -1.0f, -1.0f, 0.0f } };
#else
        const xBox kArmCollisionBox = { { 1.0f, 1.0f, 6.0f }, { -1.0f, -1.0f, 0.0f } };
#endif
        const xBox kClawCollisionBox = { { 0.3f, 3.0f, 0.5f }, { -0.3f, 0.0f, -0.5f } };
#if !IN_JUL19
        const F32 kThrowPredictTime[5] = { 0.6f, 0.6f, 0.6f, 0.6f, 0.6f };
#endif
        const S32 kArmBonesStart[5] = { 7, 16, 34, 43, 52 };

#if IN_JUL19
        const z::rubble_chunk_config rubbleChunkTypes0[4] = {
            { HASH_concrete_throw_medA_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } },
            { HASH_concrete_throw_medB_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } },
            { HASH_concrete_throw_smallA_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } },
            { HASH_concrete_throw_smallB_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } }
        };

        z::rubble_system_config rubbleSystemConfig0 = {
            HASH_concrete_omnithrow_hs, 1.25f, rubbleChunkTypes0, ARRAY_LENGTH(rubbleChunkTypes0), NULL, -5.0f
        };

        const z::rubble_chunk_config rubbleChunkTypes1[4] = {
            { HASH_car_taxi_throw_medA_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } },
            { HASH_car_taxi_throw_medB_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } },
            { HASH_car_taxi_throw_smallA_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } },
            { HASH_car_taxi_throw_smallB_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } }
        };

        z::rubble_system_config rubbleSystemConfig1 = {
            HASH_car_taxi_damga_hs, 1.25f, rubbleChunkTypes1, ARRAY_LENGTH(rubbleChunkTypes1), NULL, -5.0f
        };

        const z::rubble_chunk_config rubbleChunkTypes2[4] = {
            { HASH_car01_throw_medA_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } },
            { HASH_car01_throw_medB_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } },
            { HASH_car01_throw_smallA_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } },
            { HASH_car01_throw_smallB_hs, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 20.0f, "Melee Bot Splash" } }
        };

        z::rubble_system_config rubbleSystemConfig2 = {
            HASH_car01_Damg_hs, 1.25f, rubbleChunkTypes2, ARRAY_LENGTH(rubbleChunkTypes2), NULL, -5.0f
        };
#else
        const U32 bomb_shrap_models0[6] = {
            HASH_shrapnel_concrete_ShrapA_hs_dff, HASH_shrapnel_concrete_ShrapB_hs_dff,
            HASH_shrapnel_concrete_ShrapC_hs_dff, HASH_shrapnel_concrete_ShrapD_hs_dff,
            HASH_shrapnel_concrete_ShrapE_hs_dff, HASH_shrapnel_concrete_ShrapF_hs_dff
        };

        const zShrapnelEmitterSphere::config_type bomb_shrap_cfg0 = {
            4, 8, 0.0f, 0.5f, 0.5235988f, M_PI_2, 7.0f, 9.0f, 1.0f, 1.0f, 0.0f, 2.0f * M_PI, 0.8f, 1.0f,
            { 1.0f, 1.0f, 1.0f, 1.0f }, 2.0f, 20.0f, 0.5f, 0.5f, 1000, 1, 0, bomb_shrap_models0,
            ARRAY_LENGTH(bomb_shrap_models0)
        };

        const U32 chunk_shrap_models0[3] = {
            HASH_concrete_throw_smallA_hs, HASH_concrete_throw_smallB_hs, HASH_concrete_throw_smallC_hs
        };

        const zShrapnelEmitterSphere::config_type chunk_shrap_cfg0 = {
            5, 10, 0.0f, 0.5f, 0.87266463f, M_PI_2, 12.0f, 16.0f, 0.3f, 0.4f, 0.0f, 2.0f * M_PI, 0.8f, 1.0f,
            { 1.0f, 1.0f, 1.0f, 1.0f }, 3.0f, 20.0f, 0.5f, 0.5f, 1000, 1, 0, chunk_shrap_models0,
            ARRAY_LENGTH(chunk_shrap_models0)
        };

        const U32 health_pickup_types[6] = { HASH_HEALTH10, HASH_HEALTH10, HASH_HEALTH10,
                                             HASH_HEALTH25, HASH_HEALTH25, HASH_HEALTH50 };

        const z::rubble_chunk_config rubbleChunkTypes0[3] = {
            { HASH_concrete_throw_medA_hs_dff, 1.4f, 0.5f, 6, { 0.0f, 0.35f, 0.0f }, { 0.0f, 1.0f, 0.0f },
              { 5, 10, 2.0f, 4.0f, 0.2f, 0.8f, 0.75f, 1.0f, 0.5f, 0.7f, 0.3f },
              { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, 1.0f, "Melee Bot Splash", HASH_omni_chunk_bounce,
                HASH_omni_chunk_roll_loop, 3.0f, 15.0f }
            },
            { HASH_concrete_throw_medB_hs_dff, 1.6f, 0.5f, 6, { 0.0f, 0.23f, 0.0f }, { 0.86603f, 0.5f, 0.0f },
              { 5, 10, 2.0f, 4.0f, 0.2f, 0.8f, 0.75f, 1.0f, 0.5f, 0.7f, 0.3f },
              { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, 1.0f, "Melee Bot Splash", HASH_omni_chunk_bounce,
                HASH_omni_chunk_roll_loop, 3.0f, 15.0f }
            },
            { HASH_concrete_throw_medC_hs_dff, 1.4f, 0.5f, 6, { 0.0f, 0.3f, 0.0f }, { 0.0f, 0.0f, 1.0f },
              { 5, 10, 2.0f, 4.0f, 0.2f, 0.8f, 0.75f, 1.0f, 0.5f, 0.7f, 0.3f },
              { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, 1.0f, "Melee Bot Splash", HASH_omni_chunk_bounce,
                HASH_omni_chunk_roll_loop, 3.0f, 15.0f }
            }
        };

        z::rubble_system_config rubbleSystemConfig0 = {
            HASH_concrete_omnithrow_hs_dff, 3.0f, rubbleChunkTypes0, ARRAY_LENGTH(rubbleChunkTypes0), 4, 6, 0.5f,
            20.0f, 50.0f, 1.2f, 1.5f, 10.0f, 20.0f, 0.0f, 360.0f, 60.0f, NULL, 0.0f, false,
            { HASH_omni_chunk_smash, HASH_omni_chunk_immolate, 0 },
            { 6, 0.0f, 10.0f, 0.2f, 0.6f, { 0.3f, 5.0f, 0.4f, 1.0f }, health_pickup_types,
              ARRAY_LENGTH(health_pickup_types), NULL, 0, NULL }
        };

        const U32 bomb_shrap_models1[12] = {
            HASH_car_taxi_MedShrapA_hs,   HASH_car_taxi_MedShrapB_hs,   HASH_car_taxi_MedshrapC_hs,
            HASH_car_taxi_MedshrapD_hs,   HASH_car_taxi_medshrapE_hs,   HASH_car_taxi_smallshrapB_hs,
            HASH_car_taxi_smallshrapC_hs, HASH_car_taxi_smallshrapF_hs, HASH_car_taxi_smallshrapA_hs,
            HASH_car_taxi_smallshrapB_hs, HASH_car_taxi_smallshrapD_hs, HASH_car_taxi_smallshrapE_hs
        };

        const zShrapnelEmitterSphere::config_type bomb_shrap_cfg1 = {
            5, 8, 0.0f, 0.5f, 0.5235988f, M_PI_2, 7.0f, 9.0f, 1.0f, 1.0f, 0.0f, 2.0f * M_PI, 0.8f, 1.0f,
            { 1.0f, 1.0f, 1.0f, 1.0f }, 2.0f, 20.0f, 0.5f, 0.5f, 1000, 1, 0, bomb_shrap_models1,
            ARRAY_LENGTH(bomb_shrap_models1)
        };

        const U32 chunk_shrap_models1[2] = { HASH_car_taxi_smallshrapB_hs, HASH_car_taxi_smallshrapF_hs };

        const zShrapnelEmitterSphere::config_type chunk_shrap_cfg1 = {
            5, 10, 0.0f, 0.5f, 0.87266463f, M_PI_2, 12.0f, 16.0f, 0.3f, 0.4f, 0.0f, 2.0f * M_PI, 0.8f, 1.0f,
            { 1.0f, 1.0f, 1.0f, 1.0f }, 3.0f, 20.0f, 0.5f, 0.5f, 1000, 1, 0, chunk_shrap_models1,
            ARRAY_LENGTH(chunk_shrap_models1)
        };

        z::rubble_system_config rubbleSystemConfig1 = {
            HASH_car_taxi_damga_hs, 1.25f, NULL, 0, 3, 4, 0.5f, 20.0f, 50.0f, 1.2f, 1.5f, 10.0f, 20.0f, 0.0f, 60.0f,
            60.0f, NULL, -5.0f
        };

        const U32 bomb_shrap_models2[10] = {
            HASH_car01_MedShrapB_hs,   HASH_car01_MedshrapC_hs,   HASH_car01_MedshrapD_hs,   HASH_car01_medshrapE_hs,
            HASH_car01_medshrapF_hs,   HASH_car01_smallShrapB_hs, HASH_car01_smallShrapC_hs, HASH_car01_smallShrapF_hs,
            HASH_car01_smallShrapA_hs, HASH_car01_smallShrapD_hs
        };

        const zShrapnelEmitterSphere::config_type bomb_shrap_cfg2 = {
            10, 10, 0.0f, 0.5f, 0.5235988f, M_PI_2, 7.0f, 9.0f, 1.0f, 1.0f, 0.0f, 2.0f * M_PI, 0.8f, 1.0f,
            { 1.0f, 1.0f, 1.0f, 1.0f }, 2.0f, 20.0f, 0.5f, 0.5f, 1000, 1, 0, bomb_shrap_models2,
            ARRAY_LENGTH(bomb_shrap_models2)
        };

        const U32 chunk_shrap_models2[2] = { HASH_car_taxi_smallshrapB_hs, HASH_car_taxi_smallshrapF_hs };

        const zShrapnelEmitterSphere::config_type chunk_shrap_cfg2 = {
            5, 10, 0.0f, 0.5f, 0.87266463f, M_PI_2, 12.0f, 16.0f, 0.3f, 0.4f, 0.0f, 2.0f * M_PI, 0.8f, 1.0f,
            { 1.0f, 1.0f, 1.0f, 1.0f }, 3.0f, 20.0f, 0.5f, 0.5f, 1000, 1, 0, chunk_shrap_models2,
            ARRAY_LENGTH(chunk_shrap_models2)
        };

        z::rubble_system_config rubbleSystemConfig2 = {
            HASH_car01_Damg_hs, 1.25f, NULL, 0, 3, 7, 0.5f, 20.0f, 50.0f, 1.2f, 1.5f, 10.0f, 20.0f, 0.0f, 360.0f,
            60.0f, NULL, -5.0f
        };

        z::rubble_bomb::config_type bomb_cfg[3] = {
            { 2.0f, 0.1f, 10, { HASH_omni_smash_explode_air, HASH_omni_smash_explode_land, HASH_omni_bomb_wind_loop },
              { 0.8f, 0.6f, 0.05f, 2.0f, 25.0f, false, true },
              { 30, 35, 4.0f, 6.0f, 0.5f, 0.5f, 1.0f, 1.8f, 0.8f, 1.2f, 0.5f } },
            { 2.0f, 0.1f, 10, { HASH_omni_smash_explode_air, HASH_omni_smash_explode_land, HASH_omni_bomb_wind_loop },
              { 0.8f, 0.6f, 0.05f, 2.0f, 25.0f, false, true },
              { 30, 35, 4.0f, 6.0f, 0.5f, 0.5f, 1.0f, 1.8f, 0.8f, 1.2f, 0.5f } },
            { 2.0f, 0.1f, 10, { HASH_omni_smash_explode_air, HASH_omni_smash_explode_land, HASH_omni_bomb_wind_loop },
              { 0.8f, 0.6f, 0.05f, 2.0f, 25.0f, false, true },
              { 30, 35, 4.0f, 6.0f, 0.5f, 0.5f, 1.0f, 1.8f, 0.8f, 1.2f, 0.5f } }
        };
#endif

        bool boundHitsBound(const xBound& a, const xBound& b, xVec3& hit);
    } // namespace

#if !IN_JUL19
    zIncrediSlam::config Om10Arm::claw_pound_config;
#endif

#if IN_JUL19
    DECOMP_FORCEFLOAT(1.0f)

    void Collidable::SetupCollision(const xBox& box)
    {
        flags = k_XENT_IS_VISIBLE | k_XENT_NO_SHADOW;
#else
    void Collidable::SetupCollision(const xBox& box, bool shadow)
    {
        flags = k_XENT_IS_VISIBLE;
        if (!shadow) {
            flags |= k_XENT_NO_SHADOW;
        }
#endif
        chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
#if !IN_JUL19
        penby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
#endif
        baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_ENTITY;
        collType = k_XENT_COLLTYPE_NPC;
        xGridBoundInit(&gridb, this);
        bound.type = k_XBOUNDTYPE_OBB;
        bound.box.box = box;
        bound.box.center.x = 0.5f * (box.upper.x + box.lower.x);
        bound.box.center.y = 0.5f * (box.upper.y + box.lower.y);
        bound.box.center.z = 0.5f * (box.upper.z + box.lower.z);
        bound.mat = &collisionMat;
    }

    void Collidable::UpdateCollision(const xMat4x3* mat, const xMat4x3* parentMat)
    {
        xVec3 oldPos;
        xVec3Copy(&oldPos, &collisionMat.pos);
        xMat4x3Mul(&collisionMat, mat, parentMat);

        xVec3 delta;
        xVec3Sub(delta, collisionMat.pos, oldPos);
        xVec3AddTo(bound.box.center, delta);
        xQuickCullForBound(&bound.qcd, &bound);
        zGridUpdateEnt(this);
    }

    Om10Arm::Om10Arm()
    {
    }

#if !IN_JUL19
    // UNUSED: needed to match (speculative code)
    void Om10Arm::DebugRender()
    {
        xDrawSetColor(g_RED);
        xDrawBox(&bound.box.box, &collisionMat);
        for (S32 i = 0; i < 4; i++) {
            xDrawBox(&claws[i].bound.box.box, &claws[i].collisionMat);
        }
    }
#endif

    void Om10Arm::SetChkby(U8 value)
    {
        chkby = value;
        for (S32 i = 0; i < 4; i++) {
            claws[i].chkby = value;
        }
    }

    void Om10Arm::Reset()
    {
        actionId = 0;
        lastActionId = 0;
        UpdateClawAnimPos();
        clawRestPos = clawTargetPos = clawAnimPos;
        clawSpinSpeedTarget = 0.0f;
        clawPos = clawTargetPos;
        clawVelocity = xVec3::m_Null;
        clawDistToTarget = 0.0f;
        clawSpinPos = 0.0f;
        clawSpinSpeed = clawSpinSpeedTarget;
        curvatureTarget = 1.0f;
        curvature = 1.0f;
        clawMaxSpeed = 30.0f;
        animationBlend = 1.0f;
        locked = false;
        isStanding = true;
#if !IN_JUL19
        clawHit = false;
#endif
        actionTarget = NULL;
#if !IN_JUL19
        above = true;
#endif
    }

#if !IN_JUL19
    void Om10Arm::Kill()
    {
        for (S32 i = 0; i < 4; i++) {
            claws[i].RemoveCollision();
        }
        RemoveCollision();
    }
#endif

    static void InterpolateMat(xMat4x3& out, const xMat4x3& a, const xMat4x3& b, F32 t)
    {
        a.pos.distance(b.pos);

        xQuat q, qa, qb;
        xQuatFromMat(&qa, &a);
        xQuatFromMat(&qb, &b);
        xQuatSlerp(&q, &qa, &qb, t);
        xQuatToMat(&q, &out);
        out.pos = a.pos * (1.0f - t) + b.pos * t;
    }

    void Om10Arm::UpdateMatrices()
    {
        UpdateClawAnimPos();

        if (actionId != 0) {
            xDrawSetColor(g_RED);
            xDrawSphere(&clawTargetPos, 1.0f);
        }

        if (animationBlend < 1.0f) {
            xMat4x3 animatedBones[9];
            xMat4x3* bones = Bones();
            if (animationBlend > 0.0f) {
                memcpy(animatedBones, bones, sizeof(animatedBones));
            }

            xMat4x3 oldHandMat = bones[4];
            AlgorithmicMatrices();

            xMat4x3& newHandMat = bones[4];
            xMat4x3 invOldHandMat;
            xMat4x3OrthoInv(&invOldHandMat, &oldHandMat);
            xMat4x3 toNewHandMat;
            xMat4x3Mul(&toNewHandMat, &invOldHandMat, &newHandMat);

            xMat3x3 bladeRot;
            xMat3x3RotX(&bladeRot, -M_PI_2 * clawGrip);

            for (S32 i = 0; i < 4; i++) {
                xMat4x3Mul(&bones[i + 5], &bones[i + 5], &toNewHandMat);
                xMat3x3Mul(&bones[i + 5], &bladeRot, &bones[i + 5]);
            }

            if (animationBlend > 0.0f) {
                for (S32 i = 0; i < 9; i++) {
                    InterpolateMat(bones[i], bones[i], animatedBones[i], animationBlend);
                }
            }
        }

        xMat4x3* bodyMat = (xMat4x3*)body->model->Mat;
        xMat4x3* oldMats = bodyMat + 1 + kArmBonesStart[armNum];
        xMat4x3* newMats = (xMat4x3*)model->Mat;
        xMat4x3 bodyMatToArmMat;
        xMat4x3OrthoInv(&bodyMatToArmMat, oldMats);
        xMat4x3Mul(newMats, oldMats, bodyMat);
        for (S32 i = 0; i < 9; i++) {
            xMat4x3Mul(&newMats[i + 2], &oldMats[i], &bodyMatToArmMat);
        }
    }

    inline xMat4x3* Om10Arm::Bones()
    {
        return (xMat4x3*)body->model->Mat + 1 + kArmBonesStart[armNum];
    }

    void Om10Arm::AlgorithmicMatrices()
    {
        xMat4x3& baseMat = *body->BaseMat();
        xVec3 localClawPos;
        xMat4x3Tolocal(&localClawPos, &baseMat, &clawPos);
        xMat4x3* bones = Bones();

        xVec3 toClaw = localClawPos - bones[0].pos;
        xVec3 shoulderDir = toClaw;
#if IN_JUL19
        shoulderDir.y *= 1.0f - curvature;
#else
        shoulderDir.y *= 1.0f - 0.5f * curvature;
#endif
        shoulderDir.normalize();

        xVec3 right;
        right.assign(-shoulderDir.z, 0.0f, shoulderDir.x);

        xVec3 p0 = bones[0].pos;
        xVec3 p1 = p0 + shoulderDir * 5.0f;
        xVec3 p2 = localClawPos - toClaw * (0.3f * (1.0f - curvature));
        p2.y += 10.0f * curvature;
        xVec3 p3 = localClawPos;

        DebugDraw(p0, p1, g_RED);
        DebugDraw(p1, p2, g_RED);
        DebugDraw(p2, p3, g_RED);

#if IN_JUL19
        F32 ti[5] = { 0.0f, 0.4f, 0.65f, 0.92f, 1.0f };
        for (S32 i = 0; i < 5; i++) {
#else
        F32 ti[4] = { 0.0f, 0.4f, 0.65f, 0.92f };
        S32 i;
        for (i = 0; i < 4; i++) {
#endif
            F32 t = ti[i];
            F32 omt = 1.0f - t;
            xVec3 pos = p0 * omt * omt * omt + p1 * 3.0f * omt * omt * t + p2 * 3.0f * omt * t * t + p3 * t * t * t;
            xVec3 dpos = p0 * (-3.0f * omt * omt) + p1 * (3.0f * omt * omt - 6.0f * t * omt) +
                         p2 * (6.0f * t * omt - 3.0f * t * t) + p3 * (3.0f * t * t);
#if IN_JUL19
            xVec3 worldPos;
            xMat4x3Toworld(&worldPos, &baseMat, &pos);
            xDrawSetColor(g_BLUE);
            xDrawSphere(&worldPos, 0.1f + t);

            xMat4x3 newMat;
            newMat.at = -dpos;
            newMat.at.normalize();
            newMat.up = newMat.at.cross(right).normal();
            newMat.right = newMat.up.cross(newMat.at);
            newMat.pos = pos;
            bones[i] = newMat;
        }
#else
            xMat4x3& mat = bones[i];
            mat.at = -dpos;
            mat.at.normalize();
            mat.up = mat.at.cross(right).normal();
            mat.right = mat.up.cross(mat.at);
            mat.pos = pos;
        }

        xMat4x3& mat = bones[i];
        bones[i].pos = localClawPos;
        if (!isStanding) {
            xVec3 dpos = p3 - p2;
            mat.at = -dpos;
            mat.at.normalize();
            mat.up = mat.at.cross(right).normal();
            mat.right = mat.up.cross(mat.at);
        }
#endif
    }

    inline void Om10Arm::DebugDraw(xVec3, xVec3, xColor)
    {
    }

#if !IN_JUL19
    bool Om10Arm::FindVelTo(const xVec3& target, F32 maxSpeed, F32& vel)
    {
        F32 d = maxSpeed * maxSpeed - 2.0f * xVec3Dist(&target, &clawPos) / 1000.0f;
        if (d < 0.0f) {
            return false;
        }

        F32 root = xsqrt(d);
        vel = 1000.0f * (maxSpeed - root);
        if (vel < 0.0f) {
            vel = 1000.0f * (maxSpeed + root);
        }
        return true;
    }
#endif

    void Om10Arm::UpdateClawPos(F32 dt)
    {
#if IN_JUL19
        xVec3 dir = clawTargetPos - clawPos;
#else
        xVec3 dir;
        xVec3Sub(dir, clawTargetPos, clawPos);
#endif
        clawDistToTarget = dir.safe_normalize(-xVec3::m_UnitAxisY);
        if (!(clawDistToTarget < 2.0f)) {
#if IN_JUL19
            dir *= 1000.0f * dt;
            clawVelocity += dir;
#else
            xVec3ScaleC(dir, 1000.0f * dt);
            xVec3AddTo(clawVelocity, dir);
#endif
            F32 speed = clawVelocity.length();
            if (speed > clawMaxSpeed) {
#if IN_JUL19
                clawVelocity *= clawMaxSpeed / speed;
#else
                xVec3ScaleC(clawVelocity, clawMaxSpeed / speed);
#endif
            }
        }

#if IN_JUL19
        clawPos += clawVelocity * dt;

        if (clawPos.y < 0.7f) {
            clawPos.y = 0.7f;
            clawVelocity = xVec3::m_Null;

            xMat4x3 slamMat = g_I3;
            slamMat.pos = clawPos;
            zIncrediSlamMgr::StartSlam(slamMat, 3.0f, 20, &zIncrediSlam::default_config, body, true);
        }
#else
        xVec3AddScaled(clawPos, clawVelocity, dt);

        if (clawPos.y < 1.0f) {
            if (above) {
                above = false;
                clawPos.y = 1.0f;
                xVec3Copy(&clawVelocity, &xVec3::m_Null);

                xMat4x3 slamMat = g_I3;
                xVec3Copy(&slamMat.pos, &clawPos);
                slamMat.pos.y = 0.0f;
                zIncrediSlamMgr::StartSlam(slamMat, 3.0f, 20, &claw_pound_config, body, true);
            }
        } else {
            above = true;
        }
#endif
    }

    void Om10Arm::UpdateCurvature(F32 dt)
    {
        if (curvatureTarget - curvature > 0.0f) {
            curvature += 2.0f * dt;
            if (curvature > curvatureTarget) {
                curvature = curvatureTarget;
            }
        } else {
            curvature -= 2.0f * dt;
            if (curvature < curvatureTarget) {
                curvature = curvatureTarget;
            }
        }
    }

    void Om10Arm::UpdateClawSpin(F32 dt)
    {
        F32 accel = (clawSpinSpeedTarget - clawSpinSpeed) / dt;
        if (accel > 1.0f) {
            accel = 1.0f;
        } else if (accel < -1.0f) {
            accel = -1.0f;
        }
        clawSpinSpeed += accel;
        clawSpinPos += clawSpinSpeed * dt;
        clawSpinPos = xDangleClampFast(clawSpinPos);
    }

    void Om10Arm::UpdateMovement(F32 dt)
    {
        UpdateClawPos(dt);
        UpdateCurvature(dt);
        UpdateClawSpin(dt);
        UpdateClawGrip(dt);
    }

    void Om10Arm::UpdateClawGrip(F32 dt)
    {
        if (clawGripTarget - clawGrip > 0.0f) {
            clawGrip += 10.0f * dt;
            if (clawGrip > clawGripTarget) {
                clawGrip = clawGripTarget;
            }
        } else {
            clawGrip -= 10.0f * dt;
            if (clawGrip < clawGripTarget) {
                clawGrip = clawGripTarget;
            }
        }
    }

    void Om10Arm::UpdateClawAnimPos()
    {
        xMat4x3* bones = Bones();
        xMat4x3Toworld(&clawAnimPos, body->BaseMat(), &bones[4].pos);
    }

    xVec3 Om10Arm::GetShoulderPos() const
    {
        const xMat4x3* bones = Bones();
        xVec3 pos;
        xMat4x3Toworld(&pos, body->BaseMat(), &bones[0].pos);
        return pos;
    }

    inline const xMat4x3* Om10Arm::Bones() const
    {
        return ((Om10Arm*)this)->Bones();
    }

#if IN_JUL19
    bool Om10Arm::TryAction(Om10& boss, U8 action, xEnt* target)
    {
        if (target || CanRunAction(action)) {
#else
    bool Om10Arm::TryAction(Om10& boss, xEnt* target, U8 action)
    {
        if (CanRunAction(action, target)) {
#endif
            actionTarget = target;
            StartAction(action);
            return true;
        }
        return false;
    }

    void Om10Arm::Stand()
    {
        StartAction(eStep);
    }

#if IN_JUL19
    bool Om10Arm::CanRunAction(U8 action) const
    {
        return actionTable[action - 1]->IsRunnable(*this);
    }
#else
    bool Om10Arm::CanRunAction(U8 action, xEnt* target) const
    {
        return actionTable[action - 1]->IsRunnable(*this, target);
    }
#endif

    void Om10Arm::UpdateAction(F32 dt)
    {
        if (actionId != 0 && !CurAction()->Update(*this, dt)) {
            lastActionId = actionId;
            actionId = 0;
        }
    }

    namespace
    {
#if IN_JUL19
        struct Stomp : Om10Arm::Action
        {
            enum
            {
                ePrepare,
                eExecute,
                eRecover
            } phase;
            F32 pauseTimer;

            virtual bool IsRunnable(const Om10Arm& arm) const
            {
                F32 dist = arm.body->senses.targetDist2d;
                if (dist <= 10.0f || dist >= 30.0f) {
                    return false;
                }

                const xMat4x3* bodyMat = arm.BodyMat();
                xVec3 armDir = arm.GetShoulderPos() - bodyMat->pos;
                xVec2 armDir2d = { armDir.x, armDir.z };
                armDir2d.normalize();
                xVec2 targetDir = arm.body->senses.targetDir2d;
                return armDir2d.dot(targetDir) > 0.75f;
            }
            virtual void Begin(Om10Arm& arm)
            {
                phase = ePrepare;
                arm.clawTargetPos = arm.body->PredictTarget(arm.actionTarget, 0.0f);
                arm.clawTargetPos.y += 20.0f;
                arm.clawSpinSpeedTarget = 0.0f;
                arm.curvatureTarget = 1.0f;
                arm.locked = true;
                arm.isStanding = false;
            }
            virtual bool Update(Om10Arm& arm, F32 dt)
            {
                if (phase == eRecover) {
                    pauseTimer -= dt;
                    if (pauseTimer <= 0.0f) {
                        arm.clawGripTarget = 0.0f;
                        arm.locked = false;
                        return false;
                    }
                } else if (arm.clawDistToTarget < 2.0f) {
                    if (phase == ePrepare) {
                        phase = eExecute;
                        arm.clawTargetPos.y -= 20.0f;
                        arm.clawGripTarget = 0.0f;
                    } else {
                        pauseTimer = 1.0f;
                        arm.clawVelocity = xVec3::m_Null;
                        arm.clawTargetPos = arm.clawPos;
                        phase = eRecover;
                    }
                }
                return true;
            }
        };

        struct Pierce : Om10Arm::Action
        {
            enum
            {
                ePrepare,
                ePause,
                eExecute,
                eRecover,
                eRetract
            } phase;
            xVec3 targetPos;
            xVec3 retractPos;
            F32 pauseTimer;

            virtual bool IsRunnable(const Om10Arm& arm) const
            {
                F32 dist = arm.body->senses.targetDist2d;
                if (dist <= 20.0f || dist >= 40.0f) {
                    return false;
                }

                const xMat4x3* bodyMat = arm.BodyMat();
                xVec3 armDir = arm.GetShoulderPos() - bodyMat->pos;
                xVec2 armDir2d = { armDir.x, armDir.z };
                armDir2d.normalize();
                xVec2 targetDir = arm.body->senses.targetDir2d;
                return armDir2d.dot(targetDir) > 0.75f;
            }
            virtual void Begin(Om10Arm& arm)
            {
                phase = ePrepare;
                xVec3 shoulder = arm.GetShoulderPos();
                targetPos = arm.body->PredictTarget(arm.actionTarget, 1.0f);
                xVec3 dir = targetPos - shoulder;
                dir.normalize();
                arm.clawTargetPos = shoulder + dir * 10.0f;
                arm.curvatureTarget = 0.0f;
                targetPos -= dir * 2.0f;
                retractPos = targetPos - dir * 3.0f;
                arm.clawGripTarget = 0.0f;
                arm.clawSpinSpeedTarget = 0.0f;
                arm.locked = true;
                arm.isStanding = false;
            }
            virtual bool Update(Om10Arm& arm, F32 dt)
            {
                if (phase == ePause) {
                    pauseTimer -= dt;
                    if (pauseTimer <= 0.0f) {
                        arm.clawTargetPos = targetPos;
                        arm.clawGripTarget = 1.0f;
                        arm.clawMaxSpeed *= 4.0f;
                        phase = eExecute;
                    }
                } else if (phase == eRecover) {
                    pauseTimer -= dt;
                    if (pauseTimer <= 0.0f) {
                        arm.clawGripTarget = 0.0f;
                        arm.clawMaxSpeed *= 0.25f;
                        arm.clawTargetPos = retractPos;
                        phase = eRetract;
                    }
                } else if (arm.clawDistToTarget < 2.0f) {
                    if (phase == ePrepare) {
                        pauseTimer = 1.0f;
                        arm.clawVelocity = xVec3::m_Null;
                        arm.clawTargetPos = arm.clawPos;
                        phase = ePause;
                    } else if (phase == eExecute) {
                        pauseTimer = 1.0f;
                        arm.clawVelocity = xVec3::m_Null;
                        arm.clawTargetPos = arm.clawPos;
                        phase = eRecover;
                    } else {
                        arm.locked = false;
                        return false;
                    }
                }
                return true;
            }
        };
#else
        struct Stomp : Om10Arm::Action
        {
            enum
            {
                ePrepare,
                ePause,
                eExecute,
                eRecover
            } phase;
            F32 pauseTimer;
            xSndGroupHandle prepareGroup;
            xSndGroupHandle executeGroup;
            xSndGroupHandle impactGroup;

            Stomp()
            {
                prepareGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_stomp_prepare_sgrp"));
                executeGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_stomp_execute_sgrp"));
                impactGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_stomp_impact_sgrp"));
            }

            virtual bool IsRunnable(const Om10Arm& arm, xEnt* target) const
            {
                xVec3 targetPos;
                xVec3Copy(&targetPos, &target->frame->mat.pos);
                xVec2 toTarget2d = { targetPos.x - arm.clawRestPos.x, targetPos.z - arm.clawRestPos.z };
                if (toTarget2d.length() > 25.0f) {
                    return false;
                }
                return true;
            }
            virtual void Begin(Om10Arm& arm)
            {
                phase = ePrepare;
                xVec3Copy(&arm.clawTargetPos, &arm.actionTarget->frame->mat.pos);
                arm.clawTargetPos.y = 20.0f;
                arm.clawVelocity.assign(0.0f);
                arm.FindVelTo(arm.clawTargetPos, 0.5f, arm.clawMaxSpeed);
                arm.clawSpinSpeedTarget = 0.0f;
                arm.curvatureTarget = 1.0f;
                arm.locked = true;
                arm.isStanding = false;
                xSndMgrPlay(prepareGroup, 0, &arm.clawPos);
            }
            virtual bool Update(Om10Arm& arm, F32 dt)
            {
                switch (phase) {
                case ePrepare:
                    if (arm.clawDistToTarget < 2.0f) {
                        arm.clawVelocity = xVec3::m_Null;
                        arm.clawTargetPos = arm.clawPos;
                        pauseTimer = 0.5f;
                        phase = ePause;
                    }
                    break;
                case ePause:
                    pauseTimer -= dt;
                    if (pauseTimer <= 0.0f) {
                        arm.clawTargetPos.y = 1.0f;
                        arm.clawGripTarget = 0.0f;
                        arm.clawMaxSpeed = 80.0f;
                        arm.clawHit = true;
                        xSndMgrPlay(executeGroup, 0, &arm.clawPos);
                        phase = eExecute;
                    }
                    break;
                case eExecute:
                    if (arm.clawPos.y <= 1.0f) {
                        arm.clawTargetPos = arm.clawPos;
                        arm.clawMaxSpeed = 30.0f;
                        arm.clawHit = false;
                        pauseTimer = 1.0f;
                        xSndMgrPlay(impactGroup, 0, &arm.clawPos);
                        phase = eRecover;
                    }
                    break;
                case eRecover:
                    pauseTimer -= dt;
                    if (pauseTimer <= 0.0f) {
                        arm.clawGripTarget = 0.0f;
                        arm.locked = false;
                        return false;
                    }
                    break;
                }
                return true;
            }
        };

        struct Pierce : Om10Arm::Action
        {
            enum
            {
                ePrepare,
                ePause,
                eExecute,
                eRecover,
                eRetract
            } phase;
            xVec3 targetPos;
            xVec3 retractPos;
            F32 pauseTimer;
            xSndGroupHandle prepareGroup;
            xSndGroupHandle executeGroup;
            xSndGroupHandle impactGroup;

            Pierce()
            {
                prepareGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_pierce_prepare_sgrp"));
                executeGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_pierce_execute_sgrp"));
                impactGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_pierce_impact_sgrp"));
            }

            virtual bool IsRunnable(const Om10Arm& arm, xEnt* target) const
            {
                xVec3 targetPos;
                xVec3Copy(&targetPos, &target->frame->mat.pos);
                xVec2 toTarget2d = { targetPos.x - arm.clawRestPos.x, targetPos.z - arm.clawRestPos.z };
                if (toTarget2d.length() >= 25.0f) {
                    return false;
                }
                return true;
            }
            virtual void Begin(Om10Arm& arm)
            {
                phase = ePrepare;
                xVec3 shoulder = arm.GetShoulderPos();
                targetPos = arm.body->PredictTarget(arm.actionTarget, 0.0f);
                xVec3 dir;
                xVec3Sub(dir, targetPos, shoulder);
                dir.normalize();
                xVec3AddScaled(arm.clawTargetPos, shoulder, dir, 10.0f);
                arm.curvatureTarget = 0.0f;
                xVec3AddScaled(targetPos, dir, 1.0f);
                xVec3AddScaled(retractPos, targetPos, dir, -3.0f);
                arm.clawGripTarget = 0.0f;
                arm.clawSpinSpeedTarget = 0.0f;
                arm.locked = true;
                arm.isStanding = false;
                xSndMgrPlay(prepareGroup, 0, &arm.clawPos);
            }
            virtual bool Update(Om10Arm& arm, F32 dt)
            {
                if (phase == ePause) {
                    pauseTimer -= dt;
                    if (pauseTimer <= 0.0f) {
                        arm.clawTargetPos = targetPos;
                        arm.clawGripTarget = 1.0f;
                        arm.clawHit = true;
                        arm.FindVelTo(arm.clawTargetPos, 0.25f, arm.clawMaxSpeed);
                        xSndMgrPlay(executeGroup, 0, &arm.clawPos);
                        phase = eExecute;
                    }
                } else if (phase == eRecover) {
                    pauseTimer -= dt;
                    if (pauseTimer <= 0.0f) {
                        arm.clawGripTarget = 0.0f;
                        arm.clawMaxSpeed = 30.0f;
                        arm.clawTargetPos = retractPos;
                        phase = eRetract;
                    }
                } else if (arm.clawDistToTarget < 2.0f) {
                    if (phase == ePrepare) {
                        arm.clawVelocity = xVec3::m_Null;
                        arm.clawTargetPos = arm.clawPos;
                        pauseTimer = 0.5f;
                        phase = ePause;
                    } else if (phase == eExecute) {
                        arm.clawVelocity = xVec3::m_Null;
                        arm.clawTargetPos = arm.clawPos;
                        arm.clawHit = false;
                        xVec3 pos = { arm.clawPos.x, 0.0f, arm.clawPos.z };
                        xSndMgrPlay(impactGroup, 0, &pos);
                        arm.body->rubbleSystems[0].spawn_chunks(pos);
                        pauseTimer = 1.0f;
                        phase = eRecover;
                    } else {
                        arm.locked = false;
                        return false;
                    }
                }
                return true;
            }
        };
#endif

        struct Step : Om10Arm::Action
        {
            enum
            {
                ePrepare,
                eExecute
            } phase;
            F32 stepHeight;
#if !IN_JUL19
            xSndGroupHandle prepareGroup; // GUESSED NAME
            xSndGroupHandle executeGroup; // GUESSED NAME
            xSndGroupHandle impactGroup; // GUESSED NAME

            Step()
            {
                prepareGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_step_prepare_sgrp"));
                executeGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_step_execute_sgrp"));
                impactGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_step_impact_sgrp"));
            }
#endif

            virtual void Begin(Om10Arm& arm)
            {
                phase = ePrepare;
                arm.clawTargetPos = arm.clawAnimPos;
                stepHeight = arm.clawPos.distance(arm.clawTargetPos) / 2.0f + 3.0f;
                stepHeight = MIN(stepHeight, 10.0f);
                arm.clawTargetPos.y += stepHeight;
                arm.clawSpinSpeedTarget = 0.0f;
                arm.curvatureTarget = 1.0f;
                arm.locked = true;
                arm.isStanding = false;
#if !IN_JUL19
                xSndMgrPlay(prepareGroup, 0, &arm.clawPos);
#endif
            }
            virtual bool Update(Om10Arm& arm, F32)
            {
                if (arm.clawDistToTarget < 2.0f) {
                    if (phase == ePrepare) {
#if !IN_JUL19
                        arm.clawHit = true;
#endif
                        phase = eExecute;
                        arm.clawTargetPos.y -= stepHeight;
                        arm.clawGripTarget = 0.0f;
#if !IN_JUL19
                        xSndMgrPlay(executeGroup, 0, &arm.clawPos);
#endif
                    } else {
#if !IN_JUL19
                        arm.clawHit = false;
#endif
                        arm.locked = false;
                        arm.isStanding = true;
#if !IN_JUL19
                        xSndMgrPlay(impactGroup, 0, &arm.clawPos);
#endif
                        return false;
                    }
                }
                return true;
            }
        };

        struct GuardRemote : Om10Arm::Action
        {
            enum
            {
                eIdle,
                eStepUp,
                eStepDown,
                eGuard
            } phase;
#if !IN_JUL19
            F32 protectTimer;
            bool lifting;
            xSndGroupHandle prepareGroup; // GUESSED NAME
            xSndGroupHandle executeGroup; // GUESSED NAME
            xSndGroupHandle impactGroup; // GUESSED NAME

            GuardRemote()
            {
                prepareGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_guardremote_prepare_sgrp"));
                executeGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_guardremote_execute_sgrp"));
                impactGroup = xSndMgrGetSoundGroup(xStrHash("Omni_10_guardremote_impact_sgrp"));
            }
#endif

            virtual void Begin(Om10Arm& arm)
            {
                phase = eIdle;
                arm.locked = true;
                arm.isStanding = true;
                arm.clawGripTarget = 0.0f;
#if !IN_JUL19
                lifting = false;
                protectTimer = 10.0f;
                xSndMgrPlay(prepareGroup, 0, &arm.clawPos);
#endif
            }
            virtual bool Update(Om10Arm& arm, F32 dt)
            {
                if (phase == eIdle) {
                    if (arm.body->senses.targetDist2d < 30.0f) {
                        phase = eStepUp;
                        arm.clawTargetPos = (arm.clawPos + *xEntGetPos(arm.body->armLiftInteraction->object)) * 0.5f;
                        arm.clawTargetPos.y += 10.0f;
                        arm.isStanding = false;
                    }
                } else if (phase == eStepUp) {
                    if (arm.clawDistToTarget < 2.0f) {
                        arm.clawTargetPos = *xEntGetPos(arm.body->armLiftInteraction->object);
                        arm.clawTargetPos.y += 1.2f;
#if !IN_JUL19
                        xSndMgrPlay(executeGroup, 0, &arm.clawPos);
#endif
                        phase = eStepDown;
                    }
                } else if (phase == eStepDown) {
                    if (arm.clawDistToTarget < 2.0f) {
                        phase = eGuard;
                        arm.isStanding = true;
#if !IN_JUL19
                        xSndMgrPlay(impactGroup, 0, &arm.clawPos);
#endif
                    }
                } else {
#if IN_JUL19
                    zInteraction* action = ((zCommonPlayer*)ZPLAYER)->currAction;
                    if (action && action->type == eInteractionTypeLift) {
                        arm.SetChkby(arm.chkby & ~k_XENT_COLLTYPE_PC);
                    }
#else
                    protectTimer -= dt;
                    if (!lifting) {
                        zInteraction* action = ((zCommonPlayer*)ZPLAYER)->currAction;
                        if (action && action->type == eInteractionTypeLift) {
                            sphere_damage(arm.body, arm.clawPos, 2.0f, 0, 100, 0.0f, 0.0f);
                            arm.SetChkby(arm.chkby & ~k_XENT_COLLTYPE_PC);
                            lifting = true;
                            protectTimer = 10.0f;
                        }
                    }

                    if (protectTimer <= 0.0f) {
                        arm.body->armLiftInteraction = NULL;
                        arm.isStanding = false;
                        arm.locked = false;
                        arm.SetChkby(arm.chkby | k_XENT_COLLTYPE_PC);
                        arm.body->noAttackZone.r = -1.0f;
                        return false;
                    }
#endif

                    if (arm.body->armLiftInteraction) {
                        arm.clawTargetPos = *xEntGetPos(arm.body->armLiftInteraction->object);
                        arm.clawTargetPos.y += 1.2f;
                        arm.clawPos = arm.clawTargetPos;
                        arm.clawVelocity = xVec3::m_Null;
                    } else {
                        arm.isStanding = false;
                        arm.locked = false;
                        arm.SetChkby(arm.chkby | k_XENT_COLLTYPE_PC);
#if !IN_JUL19
                        arm.body->noAttackZone.r = -1.0f;
#endif
                        return false;
                    }
                }
                return true;
            }
        };
    } // namespace

    void Om10Arm::SetupActionTable()
    {
        actionTable = new (eMemStaticType_0, 0) Action*[4];
        actionTable[0] = new (eMemStaticType_0, 0) Stomp;
        actionTable[1] = new (eMemStaticType_0, 0) Pierce;
        actionTable[2] = new (eMemStaticType_0, 0) Step;
        actionTable[3] = new (eMemStaticType_0, 0) GuardRemote;
    }

    void Om10Arm::StartAction(U8 action)
    {
        actionId = action;
        CurAction()->Begin(*this);
    }

    void Om10Arm::Init(Om10* body, S32 armNum)
    {
        U32 size;

        this->body = body;
        this->armNum = armNum;
        model = xModelInstanceAlloc((RpAtomic*)xSTFindAsset(HASH_omnidroid_10_arm_bind, &size), this, 0);
        model->Flags &= (U16)~ModelInstance_Eval;
        model->modelID = HASH_omnidroid_10_arm_bind;

#if !IN_JUL19
        entShadow = &entShadowEmbedded;
        xVec3Copy(&entShadow->pos, &body->asset->pos);
        xVec3Init(&entShadow->vec, 0.0f, 1.0f, 0.0f);
        entShadow->shadowModel = NULL;
        entShadow->flg_castOnOneDFF = 0;
        entShadow->flg_castOnAllDFF = 0;
#endif
    }

    namespace
    {
        xLightKit* get_default_light_kit()
        {
            U32 id = globals.sceneCur->zen->easset->objectLightKit;
            if (id) {
                return (xLightKit*)xSTFindAsset(id);
            }
            return NULL;
        }

        void set_default_light_kit(xModelInstance* model)
        {
            xModelSetLightKit(model, get_default_light_kit());
        }
    } // namespace

    void Om10Arm::Setup()
    {
        SetupCollision();
        SetupActionTable();
        set_default_light_kit(model);

#if !IN_JUL19
        claw_pound_config = zIncrediSlam::default_config;
        claw_pound_config.particleTex = (RwTexture*)xSTFindAsset(xStrHash("combat_hit_rocks"));
        claw_pound_config.center.enable = TRUE;
        claw_pound_config.center.genTimeInit = 0.003f;
        claw_pound_config.center.pfadetime = 0.0f;
        claw_pound_config.center.plife = 1.5f;
        claw_pound_config.center.startSize = 0.1f;
        claw_pound_config.center.timeInit = 0.1f;
        claw_pound_config.center.velAdd.y = 15.0f;
        claw_pound_config.center.velMul.x = 15.0f;
        claw_pound_config.center.velMul.y = 15.0f;
        claw_pound_config.center.velMul.z = 15.0f;
        claw_pound_config.waveParams.endSize = 2.0f;
        claw_pound_config.waveParams.height = 2.0f;
        claw_pound_config.waveParams.life = 0.4f;
        claw_pound_config.waveParams.plife = 0.0f;
        claw_pound_config.waveParams.speed = 400.0f;
        claw_pound_config.genParTime = 1.0f;
        claw_pound_config.gravity = 60.0f;
        claw_pound_config.num_waves = 1;
        claw_pound_config.decalDefault = (RwTexture*)xSTFindAsset(xStrHash("omni_crater"));
        claw_pound_config.decalConcrete = (RwTexture*)xSTFindAsset(xStrHash("omni_crater"));
        claw_pound_config.decalDirt = (RwTexture*)xSTFindAsset(xStrHash("omni_crater"));
        claw_pound_config.decal_size = 7.0f;
#endif
    }

    void Om10Arm::Render()
    {
        UpdateMatrices();
        iModelAnimBoundWorld(&model->animBound, &model->combinedAnimBound, model->Data, model->Mat, model->Mat + 1);
        xModelBucket_Add(model);
#if !IN_JUL19
        zLightAddLocal(this);
        xShadow_ListAdd(this);
#endif
    }

    void Om10Arm::Update(F32 dt)
    {
        UpdateMovement(dt);
        HandleClawDamage();
        xModelUpdate(model, dt);
        xModelEval(model);
        UpdateAnimBlend(dt);
        UpdateAction(dt);
        UpdateCollision(dt);
    }

    void Om10Arm::SetupCollision()
    {
#if IN_JUL19
        Collidable::SetupCollision(kArmCollisionBox);
#else
        Collidable::SetupCollision(kArmCollisionBox, true);
#endif
        for (S32 i = 0; i < 4; i++) {
#if IN_JUL19
            claws[i].SetupCollision(kClawCollisionBox);
#else
            claws[i].SetupCollision(kClawCollisionBox, false);
#endif
            claws[i].model = model;
        }
    }

    void Om10Arm::UpdateCollision(F32 dt)
    {
        Collidable::UpdateCollision(&Bones()[4], BodyMat());
        for (S32 i = 0; i < 4; i++) {
            if (i != 0) {
                claws[i].UpdateCollision(Bones() + i + 5, BodyMat());
            } else {
                xMat4x3 mat;
                xMat4x3Copy(&mat, Bones() + i + 5);
                xVec3Inv(mat.up);
                claws[i].UpdateCollision(&mat, BodyMat());
            }
        }
    }

#if IN_JUL19
    namespace
    {
        xVec3 getKnockback(const xBound* bound, const xVec3& pos)
        {
            xVec3 dir = pos - bound->sph.center;
            dir.y = 0.0f;
            dir.safe_normalize(xVec3::m_Null);
            return dir * 10.0f + xVec3::m_UnitAxisY * 2.0f;
        }
    } // namespace
#endif

    xBox Om10Arm::CreateBoundingBox(F32 scale) const
    {
        xVec3 shoulder = GetShoulderPos();
        xBox box;
        box.lower.x = MIN(shoulder.x, clawAnimPos.x) - kBoxOffset.x - scale;
        box.lower.y = MIN(shoulder.y, clawAnimPos.y) - kBoxOffset.y - scale;
        box.lower.z = MIN(shoulder.z, clawAnimPos.z) - kBoxOffset.z - scale;
        box.upper.x = scale + (kBoxOffset.x + MAX(shoulder.x, clawAnimPos.x));
        box.upper.y = scale + (kBoxOffset.y + MAX(shoulder.y, clawAnimPos.y));
        box.upper.z = scale + (kBoxOffset.z + MAX(shoulder.z, clawAnimPos.z));
        return box;
    }

    void Om10Arm::HandleClawDamage()
    {
#if IN_JUL19
        if (isStanding) {
#else
        if (!clawHit) {
#endif
            return;
        }

        xBound bound;
        bound.type = k_XBOUNDTYPE_SPHERE;
        bound.sph.center = clawPos;
#if IN_JUL19
        bound.sph.r = 3.1f;
#else
        bound.sph.r = 2.5f * (1.0f - clawGrip) + 1.5f * clawGrip;
#endif
        xQuickCullForBound(&bound.qcd, &bound);
        xDrawSetColor(g_CHARTREUSE);
        xDrawSphere(&bound.sph);

        xBound plBound;
        plBound.type = k_XBOUNDTYPE_SPHERE;
        plBound.sph.center = *xEntGetPos(ZPLAYER);
        plBound.sph.r = 1.0f;
        xQuickCullForBound(&plBound.qcd, &plBound);

        xVec3 hit;
        if (!boundHitsBound(bound, plBound, hit)) {
            return;
        }

#if IN_JUL19
        xVec3 knockback = getKnockback(&bound, *xEntGetPos(ZPLAYER));
        ZPLAYER->Damage(zCombatDamageInfo(body, 10, zHS_KNOCKBACK, zHT_GENERAL, knockback, hit, xVec3::m_Null));
#else
        clawHit = false;

        xVec3 dir;
        if (actionId == ePierce) {
            xVec3Sub(dir, GetClawPos(), GetShoulderPos());
            dir.y = 0.0f;
            dir.normalize();

            xVec3 hit_pos;
            xVec3Copy(&hit_pos, &ZPLAYER->frame->mat.pos);
            hit_pos.x = clawPos.x;
            hit_pos.z = clawPos.z;
            xVec3AddScaled(hit_pos, dir, 1.5f);
            xVec3Sub(ZPLAYER->frame->dpos, hit_pos, ZPLAYER->frame->mat.pos);
            ((zCommonPlayer*)ZPLAYER)->Set_ForceDeltaPos();
        } else {
            xVec3Sub(dir, ZPLAYER->frame->mat.pos, clawPos);
            dir.y = 0.0f;
            if (dir.length2() < 0.25f) {
                xVec3Sub(dir, ZPLAYER->frame->mat.pos, body->frame->mat.pos);
                dir.y = 0.0f;
            }
            dir.normalize();
        }

        dir *= 15.0f;
        dir.y = 5.0f;
        ZPLAYER->Damage(zCombatDamageInfo(body, 10, zHS_KNOCKBACK, zHT_GENERAL, dir, hit, xVec3::m_Null));
#endif
    }

    namespace
    {
        bool boundHitsBound(const xBound& a, const xBound& b, xVec3& hit)
        {
            xCollis coll;
            memset(&coll, 0, sizeof(coll));
            coll.flags = k_HIT_CALC_TOHIT;
            xBoundHitsBound(&a, &b, &coll);
            if (coll.flags & k_HIT_IT) {
                hit = coll.tohit + *xBoundCenter(&a);
                return true;
            }
            return false;
        }
    } // namespace

    void Om10Arm::UpdateAnimBlend(F32 dt)
    {
        if (actionId != 0) {
            animationBlend = MAX(0.0f, animationBlend - 4.0f * dt);
        } else {
            animationBlend = MIN(1.0f, animationBlend + 4.0f * dt);
        }
    }

    void Om10Anim::setup()
    {
        behavior::setup();
    }

    void Om10Anim::reset()
    {
        state = eIdle;
        behavior::reset();
    }

    bool Om10Anim::runnable(F32)
    {
        return true;
    }

    void Om10Anim::enter_state(const behavior_implementation<common>*)
    {
        set_state("OT_L_Idle01", 0.15f, NULL);
    }

    void Om10Anim::update(F32)
    {
    }

    void Om10Anim::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "OT_L_Idle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "OT_T_Throw01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "OT_T_JumpStart01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
#if IN_JUL19
        xAnimTableNewState(table, "OT_T_JumpFly01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#else
        xAnimTableNewState(table, "OT_L_JumpFly01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
        xAnimTableNewState(table, "OT_T_JumpLand01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "OT_T_HeadExtend01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "OT_L_HeadIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "OT_T_HeadRetract01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "OT_T_HeadHit01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "OT_T_BellySmash01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
#if IN_JUL19
        xAnimTableNewState(table, "OT_L_Walk01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "OT_L_Walk02", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
#else
        xAnimTableNewState(table, "OT_L_Walk01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    }

    void Om10Anim::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "OT_L_Idle01", "OT_T_Throw01", ancheck_throw, NULL, 0, 0, 0.0f, 0.0f, 0, 0,
                                0.1f);
        xAnimTableNewTransition(table, "OT_T_Throw01", "OT_L_Idle01", NULL, andone, AnimTransition_Default, 0, 0.0f,
                                0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "OT_L_Idle01", "OT_T_JumpStart01", ancheck_jumpstart, NULL, 0, 0, 0.0f, 0.0f, 0,
                                0, 0.1f);
#if IN_JUL19
        xAnimTableNewTransition(table, "OT_T_JumpStart01", "OT_T_JumpFly01", ancheck_jumpfly, anflydone,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "OT_T_JumpFly01", "OT_T_JumpLand01", ancheck_jumpland, NULL, 0, 0, 0.0f, 0.0f, 0,
                                0, 0.1f);
#else
        xAnimTableNewTransition(table, "OT_T_JumpStart01", "OT_L_JumpFly01", ancheck_jumpfly, anflydone,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "OT_L_JumpFly01", "OT_T_JumpLand01", ancheck_jumpland, NULL, 0, 0, 0.0f, 0.0f, 0,
                                0, 0.1f);
#endif
        xAnimTableNewTransition(table, "OT_T_JumpLand01", "OT_L_Idle01", NULL, andone, AnimTransition_Default, 0, 0.0f,
                                0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "OT_L_Idle01", "OT_T_HeadExtend01", anCheckHeadExtend, NULL, 0, 0, 0.0f, 0.0f, 0,
                                0, 0.1f);
#if !IN_JUL19
        xAnimTableNewTransition(table, "OT_T_HeadExtend01", "OT_T_HeadRetract01", anCheckRetract, NULL, 0, 0, 0.0f,
                                0.0f, 0, 0, 0.1f);
#endif
        xAnimTableNewTransition(table, "OT_T_HeadExtend01", "OT_L_HeadIdle01", NULL, anHeadExtendDone,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "OT_L_HeadIdle01", "OT_T_HeadRetract01", anCheckRetract, NULL, 0, 0, 0.0f, 0.0f,
                                0, 0, 0.1f);
        xAnimTableNewTransition(table, "OT_T_HeadRetract01", "OT_L_Idle01", NULL, andone, AnimTransition_Default, 0,
                                0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "OT_L_HeadIdle01", "OT_T_HeadHit01", anCheckHit, NULL, 0, 0, 0.0f, 0.0f, 0, 0,
                                0.1f);
        xAnimTableNewTransition(table, "OT_T_HeadHit01", "OT_T_HeadRetract01", NULL, anRetract, AnimTransition_Default,
                                0, 0.0f, 0.0f, 0, 0, 0.1f);
#if !IN_JUL19
        xAnimTableNewTransition(table, "OT_T_HeadRetract01", "OT_T_HeadHit01", anCheckHit, NULL, 0, 0, 0.0f, 0.0f, 0, 0,
                                0.1f);
#endif
        xAnimTableNewTransition(table, "OT_L_Idle01", "OT_T_BellySmash01", ancheck_bellysmash, NULL, 0, 0, 0.0f, 0.0f,
                                0, 0, 0.1f);
        xAnimTableNewTransition(table, "OT_T_BellySmash01", "OT_L_Idle01", NULL, andone, AnimTransition_Default, 0,
                                0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "OT_L_Idle01", "OT_L_Walk01", ancheck_walk, NULL, 0, 0, 0.0f, 0.0f, 0, 0, 0.0f);
#if IN_JUL19
        xAnimTableNewTransition(table, "OT_L_Walk01", "OT_L_Walk02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f,
                                0, 0, 0.0f);
        xAnimTableNewTransition(table, "OT_L_Walk02", "OT_L_Walk01", anwalkloop, NULL, 0, 0, 0.0f, 0.0f, 0, 0, 0.0f);
#else
        xAnimTableNewTransition(table, "OT_L_Walk01", "OT_L_Idle01", ancheck_idle, NULL, 0, 0, 0.0f, 0.0f, 0, 0, 0.1f);
#endif
    }

    U32 Om10Anim::CheckHit(xAnimTransition*, xAnimSingle*)
    {
        return state == eStrafeHit;
    }

    U32 Om10Anim::CheckHeadExtend(xAnimTransition*, xAnimSingle*)
    {
        return state == eStrafeStart;
    }

    U32 Om10Anim::Retract(xAnimTransition*, xAnimSingle*)
    {
        SetState(eStrafeEnd);
        return 0;
    }

    U32 Om10Anim::CheckRetract(xAnimTransition*, xAnimSingle*)
    {
        return state == eStrafeEnd;
    }

    U32 Om10Anim::HeadExtendDone(xAnimTransition*, xAnimSingle*)
    {
        SetState(eStrafeShoot);
        return 0;
    }

#if !IN_JUL19
    U32 Om10Anim::check_idle(xAnimTransition*, xAnimSingle*)
    {
        return state == eIdle;
    }
#endif

    U32 Om10Anim::check_throw(xAnimTransition*, xAnimSingle*)
    {
        return state == eThrow;
    }

    U32 Om10Anim::check_bellysmash(xAnimTransition*, xAnimSingle*)
    {
        return state == eBellySmash;
    }

    U32 Om10Anim::check_jumpstart(xAnimTransition*, xAnimSingle*)
    {
        return state == eJumpStart;
    }

    U32 Om10Anim::check_jumpfly(xAnimTransition*, xAnimSingle*)
    {
        SetState(eJumpFly);
        return 1;
    }

    U32 Om10Anim::check_jumpland(xAnimTransition*, xAnimSingle*)
    {
        return state == eJumpLand;
    }

    U32 Om10Anim::flydone(xAnimTransition*, xAnimSingle*)
    {
        return 0;
    }

    U32 Om10Anim::check_walk(xAnimTransition*, xAnimSingle*)
    {
        return state == eWalk;
    }

#if IN_JUL19
    U32 Om10Anim::walkloop(xAnimTransition*, xAnimSingle* single)
    {
        xEnt* ent = (xEnt*)single->Play->Object;
        ent->frame->mat.pos += ent->frame->mat.at * 10.0f;
        return 1;
    }
#endif

    U32 Om10Anim::done(xAnimTransition*, xAnimSingle*)
    {
        SetState(eIdle);
        return 0;
    }

#if !IN_JUL19
    void ChildEntityBound::SetupSphere(U32 owner, xBaseEventCallback eventFunc, F32 radius)
    {
        InitBounds();
        ent.id = owner;
        ent.eventFunc = eventFunc;
        ent.collLev = k_XENT_COLLLEV_SPH;
        ent.bound.type = k_XBOUNDTYPE_SPHERE;
        ent.bound.sph.r = radius;
        xGridBoundInit(&ent.gridb, &ent);
    }

    void ChildEntityBound::Reset()
    {
        CollisionOn();
        zGridUpdateEnt(&ent);
    }

    void ChildEntityBound::CollisionOn()
    {
        ent.chkby = k_XENT_COLLTYPE_PC;
        ent.penby = k_XENT_COLLTYPE_PC;
    }

    void ChildEntityBound::UpdatePos(const xVec3& pos)
    {
        mat.pos = pos;
        ent.bound.sph.center = pos;
        xBoundUpdate(&ent.bound);
        zGridUpdateEnt(&ent);
    }

    void ChildEntityBound::InitBounds()
    {
        memset(this, 0, sizeof(*this));
        ent.baseType = eBaseTypeNPCAdditionalObj;
        ent.collType = k_XENT_COLLTYPE_STAT;
        ent.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_ENTITY;
        ent.moreFlags = k_MORE_FLAGS_HITTABLE;
        ent.model = &model;
        ent.collModel = &model;
        ent.flags = k_XENT_IS_VISIBLE;
        CollisionOn();
        model.Object = this;
        model.Mat = (RwMatrix*)&mat;
    }
#endif

    namespace
    {
#if !IN_JUL19
        void lower_head_event_handler(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
        {
            Om10* boss = (Om10*)to->id;
            switch (toEvent) {
            case eEventHit:
                if (from != boss) {
                    boss->damage(toParam[0]);
                }
                break;
            }
        }

        struct bomb_explode_cfg
        {
            z::rubble_bomb::config_type bomb_config;
            zShrapnelAsset* frag;
            xDecal::emit_context* decal;
            z::rubble_bomb::explode_notify_callback explodecb;
        };

        void ExplodeCB(z::rubble_bomb& bomb, F32, void* context)
        {
            zShrapnelAsset* frag = ((bomb_explode_cfg*)context)->frag;
            if (frag) {
                xVec3 vel = { 0.0f, -1.0f, 0.0f };
                frag->initCB(frag, bomb.get_model(), &vel, NULL);
            }
        }
#endif

#if IN_JUL19
        struct Toss : Om10::Action
        {
            S32 rubbleType;
            z::rubble_system::bomb_list::node_type* bomb;
            bool started;
            bool fling;
            bool thrown;

            virtual bool IsRunnable(const Om10&) const
            {
                return true;
            }
            virtual U32 GetBodyPartsUsed() const
            {
                return 0x20;
            }
            virtual void Begin(Om10& boss)
            {
                rubbleType = boss.actionParam - 1;
                if (rubbleType == -1) {
                    rubbleType = xrand_RandomChoice(3);
                }
                boss.anim.SetState(Om10Anim::eThrow);
                thrown = false;
                fling = false;
                started = false;
                bomb = boss.rubbleSystems[rubbleType].rubble_bombs.end();
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                F32 time = boss.model->Anim->Single->Time;
                if (!thrown && time >= 0.8f && time < 2.1f) {
                    CreateRubble(boss);
                }

                if (time >= 1.8f && time < 2.1f) {
                    StartFling();
                } else {
                    StopFling(boss);
                }

                if (boss.anim.GetState() == Om10Anim::eIdle) {
                    End(boss);
                    return false;
                }
                return true;
            }
            void End(Om10& boss)
            {
                if (bomb != boss.rubbleSystems[rubbleType].rubble_bombs.end()) {
                    bomb->value.deactivate();
                    boss.rubbleSystems[rubbleType].rubble_bombs.erase(bomb);
                }
            }
            void StopFling(Om10& boss)
            {
                if (!fling || !thrown) {
                    return;
                }

                fling = false;
                xVec3 target = boss.PredictTarget(boss.actionTarget, 2.0f);
                target = boss.PredictTarget(boss.actionTarget, boss.Pos().distance(target) / 45.0f);
                bomb->value.launch_at(target, 45.0f);
                bomb = boss.rubbleSystems[rubbleType].rubble_bombs.end();
            }
            void StartFling()
            {
                if (fling || !thrown) {
                    return;
                }

                fling = true;
                bomb->value.damage_enable(false);
                bomb->value.blur_begin();
            }
            void CreateRubble(Om10& boss)
            {
                thrown = true;
                boss.rubbleSystems[rubbleType].rubble_bombs.push_front();
                bomb = boss.rubbleSystems[rubbleType].rubble_bombs.begin();
                bomb->value.activate();
                bomb->value.track_bone(0x39, kThrowOffset);
                bomb->value.show();
            }
        };

        struct LaserStrafe : Om10::Action
        {
            xVec3 targetPos;
            xVec3 fireDir;
            F32 actionTimer;
            F32 fireTimer;
            S32 aimStartIndex;
            S32 aimEndIndex;
            F32 startDist;
            F32 speed;
            enum
            {
                EXTEND,
                AIM,
                FIRE,
                HIT,
                RETRACT
            } state;

            LaserStrafe(Om10& boss)
            {
                boss.get_parameter("BottomHeadStartIndex", &aimStartIndex, 3);
                aimStartIndex--;
                boss.get_parameter("BottomHeadEndIndex", &aimEndIndex, 4);
                boss.get_parameter("LaserStrafeStartDist", &startDist, 10.0f);
            }

            virtual U32 GetBodyPartsUsed() const
            {
                return 0x80;
            }
            virtual bool IsRunnable(const Om10& boss) const
            {
                return boss.get_target_ent() != ZPLAYER || !((zMrIncrediblePlayer*)ZPLAYER)->GetGrabbedObject();
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                if (state != RETRACT && boss.get_target_ent() == ZPLAYER &&
                    ((zMrIncrediblePlayer*)ZPLAYER)->GetGrabbedObject()) {
                    Retract(boss);
                }

                if (boss.anim.GetState() == Om10Anim::eStrafeHit &&
                    boss.anim.GetPrevState() != Om10Anim::eStrafeHit) {
                    boss.anim.ClearPrevState();
                    zThrowableSystemRemoveTarget(&boss.headPosition);
                    state = HIT;
                }

                switch (state) {
                case EXTEND:
                    if (boss.anim.GetState() == Om10Anim::eStrafeShoot) {
                        state = AIM;
                        zThrowableSystemAddTarget(&boss.headPosition, 0xFF, false);
                        xVec3 dir = { boss.get_target_dir_2d().x, 0.0f, boss.get_target_dir_2d().y };
                        xVec3AddScaled(targetPos, boss.Pos(), dir, startDist);
                    }
                    break;
                case AIM:
                {
                    bool aimed = true;
                    for (S32 i = aimStartIndex; i < aimEndIndex; i++) {
                        xVec3 direction;
                        xVec3Sub(direction, targetPos, boss.aimBones[i].bone_pos());
                        direction.safe_normalize(xVec3::m_UnitAxisZ);
                        boss.aimBones[i].aim(direction, dt);
                        if (aimed) {
                            aimed &= boss.aimBones[i].is_aimed(direction);
                        }
                    }

                    if (aimed) {
                        state = FIRE;
                        F32 laserSpeed = boss.laserBone[0].get_laser_speed();
                        F32 laserTravelTime = boss.get_target_dist() / laserSpeed;
                        xVec3 newTargetPos = boss.PredictTarget(boss.actionTarget, 1.0f + laserTravelTime);
                        xVec3Sub(fireDir, newTargetPos, targetPos);
                        speed = fireDir.normalize();
                        fireTimer = 0.0f;
                        actionTimer = 0.0f;
                    }
                    break;
                }
                case HIT:
                    if (boss.anim.GetState() == Om10Anim::eStrafeEnd) {
                        Retract(boss);
                    }
                    break;
                case FIRE:
                {
                    actionTimer += dt;
                    fireTimer -= dt;

                    xVec3 newTarget;
                    xVec3AddScaled(newTarget, targetPos, fireDir, actionTimer * speed);
                    for (S32 i = aimStartIndex; i < aimEndIndex; i++) {
                        boss.aimBones[i].aim_at(newTarget, HUGE);
                    }

                    if (fireTimer <= 0.0f) {
                        fireTimer += 0.05f;
                        boss.laserBone[0].fire(0.0f);
                    }

                    if (actionTimer >= 1.25f) {
                        Retract(boss);
                    }
                    break;
                }
                case RETRACT:
                    if (boss.anim.GetState() == Om10Anim::eIdle) {
                        return false;
                    }
                    break;
                }

                return true;
            }
            void Retract(Om10& boss)
            {
                if (state != HIT) {
                    zThrowableSystemRemoveTarget(&boss.headPosition);
                }
                state = RETRACT;
                boss.anim.SetState(Om10Anim::eStrafeEnd);
                for (S32 i = aimStartIndex; i < aimEndIndex; i++) {
                    boss.aimBones[i].auto_reset();
                }
            }
            virtual void Begin(Om10& boss)
            {
                state = EXTEND;
                boss.anim.SetState(Om10Anim::eStrafeStart);
            }
        };

        struct UberLaser : Om10::Action
        {
            xVec3 targetPos;

            virtual U32 GetBodyPartsUsed() const
            {
                return 0x40;
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                for (S32 i = 0; i < boss.aimBones.size(); i++) {
                    boss.aimBones[i].aim_at(targetPos, dt);
                }
                return boss.uberLaserBone[0].is_firing();
            }
            virtual void Begin(Om10& boss)
            {
                targetPos = boss.PredictTarget(boss.actionTarget, 0.4f);
                boss.uberLaserBone[0].fire();
            }
        };
#else
        struct Throw : Om10::Action
        {
            S32 rubbleType; // GUESSED NAME
            z::rubble_system::bomb_list::node_type* bomb; // GUESSED NAME
            bool started; // GUESSED NAME
            bool fling; // GUESSED NAME
            bool thrown; // GUESSED NAME
            bool targeted; // GUESSED NAME
            xVec3 target; // GUESSED NAME
            bomb_explode_cfg explode_cfg[3]; // GUESSED NAME

            Throw(Om10& boss)
            {
                for (S32 i = 0; i < 3; i++) {
                    explode_cfg[i].frag = NULL;
                    const char* name;
                    boss.get_parameter("ThrowExplodeShrapnel", i + 1, &name, "");
                    if (*name) {
                        explode_cfg[i].frag = (zShrapnelAsset*)xSTFindAsset(xStrHash(name));
                    }
                    explode_cfg[i].decal = NULL;
                    z::rubble_bomb::set_default_config(explode_cfg[i].bomb_config);
                    explode_cfg[i].explodecb = ExplodeCB;
                    explode_cfg[i].bomb_config = bomb_cfg[i];
                }
            }

            virtual bool IsRunnable(const Om10& boss, xEnt* target) const
            {
                xVec3 targetPos = boss.PredictTarget(target, 0.0f);
                xVec3 dir = targetPos - boss.Pos();
                dir.y = 0.0f;
                dir.safe_normalize(xVec3::m_UnitAxisY);
                if (dir.dot(boss.BaseMat()->at) < 0.8f) {
                    return false;
                }
                return true;
            }
            virtual U32 GetBodyPartsUsed() const
            {
                return 0x20;
            }
            virtual void Begin(Om10& boss)
            {
                rubbleType = boss.actionParam - 1;
                if (rubbleType == -1) {
                    rubbleType = xrand_RandomChoice(3);
                }
                boss.anim.SetState(Om10Anim::eThrow);
                thrown = false;
                fling = false;
                started = false;
                targeted = false;
                bomb = boss.rubbleSystems[rubbleType].rubble_bombs.end();
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                F32 time = boss.model->Anim->Single->Time;
                F32 predictTime = kThrowPredictTime[boss.curStage];
                F32 timeLeft = 2.1f - time;
                if (!targeted && timeLeft <= predictTime) {
                    target = boss.PredictTarget(boss.actionTarget, 1.0f + predictTime);
                    target.y += 1.5f;
                    targeted = true;
                }

                if (!thrown && time >= 0.8f && time < 2.1f) {
                    CreateRubble(boss);
                }

                if (time >= 1.8f && time < 2.1f) {
                    StartFling();
                } else {
                    StopFling(boss);
                }

                if (boss.anim.GetState() == Om10Anim::eIdle) {
                    End(boss);
                    return false;
                }
                return true;
            }
            void End(Om10& boss)
            {
                if (bomb != boss.rubbleSystems[rubbleType].rubble_bombs.end()) {
                    bomb->value.deactivate();
                    boss.rubbleSystems[rubbleType].rubble_bombs.erase(bomb);
                }
            }
            void StopFling(Om10& boss)
            {
                if (!fling || !thrown) {
                    return;
                }

                fling = false;
                xVec3 bonePos = boss.get_bone_world_position(0x38);
                bomb->value.launch_at(target, xVec3Dist(&bonePos, &target));
                bomb = boss.rubbleSystems[rubbleType].rubble_bombs.end();
            }
            void StartFling()
            {
                if (fling || !thrown) {
                    return;
                }

                fling = true;
                bomb->value.damage_enable(false);
                bomb->value.blur_begin();
            }
            void CreateRubble(Om10& boss)
            {
                thrown = true;
                boss.rubbleSystems[rubbleType].rubble_bombs.push_front();
                bomb = boss.rubbleSystems[rubbleType].rubble_bombs.begin();
#if IN_JUL19
                bomb->value.activate();
#else
                bomb_explode_cfg& cfg = explode_cfg[rubbleType];
                bomb->value.activate(&cfg.bomb_config, NULL, cfg.decal, cfg.explodecb, &cfg);
#endif
                bomb->value.track_bone(0x39, kThrowOffset);
                bomb->value.show();
            }
        };

        struct LaserStrafe : Om10::Action
        {
            xVec3 targetPos;
            xVec3 fireDir;
            F32 actionTimer;
            F32 fireTimer;
            S32 aimIndexX;
            F32 startDist;
            F32 speed;
            enum
            {
                EXTEND,
                AIM,
                FIRE,
                HIT,
                RETRACT
            } state;

            LaserStrafe(Om10& boss)
            {
                boss.get_parameter("BottomHeadRotateX", &aimIndexX, 3);
                aimIndexX--;
                boss.get_parameter("LaserStrafeStartDist", &startDist, 10.0f);
            }

            virtual U32 GetBodyPartsUsed() const
            {
                return 0x80;
            }
            virtual bool IsRunnable(const Om10& boss, xEnt* target) const
            {
                xVec3 delta;
                xVec3Sub(delta, boss.frame->mat.pos, target->frame->mat.pos);
                delta.y = 0.0f;
                if (delta.length2() > 14400.0f) {
                    return false;
                }

                if (boss.curStage == 1 || boss.curStage == 3) {
                    return true;
                }

                return !ZPLAYER->GetCarriedEntity() || boss.get_target_dist_2d() > 60.0f;
            }
            virtual void Begin(Om10& boss)
            {
                state = EXTEND;
                boss.anim.SetState(Om10Anim::eStrafeStart);
                boss.waitBeforeNextStage = false;
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                if (state != RETRACT && (!IsRunnable(boss, boss.actionTarget) || boss.nextAction == 4)) {
                    Retract(boss);
                }

                if (state != RETRACT && boss.anim.GetState() == Om10Anim::eStrafeHit &&
                    boss.anim.GetPrevState() != Om10Anim::eStrafeHit) {
                    boss.anim.ClearPrevState();
                    if (boss.waitBeforeNextStage) {
                        zThrowableSystemRemoveTarget(&boss.headPosition);
                        boss.waitBeforeNextStage = false;
                    }
                    state = HIT;
                }

                switch (state) {
                case EXTEND:
                    if (!boss.waitBeforeNextStage) {
                        xAnimSingle* single = boss.model->Anim->Single;
                        xAnimState* animState = single->State;
                        if (animState->Data->Duration - single->Time <= 0.15f &&
                            !strcmp(animState->Name, "OT_T_HeadExtend01")) {
                            zThrowableSystemAddTarget(&boss.headPosition, 0xFF, false);
                            boss.vulnerable = true;
                            boss.waitBeforeNextStage = true;
                        }
                    }

                    if (boss.anim.GetState() == Om10Anim::eStrafeShoot) {
                        state = AIM;
                        if (boss.actionTarget == ZPLAYER) {
                            xVec3 dir = { boss.get_target_dir_2d().x, 0.0f, boss.get_target_dir_2d().y };
                            xVec3AddScaled(targetPos, boss.Pos(), dir, startDist);
                        }
                    }
                    break;
                case AIM:
                {
                    xVec3 aimDir;
                    if (boss.actionTarget == ZPLAYER) {
                        xVec3Sub(aimDir, targetPos, boss.aimBones[aimIndexX].bone_pos());
                    } else {
                        xVec3Sub(aimDir, boss.actionTarget->frame->mat.pos, boss.aimBones[aimIndexX].bone_pos());
                        aimDir += boss.actionTarget->bound.sph.r;
                    }

                    boss.aimBones[aimIndexX].aim(aimDir, dt);
                    if (boss.aimBones[aimIndexX].is_aimed(aimDir)) {
                        state = FIRE;
                        if (boss.actionTarget == ZPLAYER) {
                            F32 laserSpeed = boss.laserBone[0].get_laser_speed();
                            xVec3 predicted =
                                boss.PredictTarget(boss.actionTarget, 0.4f + boss.get_target_dist_2d() / laserSpeed);
                            xVec3Sub(fireDir, predicted, targetPos);
                            speed = fireDir.normalize() / 0.4f;
                        }
                        fireTimer = 0.0f;
                        actionTimer = 0.0f;
                    }
                    break;
                }
                case HIT:
                    if (boss.anim.GetState() == Om10Anim::eStrafeEnd) {
                        Retract(boss);
                    }
                    break;
                case FIRE:
                {
                    actionTimer += dt;
                    fireTimer -= dt;

                    xVec3 aimPos;
                    if (boss.actionTarget == ZPLAYER) {
                        xVec3AddScaled(aimPos, targetPos, fireDir, actionTimer * speed);
                    } else {
                        F32 laserSpeed = boss.laserBone[0].get_laser_speed();
                        aimPos = boss.PredictTarget(boss.actionTarget, boss.get_target_dist_2d() / laserSpeed);
                    }

                    boss.aimBones[aimIndexX].aim_at(aimPos, HUGE);
                    boss.aimBones[boss.aimIndexY].aim_at(aimPos, HUGE);

                    if (fireTimer <= 0.0f) {
                        fireTimer += 0.1f;
                        boss.laserBone[0].fire(0.0f);
                    }

                    if (actionTimer >= 0.8f) {
                        Retract(boss);
                    }
                    break;
                }
                case RETRACT:
                    if (boss.vulnerable && boss.model->Anim->Single->Time >= 0.2f) {
                        boss.vulnerable = false;
                    } else if (boss.anim.GetState() == Om10Anim::eIdle) {
                        return false;
                    }
                    break;
                }

                return true;
            }
            void Retract(Om10& boss)
            {
                if (boss.waitBeforeNextStage) {
                    zThrowableSystemRemoveTarget(&boss.headPosition);
                    boss.waitBeforeNextStage = false;
                }
                state = RETRACT;
                boss.anim.SetState(Om10Anim::eStrafeEnd);
                boss.aimBones[aimIndexX].auto_reset();
            }
        };

        struct UberLaser : Om10::Action
        {
            xVec3 targetPos;
            S32 startAim; // GUESSED NAME
            S32 endAim; // GUESSED NAME
            bool aimed; // GUESSED NAME

            UberLaser(Om10& boss)
            {
                boss.get_parameter("TopHeadStartAim", &startAim, 1);
                startAim--;
                boss.get_parameter("TopHeadEndAim", &endAim, 2);
            }

            virtual U32 GetBodyPartsUsed() const
            {
                return 0x40;
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                if (aimed) {
                    bool firing = boss.uberLaserBone[0].is_firing();
                    if (!firing) {
                        for (S32 i = startAim; i < endAim; i++) {
                            boss.aimBones[i].auto_reset();
                        }
                    }
                    return firing;
                }

                aimed = true;
                for (S32 i = startAim; i < endAim; i++) {
                    F32 angle = boss.aimBones[i].aim_at(targetPos, dt);
                    aimed &= xfeq0(angle);
                }

                if (aimed) {
                    boss.uberLaserBone[0].fire();
                }
                return true;
            }
            virtual void Begin(Om10& boss)
            {
                aimed = false;
                targetPos = boss.PredictTarget(boss.actionTarget, 1.0f);

                xVec3 delta;
                xVec3Sub(delta, boss.get_target_pos(), targetPos);
                delta.y = 0.0f;
                xVec3 dir = { boss.get_target_dir_2d().x, 0.0f, boss.get_target_dir_2d().y };
                F32 dist = delta.dot(dir);
                if (dist < 1.5f) {
                    xVec3AddScaled(targetPos, dir, dist - 1.5f);
                }
                targetPos.y = 0.0f;
            }
        };
#endif

        struct Idle : Om10::Action
        {
            F32 idleTimer;

            virtual U32 GetBodyPartsUsed() const
            {
                return 0xFF;
            }
            virtual void Begin(Om10& boss)
            {
                idleTimer = 3.0f;
                boss.anim.SetState(Om10Anim::eIdle);
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                idleTimer -= dt;
                return idleTimer > 0.0f;
            }
        };

        struct Jump : Om10::Action
        {
            F32 actionTimer;
            F32 yawDelta;

            virtual U32 GetBodyPartsUsed() const
            {
                return 0xFF;
            }
            virtual void Begin(Om10& boss)
            {
                boss.anim.SetState(Om10Anim::eJumpStart);
                yawDelta = DEG2RAD(boss.jumpPointer->yaw - boss.currentPointer->yaw);
                xDangleClamp(yawDelta); // BUG: xDangleClamp result discarded
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                if (boss.anim.GetState() == Om10Anim::eJumpFly) {
                    if (boss.anim.GetPrevState() == Om10Anim::eJumpStart) {
                        actionTimer = 3.0f;
                        boss.anim.ClearPrevState();
                    }

                    if (actionTimer > 0.0f) {
                        F32 t = actionTimer / 3.0f;
                        xVec3 pos = boss.jumpPointer->loc * (1.0f - t) + boss.currentPointer->loc * t;
#if IN_JUL19
                        F32 yaw = DEG2RAD(boss.currentPointer->yaw) + yawDelta * t;
#else
                        F32 yaw = DEG2RAD(boss.currentPointer->yaw) + yawDelta * (1.0f - t);
#endif
                        xDangleClamp(yaw); // BUG: xDangleClamp result discarded
                        pos.y = 50.0f * (4.0f * (0.25f - (t - 0.5f) * (t - 0.5f)));
                        boss.Pos() = pos;
                        boss.SetYaw(yaw);
                    } else {
                        boss.Pos() = boss.jumpPointer->loc;
                        boss.SetYaw(DEG2RAD(boss.jumpPointer->yaw));
                        boss.anim.SetState(Om10Anim::eJumpLand);
                    }

                    actionTimer -= dt;
                } else if (boss.anim.GetState() == Om10Anim::eIdle) {
                    boss.currentPointer = boss.jumpPointer;
                    boss.jumpPointer = NULL;
                    boss.ResetArms();
                    return false;
                }

                return true;
            }
        };

        struct BellySmash : Om10::Action
        {
            bool smashed;

#if IN_JUL19
            virtual bool IsRunnable(const Om10&) const
#else
            virtual bool IsRunnable(const Om10&, xEnt*) const
#endif
            {
                return true;
            }
            virtual U32 GetBodyPartsUsed() const
            {
                return 0x80;
            }
            virtual void Begin(Om10& boss)
            {
                smashed = false;
                boss.anim.SetState(Om10Anim::eBellySmash);
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                F32 time = boss.model->Anim->Single->Time;
                if (!smashed && time >= 0.7f) {
                    DoSmashEffect(boss);
                    smashed = true;
                }
                return boss.anim.GetState() != Om10Anim::eIdle;
            }
            void DoSmashEffect(Om10& boss)
            {
                xMat4x3 mat = *boss.BaseMat();
#if IN_JUL19
                zIncrediSlamMgr::StartSlam(mat, 10.0f, 20, &zIncrediSlam::default_config, &boss, true);
#else
                zIncrediSlamMgr::StartSlam(mat, 10.0f, 20, &Om10::body_pound_config, &boss, true);
#endif

                xVec3 knockback = *xEntGetPos(ZPLAYER) - boss.Pos();
                F32 dist = knockback.safe_normalize(xVec3::m_UnitAxisX);
                if (dist < 10.0f) {
                    knockback *= 20.0f - dist;
                    knockback.y = 4.0f;
                    ZPLAYER->Damage(zCombatDamageInfo(&boss, 10, zHS_KNOCKBACK, zHT_GENERAL, knockback, boss.Pos(),
                                                      xVec3::m_Null));
                }
            }
        };

        struct Walk : Om10::Action
        {
            virtual U32 GetBodyPartsUsed() const
            {
                return 0xFF;
            }
            virtual void Begin(Om10& boss)
            {
                boss.anim.SetState(Om10Anim::eWalk);
            }
            virtual bool Update(Om10&, F32)
            {
                return true;
            }
        };

#if IN_JUL19
        struct GuardRemoteStage : Om10::Stage
        {
            struct GuardInfo
            {
                pointer_asset* pointer;
                zLift* liftInteraction;
                U8 guardingArmId;

                void Setup(U32 pointerId, U32 liftId, U8 armId)
                {
                    U32 size;
                    pointer = (pointer_asset*)xSTFindAsset(pointerId, &size);
                    liftInteraction = (zLift*)zSceneFindObject(liftId);
                    guardingArmId = armId;
                }
            };

            bool liftSuccess;
            U32 curSide : 1;
            GuardInfo* guardInfo;
            enum
            {
                eSideStart,
                eGuarding,
                eJumping
            } guardState;

            GuardRemoteStage(Om10&, GuardInfo* info)
            {
                guardInfo = info;
            }

            virtual void Begin(Om10& boss)
            {
                curSide = 0;
                guardState = eSideStart;
            }
            virtual bool HandleEvent(Om10& boss, xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget)
            {
                switch (toEvent) {
                case eEventJumpTo:
                    if (!toParamWidget) {
                        boss.armLiftInteraction = NULL;
                        liftSuccess = toParam[0] != 0.0f;
                        return true;
                    }
                    break;
                }
                return false;
            }
            virtual void StartAttack(Om10& boss) = 0;

            virtual bool Update(Om10& boss, F32 dt)
            {
                if (!boss.IsBusy() && !boss.IsArmAttacking()) {
                    if (guardState == eSideStart) {
                        StartArmGuardAction(boss);
                        guardState = eGuarding;
                    } else if (!boss.armLiftInteraction) {
                        if (liftSuccess) {
                            return false;
                        }
                        SwitchSides(boss);
                    } else if (!boss.ProcessEventAction(dt)) {
                        StartAttack(boss);
                    }
                }

                return true;
            }
            void SwitchSides(Om10& boss)
            {
                curSide = 1 - curSide;
                guardState = eSideStart;
                boss.JumpTo(guardInfo[curSide].pointer);
            }
            void StartArmGuardAction(Om10& boss)
            {
                boss.armLiftInteraction = guardInfo[curSide].liftInteraction;
                boss.arms[guardInfo[curSide].guardingArmId].StartAction(Om10Arm::eGuardRemote);
            }
        };

        struct Stage1 : GuardRemoteStage
        {
            pointer_asset* nextStagePointer;
            GuardInfo guardInfoStorage[2];

            Stage1(Om10& boss) : GuardRemoteStage(boss, guardInfoStorage)
            {
                U32 size;
                nextStagePointer = (pointer_asset*)xSTFindAsset(xStrHash("STAGE_2_POINT"), &size);
                guardInfoStorage[0].Setup(xStrHash("STAGE_1A_POINT"), xStrHash("LIFTPOS_STAGE_1A_LIFT"), 0);
                guardInfoStorage[1].Setup(xStrHash("STAGE_1B_POINT"), xStrHash("LIFTPOS_STAGE_1B_LIFT"), 0);
                stageEndScript = (zScript*)zSceneFindObject(xStrHash("STAGE1_END_SCRIPT"));
            }

            virtual void Begin(Om10& boss)
            {
                boss.SetStageHp(0);
                U32 size;
                boss.currentPointer = (pointer_asset*)xSTFindAsset(xStrHash("STAGE_1A_POINT"), &size);
                boss.senses.targetEnt = ZPLAYER;
                GuardRemoteStage::Begin(boss);
            }
            virtual void End(Om10& boss)
            {
                zEntEvent(stageEndScript, eEventRun);
            }
            virtual void StartAttack(Om10& boss)
            {
                F32 dist = boss.get_target_dist();
                if (dist < 10.0f) {
                    boss.SetNextAction(4);
                } else if (dist < 40.0f) {
                    boss.TryArmAttack(0xFF);
                } else {
                    S32 actions[] = { 1, 3 };
                    boss.ChooseRandomAction(actions, 2);
                }
            }
        };

        struct Stage2 : Om10::Stage
        {
            S32 maxHp;
            S32 prevHp;
            pointer_asset* nextStagePointer;
            F32 distractionTimer;
            F32 familyHealth;

            Stage2(Om10& boss)
            {
                U32 size;
                nextStagePointer = (pointer_asset*)xSTFindAsset(xStrHash("STAGE_3A_POINT"), &size);
                stageEndScript = (zScript*)zSceneFindObject(xStrHash("STAGE2_END_SCRIPT"));
                boss.get_parameter("Stage2MaxHp", &maxHp, 100);
            }

            virtual void Begin(Om10& boss)
            {
                boss.SetStageHp(maxHp);
                boss.senses.targetEnt = boss.incrediball;
                prevHp = boss.curHp;
                familyHealth = 1.0f;
                distractionTimer = 0.0f;
                ZPLAYER->pFamilyMeter->enable(true);
                ZPLAYER->pFamilyMeter->set_head(zHud::FamilyMeter::HEAD_DASH_VIOLET);
                ZPLAYER->pFamilyMeter->set_health(1.0f);
            }
            virtual void End(Om10& boss)
            {
                zEntEvent(stageEndScript, eEventRun);
                boss.JumpTo(nextStagePointer);
                ZPLAYER->pFamilyMeter->enable(false);
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                distractionTimer -= dt;
                if (distractionTimer < -1.0f) {
                    familyHealth -= 0.01f * dt;
                    if (familyHealth <= 0.0f) {
                        ZPLAYER->pFamilyMeter->set_health(0.0f);
                        boss.PlayerLosesStage();
                        return true;
                    }
                    ZPLAYER->pFamilyMeter->set_health(familyHealth);
                }

                if (!boss.IsBusy() && !boss.IsArmAttacking()) {
                    if (boss.curHp <= 0) {
                        return false;
                    }

                    if (boss.curHp < prevHp) {
                        distractionTimer = 5.0f;
                        prevHp = boss.curHp;
                    }

                    if (boss.ProcessEventAction(dt)) {
                        return true;
                    }

                    if (distractionTimer > 0.0f) {
                        DoPlayerAttack(boss);
                    } else {
                        DoIncrediballAttack(boss);
                    }
                }

                return true;
            }
            void DoPlayerAttack(Om10& boss)
            {
                boss.senses.targetEnt = ZPLAYER;
                F32 dist = boss.get_target_dist();
                if (dist < 10.0f) {
                    boss.SetNextAction(4);
                } else if (dist < 40.0f) {
                    boss.TryArmAttack(0xFF);
                } else {
                    S32 actions[] = { 1, 2, 3 };
                    boss.ChooseRandomAction(actions, 3);
                }
            }
            void DoIncrediballAttack(Om10& boss)
            {
                boss.senses.targetEnt = boss.incrediball;
                S32 actions[] = { 1, 2 };
                boss.ChooseRandomAction(actions, 2);
            }
        };

        struct Stage3 : GuardRemoteStage
        {
            pointer_asset* nextStagePointer;
            GuardInfo guardInfoStorage[2];

            Stage3(Om10& boss) : GuardRemoteStage(boss, guardInfoStorage)
            {
                U32 size;
                nextStagePointer = (pointer_asset*)xSTFindAsset(xStrHash("STAGE_CENTER_POINT"), &size);
                guardInfoStorage[0].Setup(xStrHash("STAGE_3A_POINT"), xStrHash("LIFTPOS_STAGE_3A_LIFT"), 1);
                guardInfoStorage[1].Setup(xStrHash("STAGE_3B_POINT"), xStrHash("LIFTPOS_STAGE_3B_LIFT"), 1);
                stageEndScript = (zScript*)zSceneFindObject(xStrHash("STAGE3_END_SCRIPT"));
            }

            virtual void Begin(Om10& boss)
            {
                boss.senses.targetEnt = ZPLAYER;
                boss.SetStageHp(0);
            }
            virtual void End(Om10& boss)
            {
                zEntEvent(stageEndScript, eEventRun);
                boss.JumpTo(nextStagePointer);
            }
            virtual void StartAttack(Om10& boss)
            {
                F32 dist = boss.get_target_dist();
                if (dist < 10.0f) {
                    boss.SetNextAction(4);
                } else if (dist < 40.0f) {
                    boss.TryArmAttack(0xFF);
                } else {
                    S32 actions[] = { 1, 2, 3 };
                    boss.ChooseRandomAction(actions, 3);
                }
            }
        };

        struct Stage4 : Om10::Stage
        {
            S32 maxHp;
            S32 prevHp;
            F32 distractionTimer;
            F32 familyHealth;

            Stage4(Om10& boss)
            {
                stageEndScript = (zScript*)zSceneFindObject(xStrHash("STAGE4_END_SCRIPT"));
                boss.get_parameter("Stage4MaxHp", &maxHp, 100);
            }

            virtual void Begin(Om10& boss)
            {
                boss.senses.targetEnt = boss.frozone;
                boss.SetStageHp(maxHp);
                prevHp = maxHp;
                familyHealth = 1.0f;
                distractionTimer = 0.0f;
                ZPLAYER->pFamilyMeter->enable(true);
                ZPLAYER->pFamilyMeter->set_head(zHud::FamilyMeter::HEAD_FROZONE);
                ZPLAYER->pFamilyMeter->set_health(1.0f);
            }
            virtual void End(Om10& boss)
            {
                ZPLAYER->pFamilyMeter->enable(false);
                zEntEvent(stageEndScript, eEventRun);
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                distractionTimer -= dt;
                if (distractionTimer < -1.0f) {
                    familyHealth -= 0.01f * dt;
                    if (familyHealth <= 0.0f) {
                        ZPLAYER->pFamilyMeter->set_health(0.0f);
                        boss.PlayerLosesStage();
                        return true;
                    }
                    ZPLAYER->pFamilyMeter->set_health(familyHealth);
                }

                if (!boss.IsBusy() && !boss.IsArmAttacking()) {
                    if (boss.curHp <= 0) {
                        return false;
                    }

                    if (boss.curHp < prevHp) {
                        distractionTimer = 5.0f;
                        prevHp = boss.curHp;
                    }

                    if (boss.ProcessEventAction(dt)) {
                        return true;
                    }

                    if (distractionTimer > 0.0f) {
                        DoPlayerAttack(boss);
                    } else {
                        DoFrozoneAttack(boss);
                    }
                }

                return true;
            }
            void DoPlayerAttack(Om10& boss)
            {
                boss.senses.targetEnt = ZPLAYER;
                if (boss.get_target_dist() < 40.0f) {
                    boss.TryArmAttack(Om10Arm::ePierce);
                } else {
                    S32 actions[] = { 1, 2, 3 };
                    boss.ChooseRandomAction(actions, 3);
                }
            }
            void DoFrozoneAttack(Om10& boss)
            {
                boss.senses.targetEnt = boss.frozone;
                S32 actions[] = { 1, 2 };
                boss.ChooseRandomAction(actions, 2);
            }
        };

        struct StageFinal : Om10::Stage
        {
            S32 maxHp;
            xSphere finalTarget;
            xSndGroupHandle MrIFireGroup;
            iSndHandle MrIFire;
            xSndGroupHandle EGirlFireGroup;
            iSndHandle EGirlResponse;
            xSndGroupHandle EGirlMissGroup;
            enum
            {
                eWaiting,
                eTargetting,
                eMrI,
                eElastigirl,
                eDeath
            } state;
            bool hit;
            F32 time;
            F32 period;
            F32 amplitude;
            F32 prevOffsetPitch;
            F32 prevOffsetYaw;

            StageFinal(Om10& boss)
            {
                boss.get_parameter("FinalTargetRadius", &finalTarget.r, 10.0f);
                MrIFireGroup = xSndMgrGetSoundGroup(xStrHash("MR_I_FIRE_GROUP"));
                EGirlFireGroup = xSndMgrGetSoundGroup(xStrHash("ELASTIGIRL_FIRE_GROUP"));
                EGirlMissGroup = xSndMgrGetSoundGroup(xStrHash("ELASTIGIRL_MISS_GROUP"));
                boss.get_parameter("TurretShakeAmplitude", &amplitude, 0.1f);
                boss.get_parameter("TurretShakePeriod", &period, 1.0f);
                stageEndScript = (zScript*)zSceneFindObject(xStrHash("STAGE5_END_SCRIPT"));
            }

            virtual void Begin(Om10& boss)
            {
                boss.SetStageHp(0);
                xVec3Copy(&finalTarget.center, &boss.headPosition);
                finalTarget.center.y += finalTarget.r;
                zReticle_NewActive(&finalTarget.center, finalTarget.r);
                state = eWaiting;
                time = 0.0f;
                prevOffsetPitch = 0.0f;
                prevOffsetYaw = 0.0f;
                boss.senses.targetEnt = boss.frozone;
                ZPLAYER->pFamilyMeter->enable(true);
                ZPLAYER->pFamilyMeter->set_head(zHud::FamilyMeter::HEAD_MRS_I);
                ZPLAYER->pFamilyMeter->set_health(1.0f);
            }
            virtual void End(Om10& boss)
            {
                ZPLAYER->pFamilyMeter->enable(false);
                zEntEvent(stageEndScript, eEventRun);
                zReticle_ActiveOff();
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                time += dt;
                if (time > 25.0f) {
                    ZPLAYER->pFamilyMeter->set_health(0.0f);
                    boss.PlayerLosesStage();
                    return true;
                }

                ZPLAYER->pFamilyMeter->set_health(time / 25.0f);

                if (!boss.IsBusy()) {
                    boss.SetNextAction(6);
                }

                xVec3Copy(&finalTarget.center, &boss.headPosition);
                finalTarget.center.y += finalTarget.r;
                zReticle_MoveActive(&finalTarget.center);

                zTurret* turret = ((zCommonPlayer*)ZPLAYER)->turret;
                if (turret) {
                    F32 dPitch = amplitude * isin(2.0f * M_PI * (time / period));
                    turret->pitch += dPitch - prevOffsetPitch;
                    prevOffsetPitch = dPitch;
                    F32 dYaw = amplitude * (icos(2.0f * M_PI * (time / period)) - 1.0f);
                    turret->yaw += dYaw - prevOffsetYaw;
                    prevOffsetYaw = dYaw;
                    turret->heatFraction = 1.0f;

                    if (state == eWaiting && (globals.pad0->on & (k_XPAD_A | k_XPAD_D))) {
                        xRay3 ray;
                        xVec3Copy(&ray.dir, &globals.cam->mat.at);
                        xVec3Copy(&ray.origin, &globals.cam->mat.pos);
                        ray.min_t = 0.0f;
                        ray.max_t = 20.0f + boss.get_target_dist();
                        hit = xRayHitsSphereFast(&ray, &finalTarget) != 0;
                        state = eTargetting;
                        MrIFire = xSndMgrPlay(MrIFireGroup, 0, NULL);
                    }
                }

                if (state == eTargetting) {
                    if (!xSndMgrIsPlaying(MrIFire)) {
                        xSndGroupHandle EGirlResponseGroup = hit ? EGirlFireGroup : EGirlMissGroup;
                        state = eMrI;
                        EGirlResponse = xSndMgrPlay(EGirlResponseGroup, 0, NULL);
                    }
                } else if (state == eMrI) {
                    if (!xSndMgrIsPlaying(EGirlResponse)) {
                        if (hit) {
                            return false;
                        }
                        state = eWaiting;
                    }
                }

                return true;
            }
            virtual void Reset(Om10&)
            {
                state = eWaiting;
            }
        };
#else
        struct GuardRemoteStage : Om10::Stage
        {
            struct GuardInfo
            {
                pointer_asset* pointer;
                zLift* liftInteraction;
                zScript* liftFailScript;
                U8 guardingArmId;

                void Setup(U32 pointerId, U32 liftId, U32 liftFailScriptId, U8 armId)
                {
                    U32 size;
                    pointer = (pointer_asset*)xSTFindAsset(pointerId, &size);
                    liftInteraction = (zLift*)zSceneFindObject(liftId);
                    liftFailScript = (zScript*)zSceneFindObject(liftFailScriptId);
                    guardingArmId = armId;
                }
            };

            bool liftSuccess;
            U8 curSide;
            F32 pulseTime;
            F32 iconTimer; // GUESSED NAME
            xVec3 iconPos; // GUESSED NAME
            xVec3 iconUp; // GUESSED NAME
            xVec3 iconRight; // GUESSED NAME
            GuardInfo* guardInfo;
            enum
            {
                eSideStart,
                eGuarding,
                eJumping
            } guardState;

            GuardRemoteStage(Om10&, GuardInfo* info)
            {
                guardInfo = info;
            }

            virtual void Begin(Om10& boss)
            {
                SetSide(boss, 0);
                guardState = eSideStart;
                liftSuccess = false;
                pulseTime = 0.0f;
                curHp = 1;
            }
            void SetSide(Om10& boss, S32 side)
            {
                curSide = side;
                xVec3Copy(&boss.noAttackZone.center, &guardInfo[curSide].liftInteraction->object->frame->mat.pos);
                boss.noAttackZone.r = 6.0f;
                xVec3Copy(&iconPos, &guardInfo[curSide].liftInteraction->object->frame->mat.pos);
                if (iconPos.x > 0.0f) {
                    iconPos.x -= 1.0f;
                } else {
                    iconPos.x += 1.0f;
                }
                iconTimer = 5.0f;
            }
            virtual void End(Om10& boss)
            {
                boss.noAttackZone.r = -1.0f;
            }
            virtual bool HandleEvent(Om10& boss, xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget)
            {
                switch (toEvent) {
                case eEventJumpTo:
                    if (!toParamWidget) {
                        boss.armLiftInteraction = NULL;
                        liftSuccess = toParam[0] != 0.0f;
                        return true;
                    }
                    break;
                }
                return false;
            }
            virtual void Render(Om10& boss)
            {
                if (boss.action == 5) {
                    return;
                }

                xMat4x3* view = (xMat4x3*)&globals.screen->icam->viewMatrix;
                xCam* cam = globals.cam->primary;
                if (!cam) {
                    return;
                }

                xVec3 viewPos;
                xMat4x3Toworld(&viewPos, view, &iconPos);
                F32 dist = MIN(viewPos.z, 100.0f);
                F32 size = 0.12f * dist;
                xVec3ScaleC(iconUp, cam->mat.up, size);
                xVec3ScaleC(iconRight, cam->mat.right, size / 2.0f);

                if (iconTimer > 0.0f) {
                    xMat3x3Euler((xMat3x3*)boss.iconModel->Mat, 2.0f * M_PI * pulseTime, M_PI_4, M_PI_2);
                    F32 scale = 0.25f * dist;
                    boss.iconModel->Scale.assign(scale);
                    xVec3AddScaled(((xMat4x3*)boss.iconModel->Mat)->pos, iconPos, cam->mat.up, 0.25f * scale + size);
                    boss.iconModel->Alpha = MIN(1.0f, iconTimer / 2.0f);
                    xModelBucket_Add(boss.iconModel);
                }
            }
            virtual void RenderExtra(Om10& boss)
            {
                if (boss.action == 5) {
                    return;
                }

                xIMLockContext context;
                xIMLock(context, XIM_TRISTRIP, 4);
                xColor color = { 0xFF, 0xFF, 0xFF, 0xFF };

                xVec3 v;
                xVec3 top;
                xVec3Add(top, iconPos, iconUp);
                xVec3Sub(v, top, iconRight);
                xIm3DHelperSetVertex(context, 0, v, 0.0f, 0.0f, color);
                xVec3Add(v, top, iconRight);
                xIm3DHelperSetVertex(context, 1, v, 0.5f, 0.0f, color);
                xVec3Sub(v, iconPos, iconRight);
                xIm3DHelperSetVertex(context, 2, v, 0.0f, 1.0f, color);
                xVec3Add(v, iconPos, iconRight);
                xIm3DHelperSetVertex(context, 3, v, 0.5f, 1.0f, color);

                U32 oldCull = xIm3DHelperSetRenderState(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
                U32 oldSrcBlend = xIm3DHelperSetRenderState(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
                U32 oldDestBlend = xIm3DHelperSetRenderState(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, boss.iconRaster);
                xIMRender(context, NULL);
                xIMUnlock(context);

                xIMLock(context, XIM_TRISTRIP, 4);
                S32 frame = pulseTime / 0.125f;
                if (frame >= 8) {
                    pulseTime -= 1.0f;
                    frame = 0;
                }
                F32 v0 = 0.125f * frame;
                F32 v1 = 0.125f + v0;

                bool bright = xFXHighDynamicRangeIsBright();
                xFXHighDynamicRangeBrighten(true);

                xVec3 bottom;
                xVec3AddScaled(top, iconPos, iconUp, 1.0f - v0);
                xVec3AddScaled(bottom, top, iconUp, -0.125f);
                xVec3Sub(v, top, iconRight);
                xIm3DHelperSetVertex(context, 0, v, 0.5f, v0, color);
                xVec3Add(v, top, iconRight);
                xIm3DHelperSetVertex(context, 1, v, 1.0f, v0, color);
                xVec3Sub(v, bottom, iconRight);
                xIm3DHelperSetVertex(context, 2, v, 0.5f, v1, color);
                xVec3Add(v, bottom, iconRight);
                xIm3DHelperSetVertex(context, 3, v, 1.0f, v1, color);
                xIMRender(context, NULL);
                xIMUnlock(context);

                xFXHighDynamicRangeBrighten(bright);
                xIm3DHelperRestoreRenderState(oldCull, rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
                xIm3DHelperRestoreRenderState(oldSrcBlend, rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
                xIm3DHelperRestoreRenderState(oldDestBlend, rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
            }
            virtual void UpdateUI(Om10& boss, F32 dt)
            {
                pulseTime += dt;
            }
            virtual void StartAttack(Om10& boss) = 0;

            virtual bool Update(Om10& boss, F32 dt)
            {
                if (boss.action != 5) {
                    iconTimer -= dt;
                }

                if (!boss.IsBusy()) {
                    if (guardState == eSideStart) {
                        StartArmGuardAction(boss);
                        guardState = eGuarding;
                    } else if (!boss.armLiftInteraction) {
                        if (liftSuccess) {
                            return false;
                        }
                        zEntEvent(guardInfo[curSide].liftFailScript, eEventRun);
                        SwitchSides(boss);
                    } else if (!boss.ProcessEventAction(dt)) {
                        StartAttack(boss);
                    }
                }

                return true;
            }
            void SwitchSides(Om10& boss)
            {
                SetSide(boss, 1 - curSide);
                guardState = eSideStart;
                boss.JumpTo(guardInfo[curSide].pointer);
                liftSuccess = false;
            }
            void StartArmGuardAction(Om10& boss)
            {
                boss.armLiftInteraction = guardInfo[curSide].liftInteraction;
                boss.arms[guardInfo[curSide].guardingArmId].StartAction(Om10Arm::eGuardRemote);
            }
        };

        struct Stage1 : GuardRemoteStage
        {
            pointer_asset* nextStagePointer;
            GuardInfo guardInfoStorage[2];

            Stage1(Om10& boss) : GuardRemoteStage(boss, guardInfoStorage)
            {
                U32 size;
                nextStagePointer = (pointer_asset*)xSTFindAsset(xStrHash("STAGE_2_POINT"), &size);
                guardInfoStorage[0].Setup(xStrHash("STAGE_1A_POINT"), xStrHash("LIFTPOS_STAGE_1A_01_LIFT"),
                                          xStrHash("LIFT_STAGE_1A_FAILURE_SCRIPT"), 0);
                guardInfoStorage[1].Setup(xStrHash("STAGE_1B_POINT"), xStrHash("LIFTPOS_STAGE_1B_01_LIFT"),
                                          xStrHash("LIFT_STAGE_1B_FAILURE_SCRIPT"), 0);
                stageEndScript = (zScript*)zSceneFindObject(xStrHash("STAGE1_END_SCRIPT"));
            }

            virtual void Begin(Om10& boss)
            {
                boss.SetStageHp(0);
                U32 size;
                boss.currentPointer = (pointer_asset*)xSTFindAsset(xStrHash("STAGE_1A_POINT"), &size);
                boss.actionTarget = ZPLAYER;
                GuardRemoteStage::Begin(boss);
            }
            virtual void End(Om10& boss)
            {
                GuardRemoteStage::End(boss);
                zEntEvent(stageEndScript, eEventRun);
                boss.stageDone = true;
            }
            virtual void StartAttack(Om10& boss)
            {
                F32 dist = boss.get_target_dist_2d();
                if (dist < 10.0f) {
                    boss.SetNextAction(ZPLAYER, 4);
                } else if (dist < 40.0f) {
                    if (!boss.IsArmAttacking() && boss.TryArmAttack(ZPLAYER, Om10Arm::eStomp) == 3) {
                        boss.TryAction(ZPLAYER, 1);
                    }
                } else {
                    S32 actions[] = { 1, 3 };
                    boss.TryRandomAction(ZPLAYER, actions, 2);
                }
            }
        };

        struct MultiTargetStage : Om10::Stage
        {
            S32 playerAttacks; // GUESSED NAME
            S32 damagedPlayerAttacks; // GUESSED NAME
            xEnt* otherTarget;
            S32 maxHp;
            S32 prevHp;
            pointer_asset* nextStagePointer;
            S32 otherAttacks; // GUESSED NAME
            S32 attackCount; // GUESSED NAME

            MultiTargetStage(xEnt* other, S32 numOtherAttacks, S32 numPlayerAttacks, S32 numDamagedPlayerAttacks)
            {
                playerAttacks = numPlayerAttacks;
                damagedPlayerAttacks = numDamagedPlayerAttacks;
                otherTarget = other;
                otherAttacks = numOtherAttacks;
            }

            virtual void Begin(Om10& boss)
            {
                boss.SetStageHp(maxHp);
                boss.senses.targetEnt = ZPLAYER;
                prevHp = curHp;
                attackCount = playerAttacks;
                ZPLAYER->pFamilyMeter->enable(true);
                ZPLAYER->pFamilyMeter->set_health(1.0f);
            }
            virtual void End(Om10& boss)
            {
                ZPLAYER->pFamilyMeter->enable(false);
                zEntEvent(stageEndScript, eEventRun);
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                if (zCombatGetFrom(otherTarget)->currentHitPoints <= 0) {
                    boss.PlayerLosesStage();
                    return true;
                }

                xVec3 delta;
                xVec3Sub(delta, boss.frame->mat.pos, ZPLAYER->frame->mat.pos);
                delta.y = 0.0f;
                F32 dist2 = delta.length2();

                if (boss.action != 4 && dist2 < 100.0f && curHp > 0) {
                    attackCount = 0;
                    boss.SetNextAction(ZPLAYER, 4);
                } else if (!boss.IsBusy()) {
                    if (curHp <= 0) {
                        return false;
                    }

                    if (attackCount <= -otherAttacks) {
                        attackCount = playerAttacks;
                    }

                    if (curHp < prevHp) {
                        attackCount = damagedPlayerAttacks;
                        prevHp = curHp;
                    }

                    if (boss.ProcessEventAction(dt)) {
                        return true;
                    }

                    if (attackCount > 0) {
                        DoPlayerAttack(boss, dist2);
                    } else {
                        DoOtherAttack(boss);
                    }
                }

                return true;
            }

            void DoOtherAttack(Om10& boss)
            {
                attackCount--;
                boss.TryAction(otherTarget, 1);
            }
            void DoPlayerAttack(Om10& boss, F32 dist2)
            {
                if (dist2 < 100.0f) {
                    attackCount--;
                    boss.SetNextAction(ZPLAYER, 4);
                } else if (dist2 < 1600.0f) {
                    if (!boss.IsArmAttacking()) {
                        attackCount--;
                        if (boss.TryArmAttack(ZPLAYER, Om10Arm::ePierce) == 3) {
                            boss.TryAction(ZPLAYER, 1);
                        }
                    }
                } else {
                    S32 actions[] = { 1, 2, 3 };
                    boss.TryRandomAction(ZPLAYER, actions, 3);
                }
            }
        };

        struct Stage2 : MultiTargetStage
        {
            Stage2(Om10& boss) : MultiTargetStage(boss.incrediball, 8, 1, 3)
            {
                U32 size;
                nextStagePointer = (pointer_asset*)xSTFindAsset(xStrHash("STAGE_3A_POINT"), &size);
                stageEndScript = (zScript*)zSceneFindObject(xStrHash("STAGE2_END_SCRIPT"));
                boss.get_parameter("Stage2MaxHp", &maxHp, 100);
            }

            virtual void Begin(Om10& boss)
            {
                MultiTargetStage::Begin(boss);
                ZPLAYER->pFamilyMeter->set_head(zHud::FamilyMeter::HEAD_DASH_VIOLET);
            }
            virtual void End(Om10& boss)
            {
                MultiTargetStage::End(boss);
                boss.stageDone = true;
            }
        };

        struct Stage3 : GuardRemoteStage
        {
            pointer_asset* nextStagePointer;
            GuardInfo guardInfoStorage[2];

            Stage3(Om10& boss) : GuardRemoteStage(boss, guardInfoStorage)
            {
                U32 size;
                nextStagePointer = (pointer_asset*)xSTFindAsset(xStrHash("STAGE_CENTER_POINT"), &size);
                guardInfoStorage[0].Setup(xStrHash("STAGE_3A_POINT"), xStrHash("LIFTPOS_STAGE_3A_01_LIFT"),
                                          xStrHash("LIFT_STAGE_3A_FAILURE_SCRIPT"), 0);
                guardInfoStorage[1].Setup(xStrHash("STAGE_3B_POINT"), xStrHash("LIFTPOS_STAGE_3B_01_LIFT"),
                                          xStrHash("LIFT_STAGE_3B_FAILURE_SCRIPT"), 0);
                stageEndScript = (zScript*)zSceneFindObject(xStrHash("STAGE3_END_SCRIPT"));
            }

            virtual void Begin(Om10& boss)
            {
                boss.senses.targetEnt = ZPLAYER;
                boss.SetStageHp(0);
                GuardRemoteStage::Begin(boss);
            }
            virtual void End(Om10& boss)
            {
                GuardRemoteStage::End(boss);
                zEntEvent(stageEndScript, eEventRun);
                boss.JumpTo(nextStagePointer);
                boss.stageDone = true;
            }
            virtual void StartAttack(Om10& boss)
            {
                F32 dist = boss.get_target_dist_2d();
                if (dist < 10.0f) {
                    boss.SetNextAction(ZPLAYER, 4);
                } else if (dist < 40.0f) {
                    if (!boss.IsArmAttacking() && boss.TryArmAttack(ZPLAYER, 0xFF) == 3) {
                        boss.TryAction(ZPLAYER, 1);
                    }
                } else {
                    S32 actions[] = { 1, 2, 3 };
                    boss.TryRandomAction(ZPLAYER, actions, 3);
                }
            }
        };

        struct Stage4 : MultiTargetStage
        {
            Stage4(Om10& boss) : MultiTargetStage(boss.frozone, 10, 2, 5)
            {
                stageEndScript = (zScript*)zSceneFindObject(xStrHash("STAGE4_END_SCRIPT"));
                boss.get_parameter("Stage4MaxHp", &maxHp, 100);
            }

            virtual void Begin(Om10& boss)
            {
                MultiTargetStage::Begin(boss);
                ZPLAYER->pFamilyMeter->set_head(zHud::FamilyMeter::HEAD_FROZONE);
            }
            virtual void End(Om10& boss)
            {
                MultiTargetStage::End(boss);
                boss.stageDone = true;
            }
        };

        struct Stage5 : Om10::Stage
        {
            S32 maxHp; // GUESSED NAME
            xSphere finalTarget; // GUESSED NAME
            xSndGroupHandle MrIFireGroup; // GUESSED NAME
            iSndHandle MrIFire; // GUESSED NAME
            xSndGroupHandle EGirlMissGroup; // GUESSED NAME
            xSndGroupHandle beepGroup; // GUESSED NAME
            enum
            {
                eWaiting,
                eTargetting,
                eMrI,
                eElastigirl
            } state; // GUESSED NAME
            bool hit; // GUESSED NAME
            F32 time; // GUESSED NAME
            F32 pullForceTimer; // GUESSED NAME
            F32 period; // GUESSED NAME
            F32 amplitude; // GUESSED NAME
            F32 offsetPitch; // GUESSED NAME
            F32 offsetYaw; // GUESSED NAME
            F32 prevOffsetPitch; // GUESSED NAME
            F32 prevOffsetYaw; // GUESSED NAME
            F32 pullForcePitch; // GUESSED NAME
            F32 pullForceYaw; // GUESSED NAME
            RwRaster* reticleRaster; // GUESSED NAME
            RwRaster* errorRaster; // GUESSED NAME
            xRumble::effectAsset rumbleAsset; // GUESSED NAME
            xRumble::effect rumble; // GUESSED NAME
            bool onTarget[4]; // GUESSED NAME
            S32 onTargetIndex; // GUESSED NAME
            xVec3 startPos; // GUESSED NAME

            Stage5(Om10& boss) : rumble(&rumbleAsset)
            {
                boss.get_parameter("FinalTargetRadius", &finalTarget.r, 10.0f);
                MrIFireGroup = xSndMgrGetSoundGroup(xStrHash("MR_I_FIRE_GROUP"));
                EGirlMissGroup = xSndMgrGetSoundGroup(xStrHash("ELASTIGIRL_MISS_GROUP"));
                stageEndScript = (zScript*)zSceneFindObject(xStrHash("STAGE5_END_SCRIPT"));
                reticleRaster = NULL;
                errorRaster = ((RwTexture*)xSTFindAsset(xStrHash("ui_in_crosshair_error")))->raster;
                beepGroup = xSndMgrGetSoundGroup(xStrHash("BEEP_GROUP"));
                memset(&rumbleAsset, 0, sizeof(rumbleAsset));
                rumbleAsset.priority = 0xFF;
                rumbleAsset.type = 0;
            }

            virtual void Begin(Om10& boss)
            {
                onTargetIndex = 0;
                memset(onTarget, 0, sizeof(onTarget));
                amplitude = 0.2f;
                boss.SetStageHp(0);
                state = eWaiting;
                time = 0.0f;
                pullForceTimer = M_PI;
                period = 0.0f;
                startPos = boss.frame->mat.pos;
                hit = false;
                boss.move_speed_multiply = 0.81666666f;
                boss.senses.targetEnt = ZPLAYER;
                ZPLAYER->pFamilyMeter->enable(true);
                ZPLAYER->pFamilyMeter->set_head(zHud::FamilyMeter::HEAD_MRS_I);
                ZPLAYER->pFamilyMeter->set_health(1.0f);
                xRumble::Manager::Get().Add(globals.pad0, &rumble);
            }
            virtual void End(Om10& boss)
            {
                ZPLAYER->pFamilyMeter->enable(false);
                ZPLAYER->pBossMeter->enable(false);
                zEntEvent(stageEndScript, eEventRun);
                zReticle_ActiveOff();
            }
            virtual bool Update(Om10& boss, F32 dt)
            {
                zTurret* turret = ((zCommonPlayer*)ZPLAYER)->turret;
                if (!turret) {
                    return true;
                }

                if (!reticleRaster) {
                    reticleRaster = turret->asset->targetTextureRaster;
                }

                if (state == eWaiting) {
                    state = eTargetting;
                    xVec3Copy(&finalTarget.center, &boss.headPosition);
                    finalTarget.center.y += finalTarget.r;
                    zReticle_NewActive(&finalTarget.center, finalTarget.r);
                }

                time += dt;
                if (time > 30.0f && !hit) {
                    boss.anim.SetState(Om10Anim::eIdle);
                    boss.action = -1;
                    boss.TryArmAttack(boss.elastigirl, Om10Arm::eStomp);
                    ZPLAYER->pFamilyMeter->set_health(0.0f);
                    zTurret_Dismount(turret);
                    boss.PlayerLosesStage();
                    return true;
                }

                ZPLAYER->pFamilyMeter->set_health(1.0f - time / 30.0f);

                if (!boss.IsBusy()) {
                    boss.SetNextAction(boss.actionTarget, 6);
                }

                xVec3Copy(&finalTarget.center, &boss.headPosition);
                finalTarget.center.y += finalTarget.r;

                if (!hit) {
                    if (pullForceTimer >= M_PI) {
                        F32 angle = 2.0f * M_PI * xrand_GenRandFloat();
                        offsetPitch = amplitude * icos(angle);
                        offsetYaw = amplitude * isin(angle);
                        period = xrand_RandomFloatRange(0.5f, 1.0f);
                        pullForceTimer = 0.0f;
                        prevOffsetYaw = 0.0f;
                        prevOffsetPitch = 0.0f;
                    }

                    pullForceTimer += M_PI * dt / period;
                    F32 c = icos(pullForceTimer);
                    F32 pull = 1.0f - c;
                    F32 pitch = pull * offsetPitch;
                    F32 yaw = pull * offsetYaw;
                    turret->pitch += pitch - prevOffsetPitch;
                    prevOffsetPitch = pitch;
                    turret->yaw += yaw - prevOffsetYaw;
                    prevOffsetYaw = yaw;
                    rumbleAsset.intensity = 0.35f * xabs(c);
                    if (rumbleAsset.intensity < 0.25f) {
                        rumbleAsset.intensity = 0.0f;
                    }
                }

                turret->heatFraction = 1.0f;

                if (state == eTargetting) {
                    zReticle_MoveActive(&finalTarget.center);

                    xRay3 ray;
                    xVec3Copy(&ray.dir, &globals.cam->mat.at);
                    xVec3Copy(&ray.origin, &globals.cam->mat.pos);
                    ray.min_t = 0.0f;
                    ray.max_t = 20.0f + boss.get_target_dist();
                    onTarget[onTargetIndex] = xRayHitsSphereFast(&ray, &finalTarget);
                    if (onTarget[onTargetIndex]) {
                        turret->asset->targetTextureRaster = reticleRaster;
                    } else {
                        turret->asset->targetTextureRaster = errorRaster;
                    }
                    onTargetIndex = (onTargetIndex + 1) % 4;

                    if (globals.pad0->pressed & (k_XPAD_A | k_XPAD_B | k_XPAD_C | k_XPAD_D)) {
                        rumbleAsset.intensity = 0.35f;
                        zReticle_ActiveOff();
                        state = eMrI;

                        S32 i;
                        for (i = 0; i < 4; i++) {
                            if (onTarget[i]) {
                                break;
                            }
                        }

                        if (i != 4) {
                            turret->asset->targetTextureRaster = reticleRaster;
                            hit = true;
                            pullForcePitch = 0.3f * turret->asset->yawSpeed;
                            pullForceYaw = 0.3f * turret->asset->pitchSpeed;
                            MrIFire = xSndMgrPlay(MrIFireGroup, 0, NULL);
                            turret->asset->yawSpeed = 0.0f;
                            turret->asset->pitchSpeed = 0.0f;
                        } else {
                            xSndMgrPlay(beepGroup, 0, NULL);
                            turret->asset->targetTextureRaster = NULL;
                            MrIFire = xSndMgrPlay(EGirlMissGroup, 0, NULL);
                        }
                    }
                } else if (state == eMrI) {
                    if (hit) {
                        xVec3 dir;
                        xVec3Sub(dir, finalTarget.center, globals.cam->mat.pos);
                        dir.normalize();

                        xVec3 flatDir = { dir.x, 0.0f, dir.z };
                        xVec3 camDir = { globals.cam->mat.at.x, 0.0f, globals.cam->mat.at.z };
                        flatDir.normalize();
                        camDir.normalize();
                        F32 angle = xacos(camDir.dot(flatDir));
                        if (globals.cam->mat.right.dot(dir) < 0.0f) {
                            angle = -angle;
                        }
                        turret->yaw += CLAMP(angle, -pullForcePitch * dt, pullForcePitch * dt);

                        xVec3 side;
                        xVec3Cross(side, dir, xVec3::m_UnitAxisY);
                        xVec3Copy(&camDir, &globals.cam->mat.at);
                        xVec3AddScaled(camDir, side, -camDir.dot(side));
                        camDir.normalize();
                        angle = xacos(camDir.dot(dir));
                        if (globals.cam->mat.up.dot(dir) > 0.0f) {
                            angle = -angle;
                        }
                        turret->pitch += CLAMP(angle, -pullForceYaw * dt, pullForceYaw * dt);
                    } else if (globals.pad0->pressed & (k_XPAD_A | k_XPAD_D)) {
                        xSndMgrPlay(beepGroup, 0, NULL);
                    }

                    if (!xSndMgrIsPlaying(MrIFire)) {
                        if (hit) {
                            rumbleAsset.intensity = 0.0f;
                            state = eElastigirl;
                        } else {
                            state = eTargetting;
                            zReticle_NewActive(&finalTarget.center, finalTarget.r);
                        }
                    }
                } else if (state == eElastigirl) {
                    if (boss.anim.GetState() == Om10Anim::eWalk) {
                        boss.anim.SetState(Om10Anim::eIdle);
                    }
                    return false;
                }

                return true;
            }
            virtual void Reset(Om10&)
            {
                state = eTargetting;
                zTurret* turret = ZPLAYER->GetTurret();
                if (reticleRaster) {
                    turret->asset->targetTextureRaster = reticleRaster;
                }
            }
        };
#endif
    } // namespace

#if !IN_JUL19
    zIncrediSlam::config Om10::body_pound_config;
#endif

    Om10::Om10()
    {
        add_behavior(&anim);
        add_behavior(&aimBones);
        add_behavior(&uberLaserBone);
        add_behavior(&laserBone);
    }

    void Om10::init_npc(xEntAsset* asset)
    {
#if !IN_JUL19
        common::init_npc(asset);
#endif
        for (S32 i = 0; i < 5; i++) {
            arms[i].Init(this, i);
        }
#if IN_JUL19
        common::init_npc(asset);
#endif
    }

    S32 Om10::operator()(xSweptSphere& sws)
    {
        S32 collided = 0;
#if IN_JUL19
        hitWeakpoint = false;
#endif

        xRay3 ray;
        xVec3Copy(&ray.origin, &sws.start);
        xVec3Sub(&ray.dir, &sws.end, &sws.start);
        ray.max_t = xVec3Length(&ray.dir);
        F32 one_len = 1.0f / MAX(ray.max_t, EPSILON);
        xVec3SMul(&ray.dir, &ray.dir, one_len);
        ray.flags = XRAY3_USE_MAX;
        if (!(ray.flags & XRAY3_USE_MIN)) {
            ray.flags |= XRAY3_USE_MIN;
            ray.min_t = 0.0f;
        }

        for (S32 i = 0; i < 5; i++) {
            xBox boundingBox = arms[i].CreateBoundingBox(sws.radius);
            xDrawSetColor(g_RED);
            if (xRayHitsBoxFast(&ray, &boundingBox)) {
                for (S32 j = 0; j < 4; j++) {
                    F32 testdist = sws.curdist;
                    xMat4x3 mat;
                    xMat4x3Mul(&mat, arms[i].Bones() + j, &frame->mat);
                    xDrawBox(&kLegBox, &mat);
                    if (xSweptSphereToOBB(&sws, &kLegBox, &mat)) {
                        if (sws.curdist < testdist) {
                            collided = 1;
                            sws.mptr = arms[i].model;
                            sws.oid = id;
                            sws.optr = this;
                        } else {
                            sws.curdist = testdist;
                        }
                    }
                }
            }
        }

#if IN_JUL19
        if (anim.GetState() == Om10Anim::eStrafeShoot) {
            F32 testdist = sws.curdist;
            xSphere sphere = { headPosition, weakpointRadius };
            if (xSweptSphereToSphere(&sws, &sphere)) {
                if (sws.curdist < testdist) {
                    collided = 1;
                    hitWeakpoint = true;
                    sws.mptr = model;
                    sws.oid = id;
                    sws.optr = this;
                } else {
                    sws.curdist = testdist;
                }
            }
        }
#endif

        return collided;
    }

    void Om10::setup()
    {
#if !IN_JUL19
        gOm10Defeated = false;
#endif
        common::setup();

#if !IN_JUL19
        sparks.setup();
        sparks.cfg.spark_min_life = 0.2f;
        sparks.cfg.spark_velocity = 40.0f;
        sparks.cfg.spark_gravity = 4.0f;
        sparks.cfg.spark_slow = 70.0f;
        sparks.cfg.spark_min_size = 0.1f;
        sparks.cfg.spark_max_size = 0.2f;
#endif

        commonFlags.not_throw_target = true;
        senses.updateVarsAlways = true;

        rubbleSystemConfig0.owner = this;
        rubbleSystemConfig1.owner = this;
        rubbleSystemConfig2.owner = this;
#if IN_JUL19
        rubbleSystems[0].setup(rubbleSystemConfig0);
        rubbleSystems[1].setup(rubbleSystemConfig1);
        rubbleSystems[2].setup(rubbleSystemConfig2);
#else
        rubbleSystems[0].setup(rubbleSystemConfig0, &bomb_shrap_cfg0, &chunk_shrap_cfg0);
        rubbleSystems[1].setup(rubbleSystemConfig1, &bomb_shrap_cfg1, &chunk_shrap_cfg1);
        rubbleSystems[2].setup(rubbleSystemConfig2, &bomb_shrap_cfg2, &chunk_shrap_cfg2);
#endif

#if !IN_JUL19
        incrediball = (common*)zSceneFindObject(xStrHash("INCREDIBALL_SPLINE_NPC"));
        frozone = (common*)zSceneFindObject(xStrHash("FROZONE_SPLINE_NPC"));
        elastigirl = (common*)zSceneFindObject(xStrHash("EGRL_REMOTE_SIMP"));
#endif

        SetupActionTable();
        SetupStageTable();
        zThrowableSystemAddAdditionalCollisionHandler(this);

#if IN_JUL19
        get_parameter("WeakpointRadius", &weakpointRadius, 3.0f);
#endif
        get_parameter("HeadPosition", &headPosition, xVec3::m_Null);
        xModelTagSetup(&headTag, model, &headPosition);

#if IN_JUL19
        config = z::uber_laser::default_config;
        config.charge_emit_time = 0.3f;
        config.charge_time = 0.3f;
        config.charge_config.master_lifetime = 0.3f;
        config.target_time = 0.2f;
        config.target_time_grow = 0.05f;
        config.explosion_size_multiplier = 0.4f;
        config.start_ring_velocity = 15.0f;
#endif
        for (S32 i = 0; i < uberLaserBone.size(); i++) {
#if IN_JUL19
            uberLaserBone[i].set_config(&config);
#else
            z::uber_laser::config& cfg = uberLaserBone[i].get_config();
            cfg.fire_config.points.approach_speed = 150.0f;
            cfg.charge_emit_time = 0.0f;
            cfg.charge_time = 0.0f;
            cfg.charge_config.master_lifetime = 0.0f;
            cfg.target_time = 0.7f;
            cfg.target_time_grow = 0.7f;
            cfg.target_max_size = 0.7f;
            cfg.target_grow = cfg.target_max_size / cfg.target_time_grow;
            cfg.explosion_size_multiplier = 1.0f;
            cfg.damage_sphere_multiplier = 0.85f;
            cfg.orb_size_multiplier = 1.28f;
            cfg.start_ring_velocity = 20.0f;
            cfg.explode_time = 0.2f;
            cfg.explode_grow_max_size = 3.0f;
            cfg.explode_grow = cfg.explode_grow_max_size / cfg.explode_time;
            cfg.explode_damage = 15;
            cfg.target_damage = 15;
            cfg.beam_damage = 5;
#endif
        }

#if IN_JUL19
        incrediball = (common*)zSceneFindObject(xStrHash("INCREDIBALL_SPLINE_NPC"));
        frozone = (common*)zSceneFindObject(xStrHash("FROZONE_SPLINE_NPC"));
        elastigirl = (common*)zSceneFindObject(xStrHash("ELASTIGIRL_NPC"));
#endif

        for (S32 i = 0; i < 5; i++) {
            arms[i].Setup();
        }

#if !IN_JUL19
        body_pound_config = Om10Arm::claw_pound_config;
        body_pound_config.center.enable = FALSE;
        body_pound_config.num_waves = 2;
        body_pound_config.waveParams.height = 3.0f;
        body_pound_config.waveParams.life = 0.5f;
        body_pound_config.waveParams.speed = 800.0f;
        body_pound_config.decal_size = 10.0f;

        RpAtomic* eye = (RpAtomic*)xSTFindAsset(xStrHash("omni_eye"));
        eyeModel[0] = xModelInstanceAlloc(eye, NULL, 0);
        eyeModel[0]->Pipe.Flags |= eBRIGHT;
        eyeModel[0]->Alpha = 0.999f;
        eyeModel[1] = xModelInstanceAlloc(eye, NULL, 0);
        eyeModel[1]->Pipe.Flags |= eBRIGHT;
        eyeModel[1]->Alpha = 0.999f;
        eyeBone[0] = 5;
        eyeBone[1] = 7;

        iconModel = xModelInstanceAlloc((RpAtomic*)xSTFindAsset(xStrHash("remote_syndrome")), NULL, 0);
        set_default_light_kit(iconModel);

        vulnerable = false;
        curStage = 0;
#endif
        reset();

#if !IN_JUL19
        headBound.SetupSphere((U32)this, lower_head_event_handler, 2.5f);

        get_parameter("BottomHeadRotateY", &aimIndexY, 4);
        aimIndexY--;

        iconRaster = ((RwTexture*)xSTFindAsset(xStrHash("UI_Remote_Cursor")))->raster;

        entShadow->flg_castOnOneDFF = 0;
        entShadow->flg_castOnAllDFF = 0;
#endif
    }

    void Om10::reset()
    {
        common::reset();
        ResetArms();
#if !IN_JUL19
        stagePauseTimer = 0.0f;
        if (curStage == 4) {
            zReticle_ActiveOff();
        }

        sparkTimer = 0.0f;
#endif
        curStage = 0;
#if !IN_JUL19
        stageDone = false;
#endif
        currentPointer = NULL;
        nextActionBodyPartsUsed = 0;
        actionBodyPartsUsed = 0;
        armAttackTimer = 0.0f;
        armLiftInteraction = NULL;
#if IN_JUL19
        hitWeakpoint = false;
#endif
        action = -1;
        actionParam = 0;
#if !IN_JUL19
        actionTarget = NULL;
#endif
        nextAction = -1;
#if !IN_JUL19
        nextActionTarget = NULL;
#endif
        nextActionParam = 0;
        eventActionId = -1;
#if !IN_JUL19
        vulnerable = false;

        if (waitBeforeNextStage) {
            zThrowableSystemRemoveTarget(&headPosition);
            waitBeforeNextStage = false;
        }
#endif

        rubbleSystems[0].reset();
        rubbleSystems[1].reset();
        rubbleSystems[2].reset();

        attackingArm = 5;
#if !IN_JUL19
        noAttackZone.r = -1.0f;
#endif

        zCamPlayer* player_cam = zCamGetDefault();
        F32 radius;
        get_parameter("CameraRadius", &radius, 20.0f);
#if IN_JUL19
        player_cam->set_secondary_target(*this, radius, 0.0f);
#else
        player_cam->set_secondary_target(*this, radius, -0.174f);
#endif

        ZPLAYER->pBossMeter->set_stage_count(5);
        ZPLAYER->pFamilyMeter->enable(false);

        stageTable[0]->Begin(*this);
#if !IN_JUL19
        headBound.Reset();
#endif
    }

#if IN_JUL19
    DECOMP_FORCEFLOAT(50.0f)
#endif

    void Om10::ResetArms()
    {
        for (S32 i = 0; i < 5; i++) {
            arms[i].Reset();
        }
    }

    void Om10::update_npc(F32 dt)
    {
#if !IN_JUL19
        if (sparkTimer > 0.0f) {
            sparkTimer -= dt;
            sparks.emit(dt);
        }

        zCamPlayer* player_cam = zCamGetDefault();
        zCamPlayer::rest_config cfg;
        player_cam->get_rest_default(cfg);
        cfg.pitch_offset = DEG2RAD(-5.0f);
        player_cam->set_rest(cfg, false, 0.1f);
#endif

        if (!xEntIsVisible(this)) {
            common::update_npc(dt);
            return;
        }

        for (S32 i = 0; i < 5; i++) {
            arms[i].Update(dt);
        }

        common::update_npc(dt);
        xModelTagEval(model, &headTag, &headPosition);
#if !IN_JUL19
        headBound.UpdatePos(headPosition);

        xVec3 dir;
        xVec3Sub(dir, ZPLAYER->frame->mat.pos, headPosition);
        dir.y = 0.0f;
        dir.normalize();
        xVec3AddScaled(headPosition, dir, 4.0f);
#endif
    }

    bool Om10::IsArmAttacking()
    {
        if (attackingArm == 5) {
            return false;
        }

        if (!arms[attackingArm].IsBusy()) {
            attackingArm = 5;
            return false;
        }

        return true;
    }

#if IN_JUL19
    void Om10::TryArmAttack(U8 action)
    {
        for (S32 i = 0; i < 5; i++) {
            if (!arms[i].locked) {
                if (!IsArmReserved(i)) {
                    bool attacking;
                    if (action == 0xFF) {
                        bool pierce = xrand_RandomChoice(2) != 0;
                        attacking = arms[i].TryAction(*this, pierce ? Om10Arm::ePierce : Om10Arm::eStomp, NULL);
                        if (!attacking) {
                            attacking = arms[i].TryAction(*this, pierce ? Om10Arm::eStomp : Om10Arm::ePierce, NULL);
                        }
                    } else {
                        attacking = arms[i].TryAction(*this, action, NULL);
                    }

                    if (attacking) {
                        armAttackTimer = 2.0f;
                        attackingArm = i;
                        return;
                    }
                }

                if (!arms[i].isStanding) {
                    arms[i].Stand();
                }
            }
        }
    }
#else
    S32 Om10::TryArmAttack(xEnt* target, U8 action)
    {
        xVec3& targetPos = target->frame->mat.pos;
        if (targetPos.distance(noAttackZone.center) < noAttackZone.r) {
            return 2;
        }

        S32 arm = FindClosestAvailableArm(targetPos);
        if (arm >= 5) {
            return 1;
        }

        S32 numStandingArms = 0;
        for (S32 i = 0; i < 5; i++) {
            if (arms[i].isStanding && !IsArmReserved(i)) {
                numStandingArms++;
            }
        }

        if (numStandingArms < 4) {
            return 1;
        }

        bool attacking;
        if (action == 0xFF) {
            bool pierce = xrand_RandomChoice(2) != 0;
            attacking = arms[arm].TryAction(*this, target, pierce ? Om10Arm::ePierce : Om10Arm::eStomp);
            if (!attacking) {
                attacking = arms[arm].TryAction(*this, target, pierce ? Om10Arm::eStomp : Om10Arm::ePierce);
            }
        } else {
            attacking = arms[arm].TryAction(*this, target, action);
        }

        if (!attacking) {
            return 3;
        }

        attackingArm = arm;
        return 0;
    }
#endif

    void Om10::SetupActionTable()
    {
        actionTable = new (eMemStaticType_0, 0) Action*[7];
        memset(actionTable, 0, 7 * sizeof(Action*));
#if IN_JUL19
        actionTable[3] = new (eMemStaticType_0, 0) Toss;
        actionTable[1] = new (eMemStaticType_0, 0) LaserStrafe(*this);
        actionTable[2] = new (eMemStaticType_0, 0) UberLaser;
#else
        actionTable[3] = new (eMemStaticType_0, 0) Throw(*this);
        actionTable[1] = new (eMemStaticType_0, 0) LaserStrafe(*this);
        actionTable[2] = new (eMemStaticType_0, 0) UberLaser(*this);
#endif
        actionTable[0] = new (eMemStaticType_0, 0) Idle;
        actionTable[5] = new (eMemStaticType_0, 0) Jump;
        actionTable[4] = new (eMemStaticType_0, 0) BellySmash;
        actionTable[6] = new (eMemStaticType_0, 0) Walk;
    }

#if IN_JUL19
    void Om10::ChooseRandomAction(const S32* actions, U32 count)
    {
        S32 action;
        do {
            action = actions[xrand_RandomChoice(count)];
        } while (actionTable[action] && !actionTable[action]->IsRunnable(*this));
        SetNextAction(action);
    }
#else
    bool Om10::TryRandomAction(xEnt* target, const S32* actions, U32 count)
    {
        return TryAction(target, actions[xrand_RandomChoice(count)]);
    }

    bool Om10::TryAction(xEnt* target, S32 action)
    {
        xVec3 targetPos = PredictTarget(target, 0.0f);
        if (targetPos.distance(noAttackZone.center) < noAttackZone.r) {
            return false;
        }

        bool runnable = actionTable[action]->IsRunnable(*this, target);
        if (runnable) {
            SetNextAction(target, action);
        }
        return runnable;
    }
#endif

    void Om10::BehaviorUpdate(F32 dt)
    {
#if IN_JUL19
        bool stillRunning = stageTable[curStage]->Update(*this, dt);
        if (!stillRunning || (gDebugPad && (gDebugPad->pressed & k_XPAD_RIGHT))) {
            NextStage();
        }

        if (action == -1 && nextAction != -1) {
            TryStartNextAction();
        }

        if (action != -1 && !actionTable[action]->Update(*this, dt)) {
            prevAction = action;
            action = -1;
            actionBodyPartsUsed = 0;
        }

        UpdateArmActions(dt);
#else
        xVec3 direction;
        xVec3Sub(direction, get_aim_pos(), aimBones[aimIndexY].bone_pos());
        direction.safe_normalize(xVec3::m_UnitAxisZ);
        aimBones[aimIndexY].aim(direction, dt);

        if (ZPLAYER->GetCombat()->currentHitPoints <= 0) {
            return;
        }

        stageTable[curStage]->UpdateUI(*this, dt);

        if (stagePauseTimer <= 0.0f) {
            bool stillRunning = stageDone || stageTable[curStage]->Update(*this, dt);
            if (!stillRunning) {
                NextStage();
            }

            if (action == -1 && nextAction != -1) {
                TryStartNextAction();
            }

            if (action != -1 && !actionTable[action]->Update(*this, dt)) {
                prevAction = action;
                action = -1;
                actionBodyPartsUsed = 0;
            }

            UpdateArmActions(dt);
        } else if (!globals.player.ControlOff) {
            stagePauseTimer -= dt;
        }
#endif
    }

    bool Om10::IsBusy() const
    {
        return action != -1 || nextAction != -1;
    }

#if IN_JUL19
    void Om10::SetNextAction(S32 action)
    {
        nextAction = action;
#else
    void Om10::SetNextAction(xEnt* target, S32 action)
    {
        nextAction = action;
        nextActionTarget = target;
#endif
        nextActionBodyPartsUsed = actionTable[nextAction]->GetBodyPartsUsed();
    }

    void Om10::TryStartNextAction()
    {
#if IN_JUL19
        if (!actionTable[nextAction]->IsRunnable(*this)) {
#else
        if (!actionTable[nextAction]->IsRunnable(*this, nextActionTarget)) {
#endif
            return;
        }

        for (S32 i = 0; i < 5; i++) {
            if (IsArmReserved(i) && !arms[i].isStanding) {
                return;
            }
        }

        action = nextAction;
#if IN_JUL19
        actionTarget = nextActionTarget;
#else
        senses.targetEnt = actionTarget = nextActionTarget;
#endif
        actionParam = nextActionParam;
        actionBodyPartsUsed = nextActionBodyPartsUsed;
        nextAction = -1;
        nextActionTarget = NULL;
        nextActionParam = 0;
        nextActionBodyPartsUsed = 0;
        actionTable[action]->Begin(*this);
    }

    void Om10::JumpTo(pointer_asset* pointer)
    {
        jumpPointer = pointer;
#if IN_JUL19
        SetNextAction(5);
#else
        SetNextAction(actionTarget, 5);
#endif
    }

    bool Om10::IsArmReserved(S32 arm) const
    {
        return ((actionBodyPartsUsed | nextActionBodyPartsUsed) & (1 << arm)) != 0;
    }

    bool Om10::IsArmInUse(S32 arm) const
    {
#if IN_JUL19
        return arms[arm].actionId && (actionBodyPartsUsed & (1 << arm));
#else
        return arms[arm].actionId || (actionBodyPartsUsed & (1 << arm));
#endif
    }

#if IN_JUL19
    bool Om10::TryArmAction(S32 arm, S32 action, xEnt* target)
#else
    bool Om10::TryArmAction(xEnt* target, S32 arm, S32 action)
#endif
    {
        if (IsArmInUse(arm)) {
            return false;
        }

        S32 numStandingArms = 0;
        for (S32 i = 0; i < 5; i++) {
#if IN_JUL19
            if (arms[i].isStanding && !IsArmInUse(arm)) { // BUG: tests arm, not i
#else
            if (arms[i].isStanding) {
#endif
                numStandingArms++;
            }
        }

        if (numStandingArms < 4) {
            return false;
        }

#if IN_JUL19
        return arms[arm].TryAction(*this, action, target);
#else
        return arms[arm].TryAction(*this, target, action);
#endif
    }

#if IN_JUL19
    void Om10::UpdateArmActions(F32 dt)
    {
        armAttackTimer -= dt;

        S32 numStandingArms = 0;
        for (S32 i = 0; i < 5; i++) {
            if (arms[i].isStanding && !IsArmReserved(i)) {
                numStandingArms++;
            }
        }

#else
    void Om10::UpdateArmActions(F32)
    {
#endif
        for (S32 i = 0; i < 5; i++) {
            if (!arms[i].locked && !arms[i].isStanding) {
                arms[i].Stand();
                return;
            }
        }
    }

#if IN_JUL19
    xVec3 Om10::PredictTarget(xEnt* target, F32 time)
    {
        if (!target) {
            target = get_target_ent();
        }

#else
    xVec3 Om10::PredictTarget(xEnt* target, F32 time) const
    {
#endif
        if (target == ZPLAYER) {
            xVec3 pos;
            ZPLAYER->Predict(&pos, time, 1.0f, true);
            return pos;
        }

#if IN_JUL19
        if (target->baseFlags & k_XBASE_IS_NPC) {
            return ((player*)get_target_ent())->predict(time);
        }
#else
        if (target->baseType == eBaseTypeNPC) {
            return ((player*)target)->predict(time);
        }
#endif

        return *xEntGetPos(target);
    }

    bool Om10::system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                            U32 to_param_widget_id)
    {
        if (curStage < 5 && stageTable[curStage]->HandleEvent(*this, from, to_event, to_param, to_param_widget)) {
            return true;
        }

        switch (to_event) {
#if IN_JUL19
        case eEventVisible:
        case eEventInvisible:
            break;
#else
        case eEventVisible:
            if (stageDone) {
                stageDone = false;
                if (curStage < 4) {
                    stagePauseTimer = 2.0f;
                }
                stageTable[curStage]->Begin(*this);
            }

            for (S32 i = 0; i < 5; i++) {
                arms[i].flags |= k_XENT_IS_VISIBLE;
            }

            for (S32 i = 0; i < 3; i++) {
                rubbleSystems[i].set_visible(true);
            }
            break;
        case eEventInvisible:
            for (S32 i = 0; i < 5; i++) {
                arms[i].flags &= (U8)~k_XENT_IS_VISIBLE;
            }

            if (curStage < 5) {
                for (S32 i = 0; i < 3; i++) {
                    rubbleSystems[i].set_visible(false);
                }
            }
            break;
#endif
        case eEventFire:
        {
#if IN_JUL19
            eventActionId = (S32)to_param[0];
#else
            S32 actionId = (S32)to_param[0];
            bool valid = actionId >= 0 && eventActionId <= 4; // BUG: tests eventActionId, not actionId
            if (!to_param_widget || !valid) {
                return true;
            }

            eventActionId = actionId;
#endif
            eventActionParam = (S32)to_param[1];
            eventTarget = (xEnt*)to_param_widget;
            return true;
        }
        case eEventJumpTo:
            if (to_param_widget) {
                pointer_asset* newPos = (pointer_asset*)to_param_widget;
#if IN_JUL19
                xMat3x3RotY((xMat3x3*)model->Mat, DEG2RAD(newPos->yaw));
                ((xMat4x3*)model->Mat)->pos = newPos->loc;
                TeleportTo(newPos);
#else
                if (to_param[0] > 0.0f) {
                    JumpTo(newPos);
                } else {
                    xMat3x3RotY((xMat3x3*)model->Mat, DEG2RAD(newPos->yaw));
                    ((xMat4x3*)model->Mat)->pos = newPos->loc;
                    TeleportTo(newPos);
                }
#endif
                return true;
            }
            break;
        }

        return common::system_event(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
    }

    bool Om10::ProcessEventAction(F32)
    {
        if (eventActionId == -1) {
            return false;
        }

        if (eventActionId <= 6) {
#if IN_JUL19
            SetNextAction(eventActionId);
            nextActionTarget = eventTarget;
#else
            SetNextAction(eventTarget, eventActionId);
#endif
            nextActionParam = eventActionParam;
            eventActionId = -1;
            return true;
        }

        if (eventActionId == 7 || eventActionId == 8) {
            U8 armActionId = eventActionId == 7 ? Om10Arm::eStomp : Om10Arm::ePierce;
#if IN_JUL19
            if (TryArmAction(eventActionParam, armActionId, eventTarget)) {
#else
            if (TryArmAction(eventTarget, eventActionParam, armActionId)) {
#endif
                eventActionId = -1;
                return true;
            }
            return false;
        }

        return false;
    }

    void Om10::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
    {
        common::before_anim_matrices(play, quat, tran, boneCount);
    }

    void Om10::render_npc()
    {
        if (!xEntIsVisible(this)) {
            return;
        }

        for (S32 i = 0; i < 5; i++) {
#if IN_JUL19
            if (curStage != 4 || i != 2) {
                arms[i].Render();
            }
#else
            arms[i].Render();
#endif
        }

#if !IN_JUL19
        xMat4x3Mul((xMat4x3*)eyeModel[0]->Mat, (xMat4x3*)model->Mat + eyeBone[0], (xMat4x3*)model->Mat);
        xModelBucket_Add(eyeModel[0]);

        xMat3x3 flip;
        flip.up.assign(0.0f, -1.0f, 0.0f);
        flip.right.assign(-1.0f, 0.0f, 0.0f);
        flip.at.assign(0.0f, 0.0f, 1.0f);
        xMat4x3Mul((xMat4x3*)eyeModel[1]->Mat, (xMat4x3*)model->Mat + eyeBone[1], (xMat4x3*)model->Mat);
        xMat3x3Mul((xMat3x3*)eyeModel[1]->Mat, &flip, (xMat3x3*)eyeModel[1]->Mat);
        xModelBucket_Add(eyeModel[1]);

        if (curStage < 5) {
            stageTable[curStage]->Render(*this);
        }
#endif

        common::render_npc();
    }

#if !IN_JUL19
    void Om10::render_extra()
    {
        if (!xEntIsVisible(this)) {
            return;
        }

        common::render_extra();
        if (curStage < 5) {
            stageTable[curStage]->RenderExtra(*this);
        }
    }
#endif

#if IN_JUL19
    void Om10::damage(const zCombatDamageInfo& damageInfo)
    {
        if (!valid_damage(damageInfo) || !hitWeakpoint) {
            return;
        }

        hitWeakpoint = false;
        anim.SetState(Om10Anim::eStrafeHit);

        curHp -= damageInfo.damage;
        if (curHp < 0) {
            curHp = 0;
        }

        if (maxHp > 0) {
            ZPLAYER->pBossMeter->set_health(maxHp > 0 ? (F32)curHp / (F32)maxHp : 0.0f);
        }
    }

    DECOMP_FORCEFLOAT(HUGE)
#else
    void Om10::damage(const zCombatDamageInfo&)
    {
    }

    void Om10::damage(F32 amount)
    {
        if (vulnerable && ZPLAYER->GetCombat()->currentHitPoints > 0) {
            zCombatDamageInfo* damageInfo = zCombatGetActiveDamageInfo();
            xVec3 dir;
            xVec3Sub(dir, headPosition, damageInfo->hitLocation);
            dir.y = 0.0f;
            dir.safe_normalize(xVec3::m_UnitAxisZ);
            sparks.reset(damageInfo->hitLocation, dir);
            sparkTimer = 0.3f;
            anim.SetState(Om10Anim::eStrafeHit);
            stats::add("Damage Delt", amount);

            curHp -= (S32)amount;
            if (curHp < 0) {
                curHp = 0;
            }

            if (maxHp > 0) {
                ZPLAYER->pBossMeter->set_health(maxHp > 0 ? (F32)curHp / (F32)maxHp : 0.0f);
            }
        }
    }
#endif

    void Om10::SetStageHp(S32 hp)
    {
        maxHp = hp;
        curHp = hp;
        ZPLAYER->pBossMeter->set_health(1.0f);
    }

    void Om10::SetupStageTable()
    {
        stageTable = new (eMemStaticType_0, 0) Stage*[5];
        stageTable[0] = new (eMemStaticType_0, 0) Stage1(*this);
        stageTable[1] = new (eMemStaticType_0, 0) Stage2(*this);
        stageTable[2] = new (eMemStaticType_0, 0) Stage3(*this);
        stageTable[3] = new (eMemStaticType_0, 0) Stage4(*this);
#if IN_JUL19
        stageTable[4] = new (eMemStaticType_0, 0) StageFinal(*this);
#else
        stageTable[4] = new (eMemStaticType_0, 0) Stage5(*this);
#endif
    }

    void Om10::NextStage()
    {
        stageTable[curStage]->End(*this);
        curStage++;
        ZPLAYER->pBossMeter->set_stage_completed(curStage);

#if !IN_JUL19
        if (stageDone) {
            return;
        }
#endif

        if (curStage < 5) {
            stageTable[curStage]->Begin(*this);
        } else {
            kill();
#if !IN_JUL19
            xEntShow(this);
            for (S32 i = 0; i < 3; i++) {
                rubbleSystems[i].set_visible(true);
            }
#endif
        }
    }

#if !IN_JUL19
    void Om10::kill(bool still_collide)
    {
        gOm10Defeated = true;
        for (S32 i = 0; i < 5; i++) {
            arms[i].flags &= (U8)~k_XENT_IS_VISIBLE;
            arms[i].Kill();
        }
        zCamGetDefault()->reset_secondary_target();
        zThrowableSystemClearAdditionalCollisionHandler();
        common::kill(still_collide);
    }
#endif

    void Om10::SetYaw(F32 yaw)
    {
        xMat3x3RotY(BaseMat(), yaw);
    }

    void Om10::TeleportTo(pointer_asset* pointer)
    {
        Pos() = pointer->loc;
        SetYaw(DEG2RAD(pointer->yaw));
        ResetArms();
        currentPointer = pointer;
    }

    void Om10::PlayerLosesStage()
    {
        ZPLAYER->Damage(zCombatDamageInfo(this, 10000, zHS_DEATHPLANE, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null,
                                          xVec3::m_Null));
    }

#if !IN_JUL19
    S32 Om10::FindClosestAvailableArm(const xVec3& pos) const
    {
        F32 closestDist2 = HUGE;
        S32 closest = 5;
        for (S32 i = 0; i < 5; i++) {
            if (!arms[i].locked && !IsArmReserved(i)) {
                F32 dist2 = arms[i].clawRestPos.distance2(pos);
                if (dist2 < closestDist2) {
                    closest = i;
                    closestDist2 = dist2;
                }
            }
        }
        return closest;
    }
#endif
} // namespace zNPC

#if !IN_JUL19
F32 zNPC::stagePauseTimer;
S32 zNPC::curHp;
bool zNPC::gOm10Defeated;
#endif
