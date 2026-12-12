#include "xCommon.h"
#include "zNPCBossOmnidroid.h"

#include "xCollideFast.h"
#include "xEvent.h"
#include "xFXHighDynamicRange.h"
#include "xGroup.h"
#include "xIM.h"
#include "xMath.h"
#include "xMath2.h"
#include "xMemory.h"
#include "xModelPipe.h"
#include "xMovePoint.h"
#include "xRand.h"
#include "xScrFx.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zCam.h"
#include "zCamPlayer.h"
#include "zCommonPlayer.h"
#include "zEntSimpleObj.h"
#include "zFire.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zHudBossMeter.h"
#include "zMain.h"
#include "zMrIncrediblePlayer.h"
#include "zOtherAsset.h"
#include "zParticleCustom.h"
#include "zPlayer.h"
#include "zReactiveAnimation.h"
#include "zRenderState.h"
#include "zScene.h"
#include "zSmashRing.h"
#include "zThrowableSystem.h"
#include "zUIIncredibles.h"

#include "decomp.h"

#include <string.h>

namespace
{
    struct impact_decal_config
    {
        F32 life;
        F32 pause_time;
        F32 size_x;
        F32 size_y;
        S32 blend_mode;
        const xDecal::curve_node* curve;
        S32 curve_size;
    };

    namespace tweak
    {
        xTWEAKABLE F32 scale[zNPCBossOmnidroid::MAX_VARIANT] = { 1.0f, 1.5f };
#if IN_JUL19
        xTWEAKABLE F32 max_health[zNPCBossOmnidroid::MAX_VARIANT] = { 100.0f, 100.0f };
#else
        xTWEAKABLE F32 max_health[zNPCBossOmnidroid::MAX_VARIANT] = { 525.0f, 525.0f };
#endif
        xTWEAKABLE bool use_simple_shadow[zNPCBossOmnidroid::MAX_VARIANT] = { false, true };
        xTWEAKABLE bool play_death_animation[zNPCBossOmnidroid::MAX_VARIANT] = { true, false };

        namespace lava
        {
            namespace burn
            {
#if IN_JUL19
                xTWEAKABLE zFire::property_set props = { 0.0f, 0.0f };
#else
                xTWEAKABLE zFire::property_set props = { 0.0f, 0.0f, (xSndGroupHandle)-1 };
#endif
            } // namespace burn
        } // namespace lava

        namespace collision
        {
            namespace body
            {
                xTWEAKABLE xVec3 offset = { 0.0f, 0.0f, 0.0f };
            } // namespace body

            namespace head
            {
#if IN_JUL19
                xTWEAKABLE xVec3 offset[2] = { { 0.0f, -0.2f, 0.0f }, { 0.0f, 0.2f, 0.0f } };
#else
                xTWEAKABLE xVec3 offset[2] = { { 0.0f, -0.7f, 0.0f }, { 0.0f, 0.6f, 0.0f } };
#endif
            } // namespace head

            namespace leg
            {
                xTWEAKABLE F32 segment_width[6] = { 0.44f, 0.4f, 0.37f, 0.34f, 0.32f, 0.3f };
                xTWEAKABLE F32 segment_height[6] = { 0.7f, 0.7f, 0.65f, 0.6f, 0.55f, 0.45f };
            } // namespace leg

            namespace claw
            {
                xTWEAKABLE xVec3 scale = { 0.07f, 0.15f, 1.5f };
                xTWEAKABLE xVec3 offset = { 0.0f, 0.09f, 0.0f };
                xTWEAKABLE xVec3 rotate[4] = {
                    { 0.0f, -M_PI_2, 0.0f },
                    { 0.0f, M_PI_2, 0.0f },
                    { 0.0f, -M_PI_2, 0.0f },
                    { 0.0f, -M_PI_2, 0.0f }
                };
            } // namespace claw
        } // namespace collision

        namespace heads
        {
            xTWEAKABLE xVec3 eye_offset = { 0.0f, 0.0f, 0.02f };
            xTWEAKABLE xVec3 eye_surface_offset = { 0.0f, 0.2f, 0.6f };
            xTWEAKABLE F32 target_dist_min[zNPCBossOmnidroid::MAX_VARIANT] = { 12.5f, 15.0f };
            xTWEAKABLE S32 eye_bone[2] = { 5, 7 };

            namespace flare
            {
                xTWEAKABLE xVec3 offset = { 0.0f, 0.23f, 0.8f };
            } // namespace flare

            struct
            {
                U32 type;
                F32 delay;
            } hit_explosion[2] = {
                { HASH_Omnidroid_Head_Hit_Top, 0.25f },
                { HASH_Omnidroid_Head_Hit_Bottom, 0.1f }
            };
        } // namespace heads

        namespace legs
        {
            xTWEAKABLE S32 first_bone[5] = { 8, 19, 30, 41, 52 };
            xTWEAKABLE xVec3 target_offset = { 0.0f, 0.0f, 0.0f };
        } // namespace legs

        namespace clawrangs
        {
#if IN_JUL19
            xTWEAKABLE xVec3 bone_offset = { 0.0f, 0.0f, 0.0f };
#endif
            xTWEAKABLE xVec3 damage_offset = { 0.0f, 0.0f, -0.1f };

#if IN_JUL19
            namespace blur
            {
                xModelBlur::config_data cfg = { 1, 1.5f, 2.0f, 2.0f, 2.0f, 0.3f, 0.15f, 0.0f, 32 };
            } // namespace blur
#else
            namespace blur_spin
            {
                xTWEAKABLE xVec3 offset = { 0.0f, 0.0f, 0.0f };
            } // namespace blur_spin

            namespace ribbon_center
            {
                xTWEAKABLE xVec3 offset = { 0.0f, 0.0f, 0.0f };
                xTWEAKABLE xFXRibbon::curve_node curve[3] = {
                    { 0.0f, { 0xFF, 0xFF, 0xFF, 0xFF }, 0.6f },
                    { 0.15f, { 0xFF, 0x32, 0x32, 0xC8 }, 0.3f },
                    { 1.0f, { 0x00, 0x00, 0x00, 0x00 }, 0.2f }
                };
                xFXRibbon::config_type cfg = { 0.5f, 2, 2, 0.5f, 5, curve, ARRAY_LENGTH(curve), NULL };
            } // namespace ribbon_center

            namespace ribbon_wake
            {
                xTWEAKABLE xVec3 offset = { 0.0f, 1.2f, 0.0f };
                xTWEAKABLE xFXRibbon::curve_node curve[3] = {
                    { 0.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.4f },
                    { 0.05f, { 0xFF, 0xFF, 0xFF, 0x64 }, 0.4f },
                    { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.6f }
                };
                xFXRibbon::config_type cfg = { 1.0f, 5, 6, 0.5f, 1, curve, ARRAY_LENGTH(curve), NULL };
            } // namespace ribbon_wake
#endif
        } // namespace clawrangs

        namespace rubble_chunk
        {
            xTWEAKABLE U32 shrap_models[3] = {
                HASH_prop_rock_throw_NI_b,
                HASH_prop_rock_throw_NI_c,
                HASH_prop_rock_throw_NI_d
            };

            xTWEAKABLE zShrapnelEmitterSphere::config_type shrap_cfg = {
                4, 8, 0.0f, 0.5f, 0.5235988f, M_PI_2, 7.0f, 9.0f, 0.3f, 0.5f, 0.0f, 2.0f * M_PI, 0.8f, 1.0f,
                { 1.0f, 1.0f, 1.0f, 1.0f }, 2.0f, 20.0f, 0.5f, 0.5f, 1000, 1, 0, shrap_models,
                ARRAY_LENGTH(shrap_models)
            };
        } // namespace rubble_chunk

#if IN_JUL19
        namespace rock_bomb
        {
            xTWEAKABLE F32 scale[zNPCBossOmnidroid::MAX_VARIANT] = { 1.25f, 1.875f };
        } // namespace rock_bomb
#endif

        namespace rubble_bomb
        {
#if !IN_JUL19
            xTWEAKABLE F32 scale[zNPCBossOmnidroid::MAX_VARIANT] = { 1.25f, 1.875f };
#endif
            xTWEAKABLE U32 shrap_models[3] = {
                HASH_prop_rock_throw_NI_b,
                HASH_prop_rock_throw_NI_c,
                HASH_prop_rock_throw_NI_d
            };

            xTWEAKABLE zShrapnelEmitterSphere::config_type shrap_cfg = {
                5, 10, 0.0f, 0.5f, 0.87266463f, M_PI_2, 12.0f, 16.0f, 0.4f, 0.6f, 0.0f, 2.0f * M_PI, 0.8f, 1.0f,
                { 1.0f, 1.0f, 1.0f, 1.0f }, 3.0f, 20.0f, 0.5f, 0.5f, 1000, 1, 0, shrap_models,
                ARRAY_LENGTH(shrap_models)
            };

            xTWEAKABLE U32 debris_models[2] = { HASH_omni_crater_grab_a, HASH_omni_crater_grab_b };

            zTransientModelEmitter::config_type debris_cfg = {
                96, 1, 0.5f, 50.0f, 0.05f, 0.5f, 0.0f, 0.75f, 1.0f, 0.8f, 1.0f, { 1.0f, 1.0f, 1.0f, 1.0f },
                debris_models, ARRAY_LENGTH(debris_models)
            };

            namespace grab
            {
                namespace shrapnel
                {
                    xTWEAKABLE zShrapnelEmitterSphere::config_type cfg = {
                        5, 10, 0.1f, 0.5f, 0.87266463f, 1.3962634f, 10.0f, 14.0f, 0.4f, 0.6f, 0.0f, 2.0f * M_PI, 0.8f,
                        1.0f, { 1.0f, 1.0f, 1.0f, 1.0f }, 3.0f, 20.0f, 0.5f, 0.5f, 1000, 1, 0, shrap_models,
                        ARRAY_LENGTH(shrap_models)
                    };
                } // namespace shrapnel
            } // namespace grab
        } // namespace rubble_bomb

        namespace impact_decal
        {
            xTWEAKABLE xDecal::curve_node curve0[3] = {
                { 0.0f, { 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 0.2f } },
                { 0.1f, { 0.5f, 0.5f, 0.5f, 0.8f, 1.0f, 1.0f } },
                { 1.0f, { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f } }
            };
            xTWEAKABLE xDecal::curve_node curve1[2] = {
                { 0.0f, { 1.0f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f } },
                { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } }
            };
            xTWEAKABLE impact_decal_config cfg[2] = {
                { 1.0f, 0.1f, 1.0f, 1.0f, xDecal::BLEND_MODE_BRIGHT, curve0, ARRAY_LENGTH(curve0) },
                { 0.5f, 0.0f, 1.0f, 1.0f, xDecal::BLEND_MODE_AVERAGE, curve1, ARRAY_LENGTH(curve1) }
            };
        } // namespace impact_decal

        namespace bolts
        {
            namespace decal_player
            {
                xTWEAKABLE xDecal::curve_node curve[3] = {
                    { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f } },
                    { 0.1f, { 1.0f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f } },
                    { 1.0f, { 0.0f, 0.0f, 0.0f, 0.0f, 0.6f, 0.6f } }
                };
            } // namespace decal_player

            namespace decal_env
            {
                xTWEAKABLE xDecal::curve_node curve[3] = {
                    { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f } },
                    { 0.1f, { 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 1.0f } },
                    { 1.0f, { 0.0f, 0.0f, 0.0f, 0.0f, 0.6f, 0.6f } }
                };
            } // namespace decal_env
        } // namespace bolts

        namespace state
        {
            namespace jump
            {
                xTWEAKABLE F32 min_dist[zNPCBossOmnidroid::MAX_VARIANT] = { 20.0f, 25.0f };
                xTWEAKABLE F32 away_dist[zNPCBossOmnidroid::MAX_VARIANT] = { 25.0f, 30.0f };
            } // namespace jump

            namespace dervish
            {
                namespace blur
                {
                    xTWEAKABLE F32 lifetime[zNPCBossOmnidroid::MAX_VARIANT] = { 0.03f, 0.015f };
                    xTWEAKABLE xModelBlur::config_data cfg[zNPCBossOmnidroid::MAX_VARIANT] = {
                        { 1, -1.0f, 1.5f, 1.5f, 1.5f, 0.3f, 0.1f, 0.0f, 32 },
                        { 1, 1.3f, 1.5f, 1.5f, 1.5f, 0.9f, 0.15f, 0.0f, 32 }
                    };
                } // namespace blur
            } // namespace dervish

            namespace ball
            {
                xTWEAKABLE xVec3 squeesh[zNPCBossOmnidroid::MAX_VARIANT] = {
                    { 2.3f, -2.4f, -1.0f },
                    { 3.3f, -3.6000001f, -1.5f }
                };

                namespace blur
                {
                    xTWEAKABLE F32 lifetime[zNPCBossOmnidroid::MAX_VARIANT] = { 0.1f, 0.0f };
                    xTWEAKABLE xModelBlur::config_data cfg[zNPCBossOmnidroid::MAX_VARIANT] = {
                        { 1, 2.4f, 1.5f, 1.5f, 1.5f, 0.4f, 0.4f, 0.0f, 32 },
                        { 1, 3.6000001f, 1.5f, 1.5f, 1.5f, 0.4f, 0.4f, 0.0f, 32 }
                    };
                } // namespace blur
            } // namespace ball

            namespace smash_rock
            {
                xTWEAKABLE xVec3 rock_offset = { 0.0f, 0.0f, -1.75f };

                namespace smash_ring
                {
                    xTWEAKABLE zSmashRingEmitter::config_type cfg = {
                        HASH_dust_particle, 10, 1.5f, 18.0f, 15.0f, 0.3f, 500.0f, 200.0f, 7.0f, 1.5f, 11,
                        { 0x64, 0x64, 0x64, 0xFF }, { 0xDC, 0xDC, 0xDC, 0xFF }
                    };
                } // namespace smash_ring

#if !IN_JUL19
                namespace bomb
                {
                    xTWEAKABLE z::rubble_bomb::config_type cfg[zNPCBossOmnidroid::MAX_VARIANT] = {
                        {
                            5.0f, 0.25f, 10,
                            { HASH_omni_smash_explode_air, HASH_omni_smash_explode_land, HASH_omni_bomb_wind_loop },
                            { 0.8f, 0.6f, 0.05f, 2.0f, 25.0f, false, true },
                            { 20, 25, 5.0f, 6.0f, 0.5f, 0.75f, 1.2f, 1.6f, 0.7f, 1.1f, 0.5f }
                        },
                        {
                            3.6666667f, 0.25f, 10,
                            { HASH_omni_smash_explode_air, HASH_omni_smash_explode_land, HASH_omni_bomb_wind_loop },
                            { 0.8f, 0.6f, 0.05f, 2.0f, 25.0f, false, true },
                            { 20, 25, 5.0f, 6.0f, 0.5f, 0.75f, 1.2f, 1.6f, 0.7f, 1.1f, 0.5f }
                        }
                    };
                } // namespace bomb
#endif

                namespace grab
                {
                    xTWEAKABLE struct
                    {
                        F32 t;
                        F32 value;
                    } shrap_rate_curve[5] = {
                        { 0.22f, 40.0f }, { 0.24f, 40.0f }, { 0.26f, 0.0f }, { 0.6f, 10.0f }, { 0.77f, 90.0f }
                    };
                    xTWEAKABLE struct
                    {
                        F32 t;
                        F32 value;
                    } debris_rate_curve[2] = { { 0.247f, 40.0f }, { 0.347f, 40.0f } };
                    xTWEAKABLE struct
                    {
                        F32 t;
                        F32 value;
                    } puff_rate_curve[2] = { { 0.22f, 20.0f }, { 0.74f, 20.0f } };
                    xTWEAKABLE struct
                    {
                        F32 t;
                        F32 value;
                    } trail_rate_curve[2] = { { 0.4f, 60.0f }, { 0.9f, 0.0f } };
                } // namespace grab
            } // namespace smash_rock

            namespace throw_rock
            {
                xTWEAKABLE xVec3 rock_offset = { 0.0f, 0.0f, -1.75f };

                namespace smash_ring
                {
                    xTWEAKABLE zSmashRingEmitter::config_type cfg = {
                        HASH_dust_particle, 10, 0.5f, 6.0f, 5.0f, 0.1f, 1000.0f, 50.0f, 3.0f, 1.0f, 11,
                        { 0x64, 0x64, 0x64, 0xFF }, { 0xDC, 0xDC, 0xDC, 0xFF }
                    };
                } // namespace smash_ring

#if !IN_JUL19
                namespace bomb
                {
                    xTWEAKABLE z::rubble_bomb::config_type cfg[zNPCBossOmnidroid::MAX_VARIANT] = {
                        {
                            2.0f, 0.15f, 8,
                            { HASH_omni_throw_explode_air, HASH_omni_throw_explode_land, HASH_omni_bomb_wind_loop },
                            { 0.6f, 0.3f, 0.05f, 1.0f, 15.0f, false, true },
                            { 15, 20, 3.0f, 4.0f, 0.5f, 0.75f, 1.1f, 1.5f, 0.7f, 1.1f, 0.5f }
                        },
                        {
                            1.3333334f, 0.15f, 8,
                            { HASH_omni_throw_explode_air, HASH_omni_throw_explode_land, HASH_omni_bomb_wind_loop },
                            { 0.6f, 0.3f, 0.05f, 1.0f, 15.0f, false, true },
                            { 15, 20, 3.0f, 4.0f, 0.5f, 0.75f, 1.1f, 1.5f, 0.7f, 1.1f, 0.5f }
                        }
                    };
                } // namespace bomb
#endif

                namespace grab
                {
                    xTWEAKABLE struct
                    {
                        F32 t;
                        F32 value;
                    } shrap_rate_curve[5] = {
                        { 0.22f, 40.0f }, { 0.24f, 40.0f }, { 0.26f, 0.0f }, { 0.6f, 10.0f }, { 0.77f, 90.0f }
                    };
                    xTWEAKABLE struct
                    {
                        F32 t;
                        F32 value;
                    } debris_rate_curve[2] = { { 0.309f, 40.0f }, { 0.409f, 40.0f } };
                    xTWEAKABLE struct
                    {
                        F32 t;
                        F32 value;
                    } puff_rate_curve[2] = { { 0.22f, 20.0f }, { 0.74f, 20.0f } };
                    xTWEAKABLE struct
                    {
                        F32 t;
                        F32 value;
                    } trail_rate_curve[2] = { { 0.2f, 60.0f }, { 0.7f, 0.0f } };
                } // namespace grab
            } // namespace throw_rock

            namespace boomerang
            {
                namespace blur
                {
                    xModelBlur::config_data cfg = { 1, -1.0f, 2.0f, 2.0f, 2.0f, 0.2f, 0.2f, 0.0f, 32 };
                } // namespace blur
            } // namespace boomerang

            namespace claw_swing
            {
                namespace blur
                {
                    xModelBlur::config_data cfg = { 1, -1.0f, 1.5f, 1.5f, 1.5f, 0.3f, 0.1f, 50.0f, 32 };
                } // namespace blur
            } // namespace claw_swing

            namespace beam
            {
                xTWEAKABLE F32 end_dist[zNPCBossOmnidroid::MAX_VARIANT] = { 25.0f, 37.5f };
                xTWEAKABLE F32 launch_radius[zNPCBossOmnidroid::MAX_VARIANT] = { 12.0f, 18.0f };
                xTWEAKABLE energy_system::config ensys_cfg = {
                    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 1.0f, -1.0f, 3.0f, 0.002f, 2.0f, 2.5f, 0.0f, 0.0f, 0.1f, 0.0f,
                    0.0f,
                    { 0.5f, 0.3f, 10.0f, 4.0f, 2.5f, 80.0f, 5.0f, 5.0f, 1.0f, 0.0f, 0.0f },
                    { 1.5f, 0.4f, 100.0f, 8.0f, 3.0f }
                };
            } // namespace beam

            namespace bolt
            {
                xTWEAKABLE xVec3 offset = { 0.0f, -0.2f, 0.0f };
            } // namespace bolt
        } // namespace state

        namespace rubble_system
        {
#if IN_JUL19
            xTWEAKABLE z::rubble_chunk_config type0[3] = {
                { HASH_prop_rock_throw_NI_b, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, "Melee Bot Splash" } },
                { HASH_prop_rock_throw_NI_c, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, "Melee Bot Splash" } },
                { HASH_prop_rock_throw_NI_d, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, "Melee Bot Splash" } }
            };

            xTWEAKABLE z::rubble_chunk_config type1[3] = {
                { HASH_prop_rock_throw_NI_b, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, "Melee Bot Splash" } },
                { HASH_prop_rock_throw_NI_c, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, "Melee Bot Splash" } },
                { HASH_prop_rock_throw_NI_d, 1.0f, 0.35f, { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, "Melee Bot Splash" } }
            };
#else
            xTWEAKABLE z::rubble_chunk_config type0[3] = {
                { HASH_prop_rock_throw_NI_b, 1.4f, 0.5f, 6, { 0.0f, 0.35f, 0.0f }, { 0.0f, 1.0f, 0.0f },
                  { 5, 10, 2.0f, 4.0f, 0.2f, 0.8f, 0.75f, 1.0f, 0.5f, 0.7f, 0.3f },
                  { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, 1.0f, "Melee Bot Splash", HASH_omni_chunk_bounce,
                    HASH_omni_chunk_roll_loop, 1.0f, 5.0f }
                },
                { HASH_prop_rock_throw_NI_c, 1.6f, 0.5f, 6, { 0.0f, 0.23f, 0.0f }, { 0.86603f, 0.5f, 0.0f },
                  { 5, 10, 2.0f, 4.0f, 0.2f, 0.8f, 0.75f, 1.0f, 0.5f, 0.7f, 0.3f },
                  { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, 1.0f, "Melee Bot Splash", HASH_omni_chunk_bounce,
                    HASH_omni_chunk_roll_loop, 1.0f, 5.0f }
                },
                { HASH_prop_rock_throw_NI_d, 1.4f, 0.5f, 6, { 0.0f, 0.3f, 0.0f }, { 0.0f, 0.0f, 1.0f },
                  { 5, 10, 2.0f, 4.0f, 0.2f, 0.8f, 0.75f, 1.0f, 0.5f, 0.7f, 0.3f },
                  { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, 1.0f, "Melee Bot Splash", HASH_omni_chunk_bounce,
                    HASH_omni_chunk_roll_loop, 1.0f, 5.0f }
                }
            };

            xTWEAKABLE z::rubble_chunk_config type1[3] = {
                { HASH_prop_rock_throw_NI_b, 1.4f, 0.5f, 6, { 0.0f, 0.35f, 0.0f }, { 0.0f, 1.0f, 0.0f },
                  { 5, 10, 2.0f, 4.0f, 0.2f, 0.8f, 0.75f, 1.0f, 0.5f, 0.7f, 0.3f },
                  { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, 1.0f, "Melee Bot Splash", HASH_omni_chunk_bounce,
                    HASH_omni_chunk_roll_loop, 1.0f, 5.0f }
                },
                { HASH_prop_rock_throw_NI_c, 1.6f, 0.5f, 6, { 0.0f, 0.23f, 0.0f }, { 0.86603f, 0.5f, 0.0f },
                  { 5, 10, 2.0f, 4.0f, 0.2f, 0.8f, 0.75f, 1.0f, 0.5f, 0.7f, 0.3f },
                  { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, 1.0f, "Melee Bot Splash", HASH_omni_chunk_bounce,
                    HASH_omni_chunk_roll_loop, 1.0f, 5.0f }
                },
                { HASH_prop_rock_throw_NI_d, 1.4f, 0.5f, 6, { 0.0f, 0.3f, 0.0f }, { 0.0f, 0.0f, 1.0f },
                  { 5, 10, 2.0f, 4.0f, 0.2f, 0.8f, 0.75f, 1.0f, 0.5f, 0.7f, 0.3f },
                  { 0.7f, 1.0f, 10.0f, 0.85f, 25.0f, 1.0f, "Melee Bot Splash", HASH_omni_chunk_bounce,
                    HASH_omni_chunk_roll_loop, 1.0f, 5.0f }
                }
            };
#endif
        } // namespace rubble_system
    } // namespace tweak
} // namespace

#if IN_JUL19
const S32 zNPCBossOmnidroid::max_phase[zNPCBossOmnidroid::MAX_VARIANT] = { 5, 7 };

const zNPCBossOmnidroid::action_choice_data zNPCBossOmnidroid::standard_action_choices[5] = {
    { ACTION_NEAR_BEATIT, 1.0f },
    { ACTION_BITCH_SLAP, 10.0f },
    { ACTION_STAB, 10.0f },
    { ACTION_SMASH_ROCK, 10.0f },
    { ACTION_INVALID, 0.0f }
};

static xTWEAKABLE S32 variant_phases[zNPCBossOmnidroid::MAX_VARIANT] = { 5, 7 };
#else
static xTWEAKABLE S32 variant_phases[zNPCBossOmnidroid::MAX_VARIANT] = { 6, 6 };
#endif

#if IN_JUL19
const zNPCBossOmnidroid::action_choice_data zNPCBossOmnidroid::phase_action_choices[2][8][10] = {
    {
        {
            { ACTION_JUMP_NEAR, 1.0f },
            { ACTION_JUMP_AWAY, 20.0f },
            { ACTION_BALL, 1.0f },
            { ACTION_BEAM, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_INTERMISSION, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_JUMP_NEAR, 1.0f },
            { ACTION_JUMP_AWAY, 20.0f },
            { ACTION_BALL, 1.0f },
            { ACTION_BEAM, 1.0f },
            { ACTION_BOLT, 1.0f },
            { ACTION_CLAW_SWING, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_INTERMISSION, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_JUMP_NEAR, 1.0f },
            { ACTION_JUMP_AWAY, 20.0f },
            { ACTION_BALL, 1.0f },
            { ACTION_BEAM, 1.0f },
            { ACTION_BOLT, 1.0f },
            { ACTION_CLAW_SWING, 1.0f },
            { ACTION_BOOMERANG, 1.0f },
            { ACTION_DERVISH, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_DEATH, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {

        },
        {

        }
    },
    {
        {
            { ACTION_JUMP_NEAR, 1.0f },
            { ACTION_JUMP_AWAY, 20.0f },
            { ACTION_BALL, 1.0f },
            { ACTION_BEAM, 1.0f },
            { ACTION_BOOMERANG, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_INTERMISSION, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_JUMP_NEAR, 1.0f },
            { ACTION_JUMP_AWAY, 20.0f },
            { ACTION_BALL, 1.0f },
            { ACTION_BEAM, 1.0f },
            { ACTION_BOOMERANG, 1.0f },
            { ACTION_CLAW_SWING, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_INTERMISSION, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_JUMP_NEAR, 1.0f },
            { ACTION_JUMP_AWAY, 20.0f },
            { ACTION_BALL, 1.0f },
            { ACTION_BEAM, 1.0f },
            { ACTION_BOLT, 1.0f },
            { ACTION_BOOMERANG, 1.0f },
            { ACTION_CLAW_SWING, 1.0f },
            { ACTION_DERVISH, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_INTERMISSION, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_JUMP_NEAR, 1.0f },
            { ACTION_JUMP_AWAY, 20.0f },
            { ACTION_BALL, 1.0f },
            { ACTION_BEAM, 1.0f },
            { ACTION_BOLT, 1.0f },
            { ACTION_BOOMERANG, 1.0f },
            { ACTION_CLAW_SWING, 1.0f },
            { ACTION_DERVISH, 1.0f },
            { ACTION_INVALID, 0.0f }
        },
        {
            { ACTION_DEATH, 1.0f },
            { ACTION_INVALID, 0.0f }
        }
    }
};

const zNPCBossOmnidroid::intermission_stage zNPCBossOmnidroid::intermission_sequence[2][3][10] = {
    {
        {
            { STATE_THROW_ROCK, 2.0f },
            { STATE_IDLE, 4.0f },
            { STATE_JUMP, 0.0f },
            { STATE_INVALID, 0.0f }
        },
        {
            { STATE_THROW_ROCK, 3.0f },
            { STATE_IDLE, 3.0f },
            { STATE_THROW_ROCK, 4.0f },
            { STATE_IDLE, 3.0f },
            { STATE_JUMP, 0.0f },
            { STATE_INVALID, 0.0f }
        },
        {

        }
    },
    {
        {
            { STATE_THROW_ROCK, 4.0f },
            { STATE_IDLE, 3.0f },
            { STATE_JUMP, 0.0f },
            { STATE_INVALID, 0.0f }
        },
        {
            { STATE_THROW_ROCK, 5.0f },
            { STATE_IDLE, 2.0f },
            { STATE_THROW_ROCK, 5.0f },
            { STATE_IDLE, 3.0f },
            { STATE_JUMP, 0.0f },
            { STATE_INVALID, 0.0f }
        },
        {
            { STATE_THROW_ROCK, 5.0f },
            { STATE_IDLE, 1.0f },
            { STATE_THROW_ROCK, 6.0f },
            { STATE_IDLE, 2.0f },
            { STATE_THROW_ROCK, 7.0f },
            { STATE_IDLE, 3.0f },
            { STATE_JUMP, 0.0f },
            { STATE_INVALID, 0.0f }
        }
    }
};
#else
const zNPCBossOmnidroid::action_choice_data zNPCBossOmnidroid::standard_action_choices[6] = {
    { ACTION_COOLDOWN, 1.0f, 0.0f, 0.0f, 0, 0.0f },
    { ACTION_NEAR_BEATIT, 1.0f, 0.0f, 0.0f, 0, 0.0f },
    { ACTION_BITCH_SLAP, 10.0f, 0.0f, 0.0f, 0, 0.0f },
    { ACTION_STAB, 10.0f, 0.0f, 0.0f, 0, 0.0f },
    { ACTION_SMASH_ROCK, 10.0f, 0.0f, 0.0f, 0, 0.4f },
    { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
};

const zNPCBossOmnidroid::action_choice_data zNPCBossOmnidroid::phase_action_choices[2][8][10] = {
    {
        {
            { ACTION_JUMP_NEAR, 1.0f, 0.0f, 0.0f, 0, 0.3f },
            { ACTION_JUMP_AWAY, 20.0f, 0.0f, 0.0f, 0, 0.9f },
            { ACTION_BALL, 1.0f, 0.0f, 0.0f, 1, 1.5f },
            { ACTION_BEAM, 1.0f, 0.0f, 0.0f, 1, 1.4f },
            { ACTION_BOLT, -1.0f, 5.0f, 0.0f, 0, 1.4f },
            { ACTION_BOOMERANG, -1.0f, 0.0f, 3.0f, 7, 0.0f },
            { ACTION_CLAW_SWING, -1.0f, 0.0f, 0.0f, 0, 0.8f },
            { ACTION_DERVISH, -1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_INTERMISSION, 1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_JUMP_NEAR, 1.0f, 0.0f, 0.0f, 0, 0.3f },
            { ACTION_JUMP_AWAY, 20.0f, 0.0f, 0.0f, 0, 0.9f },
            { ACTION_BALL, 1.0f, 0.0f, 0.0f, 2, 1.3f },
            { ACTION_BEAM, 1.0f, 0.0f, 0.0f, 2, 1.2f },
            { ACTION_BOLT, 1.0f, 4.0f, 2.0f, 0, 1.2f },
            { ACTION_BOOMERANG, -1.0f, 0.0f, 3.0f, 7, 0.0f },
            { ACTION_CLAW_SWING, 3.0f, 0.0f, 0.0f, 0, 0.7f },
            { ACTION_DERVISH, -1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_INTERMISSION, 1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_JUMP_NEAR, 1.0f, 0.0f, 0.0f, 0, 0.3f },
            { ACTION_JUMP_AWAY, 20.0f, 0.0f, 0.0f, 0, 0.9f },
            { ACTION_BALL, 1.0f, 0.0f, 0.0f, 3, 1.1f },
            { ACTION_BEAM, 1.0f, 0.0f, 0.0f, 3, 1.0f },
            { ACTION_BOLT, 1.0f, 5.0f, 3.0f, 0, 1.0f },
            { ACTION_BOOMERANG, -1.0f, 0.0f, 1.0f, 4, 0.0f },
            { ACTION_CLAW_SWING, 3.0f, 0.0f, 0.0f, 0, 0.6f },
            { ACTION_DERVISH, 1.0f, 7.0f, 0.0f, 0, 1.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_JUMP_NEAR, 1.0f, 0.0f, 0.0f, 0, 0.3f },
            { ACTION_JUMP_AWAY, 20.0f, 0.0f, 0.0f, 0, 0.9f },
            { ACTION_BALL, 1.0f, 0.0f, 0.0f, 3, 1.1f },
            { ACTION_BEAM, 1.0f, 0.0f, 0.0f, 3, 1.0f },
            { ACTION_BOLT, 1.0f, 5.0f, 3.0f, 0, 1.0f },
            { ACTION_BOOMERANG, -1.0f, 0.0f, 1.0f, 4, 0.0f },
            { ACTION_CLAW_SWING, 3.0f, 0.0f, 0.0f, 0, 0.6f },
            { ACTION_DERVISH, 1.0f, 7.0f, 0.0f, 0, 1.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_DEATH, 1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {

        }
    },
    {
        {
            { ACTION_JUMP_NEAR, 1.0f, 0.0f, 0.0f, 0, 0.25f },
            { ACTION_JUMP_AWAY, 20.0f, 0.0f, 0.0f, 0, 0.75f },
            { ACTION_BALL, 1.0f, 0.0f, 0.0f, 1, 1.4f },
            { ACTION_BEAM, 1.0f, 0.0f, 0.0f, 1, 1.3f },
            { ACTION_BOLT, -1.0f, 5.0f, 0.0f, 0, 1.3f },
            { ACTION_BOOMERANG, -1.0f, 0.0f, 1.0f, 4, 0.0f },
            { ACTION_CLAW_SWING, 3.0f, 0.0f, 0.0f, 0, 0.7f },
            { ACTION_DERVISH, -1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_INTERMISSION, 1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_JUMP_NEAR, 1.0f, 0.0f, 0.0f, 0, 0.25f },
            { ACTION_JUMP_AWAY, 20.0f, 0.0f, 0.0f, 0, 0.75f },
            { ACTION_BALL, 1.0f, 0.0f, 0.0f, 2, 1.2f },
            { ACTION_BEAM, 1.0f, 0.0f, 0.0f, 2, 1.1f },
            { ACTION_BOLT, 1.0f, 6.0f, 0.0f, 0, 1.1f },
            { ACTION_BOOMERANG, -1.0f, 0.0f, 2.0f, 5, 0.0f },
            { ACTION_CLAW_SWING, 3.0f, 0.0f, 0.0f, 0, 0.6f },
            { ACTION_DERVISH, -1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_INTERMISSION, 1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_JUMP_NEAR, 1.0f, 0.0f, 0.0f, 0, 0.25f },
            { ACTION_JUMP_AWAY, 20.0f, 0.0f, 0.0f, 0, 0.75f },
            { ACTION_BALL, 1.0f, 0.0f, 0.0f, 3, 1.0f },
            { ACTION_BEAM, 1.0f, 0.0f, 0.0f, 3, 0.9f },
            { ACTION_BOLT, 1.0f, 7.0f, 0.0f, 0, 0.9f },
            { ACTION_BOOMERANG, -1.0f, 0.0f, 3.0f, 6, 0.0f },
            { ACTION_CLAW_SWING, 3.0f, 0.0f, 0.0f, 0, 0.5f },
            { ACTION_DERVISH, 1.0f, 8.0f, 0.0f, 0, 0.9f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_INTERMISSION, 1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {
            { ACTION_DEATH, 1.0f, 0.0f, 0.0f, 0, 0.0f },
            { ACTION_INVALID, 0.0f, 0.0f, 0.0f, 0, 0.0f }
        },
        {

        }
    }
};

const zNPCBossOmnidroid::intermission_stage zNPCBossOmnidroid::intermission_sequence[2][3][10] = {
    {
        {
            { STATE_THROW_ROCK, 0.0f, 0.0f, 2 },
            { STATE_IDLE, 4.0f, 0.0f, 0 },
            { STATE_JUMP, 0.0f, 0.0f, 0 },
            { STATE_INVALID, 0.0f, 0.0f, 0 }
        },
        {
            { STATE_THROW_ROCK, 0.0f, 0.0f, 3 },
            { STATE_IDLE, 3.0f, 0.0f, 0 },
            { STATE_THROW_ROCK, 0.0f, 0.0f, 2 },
            { STATE_IDLE, 4.0f, 0.0f, 0 },
            { STATE_JUMP, 0.0f, 0.0f, 0 },
            { STATE_INVALID, 0.0f, 0.0f, 0 }
        },
        {
            { STATE_THROW_ROCK, 0.0f, 0.0f, 4 },
            { STATE_IDLE, 2.0f, 0.0f, 0 },
            { STATE_THROW_ROCK, 0.0f, 0.0f, 3 },
            { STATE_IDLE, 3.0f, 0.0f, 0 },
            { STATE_THROW_ROCK, 0.0f, 0.0f, 2 },
            { STATE_IDLE, 4.0f, 0.0f, 0 },
            { STATE_JUMP, 0.0f, 0.0f, 0 },
            { STATE_INVALID, 0.0f, 0.0f, 0 }
        }
    },
    {
        {
            { STATE_BOOMERANG, 0.0f, 1.0f, 3 },
            { STATE_THROW_ROCK, 0.0f, 0.0f, 2 },
            { STATE_IDLE, 4.0f, 0.0f, 0 },
            { STATE_JUMP, 0.0f, 0.0f, 0 },
            { STATE_INVALID, 0.0f, 0.0f, 0 }
        },
        {
            { STATE_BOOMERANG, 0.0f, 2.0f, 3 },
            { STATE_THROW_ROCK, 0.0f, 0.0f, 3 },
            { STATE_IDLE, 3.0f, 0.0f, 0 },
            { STATE_THROW_ROCK, 0.0f, 0.0f, 2 },
            { STATE_IDLE, 4.0f, 0.0f, 0 },
            { STATE_JUMP, 0.0f, 0.0f, 0 },
            { STATE_INVALID, 0.0f, 0.0f, 0 }
        },
        {
            { STATE_BOOMERANG, 0.0f, 3.0f, 3 },
            { STATE_THROW_ROCK, 0.0f, 0.0f, 4 },
            { STATE_IDLE, 2.0f, 0.0f, 0 },
            { STATE_THROW_ROCK, 0.0f, 0.0f, 3 },
            { STATE_IDLE, 3.0f, 0.0f, 0 },
            { STATE_THROW_ROCK, 0.0f, 0.0f, 2 },
            { STATE_IDLE, 4.0f, 0.0f, 0 },
            { STATE_JUMP, 0.0f, 0.0f, 0 },
            { STATE_INVALID, 0.0f, 0.0f, 0 }
        }
    }
};
#endif

namespace
{
#if !IN_JUL19
    xTWEAKABLE F32 historical_probabilities[zNPCBossOmnidroid::MAX_ACTION][8] = {
        { -HUGE },
        { -HUGE },
        { -HUGE },
        { -HUGE },
        { 0.0f, 0.33f, 0.5f, -HUGE },
        { 0.0f, 0.33f, 0.5f, -HUGE },
        { 0.0f, 0.33f, 0.5f, -HUGE },
        { -HUGE },
        { -HUGE },
        { 0.0f, 0.33f, 0.5f, -HUGE },
        { 0.0f, 0.33f, 0.5f, -HUGE },
        { 0.0f, 0.25f, 0.33f, 0.5f, -HUGE },
        { -HUGE },
        { -HUGE },
        { -HUGE },
        { 1.0f, 1.0f, -1.0f, -HUGE },
        { -HUGE },
        { -HUGE },
        { -HUGE },
        { -HUGE }
    };

    xTWEAKABLE U32 always_hidden_entities[21] = {
        HASH_leaves_groundcover_ni01, HASH_leaves_groundcover_ni02, HASH_leaves_groundcover_ni04,
        HASH_leaves_groundcover_ni05, HASH_leaves_groundcover_ni06, HASH_leaves_groundcover_ni07,
        HASH_leaves_groundcover_ni08, HASH_leaves_groundcover_ni09, HASH_rock_cluster_small_ni01,
        HASH_rock_cluster_small_ni04, HASH_rock_cluster_small_ni05, HASH_rock_cluster_small_ni06,
        HASH_rock_cluster_small_ni07, HASH_rock_cluster_small_ni09, HASH_rock_cluster_small_ni010,
        HASH_rock_cluster_small_ni011, HASH_rock_cluster_small_ni012, HASH_plant_medium_NI017,
        HASH_leaves_groundcover_ni03, HASH_plant_medium_bush_low_ni_23, HASH_plant_medium_bush_low_ni_24
    };

    U32 randomly_hidden_entities[139] = {
        HASH_leaves_groundcover_ni010, HASH_leaves_groundcover_ni011, HASH_leaves_groundcover_ni012,
        HASH_leaves_groundcover_ni014, HASH_leaves_groundcover_ni015, HASH_leaves_groundcover_ni016,
        HASH_leaves_groundcover_ni017, HASH_leaves_groundcover_ni018, HASH_leaves_groundcover_ni021,
        HASH_leaves_groundcover_ni022, HASH_leaves_groundcover_ni023, HASH_leaves_groundcover_ni024,
        HASH_leaves_groundcover_ni025, HASH_leaves_groundcover_ni026, HASH_leaves_groundcover_ni028,
        HASH_leaves_groundcover_ni029, HASH_leaves_groundcover_ni030, HASH_leaves_groundcover_ni031,
        HASH_leaves_groundcover_ni032, HASH_leaves_groundcover_ni033, HASH_leaves_groundcover_ni034,
        HASH_leaves_groundcover_ni035, HASH_leaves_groundcover_ni036, HASH_leaves_groundcover_ni037,
        HASH_leaves_groundcover_ni038, HASH_leaves_groundcover_ni039, HASH_leaves_groundcover_ni040,
        HASH_leaves_groundcover_ni041, HASH_leaves_groundcover_ni042, HASH_leaves_groundcover_ni043,
        HASH_leaves_groundcover_ni044, HASH_leaves_groundcover_ni045, HASH_leaves_groundcover_ni046,
        HASH_leaves_groundcover_ni047, HASH_leaves_groundcover_ni048, HASH_leaves_groundcover_ni049,
        HASH_leaves_groundcover_ni050, HASH_leaves_groundcover_ni051, HASH_leaves_groundcover_ni052,
        HASH_leaves_groundcover_ni053, HASH_leaves_groundcover_ni054, HASH_leaves_groundcover_ni055,
        HASH_leaves_groundcover_ni056, HASH_leaves_groundcover_ni057, HASH_leaves_groundcover_ni058,
        HASH_leaves_groundcover_ni059, HASH_leaves_groundcover_ni060, HASH_leaves_groundcover_ni061,
        HASH_leaves_groundcover_ni062, HASH_leaves_groundcover_ni063, HASH_leaves_groundcover_ni064,
        HASH_leaves_groundcover_ni065, HASH_leaves_groundcover_ni066, HASH_leaves_groundcover_ni067,
        HASH_leaves_groundcover_ni068, HASH_leaves_groundcover_ni069, HASH_leaves_groundcover_ni070,
        HASH_leaves_groundcover_ni071, HASH_leaves_groundcover_ni072, HASH_leaves_groundcover_ni073,
        HASH_leaves_groundcover_ni074, HASH_leaves_groundcover_ni075, HASH_leaves_groundcover_ni076,
        HASH_leaves_groundcover_ni077, HASH_leaves_groundcover_ni078, HASH_leaves_groundcover_ni079,
        HASH_leaves_groundcover_ni080, HASH_leaves_groundcover_ni081, HASH_leaves_groundcover_ni082,
        HASH_leaves_groundcover_ni083, HASH_leaves_groundcover_ni084, HASH_leaves_groundcover_ni085,
        HASH_leaves_groundcover_ni086, HASH_leaves_groundcover_ni087, HASH_leaves_groundcover_ni088,
        HASH_leaves_groundcover_ni089, HASH_leaves_groundcover_ni090, HASH_leaves_groundcover_ni091,
        HASH_leaves_groundcover_ni092, HASH_leaves_groundcover_ni093, HASH_leaves_groundcover_ni094,
        HASH_leaves_groundcover_ni095, HASH_leaves_groundcover_ni096, HASH_leaves_groundcover_ni097,
        HASH_leaves_groundcover_ni098, HASH_leaves_groundcover_ni099, HASH_leaves_groundcover_ni0100,
        HASH_leaves_groundcover_ni0101, HASH_leaves_groundcover_ni0102, HASH_leaves_groundcover_ni0103,
        HASH_leaves_groundcover_ni0104, HASH_leaves_groundcover_ni0105, HASH_leaves_groundcover_ni0106,
        HASH_leaves_groundcover_ni0107, HASH_leaves_groundcover_ni0108, HASH_leaves_groundcover_ni0109,
        HASH_leaves_groundcover_ni0110, HASH_leaves_groundcover_ni0111, HASH_leaves_groundcover_ni0112,
        HASH_leaves_groundcover_ni0113, HASH_leaves_groundcover_ni0114, HASH_leaves_groundcover_ni0115,
        HASH_leaves_groundcover_ni0116, HASH_leaves_groundcover_ni0117, HASH_leaves_groundcover_ni0118,
        HASH_leaves_groundcover_ni0119, HASH_leaves_groundcover_ni0120, HASH_leaves_groundcover_ni0121,
        HASH_leaves_groundcover_ni0122, HASH_leaves_groundcover_ni0123, HASH_leaves_groundcover_ni0124,
        HASH_leaves_groundcover_ni0125, HASH_leaves_groundcover_ni0126, HASH_leaves_groundcover_ni0127,
        HASH_leaves_groundcover_ni0128, HASH_leaves_groundcover_ni0129, HASH_leaves_groundcover_ni0130,
        HASH_leaves_groundcover_ni0131, HASH_leaves_groundcover_ni0132, HASH_leaves_groundcover_ni0133,
        HASH_leaves_groundcover_ni0134, HASH_leaves_groundcover_ni0135, HASH_leaves_groundcover_ni0136,
        HASH_leaves_groundcover_ni0137, HASH_leaves_groundcover_ni0138, HASH_leaves_groundcover_ni0139,
        HASH_leaves_groundcover_ni0140, HASH_leaves_groundcover_ni0141, HASH_leaves_groundcover_ni0142,
        HASH_leaves_groundcover_ni0143, HASH_leaves_groundcover_ni0144, HASH_leaves_groundcover_ni0145,
        HASH_leaves_groundcover_ni0146, HASH_leaves_groundcover_ni0147, HASH_leaves_groundcover_ni0148,
        HASH_leaves_groundcover_ni0149, HASH_leaves_groundcover_ni0150, HASH_leaves_groundcover_ni0151,
        HASH_leaves_groundcover_ni013
    };
#endif

    zNPCBossOmnidroid* boss;

#if !IN_JUL19
    void stay_hidden_dammit(xEnt* ent);
#endif
    bool sphere_hits_sphere(const xSphere& a, const xSphere& b);
    bool sphere_hits_bound(const xSphere& sphere, const xBound& bound);
    bool sphere_hits_ray(const xSphere& sphere, const xRay3& ray);
#if !IN_JUL19
    void player_predict(xVec3& loc, F32 time, F32 lead, bool turn);

    // GUESSED NAMES: args, locals
    void shuffle_list(U32* list, S32 size)
    {
        while (size > 1) {
            S32 i = (S32)xrand_RandomInt32() % size;
            if (i < 0) {
                i += size;
            }

            U32 temp = list[0];
            list[0] = list[i];
            list[i] = temp;
            size--;
            list++;
        }
    }

    // GUESSED NAMES: locals
    void banish_entity(xEnt* ent)
    {
        ent->asset->flags &= ~0x1;
        ent->flags &= ~k_XENT_IS_VISIBLE;
        ent->visUpdate = stay_hidden_dammit;

        if (ent->baseType == eBaseTypeStatic) {
            zEntSimpleObj* simpent = (zEntSimpleObj*)ent;
            if (simpent->smgr) {
                simpent->smgr->flags &= ~0x1;
            }
        }
    }

    void stay_hidden_dammit(xEnt* ent)
    {
        banish_entity(ent);
    }

    // GUESSED NAMES: args, locals
    void hide_entities(U32* ids, S32 size)
    {
        zScene* s = globals.sceneCur;
        zEntSimpleObj* ent = (zEntSimpleObj*)s->baseList[eBaseTypeStatic];
        zEntSimpleObj* end = ent + s->baseCount[eBaseTypeStatic];

        for (; ent != end; ent++) {
            U32 id = ent->id;
            for (S32 i = 0; i < size; i++) {
                if (id == ids[i]) {
                    banish_entity(ent);
                    size--;
                    ids[i] = ids[size];
                    break;
                }
            }
        }
    }

    // GUESSED NAMES: locals
    void hack_run_at_60()
    {
        shuffle_list(randomly_hidden_entities, ARRAY_LENGTH(randomly_hidden_entities));

        S32 random_size = std::ceilf(ARRAY_LENGTH(randomly_hidden_entities) * 0.6f);
        S32 size = ARRAY_LENGTH(always_hidden_entities) + random_size;
        U32* ids = (U32*)xMEMPUSHTEMP(size * sizeof(U32));

        memcpy(ids, always_hidden_entities, sizeof(always_hidden_entities));
        memcpy(ids + ARRAY_LENGTH(always_hidden_entities), randomly_hidden_entities, random_size * sizeof(U32));
        hide_entities(ids, size);
        xMEMPOPTEMP(ids);
    }
#endif

    DECOMP_FORCEFLOAT(1.4629181e-09f)
    DECOMP_FORCEFLOAT(4.656613e-10f)
    DECOMP_FORCEBLOCK((U32 x) { *(F32*)0 = x; })
    DECOMP_FORCEFLOAT(0.5f)
    DECOMP_FORCEFLOAT(3.0f)
    DECOMP_FORCEFLOAT(1e-5f)
    DECOMP_FORCEFLOAT(2.3283064e-10f)

    void init_bound_entity(xEnt& ent, U32 id, xModelInstance* model, xMat4x3* mat)
    {
        memset(&ent, 0, sizeof(xEnt));
        ent.id = id;
#if IN_JUL19
        ent.baseType = eBaseTypeNPCAdditionalObj;
#else
        ent.baseType = eBaseTypeOmnidroidal;
#endif
        ent.collType = k_XENT_COLLTYPE_STAT;
        ent.chkby = k_XENT_COLLTYPE_PC;
        ent.penby = k_XENT_COLLTYPE_PC;
        ent.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_ENTITY;
        ent.moreFlags = k_MORE_FLAGS_HITTABLE;
        ent.model = model;
        ent.collModel = model;
        ent.flags = k_XENT_IS_VISIBLE;

#if IN_JUL19
        memset(model, 0, sizeof(xModelInstance));
        model->Object = &ent;
        model->Mat = (RwMatrix*)mat;
#else
        if (model) {
            memset(model, 0, sizeof(xModelInstance));
            model->Object = &ent;
            model->Mat = (RwMatrix*)mat;
        }
#endif
    }

    // GUESSED NAMES: args
    void set_bound_entity_obb(xEnt& ent, xMat4x3& mat)
    {
        ent.collLev = k_XENT_COLLLEV_OBB;
        ent.bound.type = k_XBOUNDTYPE_OBB;
        ent.bound.mat = &mat;
        xGridBoundInit(&ent.gridb, &ent);
    }

    // GUESSED NAMES: args, locals
    xModelInstance* _load_model(U32 id, F32 scale)
    {
#if IN_JUL19
        xModelInstance* model = xModelInstanceAlloc(xModelFindAtomic(id, NULL), boss, 0);
#else
        xModelInstance* model = xModelInstanceAlloc(xModelFindAtomic(id, &id), boss, 0);
        model->modelID = id;
#endif

        if (scale == 1.0f) {
            scale = 0.0f;
        }

        model->Scale = scale;
        return model;
    }

#if !IN_JUL19
    RwRaster* load_raster(U32 id)
    {
        RwTexture* texture = id == 0 ? NULL : (RwTexture*)xSTFindAsset(id);
        return texture == NULL ? NULL : texture->raster;
    }
#endif

    // GUESSED NAMES: o, t
    void lerp(xVec3& o, const xVec3& a, const xVec3& b, F32 t)
    {
        o.x = a.x + t * (b.x - a.x);
        o.y = a.y + t * (b.y - a.y);
        o.z = a.z + t * (b.z - a.z);
    }

#if !IN_JUL19
    // GUESSED NAMES: args, locals
    F32 constrain_velocity(F32 vel, F32 accel, F32 max_vel, F32 dt)
    {
        F32 speed = xabs(vel);
        if (speed <= max_vel) {
            return vel;
        }

        F32 excess = speed - max_vel;
        F32 dv = accel * dt;
        if (dv > excess) {
            dv = excess;
        }

        xMATCH_SIGN(dv, vel);

        return vel - dv;
    }

    // GUESSED NAMES: args, locals
    void hit_entity(xBase& from, xEnt& ent, F32 damage, zHitSource source)
    {
        if (zReactiveIsReactive(ent)) {
            zReactiveDamage((zEntSimpleObj&)ent, source, damage);
        } else {
            F32 param[6] = { damage, (F32)source };
            zEntEvent(&from, &ent, eEventHit, param);
        }
    }
#endif

    // GUESSED NAMES: args, locals
    void apply_relative_rotation(xQuat& o, const xQuat& base, const xQuat& from, const xQuat& to)
    {
        xQuat diff;
        xQuatDiff(&diff, &from, &to);
        xQuatMul(&o, &base, &diff);
    }

    // GUESSED NAMES: args
    void apply_relative_translation(xVec3& o, const xMat4x3& base, const xMat4x3& from, const xVec3& loc)
    {
        xMat4x3Tolocal(&o, &from, &loc);
        xMat4x3Toworld(&o, &base, &o);
    }

    // GUESSED NAMES: args, locals
    void reorient_lean(xQuat& oq, xVec3& ot, const xQuat& q, const xVec3& t, F32 yaw)
    {
        xMat4x3 mat;
        xMat4x3 tmp;
        xMat4x3 rot;
        xMat4x3 inv;
        xMat4x3 res;

        xQuatToMat(&q, &mat);
        mat.pos = t;
        xMat4x3RotY(&rot, yaw);
        xMat4x3OrthoInv(&inv, &rot);
        xMat4x3Mul(&tmp, &inv, &mat);
        xMat4x3Mul(&res, &tmp, &rot);
        xQuatFromMat(&oq, &res);
        ot = res.pos;
    }

    // GUESSED NAMES: args, locals
    F32 intersect_ray_circle(F32 cx, F32 cz, F32 radius, F32 x, F32 z, F32 dx, F32 dz)
    {
        F32 ex = x - cx;
        F32 ez = z - cz;
        F32 b = dx * ex + dz * ez;
        F32 disc = xsqr(radius) + (xsqr(b) - (xsqr(ex) + xsqr(ez)));
        if (disc < 0.0f) {
            return disc;
        }

        F32 root = xsqrt(disc);
        F32 t0 = -b - root;
        F32 t1 = -b + root;
        if (t0 >= 0.0f) {
            return t0;
        }
        return t1;
    }

    bool intersect_circle_circle(F32& x, F32& y, F32 Cx, F32 Cy, F32 r, F32 Px, F32 Py, F32 d)
    {
        F32 CPx = Px - Cx;
        F32 CPy = Py - Cy;
        F32 CPmag2 = xsqr(CPx) + xsqr(CPy);
        if (CPmag2 < 0.0001f) {
            return false;
        }

        F32 CPrmag = 1.0f / xsqrt(CPmag2);
        F32 r2 = xsqr(r);
        F32 d2 = xsqr(d); // GUESSED NAME
        F32 Ax = CPrmag * (0.5f * (CPmag2 + r2 - d2));
        F32 det = r2 - xsqr(Ax);
        if (det < 0.0f) {
            return false;
        }

        F32 By = xsqrt(det);
        F32 Rx = CPx * CPrmag;
        F32 Ry = CPy * CPrmag;
        F32 Ux = -Ry;
        F32 wAx = Cx + (Ax * Rx + By * Ux);
        F32 wAy = Cy + (Ax * Ry + By * Rx);
        By = -By;
        F32 wBx = Cx + (Ax * Rx + By * Ux);
        F32 wBy = Cy + (Ax * Ry + By * Rx);

        F32 dAx = wAx - x;
        F32 dAy = wAy - y;
        F32 dBx = wBx - x;
        F32 dBy = wBy - y;
        if (xsqr(dAx) + xsqr(dAy) <= xsqr(dBx) + xsqr(dBy)) {
            x = wAx;
            y = wAy;
        } else {
            x = wBx;
            y = wBy;
        }

        return true;
    }

    // GUESSED NAMES: args, locals
    void cart_to_cyl_point(xVec3& o, const xVec3& loc, const xVec3& center)
    {
        F32 dx = loc.x - center.x;
        F32 dy = loc.y - center.y;
        F32 dz = loc.z - center.z;
        o.x = xatan2(dx, dz);
        o.y = dy;
        o.z = xsqrt(xsqr(dx) + xsqr(dz));
    }

    // GUESSED NAMES: args
    void cyl_to_cart_point(xVec3& o, const xVec3& cyl, const xVec3& center)
    {
        o = center;
        o.x += cyl.z * isin(cyl.x);
        o.y += cyl.y;
        o.z += cyl.z * icos(cyl.x);
    }

    // GUESSED NAMES: args, locals
    void cart_to_cyl_vector(xVec3& o, const xVec3& v, const xVec3& center, const xVec3& loc)
    {
        F32 dx = loc.x - center.x;
        F32 dz = loc.z - center.z;
        F32 dist = xsqrt(xsqr(dx) + xsqr(dz));

        if (dist > 0.0001f) {
            F32 idist = 1.0f / dist;
            F32 nx = idist * dx;
            F32 nz = idist * dz;
            o.x = nz * v.x - nx * v.z;
            o.z = nx * v.x + nz * v.z;
            o.x *= idist;
        } else {
            o.x = 0.0f;
            o.z = dist;
        }

        o.y = v.y;
    }

    // GUESSED NAMES: args, locals
    void cyl_to_cart_vector(xVec3& o, const xVec3& v, const xVec3& center, const xVec3& loc)
    {
        F32 dx = loc.x - center.x;
        F32 dz = loc.z - center.z;
        F32 dist = xsqrt(xsqr(dx) + xsqr(dz));

        if (dist > 0.0001f) {
            F32 idist = 1.0f / dist;
            F32 nx = idist * dx;
            F32 nz = idist * dz;
            o.x = dz * v.x + nx * v.z;
            o.z = -dx * v.x + nz * v.z;
        } else {
            o.x = v.x * dist;
            o.z = v.z;
        }
    }

    F32 spiral_arclength(F32 r0, F32 ang0, F32 r1, F32 ang1)
    {
        F32 dr = r1 - r0;
        F32 dang = ang1 - ang0;

        if (xabs(dang) < EPSILON) {
            return dr;
        }

        if (xabs(dr) < EPSILON) {
            return r0 * dang;
        }

        F32 ia = dang / dr;
        F32 t0 = r0 * ia;
        F32 root0 = xsqrt(xsqr(t0) + 1.0f); // GUESSED NAME
        F32 a0 = t0 * root0 + xlog(t0 + root0); // GUESSED NAME
        F32 t1 = r1 * ia;
        F32 root1 = xsqrt(xsqr(t1) + 1.0f); // GUESSED NAME
        F32 a1 = t1 * root1 + xlog(t1 + root1); // GUESSED NAME
        return 0.5f * (dr / dang) * (a1 - a0);
    }

    F32 spiral_time(F32 dist, F32 r, F32 ang, F32 dr, F32 dang)
    {
        bool isline = xabs(dang) < EPSILON;
        bool iscircle = xabs(dr) < EPSILON;

        if (isline && iscircle) {
            return 0.0f;
        }

        if (isline) {
            return dist / dr;
        }

        F32 est = xabs(r * dang);
        if (iscircle) {
            if (est < EPSILON) {
                return 0.0f;
            }
            return dist / est;
        }

        est = dist / (est + dr);
        F32 est_dist = spiral_arclength(r, ang, r + dr * est, ang + dang * est);
        F32 tmin = est;
        F32 tmax = est;

        if (est_dist < dist) {
            while (true) {
                tmax = 2.0f * tmax + 0.1f;
                F32 max_dist = spiral_arclength(r, ang, r + dr * tmax, ang + dang * tmax);
                if (max_dist >= dist) {
                    break;
                }
            }
        } else {
            while (true) {
                tmin = 0.5f * tmin;
                F32 min_dist = spiral_arclength(r, ang, r + dr * tmin, ang + dang * tmin);
                if (min_dist <= dist) {
                    break;
                }
            }
        }

        F32 t;
        for (S32 iterations = 10; iterations > 0; iterations--) {
            t = 0.5f * (tmin + tmax);
            F32 test_dist = spiral_arclength(r, ang, r + dr * t, ang + dang * t);
            F32 diff = test_dist - dist;
            if (xabs(diff) <= 0.001f) {
                break;
            }

            if (diff < 0.0f) {
                tmin = t;
            } else {
                tmax = t;
            }
        }

        return t;
    }

#if IN_JUL19
    // GUESSED NAMES: args
    inline void set_vert(RxObjSpace3DVertex& vert, const xVec3& loc, F32 u, F32 v, U8 c, U8 a)
    {
        RwIm3DVertexSetPos(&vert, loc.x, loc.y, loc.z);
        RwIm3DVertexSetUV(&vert, u, v);
        RwIm3DVertexSetRGBA(&vert, c, c, c, a);
    }

    // GUESSED NAMES: args
    void set_beam_verts(RxObjSpace3DVertex* verts, const xVec3& start, const xVec3& end, U8 c, U8 a,
                        const xVec3& offset)
    {
        set_vert(verts[0], start - offset, 0.0f, 0.0f, c, a);
        set_vert(verts[1], end - offset, 1.0f, 0.0f, c, a);
        set_vert(verts[2], start + offset, 0.0f, 1.0f, c, a);
        verts[3] = verts[2];
        verts[4] = verts[1];
        set_vert(verts[5], end + offset, 1.0f, 1.0f, c, a);
    }
#endif

    struct cb_gather_sphere_hits
    {
        xEnt** hits;
        xEnt** end_hits;
        const xSphere& sphere;

        // GUESSED NAMES: args
        cb_gather_sphere_hits(xEnt** hits, S32 max_hits, const xSphere& sphere)
            : hits(hits), end_hits(hits + max_hits), sphere(sphere)
        {
        }

        // GUESSED NAMES: args, locals
        bool operator()(xEnt& ent)
        {
            if (!xEntIsVisible(&ent)) {
                return true;
            }

            if (!(ent.moreFlags & k_MORE_FLAGS_HITTABLE)) {
                return true;
            }

            if (boss->partofme(ent)) {
                return true;
            }

            if (!xSphereHitsBound(sphere, ent.bound)) {
                return true;
            }

            if (ent.collLev == k_XENT_COLLLEV_MODEL) {
                xCollis coll;
                coll.flags = 0;
                if (!xSphereHitsModel(&sphere, ent.model, &coll)) {
                    return true;
                }
            }

            *hits = &ent;
            hits++;
            if (hits == end_hits) {
                return false;
            }

            return true;
        }
    };

    // GUESSED NAMES: args, locals
    S32 gather_sphere_hits(xEnt** hits, S32 max_hits, const xSphere& sphere)
    {
        xBound bound;
        bound.type = k_XBOUNDTYPE_SPHERE;
        bound.sph = sphere;
        xQuickCullForSphere(&bound.qcd, &sphere);

        cb_gather_sphere_hits cb(hits, max_hits, sphere);
        xGridCheckBound(colls_grid, bound, bound.qcd, cb);
        xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
        return cb.hits - hits;
    }

    struct cb_gather_ray_hits
    {
        xEnt** hits;
        xEnt** end_hits;
        const xRay3& ray;

        // GUESSED NAMES: args
        cb_gather_ray_hits(xEnt** hits, S32 max_hits, const xRay3& ray)
            : hits(hits), end_hits(hits + max_hits), ray(ray)
        {
        }

        // GUESSED NAMES: args, locals
        bool operator()(xEnt& ent)
        {
            if (!xEntIsVisible(&ent)) {
                return true;
            }

            if (!(ent.moreFlags & k_MORE_FLAGS_HITTABLE)) {
                return true;
            }

            if (boss->partofme(ent)) {
                return true;
            }

            if (!xRayHitsBound(ray, ent.bound)) {
                return true;
            }

            if (ent.collLev == k_XENT_COLLLEV_MODEL) {
                xCollis coll;
                coll.flags = 0;
                if (!xRayHitsModel(&ray, ent.model, &coll)) {
                    return true;
                }
            }

            *hits = &ent;
            hits++;
            if (hits == end_hits) {
                return false;
            }

            return true;
        }
    };

    // GUESSED NAMES: args, locals
    S32 gather_ray_hits(xEnt** hits, S32 max_hits, const xRay3& ray)
    {
        xBound bound;
        bound.type = k_XBOUNDTYPE_BOX;
        xBoxFromRay(bound.box.box, ray);
        xVec3Add(&bound.box.center, &bound.box.box.lower, &bound.box.box.upper);
        xVec3SMul(&bound.box.center, &bound.box.center, 0.5f);
        xQuickCullForRay(&bound.qcd, &ray);

        cb_gather_ray_hits cb(hits, max_hits, ray);
        xGridCheckBound(colls_grid, bound, bound.qcd, cb);
        xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
        return cb.hits - hits;
    }

#if !IN_JUL19
    struct cb_gather_bound_hits
    {
        xEnt** hits;
        xEnt** end_hits;
        const xBound& bound;
        xSphere sphere;

        // GUESSED NAMES: args
        cb_gather_bound_hits(xEnt** hits, S32 max_hits, const xBound& bound)
            : hits(hits), end_hits(hits + max_hits), bound(bound)
        {
            xBoundGetSphere(sphere, bound);
        }

        // GUESSED NAMES: args, locals
        bool operator()(xEnt& ent)
        {
            if (!xEntIsVisible(&ent)) {
                return true;
            }

            if (!(ent.moreFlags & k_MORE_FLAGS_HITTABLE)) {
                return true;
            }

            if (boss->partofme(ent)) {
                return true;
            }

            if (!xBoundHitsBound(bound, ent.bound)) {
                return true;
            }

            if (ent.collLev == k_XENT_COLLLEV_MODEL) {
                xCollis coll;
                coll.flags = 0;
                if (!xSphereHitsModel(&sphere, ent.model, &coll)) {
                    return true;
                }
            }

            *hits = &ent;
            hits++;
            if (hits == end_hits) {
                return false;
            }

            return true;
        }
    };

    // GUESSED NAMES: args, locals
    S32 gather_bound_hits(xEnt** hits, S32 max_hits, const xBound& bound)
    {
        cb_gather_bound_hits cb(hits, max_hits, bound);
        xGridCheckBound(colls_grid, bound, bound.qcd, cb);
        xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
        return cb.hits - hits;
    }

    // GUESSED NAMES: args, locals
    F32 xAccelMoveTime2(F32 dx, F32 v, F32 a, F32 maxv)
    {
        F32 ia = 1.0f / a;
        F32 accel_time = ia * (maxv - v);
        F32 accel_dist = accel_time * (0.5f * a * accel_time) + v * accel_time;

        if (accel_dist < dx) {
            return accel_time + (dx - accel_dist) / maxv;
        }

        return ia * (-v + xsqrt(xsqr(v) + 2.0f * a * dx));
    }

    bool cutscene_running()
    {
        return globals.cmgr && globals.cmgr->csn && globals.cmgr->csn->Ready;
    }
#endif
} // namespace

zNPCBossOmnidroid::zNPCBossOmnidroid()
{
    boss = this;
    debug_init();
}

zNPCBossOmnidroid::~zNPCBossOmnidroid()
{
}

void zNPCBossOmnidroid::destroy()
{
}

void zNPCBossOmnidroid::add_states(xAnimTable* table)
{
    anim_states[AS_IDLE] = xAnimTableNewState(table, "IDLE", AnimState_EndLoop, AS_IDLE, 1.0f, NULL, NULL, 0.0f, NULL,
                                              NULL, NULL);
    anim_states[AS_IDLE_SYMMETRIC] = xAnimTableNewState(table, "IDLE_SYMMETRIC", AnimState_EndStop, AS_IDLE_SYMMETRIC,
                                                        1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_JUMP_BEGIN] = xAnimTableNewState(table, "JUMP_BEGIN", AnimState_EndTransition, AS_JUMP_BEGIN, 1.0f,
                                                    NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_JUMP_LOOP] = xAnimTableNewState(table, "JUMP_LOOP", AnimState_EndLoop, AS_JUMP_LOOP, 1.0f, NULL,
                                                   NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_JUMP_END] = xAnimTableNewState(table, "JUMP_END", AnimState_EndStop, AS_JUMP_END, 1.0f, NULL, NULL,
                                                  0.0f, NULL, NULL, NULL);
    anim_states[AS_BALL_BEGIN] = xAnimTableNewState(table, "BALL_BEGIN", AnimState_EndTransition, AS_BALL_BEGIN, 1.0f,
                                                    NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_BALL_LOOP] = xAnimTableNewState(table, "BALL_LOOP", AnimState_EndLoop, AS_BALL_LOOP, 1.0f, NULL,
                                                   NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_BALL_END] = xAnimTableNewState(table, "BALL_END", AnimState_EndStop, AS_BALL_END, 1.0f, NULL, NULL,
                                                  0.0f, NULL, NULL, NULL);
    anim_states[AS_BITCH_SLAP] = xAnimTableNewState(table, "BITCH_SLAP", AnimState_EndStop, AS_BITCH_SLAP, 1.0f, NULL,
                                                    NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_HIT_BALLS] = xAnimTableNewState(table, "HIT_BALLS", AnimState_EndStop, AS_HIT_BALLS, 1.0f, NULL,
                                                   NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_DERVISH_BEGIN] = xAnimTableNewState(table, "DERVISH_BEGIN", AnimState_EndTransition,
                                                       AS_DERVISH_BEGIN, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_DERVISH_LOOP] = xAnimTableNewState(table, "DERVISH_LOOP", AnimState_EndLoop, AS_DERVISH_LOOP, 1.0f,
                                                      NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_DERVISH_END] = xAnimTableNewState(table, "DERVISH_END", AnimState_EndStop, AS_DERVISH_END, 1.0f,
                                                     NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_SMASH_ROCK] = xAnimTableNewState(table, "SMASH_ROCK", AnimState_EndStop, AS_SMASH_ROCK, 1.0f, NULL,
                                                    NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_THROW_ROCK] = xAnimTableNewState(table, "THROW_ROCK", AnimState_EndStop, AS_THROW_ROCK, 1.0f, NULL,
                                                    NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_BOOMERANG_SHOOT_BEGIN] = xAnimTableNewState(table, "BOOMERANG_SHOOT_BEGIN", AnimState_EndTransition,
                                                               AS_BOOMERANG_SHOOT_BEGIN, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_BOOMERANG_SHOOT_LOOP] = xAnimTableNewState(table, "BOOMERANG_SHOOT_LOOP", AnimState_EndLoop,
                                                              AS_BOOMERANG_SHOOT_LOOP, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if IN_JUL19
    anim_states[AS_BOOMERANG_SHOOT_END] = xAnimTableNewState(table, "BOOMERANG_SHOOT_END", AnimState_EndTransition,
                                                             AS_BOOMERANG_SHOOT_END, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_BOOMERANG_WAIT_LOOP] = xAnimTableNewState(table, "BOOMERANG_WAIT_LOOP", AnimState_EndLoop,
                                                             AS_BOOMERANG_WAIT_LOOP, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#else
    anim_states[AS_BOOMERANG_SHOOT_END] = xAnimTableNewState(table, "BOOMERANG_SHOOT_END", AnimState_EndStop,
                                                             AS_BOOMERANG_SHOOT_END, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
    anim_states[AS_BOOMERANG_CATCH_BEGIN] = xAnimTableNewState(table, "BOOMERANG_CATCH_BEGIN", AnimState_EndTransition,
                                                               AS_BOOMERANG_CATCH_BEGIN, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_BOOMERANG_CATCH_LOOP] = xAnimTableNewState(table, "BOOMERANG_CATCH_LOOP", AnimState_EndLoop,
                                                              AS_BOOMERANG_CATCH_LOOP, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_BOOMERANG_CATCH_END] = xAnimTableNewState(table, "BOOMERANG_CATCH_END", AnimState_EndStop,
                                                             AS_BOOMERANG_CATCH_END, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_CLAW_SWING] = xAnimTableNewState(table, "CLAW_SWING", AnimState_EndStop, AS_CLAW_SWING, 1.0f, NULL,
                                                    NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_STAB] = xAnimTableNewState(table, "STAB", AnimState_EndStop, AS_STAB, 1.0f, NULL, NULL, 0.0f, NULL,
                                              NULL, NULL);
    anim_states[AS_BEATIT] = xAnimTableNewState(table, "BEATIT", AnimState_EndStop, AS_BEATIT, 1.0f, NULL, NULL, 0.0f,
                                                NULL, NULL, NULL);
    anim_states[AS_HIT_LEG] = xAnimTableNewState(table, "HIT_LEG", AnimState_EndStop, AS_HIT_LEG, 1.0f, NULL, NULL,
                                                 0.0f, NULL, NULL, NULL);
    anim_states[AS_HIT_HEAD_TOP] = xAnimTableNewState(table, "HIT_HEAD_TOP", AnimState_EndStop, AS_HIT_HEAD_TOP, 1.0f,
                                                      NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_HIT_HEAD_BOTTOM] = xAnimTableNewState(table, "HIT_HEAD_BOTTOM", AnimState_EndStop,
                                                         AS_HIT_HEAD_BOTTOM, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_HOP_BEGIN] = xAnimTableNewState(table, "HOP_BEGIN", AnimState_EndTransition, AS_HOP_BEGIN, 1.0f,
                                                   NULL, NULL, 0.0f, NULL, NULL, NULL);
    anim_states[AS_HOP_LOOP] = xAnimTableNewState(table, "HOP_LOOP", AnimState_EndLoop, AS_HOP_LOOP, 1.0f, NULL, NULL,
                                                  0.0f, NULL, NULL, NULL);
    anim_states[AS_HOP_END] = xAnimTableNewState(table, "HOP_END", AnimState_EndStop, AS_HOP_END, 1.0f, NULL, NULL,
                                                 0.0f, NULL, NULL, NULL);
#if !IN_JUL19
    anim_states[AS_DEATH] = xAnimTableNewState(table, "DEATH", AnimState_EndStop, AS_DEATH, 1.0f, NULL, NULL, 0.0f,
                                               NULL, NULL, NULL);
#endif
}

void zNPCBossOmnidroid::add_transitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "JUMP_BEGIN", "JUMP_LOOP", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0,
                            0.0f);
    xAnimTableNewTransition(table, "BALL_BEGIN", "BALL_LOOP", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0,
                            0.0f);
    xAnimTableNewTransition(table, "DERVISH_BEGIN", "DERVISH_LOOP", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0,
                            0.0f);
    xAnimTableNewTransition(table, "BOOMERANG_SHOOT_BEGIN", "BOOMERANG_SHOOT_LOOP", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0,
                            0.0f);
#if IN_JUL19
    xAnimTableNewTransition(table, "BOOMERANG_SHOOT_END", "BOOMERANG_WAIT_LOOP", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0,
                            0.0f);
#endif
    xAnimTableNewTransition(table, "BOOMERANG_CATCH_BEGIN", "BOOMERANG_CATCH_LOOP", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0,
                            0.0f);
    xAnimTableNewTransition(table, "HOP_BEGIN", "HOP_LOOP", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0,
                            0.0f);
}

void zNPCBossOmnidroid::init_npc(xEntAsset* asset)
{
    xEntInit(this, asset);

    entShadow = &entShadow_embedded;
#if IN_JUL19
    simpShadow = &simpShadow_embedded;
    xShadowSimple_CacheInit(simpShadow, this);
    entShadow->pos = asset->pos;
    entShadow->vec.assign(0.0f, 1.0f, 0.0f);
    entShadow->shadowModel = NULL;
#else
    simpShadow = NULL;
    entShadow_embedded.pos = asset->pos;
    entShadow_embedded.vec.assign(0.0f, 1.0f, 0.0f);
    entShadow_embedded.shadowModel = NULL;
    entShadow_embedded.flg_castOnOneDFF = 0;
    entShadow_embedded.flg_castOnAllDFF = 0;
#endif

    navigation_behavior = NULL;
    collType = k_XENT_COLLTYPE_NONE;
    collLev = k_XENT_COLLLEV_BOUND;
    bound.type = k_XBOUNDTYPE_SPHERE;
    collis = NULL;
    baseFlags |= k_XBASE_IS_NPC;

    zEntParseModelInfo(this, asset->modelInfoID);

    chkby = k_XENT_COLLTYPE_TRIG | k_XENT_COLLTYPE_PC;
    penby = k_XENT_COLLTYPE_PC;
    commonFlags.old_chkby = chkby;

    frame = new (eMemStaticType_0, 0) xEntFrame;
    memset(frame, 0, sizeof(xEntFrame));

    xEnt::eventFunc = event_handler_callback;
    xEnt::update = update_callback;
    xEnt::move = NULL;
    xEnt::bupdate = NULL;
    xEnt::render = render_callback;

    npc_asset = (xEntNPCAssetIN*)(asset + 1);

    if (linkCount != 0) {
        link = (xLinkAsset*)(npc_asset + 1);
    } else {
        link = NULL;
    }

    global_parameters = zEntGetModelParams(asset->modelInfoID, &global_parameters_size);

    if (npc_asset && npc_asset->settings != 0) {
        U32 bufsize;
        void* info = xSTFindAsset(npc_asset->settings, &bufsize);

        local_parameters_size = bufsize - sizeof(U32);
        local_parameters = (xModelAssetParam*)((U32*)info + 1);
    } else {
        local_parameters_size = 0;
        local_parameters = NULL;
    }

    if (movepoint_asset_id != 0) {
        movepoint = (xMovePoint*)zSceneFindObject(movepoint_asset_id);
    } else {
        movepoint = NULL;
    }

#if !IN_JUL19
    shadow_cache_fudge_factor = 1.015625f;
#endif
}

#if !IN_JUL19
void zNPCBossOmnidroid::scene_setup()
{
    energy_system::scene_setup();
}
#endif

// GUESSED NAMES: locals
void zNPCBossOmnidroid::setup()
{
    need_post_setup = true;
    variant = globals.sceneCur->sceneID == IDTAG('N','I','0','3') ? VARIANT_09 : VARIANT_08;

    xEntSetup(this);

#if !IN_JUL19
    user_data = NULL;
#endif
    model->Anim->BeforeAnimMatrices = before_anim_matrices_callback;
    model->Data->boundingSphere.radius *= 2.0f;

    load_waypoints();
    load_models();
#if !IN_JUL19
    load_textures();
    setup_simple_shadow();
#endif
    setup_heads();
    setup_legs();

    clawrang_type* it = clawrangs, * end = it + MAX_CLAWRANG;
    for (; it != end; ++it) {
        it->setup();
    }

    setup_rubble();
    setup_bolt_emitter();
#if IN_JUL19
    setup_sequences();
#else
    setup_debris();
    setup_impact_decal();
    setup_rock_grab();
#endif
    setup_states();
    setup_actions();

#if IN_JUL19
    user_data = NULL;
#else
    stats::add("Created", 1.0f);
    hack_run_at_60();
#endif
    reset();
}

#if IN_JUL19
DECOMP_FORCEFLOAT(HUGE)
#endif

// GUESSED NAMES: locals
void zNPCBossOmnidroid::reset()
{
    need_post_reset = true;
    active_state = NULL;

    xEntReset(this);

    commonFlags.not_throw_target = true;
#if !IN_JUL19
    commonFlags.invincible = true;
#endif

    memset(&flag, 0, sizeof(flag));
    flag.face_player = true;
#if !IN_JUL19
    flag.camera_focus = true;
#endif

    phase = 0;
    hurt = 0.0f;
#if !IN_JUL19
    balls_ache_timer = 0.0f;
    balls_hits = 0;
#endif

    chkby = k_XENT_COLLTYPE_TRIG | k_XENT_COLLTYPE_PC;
    penby = k_XENT_COLLTYPE_PC;
    shadow_strength = 0.3f;
#if !IN_JUL19
    commonFlags.old_chkby = chkby;
#endif

    mat = *(xMat4x3*)model->Mat;
    facing.prev = facing.current = 0;
    facing.blend = 1.0f;
#if !IN_JUL19
    active_model = NULL;
#endif

    bound.type = k_XBOUNDTYPE_SPHERE;
    bound.sph.r = 5.0f * (1.02f * collModel->Data->boundingSphere.radius);
    model->Scale = tweak::scale[variant];
#if !IN_JUL19
    collModel->Scale = tweak::scale[variant];
#endif

    commonFlags.active = xEntIsEnabled(this);

    reset_heads();
    reset_legs();

    clawrang_type* it = clawrangs, * end = it + MAX_CLAWRANG;
    for (; it != end; ++it) {
        it->reset();
    }

#if IN_JUL19
    reset_sequences();
#else
    reset_debris();
    reset_rock_grab();
    reset_bolts();
#endif
    reset_states();
    reset_actions();
    reset_facing();
#if IN_JUL19
    bolt.reset();
#else
    bolt.laser.reset();
#endif

    xAnimPlaySetState(model->Anim->Single, anim_states[AS_IDLE]);
    xModelUpdate(model, 0.0f);
    xModelEval(model);

#if IN_JUL19
    ZPLAYER->pBossMeter->set_stage_count(max_phase[variant]);
#else
    ZPLAYER->pBossMeter->set_stage_count(variant_phases[variant] / 2);
    refresh_hud();
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::render_extra()
{
    head_type* it = heads, * end = it + MAX_HEAD;
    for (; it != end; ++it) {
        it->render_extra();
    }

    active_state->render_extra();
#if IN_JUL19
    bolt.render();
#else
    bolt.laser.render();
#endif
}

void zNPCBossOmnidroid::activate()
{
    commonFlags.active = true;
    xEntShow(this);
    anim_set_state(AS_IDLE, -1.0f, false);
}

void zNPCBossOmnidroid::deactivate()
{
    commonFlags.active = false;
    xEntHide(this);
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::damage(const zCombatDamageInfo& damageInfo)
{
#if IN_JUL19
    S32 index = -1; // GUESSED NAME
#else
    if (damageInfo.from == this) {
        return;
    }
#endif

    xMat4x3 body_mat;
#if IN_JUL19
    xModelGetBoneMat(body_mat, *model, 3);
#else
    xModelGetBoneMatScaled(body_mat, *model, 3);
#endif

    xVec3 loc; // GUESSED NAME
    xMat4x3Tolocal(&loc, &body_mat, &damageInfo.hitLocation);
    loc.right_normalize();

    F32 pitch = xasin(loc.y); // GUESSED NAME
#if IN_JUL19
    if (pitch >= M_PI / 4.0f) {
        index = 0;
    } else if (pitch <= -M_PI / 4.0f) {
        index = 1;
    }

    if (index != -1 && heads[index].protruded()) {
        hit_head(index, damageInfo.damage, damageInfo.source);
    } else {
        hit_body(damageInfo.damage, damageInfo.source);
    }
#else
    hit_where_enum where = HIT_WHERE_BODY;

    if (pitch >= M_PI / 4.0f) {
        if (get_top_head().protruded()) {
            where = HIT_WHERE_HEAD_TOP;
        }
    } else if (pitch <= -M_PI / 4.0f) {
        if (get_bottom_head().protruded()) {
            where = HIT_WHERE_HEAD_BOTTOM;
        }
    }

    hit(where, damageInfo.damage, 0);
#endif
}

// GUESSED NAMES: from, param, param_widget, param_widget_id
void zNPCBossOmnidroid::event_handler(xBase* from, U32 event, const F32* param, xBase* param_widget,
                                      U32 param_widget_id)
{
    switch (event) {
#if !IN_JUL19
    case eEventVisible:
    case eEventFastVisible:
        flags |= k_XENT_IS_VISIBLE;
        break;
    case eEventInvisible:
    case eEventFastInvisible:
        flags &= (U8)~k_XENT_IS_VISIBLE;
        break;
#endif
    case eEventReset:
        reset();
        break;
    }
}

void zNPCBossOmnidroid::update(F32 dt)
{
    if (need_post_setup) {
        post_setup();
    }

    if (need_post_reset) {
        post_reset();
    }

#if IN_JUL19
    if (flag.dead) {
        return;
    }
#else
    bool hidden = !xEntIsVisible(this) || cutscene_running(); // GUESSED NAME
    if (hidden && !flag.paused) {
        pause();
    } else if (!hidden && flag.paused) {
        unpause();
    }

    if (flag.paused) {
        return;
    }
#endif

    debug_pre_update(dt);

    state_time += dt;
#if IN_JUL19
    if (!xEntIsVisible(this)) {
        return;
    }
#else
    hit_context.timer += dt;

    bool old_phase_locked = flag.phase_locked; // GUESSED NAME
#endif

    action_type** it = actions, ** end = it + MAX_ACTION; // GUESSED NAME: it
    for (; it != end; ++it) {
        (*it)->update(dt);
    }

    update_states(dt);

#if !IN_JUL19
    if (old_phase_locked != flag.phase_locked) {
        refresh_phase();
    }

    hit_update(dt);
#endif
    update_auto_facing(dt);
    update_facing(dt);
    pre_animate(dt);
    xModelUpdate(model, dt);
    xModelEval(model);
    post_animate(dt);
#if !IN_JUL19
    refresh_ground_y();
    update_targetting();
#endif
    update_heads(dt);
    update_legs(dt);
#if !IN_JUL19
    refresh_collision_volumes();
    post_move(dt);
#endif

    clawrang_type* cit = clawrangs, * cend = cit + MAX_CLAWRANG; // GUESSED NAME
    for (; cit != cend; ++cit) {
        cit->update(dt);
    }

#if IN_JUL19
    bolt.update(dt);
    refresh_collision_volumes();
    zCamGetDefault()->set_secondary_target(bound.sph.center, bound.sph.r, 0.0f);
#else
    update_bolts(dt);
    update_debris(dt);
    update_rock_grab(dt);

    if (flag.camera_focus) {
        zCamGetDefault()->set_secondary_target(bound.sph.center, bound.sph.r, -0.17453292f);
    }

    if (flag.body_damage) {
        damage_all(bound.sph, body_damage, body_knockback, zHS_GENERAL);
    }
#endif

    debug_update(dt);

    if (flag.ready_to_die) {
        die();
    }
}

void zNPCBossOmnidroid::post_setup()
{
    need_post_setup = false;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::post_reset()
{
    need_post_reset = false;
    reset_models();

    head_type* it = heads, * end = it + MAX_HEAD;
    for (; it != end; ++it) {
        it->post_reset();
    }

#if !IN_JUL19
    ambience_sound =
        xSndMgrPlay(xSndMgrGetSoundGroup(HASH_omni_ambience_loop), xSnd_UNIQUE | xSnd_FOLLOW, xEntGetCenter(this));
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::render()
{
#if IN_JUL19
    if (!xEntIsVisible(this)) {
        return;
    }

    xEntRender(this);
#else
    if (!xEntIsVisible(this) || cutscene_running()) {
        return;
    }

    shadow_model->animBound = model->animBound;
    shadow_model->combinedAnimBound = model->combinedAnimBound;
    ball_model->animBound = model->animBound;
    ball_model->combinedAnimBound = model->combinedAnimBound;

    if (tweak::use_simple_shadow[variant]) {
        entShadow = NULL;
        render_simple_shadow();
    } else {
        entShadow = &entShadow_embedded;
    }

    if (active_model) {
        xModelInstance* old_model = model;
        model = active_model;
        xEntRender(this);
        model = old_model;
    } else {
        xEntRender(this);
    }
#endif

    active_state->render();

    head_type* hit = heads, * hend = hit + MAX_HEAD;
    for (; hit != hend; ++hit) {
        hit->render();
    }

    leg_type* lit = legs, * lend = lit + MAX_LEG;
    for (; lit != lend; ++lit) {
        lit->render();
    }

    clawrang_type* cit = clawrangs, * cend = cit + MAX_CLAWRANG;
    for (; cit != cend; ++cit) {
        cit->render();
    }

    debug_render_internal();
}

// GUESSED NAMES: param, param_widget, param_widget_id
void zNPCBossOmnidroid::event_handler_callback(xBase* from, xBase* to, U32 event, const F32* param,
                                               xBase* param_widget, U32 param_widget_id)
{
    ((zNPCBossOmnidroid*)to)->event_handler(from, event, param, param_widget, param_widget_id);
}

// GUESSED NAMES: scene
void zNPCBossOmnidroid::update_callback(xEnt* ent, xScene* scene, F32 dt)
{
    ((zNPCBossOmnidroid*)ent)->update(dt);
}

void zNPCBossOmnidroid::render_callback(xEnt* ent)
{
    ((zNPCBossOmnidroid*)ent)->render();
}

void zNPCBossOmnidroid::before_anim_matrices_callback(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    boss->transform_anim(play, quat, tran, boneCount);
}

// GUESSED NAMES: play, boneCount
void zNPCBossOmnidroid::process_leg_bones_callback(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    boss->process_leg_bones(play, quat, tran, boneCount);
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::anim_set_state(xAnimState* state, F32 blend, bool restart)
{
    if (anim_get_state() == state && !restart) {
        return;
    }

    if (blend < 0.0f) {
        blend = 0.15f;
    }

    xAnimTransition* tran = xAnimTempTransitionAlloc();
    tran->Dest = state;
    tran->Callback = NULL;
    tran->SrcTime = 0.0f;
    tran->DestTime = 0.0f;
    tran->BlendRecip = blend <= 0.0f ? 0.0f : 1.0f / blend;
    tran->BlendOffset = NULL;
    xAnimPlayStartTransition(model->Anim, tran);
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::anim_slam_state(xAnimState* state, F32 time)
{
    xAnimPlaySetState(model->Anim->Single, state, time);
    xModelUpdate(model, 0.0f);
}

void zNPCBossOmnidroid::load_waypoints()
{
#if IN_JUL19
    xMovePointAsset* mp = (xMovePointAsset*)xSTFindAsset(HASH_OMNI_ARENA_MP);
    arena.center = mp->pos;
    arena.radius = mp->arenaRadius;
#else
    xMovePoint* mp = (xMovePoint*)zSceneFindObject(HASH_OMNI_ARENA_MP);
    arena.center = mp->asset->pos;
    arena.radius = mp->asset->arenaRadius;

    xMovePoint* arena_mps[65];
    arena.extents_size = xMovePointGetAllLinked(arena_mps, ARRAY_LENGTH(arena_mps), mp, 0) - 1;

    if (arena.extents_size <= 0) {
        arena.extents_size = 16;
        arena.extents = new (eMemStaticType_0, 0) arena_extent[arena.extents_size];

        F32 ang = 0.0f;
        F32 dang = 2.0f * M_PI / arena.extents_size;

        for (S32 i = 0; i < arena.extents_size; i++) {
            arena.extents[i].angle = ang;
            arena.extents[i].radius = arena.radius;
            arena.extents[i].x = isin(ang);
            arena.extents[i].z = icos(ang);
            ang += dang;
            arena.extents[i].nx = arena.extents[i].x;
            arena.extents[i].nz = arena.extents[i].z;
        }
    } else {
        arena.extents = new (eMemStaticType_0, 0) arena_extent[arena.extents_size];

        for (S32 i = 0; i < arena.extents_size; i++) {
            xVec3& loc = arena_mps[i + 1]->asset->pos;
            F32 dx = loc.x - arena.center.x;
            F32 dz = loc.z - arena.center.z;
            arena.extents[i].angle = xatan2(dx, dz);
            arena.extents[i].radius = xsqrt(xsqr(dx) + xsqr(dz));
            F32 iradius = 1.0f / arena.extents[i].radius;
            arena.extents[i].x = dx * iradius;
            arena.extents[i].z = dz * iradius;
        }

        quicksort_float(arena.extents, arena.extents_size, sizeof(arena_extent), 0);

        for (S32 i1 = 0; i1 < arena.extents_size; i1++) {
            S32 i0 = i1 - 1;
            if (i0 < 0) {
                i0 += arena.extents_size;
            }

            S32 i2 = i1 + 1;
            if (i2 >= arena.extents_size) {
                i2 -= arena.extents_size;
            }

            F32 Bx = arena.extents[i1].x * arena.extents[i1].radius;
            F32 Bz = arena.extents[i1].z * arena.extents[i1].radius;
            F32 Ax = arena.extents[i0].x * arena.extents[i0].radius; // GUESSED NAME
            F32 Az = arena.extents[i0].z * arena.extents[i0].radius; // GUESSED NAME
            F32 Cx = arena.extents[i2].x * arena.extents[i2].radius; // GUESSED NAME
            F32 Cz = arena.extents[i2].z * arena.extents[i2].radius; // GUESSED NAME
            F32 Nx;
            F32 Nz;
            F32 n0x = -(Bz - Az); // GUESSED NAME
            F32 n1x = -(Cz - Bz); // GUESSED NAME
            F32 n0z = Bx - Ax; // FAKEMATCH: fake temp
            F32 n1z = Cx - Bx; // FAKEMATCH: fake temp
            Nz = n0z; // FAKEMATCH: dead store
            Nz = n1z; // FAKEMATCH: dead store
            Nz = n0z + n1z;
            Nx = n0x + n1x;
            F32 Nmag2 = xsqr(Nx) + xsqr(Nz);

            if (Nmag2 > xsqr(0.0001f)) {
                F32 inv = xinvsqrt(Nmag2); // GUESSED NAME
                arena.extents[i1].nx = Nx * inv;
                arena.extents[i1].nz = Nz * inv;
            } else {
                arena.extents[i1].nx = arena.extents[i1].x;
                arena.extents[i1].nz = arena.extents[i1].z;
            }
        }
    }
#endif

    xGroup* group = (xGroup*)zSceneFindObject(HASH_OMNI_PERCH_GROUP);
    perches_size = 0;
    S32 group_size = group->asset->itemCount;

    for (S32 i = 0; i < group_size; i++) {
        U32 id = xGroupGetItem(group, i);
        if (id) {
            pointer_asset* p = (pointer_asset*)xSTFindAsset(id);
            if (p && p->valid()) {
                perches_size++;
            }
        }
    }

    perches = new (eMemStaticType_0, 0) perch_point[perches_size];
    perch_point* perch = perches;

    for (S32 i = 0; i < group_size; i++) {
        U32 id = xGroupGetItem(group, i);
        if (id) {
            pointer_asset* p = (pointer_asset*)xSTFindAsset(id);
            if (p && p->valid()) {
                xMat3x3Euler(&perch->mat, p->yaw, 0.0f, 0.0f);
                perch->mat.pos = p->loc;
                perch->yaw = p->yaw;
                perch++;
            }
        }
    }
}

void zNPCBossOmnidroid::load_models()
{
    collModel = camcollModel = _load_model(0xFDC8AA20, 5.0f);

#if !IN_JUL19
    shadow_model = _load_model(HASH_omni_shadow_bind, tweak::scale[variant]);
    shadow_model->Mat = model->Mat;
    shadow_model->Anim = model->Anim;
    shadow_model->Flags |= 0x104;
    entShadow_embedded.shadowModel = shadow_model->Data;

    ball_model = _load_model(HASH_omni_ball_bind, tweak::scale[variant]);
    ball_model->Mat = model->Mat;
    ball_model->Anim = model->Anim;
    ball_model->Flags |= 0x104;
#endif
}

#if !IN_JUL19
void zNPCBossOmnidroid::load_textures()
{
    tweak::clawrangs::ribbon_center::cfg.raster = xFXRibbon::get_raster(HASH_claw_laser_trail);
    tweak::clawrangs::ribbon_wake::cfg.raster = xFXRibbon::get_raster(HASH_fx_streak1);
}
#endif

// GUESSED NAMES: locals
void zNPCBossOmnidroid::reset_models()
{
    xLightKit* lightkit = model->LightKit;
    clawrang_type* it = clawrangs, * end = it + MAX_CLAWRANG;

#if !IN_JUL19
    shadow_model->LightKit = lightkit;
    ball_model->LightKit = lightkit;
#endif

    for (; it != end; ++it) {
        xModelSetLightKit(it->claw_model, lightkit);
#if !IN_JUL19
        xModelSetLightKit(it->blur_model, lightkit);
#endif
    }
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::set_state(state_enum state, bool force)
{
    if (!force && state == active_state->id) {
        return;
    }

    active_state->exit();
    active_state = states[state];
    active_state->enter();
    state_time = 0.0f;
#if !IN_JUL19
    action_chosen.action = ACTION_INVALID;
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::refresh_collision_volumes()
{
#if !IN_JUL19
    F32 scale = 5.0f * tweak::scale[variant];
    camcollModel->Scale = scale;
    bound.sph.r = 1.05f * collModel->Data->boundingSphere.radius * scale;
#endif

    xMat4x3& coll_mat = *(xMat4x3*)camcollModel->Mat;
    xModelGetBoneMat((xMat3x3&)coll_mat, *boss->model, 3);

    xMat4x3 bone_mat;
    xModelGetBoneMatScaled(bone_mat, *boss->model, 3);
    xMat4x3Toworld(&coll_mat.pos, &bone_mat, &tweak::collision::body::offset);

    bound.sph.center = coll_mat.pos;
    xBoundUpdate(&bound);
    zGridUpdateEnt(this);
}

// GUESSED NAMES: boneCount, locals
void zNPCBossOmnidroid::transform_anim(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    for (S32 i = 0; i < MAX_HEAD; i++) {
        xQuatIdent(&quat[tweak::heads::eye_bone[i] - 1]);
    }

    reorient_bones(play, quat, tran, boneCount);

    if (active_state) {
        active_state->transform_anim(play, quat, tran, boneCount);
    }

    leg_type* lit = legs, * lend = lit + MAX_LEG;
    for (; lit != lend; ++lit) {
        lit->transform_anim(play, quat, tran, boneCount);
    }

#if !IN_JUL19
    clawrang_type* cit = clawrangs, * cend = cit + MAX_CLAWRANG;
    for (; cit != cend; ++cit) {
        cit->transform_anim(play, quat, tran, boneCount);
    }
#endif
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::pre_animate(F32 dt)
{
    *(xMat4x3*)model->Mat = mat;
    active_state->pre_animate(dt);

    leg_type* it = legs, * end = it + MAX_LEG;
    for (; it != end; ++it) {
        it->pre_animate(dt);
    }
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::post_animate(F32 dt)
{
    active_state->post_animate(dt);
}

#if !IN_JUL19
// GUESSED NAMES: args
void zNPCBossOmnidroid::post_move(F32 dt)
{
    active_state->post_move(dt);
}
#endif

// GUESSED NAMES: play
void zNPCBossOmnidroid::reorient_bones(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bones)
{
    S32 index0 = facing.prev;
    F32 blend = facing.blend;
    S32 index1 = facing.current;

    if ((index0 == 0 && blend <= 0.0f) || (index1 == 0 && blend >= 1.0f)) {
        return;
    }

    blend = xSCurve(blend);

    F32 rot0 = 1.2566371f * index0;
    F32 rot1 = 1.2566371f * index1;

    xVec3& tilt_tran = tran[1];
    xQuat& tilt_quat = quat[1];
    xQuat tilt_quat0;
    xQuat tilt_quat1;
    xVec3 tilt_tran0;
    xVec3 tilt_tran1;
    reorient_lean(tilt_quat0, tilt_tran0, tilt_quat, tilt_tran, rot0);
    reorient_lean(tilt_quat1, tilt_tran1, tilt_quat, tilt_tran, rot1);
    xQuatSlerp(&tilt_quat, &tilt_quat0, &tilt_quat1, blend);
    lerp(tilt_tran, tilt_tran0, tilt_tran1, blend);

    xVec3& body_tran = tran[2];
    xQuat& body_quat = quat[2];
    xQuat body_quat0;
    xQuat body_quat1;
    xVec3 body_tran0;
    xVec3 body_tran1;
    reorient_lean(body_quat0, body_tran0, body_quat, body_tran, rot0);
    reorient_lean(body_quat1, body_tran1, body_quat, body_tran, rot1);
    xQuatSlerp(&body_quat, &body_quat0, &body_quat1, blend);
    lerp(body_tran, body_tran0, body_tran1, blend);

    xQuat* temp_quat = (xQuat*)xMEMPUSHTEMP(bones * sizeof(xQuat));
    xVec3* temp_tran = (xVec3*)xMEMPUSHTEMP(bones * sizeof(xVec3));
    xMemoryCopyUpA128(temp_quat, quat, bones * sizeof(xQuat));
    xMemoryCopyUpA32(temp_tran, tran, bones * sizeof(xVec3));

    for (S32 dst_leg = 0; dst_leg < MAX_LEG; dst_leg++) {
        S32 src0_leg = dst_leg - index0;
        if (src0_leg < 0) {
            src0_leg += MAX_LEG;
        }

        S32 src1_leg = dst_leg - index1;
        if (src1_leg < 0) {
            src1_leg += MAX_LEG;
        }

        S32 dst_root_bone = tweak::legs::first_bone[dst_leg] - 1;
        S32 src0_root_bone = tweak::legs::first_bone[src0_leg] - 1;
        S32 src1_root_bone = tweak::legs::first_bone[src1_leg] - 1;

        xQuat& dst_base_quat = legs[dst_leg].base_quat;
        xQuat src0_dst_quat;
        xQuat src1_dst_quat;
        apply_relative_rotation(src0_dst_quat, dst_base_quat, legs[src0_leg].base_quat, temp_quat[src0_root_bone]);
        apply_relative_rotation(src1_dst_quat, dst_base_quat, legs[src1_leg].base_quat, temp_quat[src1_root_bone]);
        xQuatSlerp(&quat[dst_root_bone], &src0_dst_quat, &src1_dst_quat, blend);

        xVec3 src0_dst_tran;
        xVec3 src1_dst_tran;
        xMat4x3& dst_base_mat = legs[dst_leg].base_mat;
        apply_relative_translation(src0_dst_tran, dst_base_mat, legs[src0_leg].base_mat, temp_tran[src0_root_bone]);
        apply_relative_translation(src1_dst_tran, dst_base_mat, legs[src1_leg].base_mat, temp_tran[src1_root_bone]);
        lerp(tran[dst_root_bone], src0_dst_tran, src1_dst_tran, blend);

        for (S32 i = 0; i < 10; i++) {
            S32 src0_bone = src0_root_bone + 1 + i;
            S32 src1_bone = src1_root_bone + 1 + i;
            S32 dst_bone = dst_root_bone + 1 + i;
            xQuatSlerp(&quat[dst_bone], &temp_quat[src0_bone], &temp_quat[src1_bone], blend);
            lerp(tran[dst_bone], temp_tran[src0_bone], temp_tran[src1_bone], blend);
        }
    }

    xMEMPOPTEMP(temp_tran);
    xMEMPOPTEMP(temp_quat);
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::eval_leg_points(xVec3* points, S32 leg, S32 bone)
{
    for (S32 i = 0; i < MAX_LEG; i++) {
#if IN_JUL19
        set_facing(i, true);
#else
        set_facing(i, 0.0f);
#endif
        xModelEval(model);
        S32 index = get_leg_index(leg);
        points[i] = ((xMat4x3*)model->Mat)[tweak::legs::first_bone[index] + bone].pos;
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::eval_leg_matrices(xMat4x3* mats, S32 leg, S32 bone)
{
    for (S32 i = 0; i < MAX_LEG; i++) {
#if IN_JUL19
        set_facing(i, true);
#else
        set_facing(i, 0.0f);
#endif
        xModelEval(model);
        S32 index = get_leg_index(leg);
        mats[i] = ((xMat4x3*)model->Mat)[tweak::legs::first_bone[index] + bone];
    }
}

#if !IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::refresh_simple_shadow()
{
    RwTexture* texture = (RwTexture*)xSTFindAsset(HASH_omni_shadow_big);
    simpShadow_embedded.ptr_raster = texture == NULL ? NULL : texture->raster;
    simpShadow_embedded.flags |= 0x10;
}

void zNPCBossOmnidroid::setup_simple_shadow()
{
    xShadowSimple_CacheInit_Expert(&simpShadow_embedded, NULL, 0xBE);
    refresh_simple_shadow();
}

void zNPCBossOmnidroid::render_simple_shadow()
{
    (xMat3x3&)shadow_mat = g_I3;
    shadow_mat.pos = bound.sph.center;
    xShadowSimple_Add_Expert(&simpShadow_embedded, &shadow_mat, 0xBE, 5.0f * tweak::scale[variant], 50.0f, 1.0f);
}

void zNPCBossOmnidroid::pause()
{
    flag.paused = true;

    if (ambience_sound != XSNDMGR_INVALID_SND_HANDLE) {
        xSndMgrStop(ambience_sound);
    }

    rubble_system.set_visible(false);
}

void zNPCBossOmnidroid::unpause()
{
    flag.paused = false;
    ambience_sound =
        xSndMgrPlay(xSndMgrGetSoundGroup(HASH_omni_ambience_loop), xSnd_UNIQUE | xSnd_FOLLOW, xEntGetCenter(this));
    rubble_system.set_visible(true);
}
#endif

// GUESSED NAMES: args, locals
bool zNPCBossOmnidroid::sphere_hits_player(const xSphere& sphere)
{
    const xSphere* spheres[zPlayer::MAX_EXTRA_SPHERES];
    S32 spheres_size = ZPLAYER->GetCollisionSpheres(spheres);
    const xSphere** it = spheres;
    const xSphere** end = spheres + spheres_size;
    for (; it != end; ++it) {
        if (sphere_hits_sphere(**it, sphere)) {
            return true;
        }
    }
    return false;
}

namespace
{
    // GUESSED NAMES: args
    bool sphere_hits_sphere(const xSphere& a, const xSphere& b)
    {
        return xSphereHitsSphere(a, b);
    }
} // namespace

// GUESSED NAMES: args, locals
bool zNPCBossOmnidroid::bound_hits_player(const xBound& bound)
{
    const xSphere* spheres[zPlayer::MAX_EXTRA_SPHERES];
    S32 spheres_size = ZPLAYER->GetCollisionSpheres(spheres);
    const xSphere** it = spheres;
    const xSphere** end = spheres + spheres_size;
    for (; it != end; ++it) {
        if (sphere_hits_bound(**it, bound)) {
            return true;
        }
    }
    return false;
}

namespace
{
    // GUESSED NAMES: args
    bool sphere_hits_bound(const xSphere& sphere, const xBound& bound)
    {
        return xSphereHitsBound(sphere, bound);
    }
} // namespace

// GUESSED NAMES: locals
bool zNPCBossOmnidroid::ray_hits_player(const xRay3& ray)
{
    const xSphere* spheres[zPlayer::MAX_EXTRA_SPHERES];
    S32 spheres_size = ZPLAYER->GetCollisionSpheres(spheres);
    const xSphere** it = spheres;
    const xSphere** end = spheres + spheres_size;
    for (; it != end; ++it) {
        if (sphere_hits_ray(**it, ray)) {
            return true;
        }
    }
    return false;
}

namespace
{
    // GUESSED NAMES: args
    bool sphere_hits_ray(const xSphere& sphere, const xRay3& ray)
    {
        return xRayHitsSphereFast(&ray, &sphere) != 0;
    }
} // namespace

#if IN_JUL19
// GUESSED NAMES: dx, dz, locals
void zNPCBossOmnidroid::hurt_player(S32 damage, F32 knockback, F32 dx, F32 dz)
{
    zCombatDamageInfo bramage;
    bramage.from = boss;
    bramage.damage = damage;
    bramage.source = zHS_KNOCKBACK;
    bramage.target = zHT_GENERAL;
    bramage.hitLocation = xEntGetFrame(ZPLAYER)->pos;

    F32 yaw = xatan2(dx, dz);
    F32 xdir = isin(yaw);
    F32 zdir = icos(yaw);
    F32 sin_pitch = isin(DEG2RAD(40.0f));
    F32 cos_pitch = icos(DEG2RAD(40.0f));
    bramage.knockback.assign(cos_pitch * (knockback * xdir), knockback * sin_pitch, cos_pitch * (knockback * zdir));

    ZPLAYER->Damage(bramage);
}

// GUESSED NAMES: from, locals
void zNPCBossOmnidroid::hurt_player(S32 damage, F32 knockback, const xVec3& from)
{
    const xVec3& p1 = xEntGetFrame(ZPLAYER)->pos;
    hurt_player(damage, knockback, p1.x - from.x, p1.z - from.z);
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::damage_scene(const xSphere& sphere, S32 damage)
{
    xEnt* hits[32];
    S32 hits_size = gather_sphere_hits(hits, 32, sphere);
    if (hits_size > 0) {
        F32 param[6] = { damage, zHS_GENERAL };
        xEnt** it = hits;
        xEnt** end = hits + hits_size;
        for (; it != end; ++it) {
            zEntEvent(this, *it, eEventHit, param);
        }
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::damage_scene(const xRay3& ray, S32 damage)
{
    xEnt* hits[32];
    S32 hits_size = gather_ray_hits(hits, 32, ray);
    if (hits_size > 0) {
        F32 param[6] = { damage, zHS_GENERAL };
        xEnt** it = hits;
        xEnt** end = hits + hits_size;
        for (; it != end; ++it) {
            zEntEvent(this, *it, eEventHit, param);
        }
    }
}

// GUESSED NAMES: dx, dz
void zNPCBossOmnidroid::damage_all(const xSphere& sphere, S32 damage, F32 knockback, F32 dx, F32 dz)
{
    if (sphere_hits_player(sphere)) {
        hurt_player(damage, knockback, dx, dz);
    }

    damage_scene(sphere, damage);
}

// GUESSED NAMES: from
void zNPCBossOmnidroid::damage_all(const xSphere& sphere, S32 damage, F32 knockback, const xVec3& from)
{
    const xVec3& p1 = xEntGetFrame(ZPLAYER)->pos;
    damage_all(sphere, damage, knockback, p1.x - from.x, p1.z - from.z);
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::damage_all(const xBound& bound, S32 damage, F32 knockback, F32 dx, F32 dz)
{
    if (bound_hits_player(bound)) {
        hurt_player(damage, knockback, dx, dz);
    }
}

// GUESSED NAMES: ray, dx, dz
void zNPCBossOmnidroid::damage_all(const xRay3& ray, S32 damage, F32 knockback, F32 dx, F32 dz)
{
    if (ray_hits_player(ray)) {
        hurt_player(damage, knockback, dx, dz);
    }

    damage_scene(ray, damage);
}

// GUESSED NAMES: ray, from
void zNPCBossOmnidroid::damage_all(const xRay3& ray, S32 damage, F32 knockback, const xVec3& from)
{
    const xVec3& p1 = xEntGetFrame(ZPLAYER)->pos;
    damage_all(ray, damage, knockback, p1.x - from.x, p1.z - from.z);
}
#else
// GUESSED NAMES: sin_pitch, cos_pitch
bool zNPCBossOmnidroid::hurt_player(S32 damage, F32 knockback, F32 xdir, F32 zdir, zHitSource source, F32 sin_pitch,
                                    F32 cos_pitch)
{
    zCombatDamageInfo bramage;
    bramage.flags = 1;
    bramage.from = boss;
    bramage.damage = damage;
    bramage.source = source;
    bramage.target = zHT_GENERAL;
    bramage.hitLocation = xEntGetFrame(ZPLAYER)->pos;

    F32 mag2 = xsqr(xdir) + xsqr(zdir);
    if (mag2 < xsqr(0.0001f)) {
        xdir = knockback;
        zdir = 0.0f;
    } else {
        F32 xzscale = knockback * xinvsqrt(mag2);
        xdir = xzscale * xdir;
        zdir = xzscale * zdir;
    }

    F32 default_sin_pitch = isin(DEG2RAD(40.0f)); // GUESSED NAME
    F32 default_cos_pitch = icos(DEG2RAD(40.0f)); // GUESSED NAME
    bramage.knockback.assign(xdir * cos_pitch, knockback * sin_pitch, zdir * cos_pitch);

    ((zCommonPlayer*)ZPLAYER)->hitJuggleCount = 0;
    return ZPLAYER->Damage(bramage);
}

// GUESSED NAMES: locals
bool zNPCBossOmnidroid::hurt_player(S32 damage, F32 knockback, F32 xdir, F32 zdir, zHitSource source)
{
    F32 sin_pitch = isin(DEG2RAD(40.0f));
    F32 cos_pitch = icos(DEG2RAD(40.0f));
    return hurt_player(damage, knockback, xdir, zdir, source, sin_pitch, cos_pitch);
}

// GUESSED NAMES: from, locals
bool zNPCBossOmnidroid::hurt_player(S32 damage, F32 knockback, const xVec3& from, zHitSource source)
{
    const xVec3& p1 = xEntGetFrame(ZPLAYER)->pos;
    return hurt_player(damage, knockback, p1.x - from.x, p1.z - from.z, source);
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::damage_scene(const xSphere& sphere, S32 damage, zHitSource source)
{
    xEnt* hits[64];
    S32 hits_size = gather_sphere_hits(hits, 64, sphere);
    xEnt** it = hits;
    xEnt** end = hits + hits_size;
    for (; it != end; ++it) {
        hit_entity(*this, **it, damage, source);
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::damage_scene(const xRay3& ray, S32 damage, zHitSource source)
{
    xEnt* hits[64];
    S32 hits_size = gather_ray_hits(hits, 64, ray);
    xEnt** it = hits;
    xEnt** end = hits + hits_size;
    for (; it != end; ++it) {
        hit_entity(*this, **it, damage, source);
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::damage_scene(const xBound& bound, S32 damage, zHitSource source)
{
    xEnt* hits[64];
    S32 hits_size = gather_bound_hits(hits, 64, bound);
    xEnt** it = hits;
    xEnt** end = hits + hits_size;
    for (; it != end; ++it) {
        hit_entity(*this, **it, damage, source);
    }
}

// GUESSED NAMES: dx, dz, locals
bool zNPCBossOmnidroid::damage_all(const xSphere& sphere, S32 damage, F32 knockback, F32 dx, F32 dz,
                                   zHitSource source)
{
    bool hit_player = false;
    if (sphere_hits_player(sphere)) {
        hit_player = hurt_player(damage, knockback, dx, dz, source);
    }

    damage_scene(sphere, damage, source);
    return hit_player;
}

// GUESSED NAMES: from
bool zNPCBossOmnidroid::damage_all(const xSphere& sphere, S32 damage, F32 knockback, const xVec3& from,
                                   zHitSource source)
{
    const xVec3& p1 = xEntGetFrame(ZPLAYER)->pos;
    return damage_all(sphere, damage, knockback, p1.x - from.x, p1.z - from.z, source);
}

// GUESSED NAMES: ray, dx, dz, locals
bool zNPCBossOmnidroid::damage_all(const xRay3& ray, S32 damage, F32 knockback, F32 dx, F32 dz, zHitSource source)
{
    bool hit_player = false;
    if (ray_hits_player(ray)) {
        hit_player = hurt_player(damage, knockback, dx, dz, source);
    }

    damage_scene(ray, damage, source);
    return hit_player;
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::body_damage_enable(S32 damage, F32 knockback)
{
    flag.body_damage = true;
    body_damage = damage;
    body_knockback = knockback;
}

void zNPCBossOmnidroid::body_damage_disable()
{
    flag.body_damage = false;
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::get_collision_flags(collision_flags& flags, const xEnt& ent)
{
    flags.collType = ent.collType;
    flags.chkby = ent.chkby;
    flags.penby = ent.penby;
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::set_collision_flags(const collision_flags& flags, xEnt& ent)
{
    ent.collType = flags.collType;
    ent.chkby = flags.chkby;
    ent.penby = flags.penby;
}

void zNPCBossOmnidroid::colltemp_off()
{
    collision_flags offfalgs = { 0, 0, 0 };

    get_collision_flags(colltemp.body, *this);
    set_collision_flags(offfalgs, *this);

    for (S32 i = 0; i < MAX_HEAD; i++) {
        get_collision_flags(colltemp.head[i], heads[i].bound.ent);
        set_collision_flags(offfalgs, heads[i].bound.ent);
    }

    for (S32 i = 0; i < MAX_LEG; i++) {
        for (S32 j = 0; j < 10; j++) {
            get_collision_flags(colltemp.leg[i][j], legs[i].bounds[j].ent);
            set_collision_flags(offfalgs, legs[i].bounds[j].ent);
        }
    }
}

void zNPCBossOmnidroid::colltemp_restore()
{
    set_collision_flags(colltemp.body, *this);

    for (S32 i = 0; i < MAX_HEAD; i++) {
        set_collision_flags(colltemp.head[i], heads[i].bound.ent);
    }

    for (S32 i = 0; i < MAX_LEG; i++) {
        for (S32 j = 0; j < 10; j++) {
            set_collision_flags(colltemp.leg[i][j], legs[i].bounds[j].ent);
        }
    }
}
#endif

// GUESSED NAMES: args, locals
bool zNPCBossOmnidroid::player_in_cylinder(F32 min_radius, F32 max_radius, F32 predict_time)
{
    F32 x, z;
    if (predict_time > 0.0f) {
        xVec3 loc;
#if IN_JUL19
        ZPLAYER->Predict(&loc, predict_time, 1.0f, true);
#else
        player_predict(loc, predict_time, 1.0f, true);
#endif
        x = loc.x;
        z = loc.z;
    } else {
        x = xEntGetFrame(ZPLAYER)->pos.x;
        z = xEntGetFrame(ZPLAYER)->pos.z;
    }

    F32 min_dist2 = xsqr(min_radius);
    F32 max_dist2 = xsqr(max_radius);
    F32 dx = mat.pos.x - x;
    F32 dz = mat.pos.z - z;
    F32 dist2 = xsqr(dx) + xsqr(dz);
    return dist2 >= min_dist2 && dist2 <= max_dist2;
}

namespace
{
#if !IN_JUL19
    // GUESSED NAMES: args
    void player_predict(xVec3& loc, F32 time, F32 lead, bool turn)
    {
        ZPLAYER->Predict(&loc, time, lead, turn);
    }
#endif
} // namespace

void zNPCBossOmnidroid::reset_facing()
{
    facing.prev = facing.current = facing.next = 0;
    facing.blend = 1.0f;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::update_facing(F32 dt)
{
#if IN_JUL19
    F32 dblend = 2.5f * dt;
#else
    if (facing.blend_time <= 0.0f) {
        facing.current = facing.next;
        facing.blend = 1.0f;
        return;
    }

    F32 dblend = 1.0f / facing.blend_time * dt;
#endif
    facing.blend += dblend;
    if (facing.blend >= 1.0f) {
        if (facing.next != facing.current) {
            facing.prev = facing.current;
            facing.current = facing.next;
            facing.blend -= 1.0f;
        }

        if (facing.blend > 1.0f) {
            facing.blend = 1.0f;
        }
    }
}

#if !IN_JUL19
// GUESSED NAMES: locals
F32 zNPCBossOmnidroid::get_facing_blend_time() const
{
    F32 time = 0.0f;

    if (facing.prev != facing.current) {
        time += (1.0f - facing.blend) * facing.blend_time;
    }

    if (facing.current != facing.next) {
        time += facing.blend_time;
    }

    return time;
}
#endif

#if IN_JUL19
void zNPCBossOmnidroid::set_facing(S32 to, bool immediate)
#else
void zNPCBossOmnidroid::set_facing(S32 to, F32 blend_time)
#endif
{
#if !IN_JUL19
    if (blend_time < 0.0f) {
        blend_time = 0.4f;
    }

    to %= MAX_LEG;
    if (to < 0) {
        to += MAX_LEG;
    }
#endif

#if IN_JUL19
    if (immediate) {
#else
    if (blend_time <= 0.0f) {
#endif
        facing.prev = facing.current;
        facing.current = to;
        facing.next = facing.current;
        facing.blend = 1.0f;
    } else if (to == facing.current) {
        facing.next = facing.current;
    } else if (facing.blend <= 0.0f || facing.blend >= 1.0f) {
        facing.prev = facing.current;
        facing.current = to;
        facing.next = facing.current;
        facing.blend = 0.0f;
    } else if (to == facing.prev) {
        facing.prev = facing.current;
        facing.current = to;
        facing.next = facing.current;
        facing.blend = 1.0f - facing.blend;
    } else {
        facing.next = to;
    }

#if !IN_JUL19
    facing.blend_time = blend_time;
#endif
}

#if !IN_JUL19
void zNPCBossOmnidroid::cancel_next_facing()
{
    facing.next = facing.current;
}
#endif

// GUESSED NAMES: args
void zNPCBossOmnidroid::update_auto_facing(F32 dt)
{
    if (!flag.face_player) {
        return;
    }

    const xVec3& target = xEntGetFrame(ZPLAYER)->pos;
    F32 target_yaw = get_yaw_to_target(target); // GUESSED NAME
    F32 yaw = xatan2(mat.at.x, mat.at.z); // GUESSED NAME
    F32 facing_yaw = yaw + 2.0f * M_PI / MAX_LEG * facing.current; // GUESSED NAME
    if (xabs(xrmod(M_PI + (target_yaw - facing_yaw)) - M_PI) > DEG2RAD(36.1f)) {
        S32 new_facing = (S32)(MAX_LEG / (2.0f * M_PI) * xrmod(target_yaw - yaw) + 0.5f);
        if (new_facing < 0) {
            new_facing += MAX_LEG;
        }
#if IN_JUL19
        set_facing(new_facing, false);
#else
        set_facing(new_facing, -1.0f);
#endif
    }
}

// GUESSED NAMES: args, locals
S32 zNPCBossOmnidroid::get_nearest_facing(const xVec3& target, F32 yaw_offset) const
{
    F32 target_yaw = get_yaw_to_target(target);
#if IN_JUL19
    F32 yaw = yaw_offset + xatan2(mat.at.x, mat.at.z);
    F32 facing_yaw = yaw + 2.0f * M_PI / MAX_LEG * facing.current; // GUESSED NAME
    F32 dyaw = xrmod(M_PI + (target_yaw - facing_yaw)) - M_PI; // GUESSED NAME
    S32 nearest = (S32)(MAX_LEG / (2.0f * M_PI) * xrmod(target_yaw - yaw) + 0.5f);
#else
    F32 yaw = xatan2(mat.at.x, mat.at.z);
    S32 nearest = (S32)(MAX_LEG / (2.0f * M_PI) * xrmod(target_yaw - (yaw_offset + yaw)) + 0.5f);
    nearest %= MAX_LEG;
#endif
    if (nearest < 0) {
        nearest += MAX_LEG;
    }
    return nearest;
}

#if IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::setup_sequences()
{
    sequences[SEQUENCE_START] = &start_sequence;
    sequences[SEQUENCE_V08_PHASE0] = &v08_phase0_sequence;
    sequences[SEQUENCE_V08_PHASE1] = &v08_phase1_sequence;
    sequences[SEQUENCE_V08_PHASE2] = &v08_phase2_sequence;
    sequences[SEQUENCE_V08_PHASE3] = &v08_phase3_sequence;
    sequences[SEQUENCE_V08_PHASE4] = &v08_phase4_sequence;

    sequence_type** it = sequences;
    sequence_type** end = it + MAX_SEQUENCE;
    for (; it != end; ++it) {
        (*it)->id = (sequence_enum)(it - sequences);
        (*it)->setup();
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::reset_sequences()
{
    sequence_type** it = sequences;
    sequence_type** end = it + MAX_SEQUENCE;
    for (; it != end; ++it) {
        (*it)->reset();
    }

    sequence_stack[0] = sequences[SEQUENCE_START];
    sequence_stack_size = 1;
    sequence_stack[0]->enter();
}
#endif

// GUESSED NAMES: locals
void zNPCBossOmnidroid::setup_states()
{
    states[STATE_IDLE] = &idle_state;
    states[STATE_JUMP] = &jump_state;
    states[STATE_HIT] = &hit_state;
    states[STATE_BITCH_SLAP] = &bitch_slap_state;
    states[STATE_DERVISH] = &dervish_state;
    states[STATE_BALL] = &ball_state;
    states[STATE_SMASH_ROCK] = &smash_rock_state;
    states[STATE_THROW_ROCK] = &throw_rock_state;
    states[STATE_BOOMERANG] = &boomerang_state;
    states[STATE_BEAM] = &beam_state;
    states[STATE_BOLT] = &bolt_state;
    states[STATE_CLAW_SWING] = &claw_swing_state;
    states[STATE_STAB] = &stab_state;
    states[STATE_BEATIT] = &beatit_state;
#if !IN_JUL19
    states[STATE_DEATH] = &death_state;
#endif

    state_type** it = states;
    state_type** end = it + MAX_STATE;
    for (; it != end; ++it) {
        (*it)->id = (state_enum)(it - states);
        (*it)->setup();
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::reset_states()
{
    state_type** it = states;
    state_type** end = it + MAX_STATE;
    for (; it != end; ++it) {
        (*it)->reset();
    }

    active_state = states[STATE_START];
    active_state->enter();
    state_time = 0.0f;
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::update_states(F32 dt)
{
    active_state->update(dt);
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::setup_actions()
{
    actions[ACTION_IDLE] = &idle_action;
    actions[ACTION_JUMP] = &jump_action;
    actions[ACTION_HIT] = &hit_action;
    actions[ACTION_BITCH_SLAP] = &bitch_slap_action;
    actions[ACTION_DERVISH] = &dervish_action;
    actions[ACTION_BALL] = &ball_action;
    actions[ACTION_SMASH_ROCK] = &smash_rock_action;
    actions[ACTION_THROW_ROCK] = &throw_rock_action;
    actions[ACTION_BOOMERANG] = &boomerang_action;
    actions[ACTION_BEAM] = &beam_action;
    actions[ACTION_BOLT] = &bolt_action;
    actions[ACTION_CLAW_SWING] = &claw_swing_action;
    actions[ACTION_STAB] = &stab_action;
    actions[ACTION_BEATIT] = &beatit_action;
#if !IN_JUL19
    actions[ACTION_COOLDOWN] = &cooldown_action;
#endif
    actions[ACTION_NEAR_BEATIT] = &near_beatit_action;
    actions[ACTION_JUMP_NEAR] = &jump_near_action;
    actions[ACTION_JUMP_AWAY] = &jump_away_action;
    actions[ACTION_INTERMISSION] = &intermission_action;
    actions[ACTION_DEATH] = &death_action;

    action_type** it = actions;
    action_type** end = it + MAX_ACTION;
    for (; it != end; ++it) {
        (*it)->id = (action_enum)(it - actions);
        (*it)->setup();
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::reset_actions()
{
#if !IN_JUL19
    action_chosen.action = ACTION_INVALID;
#endif

    action_type** it = actions;
    action_type** end = it + MAX_ACTION;
    for (; it != end; ++it) {
        (*it)->reset();
    }

#if !IN_JUL19
    action_history_start = 0;
    action_history_size = 0;
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::setup_heads()
{
    for (S32 i = 0; i < MAX_HEAD; i++) {
        heads[i].setup();
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::reset_heads()
{
    for (S32 i = 0; i < MAX_HEAD; i++) {
        heads[i].reset();
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::update_heads(F32 dt)
{
    for (S32 i = 0; i < MAX_HEAD; i++) {
        heads[i].update(dt);
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::setup_legs()
{
    leg_type* it = legs;
    leg_type* end = it + MAX_LEG;
    for (; it != end; ++it) {
        it->setup();
    }

    model->Anim->BeforeAnimMatrices = process_leg_bones_callback;
    xAnimPlaySetState(model->Anim->Single, anim_states[AS_IDLE_SYMMETRIC]);
    xModelUpdate(model, 0.0f);
    xModelEval(model);
    model->Anim->BeforeAnimMatrices = before_anim_matrices_callback;
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::process_leg_bones(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    for (S32 i = 0; i < MAX_LEG; i++) {
        S32 bone = tweak::legs::first_bone[i] - 1;
        legs[i].base_quat = quat[bone];

        xVec3 dir = { -tran[bone].x, 0.0f, -tran[bone].z };
        xMat3x3LookVec(&legs[i].base_mat, &dir);
        legs[i].base_mat.pos = tran[bone];
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::reset_legs()
{
    leg_type* it = legs;
    leg_type* end = it + MAX_LEG;
    for (; it != end; ++it) {
        it->reset();
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::update_legs(F32 dt)
{
    leg_type* it = legs;
    leg_type* end = it + MAX_LEG;
    for (; it != end; ++it) {
        it->update(dt);
    }
}

#if !IN_JUL19
void zNPCBossOmnidroid::reset_bolts()
{
    bolt.hit_player_timer = 0.0f;
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::update_bolts(F32 dt)
{
    bolt.hit_player_timer += dt;

    if (bolt.laser.visible()) {
        colltemp_off();
        bolt.laser.update(dt);
        colltemp_restore();
    }
}

bool zNPCBossOmnidroid::allow_rubble_pickup_spawn(const xVec3& loc)
{
    return boss->within_arena(loc, 0.0f);
}

void zNPCBossOmnidroid::set_rubble_config(z::rubble_system_config& cfg)
{
    static const U32 health_pickup_types[6] = {
        HASH_HEALTH10, HASH_HEALTH10, HASH_HEALTH10, HASH_HEALTH25, HASH_HEALTH25, HASH_HEALTH50
    };
    static const U32 power_pickup_types[6] = {
        HASH_incredipower25, HASH_incredipower25, HASH_incredipower25, HASH_incredipower25, HASH_incredipower50,
        HASH_incredipower50
    };

    cfg.bomb_model_id = HASH_prop_rock_throw_NI_a;
    cfg.bomb_scale = tweak::rubble_bomb::scale[variant];
    cfg.emit_min = 4;
    cfg.emit_max = 6;
    cfg.yaw_variance = 0.5f;
    cfg.pitch_min = 20.0f;
    cfg.pitch_max = 50.0f;
    cfg.radius_min = 1.2f;
    cfg.radius_max = 1.5f;
    cfg.vel_min = 10.0f;
    cfg.vel_max = 20.0f;
    cfg.rot_vel_min = 0.0f;
    cfg.rot_vel_max = 360.0f;
    cfg.gravity = 30.0f;
    cfg.collide_dynamic = true;
    cfg.sound.smash = HASH_omni_chunk_smash;
    cfg.sound.burn = HASH_omni_chunk_immolate;
    cfg.pickup.max_active = 4;
    cfg.pickup.ground_y = arena.center.y;
    cfg.pickup.spawn_delay = 8.0f;
    cfg.pickup.probability = 0.25f;
    cfg.pickup.health_ratio = 0.6f;
    cfg.pickup.er.threshold = 0.33333334f;
    cfg.pickup.er.spawn_delay = 4.0f;
    cfg.pickup.er.probability = 0.4f;
    cfg.pickup.er.health_ratio = 1.0f;
    cfg.pickup.health_types = health_pickup_types;
    cfg.pickup.health_types_size = ARRAY_LENGTH(health_pickup_types);
    cfg.pickup.power_types = power_pickup_types;
    cfg.pickup.power_types_size = ARRAY_LENGTH(power_pickup_types);
    cfg.pickup.allow_spawn = allow_rubble_pickup_spawn;

    switch (variant) {
    case VARIANT_08:
        cfg.chunk_types = tweak::rubble_system::type0;
        cfg.chunk_type_count = ARRAY_LENGTH(tweak::rubble_system::type0);
        break;
    case VARIANT_09:
        cfg.chunk_types = tweak::rubble_system::type1;
        cfg.chunk_type_count = ARRAY_LENGTH(tweak::rubble_system::type1);
        break;
    }

    cfg.owner = this;
    cfg.ymin = arena.center.y + -5.0f;
}
#endif

// GUESSED NAMES: locals
void zNPCBossOmnidroid::setup_rubble()
{
    z::rubble_system_config cfg;
#if IN_JUL19
    cfg.bomb_model_id = HASH_prop_rock_throw_NI_a;
    cfg.bomb_scale = tweak::rock_bomb::scale[variant];

    switch (variant) {
    case VARIANT_08:
        cfg.chunk_types = tweak::rubble_system::type0;
        cfg.chunk_type_count = ARRAY_LENGTH(tweak::rubble_system::type0);
        break;
    case VARIANT_09:
        cfg.chunk_types = tweak::rubble_system::type1;
        cfg.chunk_type_count = ARRAY_LENGTH(tweak::rubble_system::type1);
        break;
    }

    cfg.owner = this;
    cfg.ymin = arena.center.y + -5.0f;
    rubble_system.setup(cfg);
#else
    set_rubble_config(cfg);
    rubble_system.setup(cfg, &tweak::rubble_bomb::shrap_cfg, &tweak::rubble_chunk::shrap_cfg);
#endif
}

void zNPCBossOmnidroid::setup_bolt_emitter()
{
#if IN_JUL19
    bolt.init(64, "NPC|boss|omnidroid|laser_bolts|", false);
    bolt.set_texture(HASH_spark_single2);

    xLaserBoltEmitter::config& cfg = bolt.cfg; // GUESSED NAME
    cfg.flags = xLaserBoltEmitter::FLAG_BRIGHT;
    cfg.radius = 0.1f;
    cfg.length = 2.0f;
    cfg.vel = 40.0f;
    cfg.fade_dist = 30.0f;
    cfg.kill_dist = 40.0f;
    cfg.safe_dist = 1.0f;
    cfg.hit_radius = 0.1f;
    cfg.rand_ang = 0.0f;
    cfg.scar_life = 0.0f;
    cfg.bolt_uv[0].assign(0.0f, 0.0f);
    cfg.bolt_uv[1].assign(1.0f, 1.0f);
    cfg.hit_interval = 1;
    cfg.damage = 1.0f;
    cfg.blend_src = rwBLENDONE;
    cfg.blend_dst = rwBLENDONE;
    bolt.refresh_config();
#else
    static const xDecalEmitter::curve_node trail_curve[2] = {
        { 0.0f, { 0xFF, 0xFF, 0xFF, 0xFF }, 0.5f },
        { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.0f }
    };

    bolt.laser.init(64, "NPC|boss|omnidroid|bolts|", false);
    bolt.laser.set_texture(HASH_omni_bolt);

    xLaserBoltEmitter::config& cfg = bolt.laser.cfg; // GUESSED NAME
    cfg.flags = xLaserBoltEmitter::FLAG_BRIGHT;
    cfg.radius = 0.4f;
    cfg.length = 10.0f;
    cfg.vel = 100.0f;
    cfg.fade_dist = 70.0f;
    cfg.kill_dist = 80.0f;
    cfg.safe_dist = tweak::scale[variant];
    cfg.hit_radius = 0.1f;
    cfg.rand_ang = 0.0f;
    cfg.scar_life = 0.0f;
    cfg.bolt_uv[0].assign(0.0f, 0.0f);
    cfg.bolt_uv[1].assign(1.0f, 1.0f);
    cfg.hit_interval = 1;
    cfg.damage = 8.0f;
    cfg.knockback = 20.0f;
    cfg.knockback_pitch = DEG2RAD(40.0f);
    cfg.blend_src = rwBLENDONE;
    cfg.blend_dst = rwBLENDONE;
    bolt.laser.refresh_config();
    bolt.laser.set_owner(this);

    bolt.trail.init(255, NULL);
    bolt.trail.set_curve(trail_curve, ARRAY_LENGTH(trail_curve));
    bolt.trail.set_texture("omni_beam_flare");
    bolt.trail.set_default_config();
    bolt.trail.cfg.flags = 0;
    bolt.trail.cfg.life_time = 0.55f;
    bolt.trail.cfg.blend_src = rwBLENDSRCALPHA;
    bolt.trail.cfg.blend_dst = rwBLENDONE;
    bolt.trail.refresh_config();
    bolt.trail.add_tweaks("NPC|boss|omnidroid|bolts|trail|");

    bolt.launch_effect[0].type = xLaserBoltEmitter::FX_TYPE_SOUND;
    bolt.launch_effect[0].data.sound = xSndMgrGetSoundGroup(HASH_Omni_bolt_fire);
    bolt.laser.attach_effects(xLaserBoltEmitter::FX_WHEN_LAUNCH, bolt.launch_effect, ARRAY_LENGTH(bolt.launch_effect));

    bolt.head_effect[0].type = xLaserBoltEmitter::FX_TYPE_DECAL_DIST;
    bolt.head_effect[0].orient = xLaserBoltEmitter::FX_ORIENT_PATH;
    bolt.head_effect[0].rate = 2.0f;
    bolt.head_effect[0].data.decal = &bolt.trail;
    bolt.head_effect[1].type = xLaserBoltEmitter::FX_TYPE_SOUND;
    bolt.head_effect[1].data.sound = xSndMgrGetSoundGroup(HASH_Omni_bolt_loop);
    bolt.laser.attach_effects(xLaserBoltEmitter::FX_WHEN_HEAD, bolt.head_effect, ARRAY_LENGTH(bolt.head_effect));

    bolt.impact_effect[0].type = xLaserBoltEmitter::FX_TYPE_CALLBACK;
    bolt.impact_effect[0].data.callback.fp = bolt_impact_callback;
    bolt.impact_effect[0].data.callback.context = NULL;
    bolt.impact_effect[1].type = xLaserBoltEmitter::FX_TYPE_SOUND;
    bolt.impact_effect[1].data.sound = xSndMgrGetSoundGroup(HASH_Omni_bolt_impact);
    bolt.laser.attach_effects(xLaserBoltEmitter::FX_WHEN_IMPACT, bolt.impact_effect, ARRAY_LENGTH(bolt.impact_effect));

    bolt.impact_explosion = zExplosion::find_type(HASH_Omnidroid_Bolt_Impact);

    bolt.decal_player_curve.reset(sizeof(xDecal::animix) / sizeof(F32), tweak::bolts::decal_player::curve,
                                  ARRAY_LENGTH(tweak::bolts::decal_player::curve));
    bolt.decal_player_curve.add_tweaks("NPC|boss|omnidroid|bolts|decal_player|anim|",
                                       (const char**)xDecal::animix_labels);
    bolt.decal_env_curve.reset(sizeof(xDecal::animix) / sizeof(F32), tweak::bolts::decal_env::curve,
                               ARRAY_LENGTH(tweak::bolts::decal_env::curve));
    bolt.decal_env_curve.add_tweaks("NPC|boss|omnidroid|bolts|decal_env|anim|", (const char**)xDecal::animix_labels);

    refresh_bolt_decals();
#endif
}

#if !IN_JUL19
void zNPCBossOmnidroid::refresh_bolt_decals()
{
    xDecal::set_default_emit_context(bolt.decal_player);
    bolt.decal_player.owner = IDTAG('O','M','N','1');
    bolt.decal_player.blend_mode = xDecal::BLEND_MODE_BRIGHT;
    bolt.decal_player.curve = &bolt.decal_player_curve;
    bolt.decal_player.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
    bolt.decal_player.hard_max_owned = 4;
    bolt.decal_player.max_owned = 0;
    bolt.decal_player.life = 6.0f;
    bolt.decal_player.accel_aging = 0.0f;
    bolt.decal_player.max_dist = 1.2f;
    bolt.decal_player.size.x = 0.65f;
    bolt.decal_player.size.y = 0.65f;
    bolt.decal_player.texture = (RwTexture*)xSTFindAsset(HASH_omni_beam_flare);
    bolt.decal_player.uv[0].x = 0.1f;
    bolt.decal_player.uv[0].y = 0.1f;
    bolt.decal_player.uv[1].x = 0.9f;
    bolt.decal_player.uv[1].y = 0.9f;

    xDecal::set_default_emit_context(bolt.decal_env);
    bolt.decal_env.owner = IDTAG('O','M','N','2');
    bolt.decal_env.blend_mode = xDecal::BLEND_MODE_BRIGHT;
    bolt.decal_env.curve = &bolt.decal_env_curve;
    bolt.decal_env.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
    bolt.decal_env.hard_max_owned = 0;
    bolt.decal_env.max_owned = 0;
    bolt.decal_env.life = 4.0f;
    bolt.decal_env.accel_aging = 0.0f;
    bolt.decal_env.max_dist = 1.0f;
    bolt.decal_env.size.x = 2.0f;
    bolt.decal_env.size.y = 2.0f;
    bolt.decal_env.texture = (RwTexture*)xSTFindAsset(HASH_omni_beam_flare);
    bolt.decal_env.uv[0].x = 0.05f;
    bolt.decal_env.uv[0].y = 0.05f;
    bolt.decal_env.uv[1].x = 0.95f;
    bolt.decal_env.uv[1].y = 0.95f;
}

void zNPCBossOmnidroid::bolt_impact_callback(xLaserBoltEmitter::bolt& b, void*)
{
    zExplosion::emit(boss->bolt.impact_explosion, b.loc);

    if (b.hit_ent == ZPLAYER) {
        boss->bolt.hit_player_timer = 0.0f;

        xMat4x3 mat;
        xMat3x3LookVec5(mat, b.dir, g_Y3);
        F32 dist = -0.3f + b.hit_dist;
        mat.pos.x = b.origin.x + b.dir.x * dist;
        mat.pos.y = b.origin.y + b.dir.y * dist;
        mat.pos.z = b.origin.z + b.dir.z * dist;
        xDecal::emit(boss->bolt.decal_player, mat, 0x10);
    } else if (b.hit_ent == NULL) {
        xVec3 dir = b.hit_norm;
        dir.negate();

        xMat4x3 mat;
        xMat3x3LookVec4(mat, dir, g_X3);
        mat.pos.x = b.loc.x + -0.2f * dir.x;
        mat.pos.y = b.loc.y + -0.2f * dir.y;
        mat.pos.z = b.loc.z + -0.2f * dir.z;
        xDecal::emit_env(boss->bolt.decal_env, mat);
    }
}

void zNPCBossOmnidroid::setup_debris()
{
    bomb_debris_emitter.create();
}

void zNPCBossOmnidroid::reset_debris()
{
    bomb_debris_emitter.reset();
    bomb_debris_emitter.activate(tweak::rubble_bomb::debris_cfg);
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::update_debris(F32 dt)
{
}

void zNPCBossOmnidroid::emit_debris(const debris_region& deb, const xVec3& center)
{
    S32 emit = deb.emit_min;
    if (deb.emit_min < deb.emit_max) {
        emit += xrand_RandomInt32() % (deb.emit_max - deb.emit_min);
    }

    if (emit <= 0) {
        return;
    }

    xVec3* dir_buffer = (xVec3*)xMEMPUSHTEMP(emit * sizeof(xVec3));
    xRandUniformSpherePoints(dir_buffer, emit, 0.0f, 0.0f);

    const zTransientModelEmitter::config_type& cfg = bomb_debris_emitter.get_config();
    xVec3* dir = dir_buffer;
    while (emit > 0) {
        U32 rnd = xrand_RandomInt32(); // GUESSED NAME
        F32 yaw = (2.0f * M_PI / 4294967296.0f) * rnd - M_PI;
        F32 sin_yaw = isin(yaw); // GUESSED NAME
        F32 cos_yaw = icos(yaw); // GUESSED NAME

        xMat4x3 debris_mat;
        debris_mat.right.assign(cos_yaw, 0.0f, -sin_yaw);
        debris_mat.up.assign(0.0f, 1.0f, 0.0f);
        debris_mat.at.assign(sin_yaw, 0.0f, cos_yaw);

        F32 rr = xurand();
        F32 r = deb.radius_range * xsqr(rr);
        if (rnd & 1) {
            r = -r;
        }
        r = deb.radius + r;

        debris_mat.pos.assign(center.x + r * dir->x, center.y, center.z + r * dir->y);
        if (within_arena(debris_mat.pos, -cfg.overlap_radius)) {
            bomb_debris_emitter.spawn(debris_mat, -1.0f);
        }

        dir++;
        emit--;
    }

    xMEMPOPTEMP(dir_buffer);
}

void zNPCBossOmnidroid::bomb_exploded(z::rubble_bomb& bomb, F32 ground_y, void* context)
{
    if (ground_y > -HUGE) {
        xVec3 center = bomb.get_matrix().pos;
        center.y = ground_y;
        boss->emit_debris(*(const debris_region*)context, center);
    }
}

void zNPCBossOmnidroid::setup_rock_grab()
{
    refresh_impact_decal(rock_grab.decal, 3.0f);
    rock_grab.shrap_emitter.create();
}

void zNPCBossOmnidroid::reset_rock_grab()
{
    rock_grab.shrap_emitter.reset();
    rock_grab.shrap_emitter.activate(tweak::rubble_bomb::grab::shrapnel::cfg);
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::update_rock_grab(F32 dt)
{
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::start_rock_grab_effects(const xResponseCurve& shrap_rate, const xResponseCurve& debris_rate,
                                                const xResponseCurve& puff_rate, const xResponseCurve& trail_rate)
{
    rock_grab.shrap_emitted = (0.99f / 4294967296.0f) * xrand_RandomInt32();
    rock_grab.shrap_rate_curve = &shrap_rate;
    rock_grab.debris_emitted = (0.99f / 4294967296.0f) * xrand_RandomInt32();
    rock_grab.debris_rate_curve = &debris_rate;
    rock_grab.puff_emitted = (0.99f / 4294967296.0f) * xrand_RandomInt32();
    rock_grab.puff_rate_curve = &puff_rate;
    rock_grab.trail_emitted = (0.99f / 4294967296.0f) * xrand_RandomInt32();
    rock_grab.trail_rate_curve = &trail_rate;
}

void zNPCBossOmnidroid::stop_rock_grab_effects()
{
}

void zNPCBossOmnidroid::update_rock_grab_effects(F32 time, F32 dt)
{
    xVec3 claw_loc;
    S32 leg = get_leg_index(0); // GUESSED NAME
    xModelGetBoneLocationScaled(claw_loc, *boss->model, tweak::legs::first_bone[leg] + 6);

    bool land = false; // GUESSED NAME
    if (time <= rock_grab.debris_rate_curve->start_t() && time + dt > rock_grab.debris_rate_curve->start_t()) {
        land = true;
    }

    if (land) {
        rock_grab.ground_loc.assign(claw_loc.x, mat.pos.y, claw_loc.z);
    }

    if (time >= rock_grab.shrap_rate_curve->start_t() && time < rock_grab.shrap_rate_curve->end_t()) {
        F32 shrap_rate;
        rock_grab.shrap_rate_curve->eval_linear(time, &shrap_rate);
        rock_grab.shrap_emitted += shrap_rate * dt;
        S32 shrap_emit = (S32)rock_grab.shrap_emitted;
        if (shrap_emit > 0) {
            xMat4x3 shrap_mat;
            shrap_mat.right.assign(0.0f, 0.0f, 1.0f);
            shrap_mat.up.assign(1.0f, 0.0f, 0.0f);
            shrap_mat.at.assign(0.0f, 1.0f, 0.0f);
            shrap_mat.pos.x = claw_loc.x;
            shrap_mat.pos.y = 0.5f + mat.pos.y;
            shrap_mat.pos.z = claw_loc.z;
            rock_grab.shrap_emitted -= shrap_emit;
            rock_grab.shrap_emitter.spawn(shrap_mat, shrap_emit);
        }
    }

    if (time >= rock_grab.debris_rate_curve->start_t() && time < rock_grab.debris_rate_curve->end_t()) {
        F32 debris_rate;
        rock_grab.debris_rate_curve->eval_linear(time, &debris_rate);
        rock_grab.debris_emitted += debris_rate * dt;
        S32 debris_emit = (S32)rock_grab.debris_emitted;
        if (debris_emit > 0) {
            debris_region deb;
            deb.emit_min = deb.emit_max = debris_emit;
            deb.radius = 1.0f;
            deb.radius_range = 0.2f;
            emit_debris(deb, rock_grab.ground_loc);
        }
    }

    if (time >= rock_grab.puff_rate_curve->start_t() && time < rock_grab.puff_rate_curve->end_t()) {
        F32 puff_rate;
        rock_grab.puff_rate_curve->eval_linear(time, &puff_rate);
        rock_grab.puff_emitted += puff_rate * dt;
        S32 puff_emit = (S32)rock_grab.puff_emitted;
        if (puff_emit > 0) {
            xVec3 puff_center = { claw_loc.x, mat.pos.y, claw_loc.z };
            xVec3* puff_loc = (xVec3*)xMEMPUSHTEMP(puff_emit * sizeof(xVec3));
            xVec3* puff_vel = (xVec3*)xMEMPUSHTEMP(puff_emit * sizeof(xVec3));
            get_stomp_placement(puff_loc, puff_vel, puff_emit, puff_center, 1.0f, 6.0f, 11.0f, -2.0f, 5.0f);
            zParticleCustomEmitDust(puff_loc, puff_vel, puff_emit, 0.7f, 0.4f, 0.7f - 0.4f, 0.4f, 0.7f - 0.4f, 0.5f,
                                    dt);
            xMEMPOPTEMP(puff_vel);
            xMEMPOPTEMP(puff_loc);
        }
    }

    if (time >= rock_grab.trail_rate_curve->start_t() && time < rock_grab.trail_rate_curve->end_t()) {
        F32 trail_rate;
        rock_grab.trail_rate_curve->eval_linear(time, &trail_rate);
        rock_grab.trail_emitted += trail_rate * dt;
        S32 trail_emit = (S32)rock_grab.trail_emitted;
        if (trail_emit > 0) {
            xVec3* trail_loc = (xVec3*)xMEMPUSHTEMP(trail_emit * sizeof(xVec3));
            xVec3* trail_vel = (xVec3*)xMEMPUSHTEMP(trail_emit * sizeof(xVec3));
            F32 trail_radius = 0.6f * tweak::scale[variant];
            F32 cx = claw_loc.x, cy = claw_loc.y, cz = claw_loc.z;
            for (S32 i = 0; i < trail_emit; i++) {
                F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
                F32 zdir = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
                F32 r = xsqrt(1.0f - xsqr(zdir)); // GUESSED NAME
                F32 xdir = r * icos(ang), ydir = r * isin(ang);
                F32 velmag = (4.0f / 4294967296.0f) * xrand_RandomInt32() + 3.0f;
                trail_loc[i].assign(cx + trail_radius * xdir, cy + trail_radius * ydir, cz + trail_radius * zdir);
                trail_vel[i].assign(velmag * xdir, velmag * ydir, velmag * zdir);
            }

            zParticleCustomEmitDust(trail_loc, trail_vel, trail_emit, 0.5f, 0.6f, 1.0f - 0.6f, 0.6f, 1.0f - 0.6f,
                                    0.0f, dt);
            xMEMPOPTEMP(trail_vel);
            xMEMPOPTEMP(trail_loc);
        }
    }

    if (land) {
        F32 rot = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32() - M_PI;
        F32 sin_rot = isin(rot); // GUESSED NAME
        F32 cos_rot = icos(rot); // GUESSED NAME

        xMat4x3 decal_mat;
        decal_mat.right.assign(sin_rot, 0.0f, cos_rot);
        decal_mat.up.assign(-cos_rot, 0.0f, sin_rot);
        decal_mat.at.assign(0.0f, -1.0f, 0.0f);
        decal_mat.pos = rock_grab.ground_loc;
        decal_mat.pos.y += 0.2f;
        xDecal::emit_env(rock_grab.decal, decal_mat);
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::setup_impact_decal()
{
    for (S32 i = 0; i < MAX_VARIANT; i++) {
        impact_decal.curve[i].reset(sizeof(xDecal::animix) / sizeof(F32), tweak::impact_decal::cfg[i].curve,
                                    tweak::impact_decal::cfg[i].curve_size);
    }
}

void zNPCBossOmnidroid::refresh_impact_decal(xDecal::emit_context& decal, F32 scale)
{
    xDecal::set_default_emit_context(decal);
    scale *= tweak::scale[boss->variant];
    const impact_decal_config& cfg = tweak::impact_decal::cfg[boss->variant];
    decal.owner = IDTAG('O','M','N','3');
    decal.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
    decal.priority = 0;
    decal.max_owned = 5;
    decal.life = cfg.life;
    decal.max_dist = 0.5f;
    decal.size.x = cfg.size_x * scale;
    decal.size.y = cfg.size_y * scale;
    decal.blend_mode = cfg.blend_mode;
    decal.texture = (RwTexture*)xSTFindAsset(HASH_omni_crater);
    decal.uv[0].assign(0.0f, 0.0f);
    decal.uv[1].assign(1.0f, 1.0f);
    decal.curve = &impact_decal.curve[boss->variant];

    if (cfg.pause_time >= 0.0f) {
        decal.flags |= xDecal::emit_context::FLAG_PAUSE;
        if (cfg.pause_time <= cfg.life) {
            decal.pause_time = cfg.pause_time;
        } else {
            decal.pause_time = cfg.life;
        }
    }

    const xDecal::curve_node* node = (const xDecal::curve_node*)decal.curve->get_curve();
    const xDecal::curve_node* end_node = node + decal.curve->nodes();
    for (; node != end_node; node++) {
        if (node->ani.scale_x != 1.0f && node->ani.scale_y != 1.0f) {
            decal.flags |= xDecal::emit_context::FLAG_ANIM_UV;
            break;
        }
    }
}
#endif

void zNPCBossOmnidroid::refresh_phase()
{
#if IN_JUL19
    S32 phases = variant_phases[variant];
    S32 rounds = phases / 2 + 1;
    F32 phase_health[2] = { (tweak::max_health[variant] - 10.0f * (rounds - 1)) / rounds, 10.0f };
    F32 health_lost = hurt;
    S32 new_phase = 0;

    for (; new_phase < phases; new_phase++) {
        health_lost -= phase_health[new_phase & 1];
        if (health_lost <= 0.0f) {
            break;
        }
    }

    phase = new_phase;
    ZPLAYER->pBossMeter->set_stage_completed(new_phase);
#else
    if (flag.phase_locked) {
        return;
    }

    S32 phases = variant_phases[variant];
    F32 stage_hurt = tweak::max_health[variant] / (phases / 2); // GUESSED NAME
    S32 old_phase = phase; // GUESSED NAME
    S32 stage = (S32)(hurt / stage_hurt); // GUESSED NAME
    F32 stage_health = stage_hurt - (hurt - stage * stage_hurt); // GUESSED NAME
    phase = stage * 2;
    if (stage_health <= (1.0f / 3.0f) * stage_hurt) {
        phase++;
    }

    phase = CLAMP(phase, 0, phases);
    if (phase != old_phase) {
        if (!(phase & 1)) {
            hurt = stage * stage_hurt;
        }

        active_state->phase_change();
    }
#endif
}

#if IN_JUL19
// GUESSED NAMES: args
void zNPCBossOmnidroid::hit_body(F32 damage, zHitSource source)
{
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::hit_head(S32 index, F32 damage, zHitSource source)
{
    if (flag.invulnerable) {
        return;
    }

    hit_state.where = index == 0 ? HIT_WHERE_HEAD_TOP : HIT_WHERE_HEAD_BOTTOM;
    hurt += 0.5f * damage;
    refresh_phase();
    set_state(STATE_HIT, true);
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::hit_leg(S32 index, F32 damage, zHitSource source)
{
    if (flag.invulnerable) {
        return;
    }

    hurt += 0.25f * damage;
    refresh_phase();
    hit_state.where = damage >= 15.0f ? HIT_WHERE_HEAVY : HIT_WHERE_LIGHT;
    hit_state.index = index;
    set_state(STATE_HIT, true);
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::hit_claw(S32 index, F32 damage, zHitSource source)
{
    if (flag.invulnerable) {
        return;
    }

    hurt += 0.25f * damage;
    refresh_phase();
    hit_state.where = damage >= 15.0f ? HIT_WHERE_HEAVY : HIT_WHERE_LIGHT;
    hit_state.index = index;
    set_state(STATE_HIT, true);
}
#endif

#if !IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::refresh_hud()
{
    S32 phases = variant_phases[variant];
    F32 stage_hurt = tweak::max_health[variant] / (phases / 2);
    S32 stage = phase / 2;
    F32 stage_health = stage_hurt - (hurt - stage * stage_hurt);
    stage_health = CLAMP(stage_health, 0.0f, stage_hurt);
    ZPLAYER->pBossMeter->set_stage_completed(stage);

    F32 health = stage_health / stage_hurt;
    if (phase == phases) {
        health = 0.0f;
    }

    ZPLAYER->pBossMeter->set_health(health);
}

void zNPCBossOmnidroid::hit(hit_where_enum where, F32 damage, S32 index)
{
    if (flag.invulnerable) {
        return;
    }

    if (hit_context.timer < hit_context.rehit_time) {
        return;
    }

    if ((where == HIT_WHERE_LEG || where == HIT_WHERE_CLAW) &&
        (flag.legs_invulnerable || legs[index].flag.invulnerable)) {
        return;
    }

    hit_context.index = index;
    hit_context.where_original = where;
    hit_context.damage_original = damage;

    switch (where) {
    case HIT_WHERE_LEG:
    case HIT_WHERE_CLAW:
        if (damage >= 15.0f) {
            hit_context.damage = 0.4f * damage;
            hit_context.where = HIT_WHERE_BALLS;
            hit_context.anim_state = AS_HIT_BALLS;
            hit_context.rehit_time = 100.0f;
            hit_context.exit_time = 0.45f;
        } else {
            hit_context.damage = damage * (where == HIT_WHERE_LEG ? 0.3f : 0.3f);
            hit_context.where = HIT_WHERE_LEG;
            hit_context.anim_state = AS_HIT_LEG;
            hit_context.rehit_time = 0.15f;
            hit_context.exit_time = 0.05f;
        }
        break;
    case HIT_WHERE_HEAD_TOP:
        hit_context.where = HIT_WHERE_HEAD_TOP;
        hit_context.damage = 0.8f * damage;
        hit_context.anim_state = AS_HIT_HEAD_TOP;
        hit_context.rehit_time = 100.0f;
        hit_context.exit_time = 0.5f;
        break;
    case HIT_WHERE_HEAD_BOTTOM:
        hit_context.where = HIT_WHERE_HEAD_BOTTOM;
        hit_context.damage = damage;
        hit_context.anim_state = AS_HIT_HEAD_BOTTOM;
        hit_context.rehit_time = 100.0f;
        hit_context.exit_time = 0.5f;
        break;
    case HIT_WHERE_CLAWRANG:
        hit_context.where = HIT_WHERE_BALLS;
        hit_context.damage = 0.6f * damage;
        hit_context.anim_state = AS_HIT_BALLS;
        hit_context.rehit_time = 100.0f;
        hit_context.exit_time = 0.45f;
        break;
    case HIT_WHERE_BALLS:
    default:
        hit_context.where = HIT_WHERE_NONE;
        hit_context.damage = 0.0f;
        hit_context.anim_state = AS_INVALID;
        hit_context.rehit_time = 0.0f;
        hit_context.exit_time = 0.0f;
        break;
    }

    if (hit_context.where == HIT_WHERE_NONE) {
        return;
    }

    hit_context.timer = 0.0f;
    F32 max_rehit_time = anim_duration(hit_context.anim_state) - hit_context.exit_time;
    if (hit_context.rehit_time > max_rehit_time) {
        hit_context.rehit_time = max_rehit_time;
    }

    hurt += hit_context.damage;
    stats::add("Damage Delt", hit_context.damage);
    refresh_phase();
    refresh_hud();

    if (!active_state->override_hit()) {
        set_state(STATE_HIT, true);
    }
}

F32 zNPCBossOmnidroid::hit_response_time() const
{
    switch (hit_context.where) {
    case HIT_WHERE_HEAD_TOP:
    case HIT_WHERE_HEAD_BOTTOM:
        return anim_duration(hit_context.anim_state);
    case HIT_WHERE_BALLS:
    case HIT_WHERE_LEG:
        return anim_duration(hit_context.anim_state);
    case HIT_WHERE_CLAW:
        break;
    }

    return 0.0f;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::hit_respond()
{
    if (hit_context.where == HIT_WHERE_NONE) {
        return;
    }

    flag.face_player = false;

    switch (hit_context.where) {
    case HIT_WHERE_HEAD_TOP:
        get_top_head().play_hit_anim();
        anim_set_state(hit_context.anim_state, -1.0f, true);
        hit_context.response_state = HIT_RESPONSE_ANIMATE;
        break;
    case HIT_WHERE_HEAD_BOTTOM:
        get_bottom_head().play_hit_anim();
        anim_set_state(hit_context.anim_state, -1.0f, true);
        hit_context.response_state = HIT_RESPONSE_ANIMATE;
        break;
    case HIT_WHERE_BALLS: {
        cancel_next_facing();
        S32 current = get_facing();
        S32 facing0 = (hit_context.index + MAX_LEG) % MAX_LEG;
        S32 facing1 = (hit_context.index + MAX_LEG - 1) % MAX_LEG;
        if (current != facing0 && current != facing1) {
            if (facing.prev == facing0) {
                set_facing(facing0, 0.1f);
            } else if (facing.prev == facing1) {
                set_facing(facing1, 0.1f);
            } else {
                S32 dist0 = facing0 - current;
                if (dist0 > MAX_LEG / 2) {
                    dist0 = MAX_LEG - dist0;
                } else if (dist0 < -(MAX_LEG / 2)) {
                    dist0 += MAX_LEG;
                }

                S32 dist1 = facing1 - current;
                if (dist1 > MAX_LEG / 2) {
                    dist1 = MAX_LEG - dist1;
                } else if (dist1 < -(MAX_LEG / 2)) {
                    dist1 += MAX_LEG;
                }

                if (dist0 < dist1) {
                    set_facing(facing0, 0.1f);
                } else {
                    set_facing(facing1, 0.1f);
                }
            }
        }

        balls_ache_timer = 4.5f;
        balls_hits++;
        anim_set_state(hit_context.anim_state, -1.0f, true);
        hit_context.response_state = HIT_RESPONSE_ANIMATE;
        break;
    }
    case HIT_WHERE_LEG:
        set_facing(hit_context.index % MAX_LEG, 0.1f);
        anim_set_state(AS_HIT_LEG, -1.0f, true);
        hit_context.response_state = HIT_RESPONSE_ANIMATE;
        break;
    case HIT_WHERE_CLAW:
        break;
    }
}

void zNPCBossOmnidroid::hit_update(F32 dt)
{
    balls_ache_timer -= dt;
    if (balls_ache_timer <= 0.0f) {
        balls_hits = 0;
    }

    switch (hit_context.response_state) {
    case HIT_RESPONSE_WAIT:
        if (!blending_facing()) {
            anim_set_state(hit_context.anim_state, -1.0f, true);
            hit_context.response_state = HIT_RESPONSE_ANIMATE;
        }
        break;
    case HIT_RESPONSE_ANIMATE:
        if (anim_time_remaining() <= hit_context.exit_time + dt) {
            hit_cancel();
        }
        break;
    }
}

void zNPCBossOmnidroid::hit_cancel()
{
    flag.face_player = true;
    hit_context.response_state = HIT_RESPONSE_NONE;
}

bool zNPCBossOmnidroid::hit_finished() const
{
    return hit_context.response_state == HIT_RESPONSE_NONE;
}
#endif

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::get_scaled_matrix(xMat4x3& scaled_mat) const
{
    F32 scale = tweak::scale[variant];
    xMat3x3MulScaleC(&scaled_mat, &mat, scale, scale, scale);
    scaled_mat.pos = mat.pos;
}

// GUESSED NAMES: args, locals
#if IN_JUL19
void zNPCBossOmnidroid::clamp_by_arena(xVec3& loc) const
#else
void zNPCBossOmnidroid::clamp_by_arena_circle(xVec3& loc) const
#endif
{
    F32 dx = loc.x - arena.center.x;
    F32 dz = loc.z - arena.center.z;
    F32 dist2 = xsqr(dx) + xsqr(dz);
    if (dist2 <= xsqr(arena.radius)) {
        return;
    }

    F32 scale = arena.radius * xinvsqrt(dist2);
    loc.x = arena.center.x + dx * scale;
    loc.z = arena.center.z + dz * scale;
}

#if !IN_JUL19
bool zNPCBossOmnidroid::clamp_by_arena_extent(xVec3& loc, F32 expand) const
{
    if (boss->within_arena(loc, expand)) {
        return false;
    }

    nearest_arena_border_point(loc, expand);
    return true;
}

void zNPCBossOmnidroid::nearest_arena_border_point(xVec3& loc, F32 expand) const
{
    F32 Cx = loc.x - arena.center.x;
    F32 Cz = loc.z - arena.center.z;
    F32 best_Px, best_Pz;
    F32 best_dist2 = HUGE;

    const arena_extent* extent0 = arena.extents + arena.extents_size - 1;
    const arena_extent* extent1 = arena.extents;
    const arena_extent* end_extent1 = extent1 + arena.extents_size;
    for (; extent1 != end_extent1; extent0 = extent1, extent1++) {
        F32 Ax, Az, Bx, Bz;
        get_arena_point(Ax, Az, *extent0, expand);
        get_arena_point(Bx, Bz, *extent1, expand);

        F32 Px, Pz;
        xMath2NearestPointOnLine(Px, Pz, Cx, Cz, Ax, Az, Bx, Bz);
        F32 CPx = Px - Cx;
        F32 CPz = Pz - Cz;
        F32 dist2 = xsqr(CPx) + xsqr(CPz);
        if (dist2 < best_dist2) {
            best_Px = Px;
            best_Pz = Pz;
            best_dist2 = dist2;
        }
    }

    loc.x = best_Px + arena.center.x;
    loc.z = best_Pz + arena.center.z;
}

F32 zNPCBossOmnidroid::clip_ray_by_arena(F32 Cx, F32 Cz, F32 Vx, F32 Vz, F32 dist, F32 expand) const
{
    const arena_extent* extent0 = arena.extents + arena.extents_size - 1;
    const arena_extent* extent1 = arena.extents;
    const arena_extent* end_extent1 = extent1 + arena.extents_size;
    for (; extent1 != end_extent1; extent0 = extent1, extent1++) {
        F32 Ax, Az, Bx, Bz;
        get_arena_point(Ax, Az, *extent0, expand);
        get_arena_point(Bx, Bz, *extent1, expand);

        F32 ABx = Bx - Ax;
        F32 ABz = Bz - Az;
        if (Vx * ABz > Vz * ABx) {
            continue;
        }

        F32 denom = ABx * Vz - Vx * ABz;
        if (xabs(denom) < EPSILON) {
            continue;
        }

        F32 idenom = 1.0f / denom;
        F32 ACx = Cx - Ax; // GUESSED NAME
        F32 ACz = Cz - Az; // GUESSED NAME
        F32 s = idenom * (ACx * Vz - Vx * ACz);
        if (s < 0.0f || s > 1.0f) {
            continue;
        }

        F32 t = idenom * (Cx * ABz - ABx * Cz + Bx * Az - Ax * Bz);
        if (dist > t) {
            dist = t;
        }
    }

    return dist;
}

// GUESSED NAMES: args, locals
F32 zNPCBossOmnidroid::clip_ray_by_arena_far(F32 Cx, F32 Cz, F32 Vx, F32 Vz, F32 expand, S32* extent) const
{
    F32 best_t = -HUGE;
    F32 best_s;
    const arena_extent* best_extent0;
    const arena_extent* best_extent1;

    const arena_extent* extent0 = arena.extents + arena.extents_size - 1;
    const arena_extent* extent1 = arena.extents;
    const arena_extent* end_extent1 = extent1 + arena.extents_size;
    for (; extent1 != end_extent1; extent0 = extent1, extent1++) {
        F32 Ax, Az, Bx, Bz;
        get_arena_point(Ax, Az, *extent0, expand);
        get_arena_point(Bx, Bz, *extent1, expand);

        F32 ABx = Bx - Ax;
        F32 ABz = Bz - Az;
        F32 denom = ABx * Vz - ABz * Vx;
        if (xabs(denom) < EPSILON) {
            continue;
        }

        F32 idenom = 1.0f / denom;
        F32 ACx = Cx - Ax;
        F32 ACz = Cz - Az;
        F32 s = idenom * (ACx * Vz - Vx * ACz);
        if (s < 0.0f || s > 1.0f) {
            continue;
        }

        F32 t = idenom * (Cx * ABz - ABx * Cz + Bx * Az - Ax * Bz);
        if (t > best_t) {
            best_t = t;
            best_extent0 = extent0;
            best_s = s;
            best_extent1 = extent1;
        }
    }

    if (extent) {
        if (best_t == -HUGE) {
            *extent = 0;
        } else if (best_s < 0.5f) {
            *extent = best_extent0 - arena.extents;
        } else {
            *extent = best_extent1 - arena.extents;
        }
    }

    return best_t;
}

bool zNPCBossOmnidroid::within_arena(F32 Cx, F32 Cz, F32 expand) const
{
    S32 in = 0;

    const arena_extent* extent0 = arena.extents + arena.extents_size - 1;
    const arena_extent* extent1 = arena.extents;
    const arena_extent* end_extent1 = extent1 + arena.extents_size;
    for (; extent1 != end_extent1; extent0 = extent1, extent1++) {
        F32 Ax, Az, Bx, Bz;
        get_arena_point(Ax, Az, *extent0, expand);
        get_arena_point(Bx, Bz, *extent1, expand);

        if ((Az < Cz && Bz >= Cz) || (Bz < Cz && Az >= Cz)) {
            F32 t = (Cz - Az) / (Bz - Az); // GUESSED NAME
            if (Ax + t * (Bx - Ax) < Cx) {
                in ^= 1;
            }
        }
    }

    return in != 0;
}
#endif

// GUESSED NAMES: args
F32 zNPCBossOmnidroid::get_yaw_to_target(const xVec3& target) const
{
    return xatan2(target.x - mat.pos.x, target.z - mat.pos.z);
}

F32 zNPCBossOmnidroid::get_body_radius() const
{
    return 2.4f * tweak::scale[variant];
}

#if IN_JUL19
F32 zNPCBossOmnidroid::get_ground_y() const
{
    return -0.5f + arena.center.y;
}
#endif

#if !IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::refresh_ground_y()
{
    xMat4x3 body_mat;
    xModelGetBoneMatScaled(body_mat, *boss->model, 3);

    xRay3 ray;
    xMat4x3Toworld(&ray.origin, &body_mat, &tweak::collision::body::offset);
    ray.dir.assign(0.0f, -1.0f, 0.0f);
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
    ray.min_t = 0.0f;
    ray.max_t = 100.0f;

    xCollis coll;
    coll.flags = 0;
    xRayHitsSceneFlags(globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_ENV);

    if (coll.flags & k_HIT_IT) {
        ground_y = ray.origin.y - coll.dist;
    } else {
        ground_y = -1000.0f;
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::update_targetting()
{
    const xVec3& loc = xEntGetFrame(ZPLAYER)->pos;
    F32 dx = loc.x - mat.pos.x;
    F32 dz = loc.z - mat.pos.z;
    F32 min_dist = tweak::heads::target_dist_min[variant];
    flag.targetted = xsqr(dx) + xsqr(dz) < xsqr(min_dist);
}
#endif

// GUESSED NAMES: locals
S32 zNPCBossOmnidroid::at_perch() const
{
    S32 i;
    for (i = 0; i < perches_size; i++) {
        const xVec3& loc = perches[i].mat.pos;
        if (xabs(mat.pos.x - loc.x) <= 0.01f && xabs(mat.pos.y - loc.y) <= 0.01f && xabs(mat.pos.z - loc.z) <= 0.01f) {
            break;
        }
    }

    if (i >= perches_size) {
        i = -1;
    }

    return i;
}

// GUESSED NAMES: locals
bool zNPCBossOmnidroid::near_player() const
{
    const xVec3* center = xEntGetCenter(ZPLAYER);
    F32 dx = mat.pos.x - center->x;
    F32 dz = mat.pos.z - center->z;
#if IN_JUL19
    return xsqr(dx) + xsqr(dz) <= xsqr(8.0f);
#else
    F32 dist = 12.0f * tweak::scale[boss->variant];
    return xsqr(dx) + xsqr(dz) <= xsqr(dist);
#endif
}

void zNPCBossOmnidroid::die()
{
    flag.dead = true;
#if IN_JUL19
    flags &= (U8)~k_XENT_IS_VISIBLE;
    xGridRemove(&gridb);
#else
    flag.ready_to_die = false;
#endif

    zCamPlayer* player_cam = zCamGetDefault();
    player_cam->reset_secondary_target();

    for (S32 i = 0; i < MAX_HEAD; i++) {
        heads[i].death();
    }

    for (S32 i = 0; i < MAX_LEG; i++) {
        legs[i].death();
        clawrangs[i].death();
    }

    state_type** state = states;
    state_type** end_state = state + MAX_STATE;
    for (; state != end_state; state++) {
        (*state)->death();
    }

    action_type** action = actions;
    action_type** end_action = action + MAX_ACTION;
    for (; action != end_action; action++) {
        (*action)->death();
    }

    ZPLAYER->pBossMeter->set_stage_count(0);
#if !IN_JUL19
    stats::add("Killed", 1.0f);
#endif
    zEntEvent(this, eEventDeath);
}

#if !IN_JUL19
void zNPCBossOmnidroid::get_stomp_placement(xVec3* loc, xVec3* vel, S32 size, const xVec3& center, F32 radius,
                                            F32 xzvel_min, F32 xzvel_max, F32 yvel_min, F32 yvel_max) const
{
    radius *= tweak::scale[boss->variant];
    F32 cx = center.x, cy = center.y, cz = center.z;
    F32 xzvel_scale = (1.0f / 4294967296.0f) * (xzvel_max - xzvel_min);
    F32 yvel_scale = (1.0f / 4294967296.0f) * (yvel_max - yvel_min);

    for (S32 i = 0; i < size; i++) {
        F32 rr = radius * xurand();
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32() - M_PI;
        F32 sin_ang = isin(ang); // GUESSED NAME
        F32 cos_ang = icos(ang); // GUESSED NAME
        loc[i].assign(cx + rr * sin_ang, cy, cz + rr * cos_ang);

        F32 yvel = yvel_min + yvel_scale * xrand_RandomInt32(); // GUESSED NAME
        F32 xzvel = xzvel_min + xzvel_scale * xrand_RandomInt32();
        vel[i].assign(xzvel * sin_ang, yvel, xzvel * cos_ang);
    }
}

// GUESSED NAMES: args, locals
bool zNPCBossOmnidroid::check_hit_connect(xEnt& ent, zCombatDamageInfo& info) const
{
    if (flag.invulnerable) {
        return false;
    }

    if (hit_context.timer < hit_context.rehit_time) {
        return false;
    }

    S32 index = get_head(ent);
    if (index != -1) {
        return heads[index].vulnerable();
    }

    index = get_leg(ent);
    if (index != -1) {
        return legs[index].vulnerable();
    }

    index = get_clawrang(ent);
    if (index != -1) {
        return clawrangs[index].check_slam_hit(info) > 0;
    }

    return true;
}

// GUESSED NAMES: locals
F32 zNPCBossOmnidroid::gimme_throw_delay() const
{
    for (z::rubble_system::chunk_list::node_type *rc = boss->rubble_system.rubble_chunks.begin(),
                                                 *end_rc = boss->rubble_system.rubble_chunks.end();
         rc != end_rc; rc = rc->next) {
        F32 t = rc->value.time_to_target();
        if (t <= 0.0f) {
            continue;
        }

        if (t > 0.5f) {
            return 0.0f;
        }

        return 0.1f + t;
    }

    return 0.0f;
}
#endif

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::next_state()
{
    start_choice();
    add_choices(standard_action_choices);
    add_choices(phase_action_choices[variant][phase]);
#if IN_JUL19
    action_type* action = actions[make_choice()];
    action->initiate();
#else
    action_chosen = make_choice();

    action_type* action = actions[action_chosen.action];
    action->initiate(action_chosen);
    if (action->historically_significant()) {
        add_action_history(action_chosen);
    }
#endif

    return action->get_state();
}

#if !IN_JUL19
// GUESSED NAMES: args
void zNPCBossOmnidroid::add_action_history(const action_choice_data& choice)
{
    action_history_start--;
    if (action_history_start < 0) {
        action_history_start = 63;
    }

    if (action_history_size < 64) {
        action_history_size++;
    }

    action_history[action_history_start] = choice;
}

F32 zNPCBossOmnidroid::get_historical_probability(action_enum id) const
{
    xTWEAKABLE F32* prob = historical_probabilities[id];
    if (prob[0] == 1.0f) {
        F32 last_prob = 1.0f;
        for (S32 i = 1; i < action_history_size; i++) {
            if (prob[i] == -HUGE) {
                break;
            }

            if (action_history[(action_history_start + i - 1) & 63].action != id) {
                break;
            }

            last_prob = prob[i];
        }

        return last_prob;
    }

    for (S32 i = 0; i < action_history_size; i++) {
        if (prob[i] == -HUGE) {
            break;
        }

        if (action_history[(action_history_start + i) & 63].action == id) {
            return prob[i];
        }
    }

    return 1.0f;
}

// GUESSED NAMES: args, locals
S32 zNPCBossOmnidroid::get_last_usage(action_enum action, S32 history) const
{
    if (history > action_history_size) {
        history = action_history_size;
    }

    for (S32 i = 0; i < history; i++) {
        if (action_history[(i + action_history_start) & 63].action == action) {
            return i;
        }
    }

    return history;
}
#endif

void zNPCBossOmnidroid::start_choice()
{
    choices_size = 0;
    choice_priority = -1;
}

void zNPCBossOmnidroid::add_choices(const action_choice_data* action_choices)
{
    for (const action_choice_data* choice = action_choices; choice->action != ACTION_INVALID; choice++) {
        action_type* action = actions[choice->action];
        action->refresh();
#if !IN_JUL19
        if (choice->probability < 0.0f) {
            continue;
        }

        F32 probability = action->adjust_probability(choice->probability);
        if (probability < 0.0f) {
            continue;
        }
#endif

        S32 priority = action->priority();
        if (priority < choice_priority) {
            continue;
        }

        if (!action->ready()) {
            continue;
        }

        if (priority > choice_priority) {
            choices_size = 0;
            choice_priority = priority;
        }

        choices[choices_size] = *choice;
#if !IN_JUL19
        choices[choices_size].probability = probability;
#endif
        choices_size++;
    }
}

#if IN_JUL19
zNPCBossOmnidroid::action_enum zNPCBossOmnidroid::make_choice()
#else
zNPCBossOmnidroid::action_choice_data& zNPCBossOmnidroid::make_choice()
#endif
{
    action_choice_data* choice = choices;
    action_choice_data* end_choice = choices + choices_size;
    F32 total_probability = 0.0f;
    for (; choice != end_choice; choice++) {
#if IN_JUL19
        choice->probability = actions[choice->action]->adjust_probability(choice->probability);
#endif
        total_probability += choice->probability;
    }

    F32 rval = total_probability * xurand();
    for (choice = choices; choice != end_choice; choice++) {
        if (rval <= choice->probability) {
#if IN_JUL19
            return choice->action;
#else
            return *choice;
#endif
        }

        rval -= choice->probability;
    }

#if IN_JUL19
    return end_choice[-1].action;
#else
    return end_choice[-1];
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::head_type::setup()
{
#if !IN_JUL19
    S32 index = this - boss->heads;
    flags = 0;
#endif
    eye_model = _load_model(HASH_omni_eye, tweak::scale[boss->variant]);
    setup_collision();
#if !IN_JUL19
    flare_raster = load_raster(HASH_omni_beam_flare);
    hit_explosion.type = tweak::heads::hit_explosion[index].type == 0
                             ? -1
                             : zExplosion::find_type(tweak::heads::hit_explosion[index].type);

    if (index == 0) {
        static const struct
        {
            F32 t;
            F32 value;
        } curve_top[4] = { { 0.0f, 1.0f }, { 0.2f, 0.0f }, { 0.7f, 0.0f }, { 1.7f, 1.0f } };
        hit_anim.curve.reset(1, curve_top, ARRAY_LENGTH(curve_top));
    } else {
        static const struct
        {
            F32 t;
            F32 value;
        } curve_bottom[4] = { { 0.0f, 1.0f }, { 0.2f, 0.0f }, { 0.7f, 0.0f }, { 1.7f, 1.0f } };
        hit_anim.curve.reset(1, curve_bottom, ARRAY_LENGTH(curve_bottom));
    }
#endif
}

void zNPCBossOmnidroid::head_type::reset()
{
#if !IN_JUL19
    if (flags & 0x20) {
        zThrowableSystemRemoveTarget(&throw_target);
    }

    if (flags & 0x80) {
        hit_explosion.emitter.stop();
    }
#endif

    flags = 0;
    flags |= 0x1;
    yaw_goal = 0.0f;
    pitch_goal = 0.0f;
#if !IN_JUL19
    reset_turn_speed();
#endif
}

void zNPCBossOmnidroid::head_type::post_reset()
{
    refresh_goal();
    yaw = yaw_goal;
    yaw_vel = 0.0f;
    pitch = pitch_goal;
    pitch_vel = 0.0f;
}

void zNPCBossOmnidroid::head_type::death()
{
    xGridRemove(&bound.ent.gridb);
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::head_type::update(F32 dt)
{
    if (flags & 0x1) {
        target = *xEntGetCenter(ZPLAYER);
    }

#if !IN_JUL19
    update_hit_anim(dt);
    update_hit_explosion(dt);
#endif
    update_height(dt);
    apply_height();
    refresh_goal();

    if (flags & 0x2) {
        if (flags & 0x4) {
            yaw = yaw_goal;
            yaw_vel = 0.0f;
            pitch = pitch_goal;
            pitch_vel = 0.0f;
            flags &= ~0x4;
        }

        interpolate_rotation(dt);
        apply_rotation();
    }

    refresh_collision();

#if !IN_JUL19
    bool targetable = (flags & 0x2) && !boss->flag.invulnerable && !boss->flag.targetted &&
                      this == &boss->get_top_head();
    if (targetable && !(flags & 0x20)) {
        zThrowableSystemAddTarget(&throw_target, 10, true);
        flags |= 0x20;
    } else if (!targetable && (flags & 0x20)) {
        zThrowableSystemRemoveTarget(&throw_target);
        flags &= ~0x20;
    }

    xModelGetBoneLocationScaled(eye_loc, *boss->model, tweak::heads::eye_bone[this - boss->heads]);
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::head_type::render()
{
    if (!(flags & 0x2)) {
        return;
    }

    S32 eye_bone = tweak::heads::eye_bone[this - boss->heads];
    xMat4x3& eye_mat = *(xMat4x3*)eye_model->Mat;
    xMat4x3 mat;
    xModelGetBoneMatScaled(mat, *boss->model, eye_bone);
    xModelGetBoneMat((xMat3x3&)eye_mat, *boss->model, eye_bone);
    if (this == &boss->heads[1]) {
        eye_mat.up.negate();
        mat.up.negate();
    }

    xVec3 eye_offset;
    xMat3x3RMulVec(&eye_offset, &mat, &tweak::heads::eye_offset);
    eye_mat.pos = mat.pos;
    eye_mat.pos += eye_offset;
    xModelRender(eye_model);
}

void zNPCBossOmnidroid::head_type::render_extra()
{
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::head_type::get_eye_surface_loc(xVec3& loc) const
{
    xMat4x3 mat;
    xModelGetBoneMatScaled(mat, *boss->model, tweak::heads::eye_bone[this - boss->heads]);
    xMat4x3Toworld(&loc, &mat, &tweak::heads::eye_surface_offset);
}

#if !IN_JUL19
// GUESSED NAMES: args
void zNPCBossOmnidroid::head_type::get_eye_matrix(xMat3x3& mat) const
{
    xModelGetBoneMat(mat, *boss->model, tweak::heads::eye_bone[this - boss->heads]);
}
#endif

// GUESSED NAMES: args
#if IN_JUL19
void zNPCBossOmnidroid::head_type::get_eye_matrix(xMat4x3& mat) const
#else
void zNPCBossOmnidroid::head_type::get_eye_matrix_scaled(xMat4x3& mat) const
#endif
{
    xModelGetBoneMatScaled(mat, *boss->model, tweak::heads::eye_bone[this - boss->heads]);
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::head_type::face_player(bool snap)
{
    flags |= 0x1;
    if (snap) {
        snap_facing();
    }
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::head_type::face_target(const xVec3& target, bool snap)
{
    flags &= ~0x1;
    this->target = target;
    if (snap) {
        snap_facing();
    }
}

void zNPCBossOmnidroid::head_type::set_height(F32 height, F32 blend_time)
{
    bool start_blend = !(flags & 0x8);
    ghog.height_goal = height;

    if (blend_time < 0.0f) {
        blend_time = 0.5f;
    }

    if (blend_time <= 0.0f) {
        ghog.blend_rate = 0.0f;
        ghog.blend = 1.0f;
        ghog.s = 1.0f;
    } else {
        ghog.blend_rate = 1.0f / blend_time;
        if (start_blend) {
            ghog.blend = 0.0f;
            ghog.s = 0.0f;
        }
    }

    if (blend_time <= 0.0f || start_blend) {
        ghog.height = height;
        ghog.height_vel = 0.0f;
    }

    flags |= 0x8;
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::head_type::reset_height(F32 blend_time)
{
    if (blend_time < 0.0f) {
        blend_time = 0.5f;
    }

    if (blend_time <= 0.0f) {
        flags &= ~0x8;
    } else {
        ghog.blend_rate = -1.0f / blend_time;
    }
}

#if !IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::head_type::play_hit_anim()
{
    flags |= 0x10;
    hit_anim.time = 0.0f;

    if (hit_explosion.type != -1) {
        S32 index = this - boss->heads;
        hit_explosion.time = 0.0f;
        hit_explosion.rate = 1.0f / tweak::heads::hit_explosion[index].delay;
        if (!(flags & 0x80)) {
            flags |= 0x80;
            hit_explosion.emitter.start(hit_explosion.type, eye_loc);
        }
    }
}

void zNPCBossOmnidroid::head_type::render_flare(F32 width, F32 height, F32 alpha, F32 glow)
{
    S32 index = this - boss->heads;

    xMat4x3 mat;
    get_eye_matrix_scaled(mat);
    if (index == 1) {
        mat.up.negate();
    }

    xMat4x3Toworld(&mat.pos, &mat, &tweak::heads::flare::offset);
    mat.right *= width;
    mat.up *= height;

    static const xVec3 card_pos[4] = {
        { -0.5f, -0.5f, 0.0f }, { -0.5f, 0.5f, 0.0f }, { 0.5f, -0.5f, 0.0f }, { 0.5f, 0.5f, 0.0f }
    };
    static const xVec2 card_uv[4] = { { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f } };

    xIMLockParameters params;
    params.flags = 0x5;
    params.cpos = card_pos;
    params.cuv = card_uv;

    xIMLockContext lock;
    xIMLock(lock, XIM_TRISTRIP, 4, params);

    U32 value = 255.9f * alpha; // GUESSED NAME
    U32 color = (U32)(255.9f * glow) + (value << 8) + (value << 16) + (value << 24);
    xMemorySetV32A128(lock.color, color, 4 * sizeof(U32));

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, flare_raster);
    xIMRender(lock, &mat);
    xIMUnlock(lock);
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::head_type::set_turn_speed(F32 yaw_accel, F32 yaw_max_vel, F32 pitch_accel,
                                                  F32 pitch_max_vel)
{
    flags |= 0x40;
    this->yaw_accel = yaw_accel;
    this->yaw_max_vel = yaw_max_vel;
    this->pitch_accel = pitch_accel;
    this->pitch_max_vel = pitch_max_vel;
}

void zNPCBossOmnidroid::head_type::reset_turn_speed()
{
    flags &= ~0x40;
    yaw_accel = M_PI;
    yaw_max_vel = 2.0f * M_PI;
    pitch_accel = M_PI_2;
    pitch_max_vel = M_PI;
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::head_type::update_hit_anim(F32 dt)
{
    if (!(flags & 0x10)) {
        return;
    }

    hit_anim.time += dt;
    if (hit_anim.time >= hit_anim.curve.end_t()) {
        flags &= ~0x10;
    } else {
        hit_anim.curve.eval_smooth(hit_anim.time, &hit_anim.height);
    }
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::head_type::update_hit_explosion(F32 dt)
{
    if (!(flags & 0x80)) {
        return;
    }

    hit_explosion.time += hit_explosion.rate * dt;
    if (hit_explosion.time >= 1.0f) {
        flags &= ~0x80;
        hit_explosion.emitter.stop();
    } else {
        hit_explosion.emitter.update(eye_loc, dt, 1.0f - hit_explosion.time);
    }
}
#endif

void zNPCBossOmnidroid::head_type::update_height(F32 dt)
{
    if (!(flags & 0x8)) {
        return;
    }

    ghog.blend += ghog.blend_rate * dt;
    ghog.blend = CLAMP(ghog.blend, 0.0f, 1.0f);
    if (ghog.blend_rate < 0.0f && ghog.blend <= 0.0f) {
        flags &= ~0x8;
        return;
    }

    ghog.s = xSCurve(ghog.blend);
    xAccelMove(ghog.height, ghog.height_vel, 3.0f, dt, ghog.height_goal, 3.0f);
}

void zNPCBossOmnidroid::head_type::apply_height()
{
#if IN_JUL19
    if (!(flags & 0x8)) {
        return;
    }

    if (ghog.blend <= 0.0f) {
        return;
    }

    xMat4x3* mats = (xMat4x3*)boss->model->Mat; // GUESSED NAME
    xMat4x3& eye_mat = mats[tweak::heads::eye_bone[this - boss->heads]];
    xVec3& body_loc = mats[3].pos;
    xVec3 eye_offset0 = { eye_mat.pos.x - body_loc.x, eye_mat.pos.y - body_loc.y, eye_mat.pos.z - body_loc.z };
    F32 side = eye_mat.up.dot(eye_offset0); // GUESSED NAME
    F32 height = 2.0f + ghog.height - 0.01f;
    xMATCH_SIGN(height, side);

    xVec3 eye_offset1 = { eye_mat.up.x * height, eye_mat.up.y * height, eye_mat.up.z * height }; // GUESSED NAME
    lerp(eye_mat.pos, eye_offset0, eye_offset1, ghog.s);
    eye_mat.pos += body_loc;
#else
    if (!(flags & 0x8) && !(flags & 0x10)) {
        return;
    }

    xMat4x3* mats = (xMat4x3*)boss->model->Mat; // GUESSED NAME
    xMat4x3& eye_mat = mats[tweak::heads::eye_bone[this - boss->heads]];
    xVec3& body_loc = mats[3].pos;
    xVec3 eye_offset0 = { eye_mat.pos.x - body_loc.x, eye_mat.pos.y - body_loc.y, eye_mat.pos.z - body_loc.z };
    xVec3 dir = eye_offset0;
    F32 height = dir.normalize() - 2.0f;

    if (flags & 0x8) {
        height = ghog.s * (ghog.height - 0.01f) + (1.0f - ghog.s) * height;
    }

    if (flags & 0x10) {
        height *= hit_anim.height;
    }

    F32 extend = 2.0f + height;
    eye_mat.pos.x = body_loc.x + dir.x * extend;
    eye_mat.pos.y = body_loc.y + dir.y * extend;
    eye_mat.pos.z = body_loc.z + dir.z * extend;
#endif
}

void zNPCBossOmnidroid::head_type::refresh_goal()
{
    S32 eye_bone = tweak::heads::eye_bone[this - boss->heads];
    xMat4x3* mats = (xMat4x3*)boss->model->Mat; // GUESSED NAME
    xVec3& body_loc = mats[3].pos;
    xMat4x3& eye_mat = mats[eye_bone];
    xVec3 eye_offset = { eye_mat.pos.x - body_loc.x, eye_mat.pos.y - body_loc.y, eye_mat.pos.z - body_loc.z };

    F32 height = xabs(eye_mat.up.dot(eye_offset)); // GUESSED NAME
    if (height < 2.0f) {
#if IN_JUL19
        if (flags & 0x2) {
            flags &= ~0x2;
            zThrowableSystemRemoveTarget(&throw_target);
        }
#else
        flags &= ~0x2;
#endif
        return;
    }

#if IN_JUL19
    pitch_blend = 2.0f * (height - 2.0f);
#else
    pitch_blend = 2.222222f * (height - 2.0f);
#endif
    if (pitch_blend > 1.0f) {
        pitch_blend = 1.0f;
    }

    xMat3x3 world_eye_mat;
    xModelGetBoneMat(world_eye_mat, *boss->model, eye_bone);
    xVec3 world_eye_loc;
    xModelGetBoneLocationScaled(world_eye_loc, *boss->model, eye_bone);
    throw_target = world_eye_loc;

    F32 dx = target.x - world_eye_loc.x;
    F32 dy = target.y - world_eye_loc.y;
    F32 dz = target.z - world_eye_loc.z;
#if IN_JUL19
    F32 dist2 = xsqr(dx) + xsqr(dy) + xsqr(dz); // GUESSED NAME
    if (dist2 > 0.001f) {
        xVec3 eye_euler; // GUESSED NAME
        xMat3x3GetEuler(&world_eye_mat, &eye_euler);
        F32 idist = xinvsqrt(dist2); // GUESSED NAME
        F32 target_yaw = xatan2(dx, dz); // GUESSED NAME
        F32 target_pitch = -xasin(dy * idist); // GUESSED NAME
        yaw_goal = xrmod(M_PI + (target_yaw - eye_euler.x)) - M_PI;
        pitch_goal = xrmod(M_PI + (target_pitch - eye_euler.y)) - M_PI;
        pitch_goal = CLAMP(pitch_goal, DEG2RAD(-18.0f), DEG2RAD(20.0f));
    }

    if (!(flags & 0x2)) {
        flags |= 0x2;
        zThrowableSystemAddTarget(&throw_target, 0, true);
        yaw = yaw_goal;
        pitch = pitch_goal;
    }
#else
    if (xsqr(dx) + xsqr(dy) + xsqr(dz) > 0.001f) {
        xMat3x3 look_mat;
        xMat3x3LookVec5(look_mat, dx, dy, dz, world_eye_mat.up);
        xMat3x3 world_eye_imat;
        xMat3x3Transpose(&world_eye_imat, &world_eye_mat);
        xMat3x3 local_look_mat;
        xMat3x3Mul(&local_look_mat, &look_mat, &world_eye_imat);
        xVec3 goal_euler;
        xMat3x3GetEuler(&local_look_mat, &goal_euler);
        yaw_goal = goal_euler.x;
        pitch_goal = CLAMP(goal_euler.y, DEG2RAD(-18.0f), DEG2RAD(20.0f));
    }

    if (!(flags & 0x2)) {
        flags |= 0x2;
        yaw = yaw_goal;
        yaw_vel = 0.0f;
        pitch = pitch_goal;
        pitch_vel = 0.0f;
    }
#endif
}

void zNPCBossOmnidroid::head_type::interpolate_rotation(F32)
{
#if IN_JUL19
    F32 dyaw = xrmod(M_PI + (yaw_goal - yaw)) - M_PI; // GUESSED NAME
    xAccelMove(yaw, yaw_vel, M_PI, globals.update_dt, yaw + dyaw, 2.0f * M_PI);
    xAccelMove(pitch, pitch_vel, M_PI_2, globals.update_dt, pitch_goal, M_PI);
#else
    xAccelMove(yaw, yaw_vel, yaw_accel, globals.update_dt, yaw + (xrmod(M_PI + (yaw_goal - yaw)) - M_PI),
               yaw_max_vel);
    xAccelMove(pitch, pitch_vel, pitch_accel, globals.update_dt, pitch_goal, pitch_max_vel);
#endif
    yaw = xrmod(M_PI + yaw) - M_PI;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::head_type::apply_rotation()
{
    xMat4x3& eye_mat = ((xMat4x3*)boss->model->Mat)[tweak::heads::eye_bone[this - boss->heads]];
    xMat4x3 mat;
    xMat3x3Euler(&mat, yaw, pitch * pitch_blend, 0.0f);
    mat.pos = 0.0f;
    xMat4x3Mul(&eye_mat, &mat, &eye_mat);
}

void zNPCBossOmnidroid::head_type::setup_collision()
{
#if IN_JUL19
    init_bound_entity(bound.ent, 0, &bound.model, &bound.mat);
#else
    init_bound_entity(bound.ent, this - boss->heads, &bound.model, &bound.mat);
#endif
    bound.ent.eventFunc = event_handler_callback;
    bound.ent.collLev = k_XENT_COLLLEV_SPH;
    bound.ent.bound.type = k_XBOUNDTYPE_SPHERE;
#if IN_JUL19
    bound.ent.bound.sph.r = tweak::scale[boss->variant];
#else
    bound.ent.bound.sph.r = 1.2f * tweak::scale[boss->variant];
#endif
    xGridBoundInit(&bound.ent.gridb, &bound.ent);
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::head_type::refresh_collision()
{
    if (flags & 0x2) {
        bound.ent.chkby = k_XENT_COLLTYPE_PC;
        bound.ent.penby = k_XENT_COLLTYPE_PC;

        S32 index = this - boss->heads;
        xMat4x3 mat;
        xModelGetBoneMatScaled(mat, *boss->model, tweak::heads::eye_bone[index]);
        xMat4x3Toworld(&bound.mat.pos, &mat, &tweak::collision::head::offset[index]);
        bound.ent.bound.sph.center = bound.mat.pos;
        xBoundUpdate(&bound.ent.bound);
#if IN_JUL19
        zGridUpdateEnt(&bound.ent);
#endif
    } else {
        bound.ent.chkby = k_XENT_COLLTYPE_NONE;
        bound.ent.penby = k_XENT_COLLTYPE_NONE;
    }

#if !IN_JUL19
    zGridUpdateEnt(&bound.ent);
#endif
}

// GUESSED NAMES: from, param, param_widget, param_widget_id
void zNPCBossOmnidroid::head_type::event_handler(xBase* from, xBase* to, U32 event, const F32* param,
                                                 xBase* param_widget, U32 param_widget_id)
{
    switch (event) {
    case eEventHit:
#if IN_JUL19
        boss->hit_head(this - boss->heads, param[0], (zHitSource)param[1]);
#else
        if (from == boss) {
            break;
        }

        boss->hit(this - boss->heads == 0 ? HIT_WHERE_HEAD_TOP : HIT_WHERE_HEAD_BOTTOM, param[0], 0);
#endif
        break;
    }
}

// GUESSED NAMES: param, param_widget, param_widget_id
void zNPCBossOmnidroid::head_type::event_handler_callback(xBase* from, xBase* to, U32 event, const F32* param,
                                                          xBase* param_widget, U32 param_widget_id)
{
    boss->heads[to->id].event_handler(from, to, event, param, param_widget, param_widget_id);
}

void zNPCBossOmnidroid::leg_type::setup()
{
#if !IN_JUL19
    memset(&flag, 0, sizeof(flag));
#endif
    setup_collision();
#if !IN_JUL19
    setup_stomp();
#endif
}

void zNPCBossOmnidroid::leg_type::reset()
{
#if IN_JUL19
    flags = 0;
#else
    if (flag.targetable) {
        zThrowableSystemRemoveTarget(&throw_target);
    }

    memset(&flag, 0, sizeof(flag));
#endif
    reset_collision();
#if !IN_JUL19
    reset_stomp();
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::leg_type::death()
{
    for (child_entity_bound *bound = bounds, *end_bound = bounds + 10; bound != end_bound; bound++) {
        xGridRemove(&bound->ent.gridb);
    }
}

#if IN_JUL19
void zNPCBossOmnidroid::leg_type::update(F32 dt)
{
    refresh_collision();

    if (flags & 0x1) {
        xSphere claw_sphere;
        get_claw_sphere(claw_sphere);
        if (hit_test_player(claw_sphere)) {
            if (knockback_dir) {
                xVec3 dir = { knockback_dir->x, 0.0f, knockback_dir->z };
                dir.right_normalize();
                boss->hurt_player(damage, knockback, dir.x, dir.z);
            } else {
                boss->hurt_player(damage, knockback);
            }
        }

        if (!(flags & 0x2)) {
            boss->damage_scene(claw_sphere, damage);
        }
    }

    if (flags & 0x2) {
        xMemorySetV32A128(&((xMat4x3*)boss->model->Mat)[tweak::legs::first_bone[this - boss->legs] + 7], 0,
                          4 * sizeof(xMat4x3));
    }
}
#else
void zNPCBossOmnidroid::leg_type::update(F32 dt)
{
    S32 leg_index = this - boss->legs;
    refresh_collision();

    if (flag.touch_damage) {
        xSphere claw_sphere;
        get_claw_sphere(claw_sphere);
        if (hit_test_player(claw_sphere)) {
            if (knockback_dir) {
                xVec3 dir = { knockback_dir->x, 0.0f, knockback_dir->z };
                dir.right_normalize();
                boss->hurt_player(damage, knockback, dir.x, dir.z, zHS_KNOCKBACK);
            } else {
                boss->hurt_player(damage, knockback, zHS_KNOCKBACK);
            }
        }

        if (!flag.hide_claw) {
            boss->damage_scene(claw_sphere, damage, zHS_GENERAL);
        }
    }

    if (flag.hide_claw) {
        xMemorySetV32A128(&((xMat4x3*)boss->model->Mat)[tweak::legs::first_bone[leg_index] + 7], 0,
                          4 * sizeof(xMat4x3));
    }

    if (!flag.hide_claw) {
        update_stomp(dt);
    }

    bool targetable = !flag.invulnerable && !flag.disable_collision && !flag.touch_damage && // GUESSED NAME
                      !boss->flag.invulnerable && !boss->flag.legs_invulnerable && boss->flag.targetted;
    if (targetable && !flag.targetable) {
        zThrowableSystemAddTarget(&throw_target, 0, false);
        flag.targetable = true;
    } else if (!targetable && flag.targetable) {
        zThrowableSystemRemoveTarget(&throw_target);
        flag.targetable = false;
    }

    if (targetable) {
        xMat4x3 mat; // GUESSED NAME
        xModelGetBoneMatScaled(mat, *boss->model, tweak::legs::first_bone[leg_index] + 3);
        xMat4x3Toworld(&throw_target, &mat, &tweak::legs::target_offset);
    }
}
#endif

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::leg_type::pre_animate(F32 dt)
{
#if IN_JUL19
    if (!(flags & 0x4)) {
#else
    if (!flag.hip_pivot) {
#endif
        return;
    }

    hip_pivot.blend += hip_pivot.blend_rate * dt;
    if (hip_pivot.blend >= 1.0f) {
        hip_pivot.blend = 1.0f;

        xQuat ident;
        xQuatIdent(&ident);
        if (xQuatEquals(&hip_pivot.end, &ident)) {
#if IN_JUL19
            flags &= ~0x4;
#else
            flag.hip_pivot = false;
#endif
        }
    }
}

// GUESSED NAMES: play, tran, boneCount
void zNPCBossOmnidroid::leg_type::transform_anim(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
#if IN_JUL19
    if (!(flags & 0x4)) {
#else
    if (!flag.hip_pivot) {
#endif
        return;
    }

    xQuat& hip_quat = quat[tweak::legs::first_bone[this - boss->legs] - 1];
    if (hip_pivot.blend >= 1.0f) {
        xQuatMul(&hip_quat, &hip_quat, &hip_pivot.end);
    } else {
        xQuat pivot_quat;
        xQuatSlerp(&pivot_quat, &hip_pivot.start, &hip_pivot.end, xSCurve(hip_pivot.blend));
        xQuatMul(&hip_quat, &hip_quat, &pivot_quat);
    }
}

void zNPCBossOmnidroid::leg_type::render()
{
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::leg_type::set_hip_pivot(const xQuat& rot, F32 blend_time)
{
    if (blend_time <= 0.0f) {
        xQuat ident;
        xQuatIdent(&ident);
        if (xQuatEquals(&rot, &ident)) {
#if IN_JUL19
            flags &= ~0x4;
#else
            flag.hip_pivot = false;
#endif
        } else {
#if IN_JUL19
            flags |= 0x4;
#else
            flag.hip_pivot = true;
#endif
            hip_pivot.start = hip_pivot.end = rot;
            hip_pivot.blend_rate = 0.0f;
            hip_pivot.blend = 1.0f;
        }

        return;
    }

#if IN_JUL19
    if (flags & 0x4) {
#else
    if (flag.hip_pivot) {
#endif
        xQuatSlerp(&hip_pivot.start, &hip_pivot.start, &hip_pivot.end, xSCurve(hip_pivot.blend));
        hip_pivot.end = rot;
    } else {
#if IN_JUL19
        flags |= 0x4;
#else
        flag.hip_pivot = true;
#endif
        xQuatIdent(&hip_pivot.start);
        hip_pivot.end = rot;
    }

    hip_pivot.blend_rate = 1.0f / blend_time;
    hip_pivot.blend = 0.0f;
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::leg_type::damage_enable(S32 damage, F32 knockback, F32 claw_radius,
                                                const xVec3* knockback_dir)
{
#if IN_JUL19
    flags |= 0x1;
#else
    flag.touch_damage = true;
#endif
    this->damage = damage;
    this->knockback = knockback;
    this->claw_radius = claw_radius;
    this->knockback_dir = knockback_dir;

#if IN_JUL19
    for (child_entity_bound *bound = bounds, *end_bound = bounds + 10; bound != end_bound; bound++) { // GUESSED NAMES
        bound->ent.chkby = k_XENT_COLLTYPE_NONE;
        bound->ent.penby = k_XENT_COLLTYPE_NONE;
    }
#endif
}

void zNPCBossOmnidroid::leg_type::damage_disable()
{
#if IN_JUL19
    flags &= ~0x1;

    for (child_entity_bound *bound = bounds, *end_bound = bounds + 10; bound != end_bound; bound++) { // GUESSED NAMES
        bound->ent.chkby = k_XENT_COLLTYPE_PC;
        bound->ent.penby = k_XENT_COLLTYPE_PC;
    }
#else
    flag.touch_damage = false;
#endif
}

void zNPCBossOmnidroid::leg_type::setup_collision()
{
    S32 leg_index = this - boss->legs;

    for (S32 seg = 0; seg < 6; seg++) {
        child_entity_bound& bound = segment_bounds[seg];
        U32 id = boss->get_leg_segment_id(leg_index, seg); // GUESSED NAME
        init_bound_entity(bound.ent, id, &bound.model, &bound.mat);
        bound.ent.eventFunc = event_handler_callback;
        set_bound_entity_obb(bound.ent, bound.mat);
    }

    for (S32 claw = 0; claw < 4; claw++) {
        child_entity_bound& bound = claw_bounds[claw];
        U32 id = boss->get_claw_id(leg_index, claw); // GUESSED NAME
        init_bound_entity(bound.ent, id, &bound.model, &bound.mat);
        bound.ent.eventFunc = event_handler_callback;
        set_bound_entity_obb(bound.ent, bound.mat);
    }
}

void zNPCBossOmnidroid::leg_type::reset_collision()
{
    F32 scale = tweak::scale[boss->variant];

    for (S32 seg = 0; seg < 6; seg++) {
        xBox& box = segment_bounds[seg].ent.bound.box.box;
        box.lower.x = scale * (-0.5f * tweak::collision::leg::segment_width[seg]);
        box.lower.y = scale * (-0.5f * tweak::collision::leg::segment_height[seg]);
        box.lower.z = 0.0f;
        box.upper.x = scale * (0.5f * tweak::collision::leg::segment_width[seg]);
        box.upper.y = scale * (0.5f * tweak::collision::leg::segment_height[seg]);
        box.upper.z = 0.0f;
    }

    for (S32 claw = 0; claw < 4; claw++) {
        child_entity_bound& child = claw_bounds[claw];
        xBox& box = child.ent.bound.box.box;
        box.lower.x = -0.5f * tweak::collision::claw::scale.x;
        box.lower.y = -0.5f * tweak::collision::claw::scale.y;
        box.lower.z = 0.0f;
        box.upper.x = 0.5f * tweak::collision::claw::scale.x;
        box.upper.y = 0.5f * tweak::collision::claw::scale.y;
        box.upper.z = tweak::collision::claw::scale.z;
        box.lower += tweak::collision::claw::offset;
        box.upper += tweak::collision::claw::offset;
        xMat3x3Euler(&child.rot_mat, &tweak::collision::claw::rotate[claw]);
    }
}

void zNPCBossOmnidroid::leg_type::refresh_collision()
{
    S32 leg_index = this - boss->legs; // GUESSED NAME
    S32 bone_index = tweak::legs::first_bone[leg_index];
    xMat4x3 bone_mat[2];
    S32 bone_mat_index = 0;
    xModelGetBoneMatScaled(bone_mat[0], *boss->model, bone_index);
    bone_index++;

    for (S32 seg = 0; seg < 6; seg++, bone_index++) {
#if !IN_JUL19
        child_entity_bound& child = segment_bounds[seg];
        if (flag.disable_collision || flag.touch_damage) {
            child.ent.chkby = k_XENT_COLLTYPE_NONE;
            child.ent.penby = k_XENT_COLLTYPE_NONE;
        } else {
            child.ent.chkby = k_XENT_COLLTYPE_PC;
            child.ent.penby = k_XENT_COLLTYPE_PC;
        }
#endif

        xMat4x3& bone0_mat = bone_mat[bone_mat_index];
        bone_mat_index ^= 1;
        xMat4x3& bone1_mat = bone_mat[bone_mat_index];
        xModelGetBoneMatScaled(bone1_mat, *boss->model, bone_index);

#if IN_JUL19
        child_entity_bound& child = segment_bounds[seg];
#endif
        xBound& bound = child.ent.bound;
        xMat4x3& mat = child.mat;
        mat.at = bone1_mat.pos;
        mat.at -= bone0_mat.pos;
        F32 len = mat.at.safe_normalize(bone0_mat.at); // GUESSED NAME
        mat.up = bone0_mat.up;
        mat.right.cross(mat.up, mat.at);
        mat.right.safe_normalize(bone0_mat.right);
        mat.up.cross(mat.at, mat.right);
        mat.pos = bone0_mat.pos;
        bound.box.box.upper.z = len;
        xBoundUpdate(&bound);
        zGridUpdateEnt(&child.ent);
    }

    bone_index = tweak::legs::first_bone[leg_index] + 7;
    for (S32 claw = 0; claw < 4; claw++, bone_index++) {
        child_entity_bound& child = claw_bounds[claw];
#if !IN_JUL19
        if (flag.hide_claw || flag.disable_collision || flag.touch_damage) {
            child.ent.chkby = k_XENT_COLLTYPE_NONE;
            child.ent.penby = k_XENT_COLLTYPE_NONE;
        } else {
            child.ent.chkby = k_XENT_COLLTYPE_PC;
            child.ent.penby = k_XENT_COLLTYPE_PC;
        }
#endif

        xMat4x3& mat = child.mat;
        xMat4x3 bone_mat;
        xModelGetBoneMatScaled(bone_mat, *boss->model, bone_index);
        xMat3x3Mul(&mat, &child.rot_mat, &bone_mat);
        mat.pos = bone_mat.pos;
        xBoundUpdate(&child.ent.bound);
        zGridUpdateEnt(&child.ent);
    }
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::leg_type::get_claw_sphere(xSphere& sphere) const
{
    xModelGetBoneLocationScaled(sphere.center, *boss->model, tweak::legs::first_bone[this - boss->legs] + 6);
    sphere.r = claw_radius * tweak::scale[boss->variant];
}

bool zNPCBossOmnidroid::leg_type::hit_test_player(const xSphere& claw_sphere)
{
    const xSphere* player_spheres[zPlayer::MAX_EXTRA_SPHERES];
    S32 player_spheres_size = ZPLAYER->GetCollisionSpheres(player_spheres);

#if IN_JUL19
    if (!(flags & 0x2)) {
#else
    if (!flag.hide_claw) {
#endif
        const xSphere** o = player_spheres;
        const xSphere** endo = player_spheres + player_spheres_size;
        for (; o != endo; ++o) {
            if (sphere_hits_sphere(**o, claw_sphere)) {
                return true;
            }
        }
    }

    child_entity_bound* bound = segment_bounds;
    child_entity_bound* end_bound = segment_bounds + 6;
    for (; bound != end_bound; ++bound) {
        const xSphere** o = player_spheres;
        const xSphere** endo = player_spheres + player_spheres_size;
        for (; o != endo; ++o) {
            if (sphere_hits_bound(**o, bound->ent.bound)) {
                return true;
            }
        }
    }

    return false;
}

#if !IN_JUL19
void zNPCBossOmnidroid::leg_type::setup_stomp()
{
    stomp.weak_sound = xSndMgrGetSoundGroup(HASH_omni_stomp_weak);
    stomp.hard_sound = xSndMgrGetSoundGroup(HASH_omni_stomp_hard);
}

void zNPCBossOmnidroid::leg_type::reset_stomp()
{
    stomp.last_loc.x = HUGE;
    stomp.dust.rate = 0.0f;
    stomp.dust.emitted = xurand();
    stomp.pebble.rate = 0.0f;
    stomp.pebble.emitted = xurand();
}

void zNPCBossOmnidroid::leg_type::update_stomp(F32 dt)
{
    F32 xzvel; // FAKEMATCH: declaration order
    F32 ground_y; // FAKEMATCH: declaration order, GUESSED NAME
    F32 yvel; // FAKEMATCH: declaration order
    F32 emit_dt = dt; // FAKEMATCH: fake temp
    ground_y = boss->get_ground_y();
    xMat4x3 claw_mat;
    xModelGetBoneMatScaled(claw_mat, *boss->model, tweak::legs::first_bone[this - boss->legs] + 6);

    if (stomp.last_loc.x == HUGE) {
        stomp.last_loc = claw_mat.pos;
    }

    F32 dx = claw_mat.pos.x - stomp.last_loc.x;
    F32 dy = claw_mat.pos.y - stomp.last_loc.y;
    F32 dz = claw_mat.pos.z - stomp.last_loc.z;
    stomp.last_loc = claw_mat.pos;

    F32 yupper = 0.5f + ground_y;
    bool grounded = claw_mat.pos.y >= -20.0f + ground_y && claw_mat.pos.y <= yupper; // GUESSED NAME
    S32 was_grounded = flag.claw_grounded;
    F32 idt = 1.0f / dt;
    yvel = dy * idt;
    xzvel = idt * xsqrt(xsqr(dx) + xsqr(dz));

    if (grounded || was_grounded) {
        flag.claw_grounded = grounded;
        bool landed = grounded && !was_grounded; // GUESSED NAME
        bool lifted = !grounded && was_grounded; // GUESSED NAME

        if (landed || lifted) {
            stomp.center.assign(claw_mat.pos.x, ground_y, claw_mat.pos.z);

            stomp.dust.rate += get_stomp_rate(yvel, xzvel, 0.1f, 1.0f / 9.9f, 0.0f, 200.0f, 3.0f, 1.0f, 0.0f, 0.0f, 0.1f,
                                              1.0f / 9.9f, 0.0f, 0.0f);
            if (landed) {
                stomp.dust.rate += 300.0f;
            } else if (lifted) {
                stomp.dust.rate += 300.0f;
            }

            if (stomp.dust.rate >= 2200.0f) {
                stomp.dust.rate = 2200.0f;
            }

            stomp.pebble.rate += get_stomp_rate(yvel, xzvel, 0.1f, 1.0f / 9.9f, 0.0f, 100.0f, 3.0f, 1.0f, 0.0f, 0.0f,
                                                0.1f, 1.0f / 9.9f, 0.0f, 0.0f);
            if (landed) {
                stomp.pebble.rate += 50.0f;
            } else if (lifted) {
                stomp.pebble.rate += 50.0f;
            }

            if (stomp.pebble.rate >= 300.0f) {
                stomp.pebble.rate = 300.0f;
            }
        }

        if (landed) {
            F32 speed = xabs(yvel); // GUESSED NAME
            if (speed > 45.0f) {
                xSndMgrPlay(stomp.hard_sound, 0, &stomp.center);
            } else if (speed > 1.0f) {
                xSndMgrPlay(stomp.weak_sound, 0, &stomp.center);
            }
        }
    }

    stomp.dust.emitted += stomp.dust.rate * dt;
    S32 dust_amount = stomp.dust.emitted;
    if (dust_amount > 0) {
        stomp.dust.emitted -= dust_amount;
        xVec3* dust_loc = (xVec3*)xMEMPUSHTEMP(dust_amount * sizeof(xVec3));
        xVec3* dust_vel = (xVec3*)xMEMPUSHTEMP(dust_amount * sizeof(xVec3));
        boss->get_stomp_placement(dust_loc, dust_vel, dust_amount, stomp.center, 1.0f, 3.0f, 9.0f, 0.0f, 0.0f);
        zParticleCustomEmitDust(dust_loc, dust_vel, dust_amount, 0.25f, 0.3f, 0.5f - 0.3f, 0.15f, 0.5f - 0.15f, 0.5f, dt);
        xMEMPOPTEMP(dust_vel);
        xMEMPOPTEMP(dust_loc);
        emit_dt = dt; // FAKEMATCH: fake temp
    }

    stomp.dust.rate -= 2000.0f * dt;
    if (stomp.dust.rate < 0.0f) {
        stomp.dust.rate = 0.0f;
    }

    stomp.pebble.emitted += stomp.pebble.rate * dt;
    S32 pebble_amount = stomp.pebble.emitted;
    if (pebble_amount > 0) {
        stomp.pebble.emitted -= pebble_amount;
        xVec3* pebble_loc = (xVec3*)xMEMPUSHTEMP(pebble_amount * sizeof(xVec3));
        xVec3* pebble_vel = (xVec3*)xMEMPUSHTEMP(pebble_amount * sizeof(xVec3));
        boss->get_stomp_placement(pebble_loc, pebble_vel, pebble_amount, stomp.center, 0.5f, 1.0f, 2.0f, 6.0f, 8.0f);
        zParticleCustomEmitPebble(pebble_loc, pebble_vel, pebble_amount, ground_y, 0.1f, 0.15f - 0.1f, emit_dt);
        xMEMPOPTEMP(pebble_vel);
        xMEMPOPTEMP(pebble_loc);
    }

    stomp.pebble.rate -= 2000.0f * dt;
    if (stomp.pebble.rate < 0.0f) {
        stomp.pebble.rate = 0.0f;
    }
}

// GUESSED NAMES: up_vel_scale
F32 zNPCBossOmnidroid::leg_type::get_stomp_rate(F32 yvel, F32 xzvel, F32 down_vel_min, F32 down_vel_scale,
                                                F32 down_rate_min, F32 down_rate_range, F32 up_vel_min,
                                                F32 up_vel_scale, F32 up_rate_min, F32 up_rate_range,
                                                F32 side_vel_min, F32 side_vel_scale, F32 side_rate_min,
                                                F32 side_rate_range) const
{
    F32 rate = 0.0f;

    if (yvel < 0.0f) {
        if (yvel <= -down_vel_min) {
            F32 down_t = down_vel_scale * (-yvel - down_vel_min);
            if (down_t >= 1.0f) {
                rate += down_rate_min + down_rate_range;
            } else {
                rate += down_rate_min + down_rate_range * down_t;
            }
        }
    } else if (yvel >= up_vel_min) {
        F32 up_t = down_vel_scale * (yvel - up_vel_min);
        if (up_t >= 1.0f) {
            rate += up_rate_min + up_rate_range;
        } else {
            rate += up_rate_min + up_rate_range * up_t;
        }
    }

    if (xzvel >= side_vel_min) {
        F32 side_t = side_vel_scale * (xzvel - side_vel_min);
        if (side_t >= 1.0f) {
            rate += side_rate_min + side_rate_range;
        } else {
            rate += side_rate_min + side_rate_range * side_t;
        }
    }

    return rate;
}
#endif

// GUESSED NAMES: from, param, param_widget, param_widget_id
void zNPCBossOmnidroid::leg_type::event_handler(xBase* from, xBase* to, U32 event, const F32* param,
                                                xBase* param_widget, U32 param_widget_id)
{
    switch (event) {
    case eEventHit:
#if IN_JUL19
        if (boss->is_claw_id(to->id)) {
            boss->hit_claw(this - boss->legs, param[0], (zHitSource)param[1]);
        } else {
            boss->hit_leg(this - boss->legs, param[0], (zHitSource)param[1]);
        }
#else
        if (from == boss) {
            break;
        }

        boss->hit(boss->is_claw_id(((xEnt*)to)->id) ? HIT_WHERE_CLAW : HIT_WHERE_LEG, param[0], this - boss->legs);
#endif
        break;
    }
}

// GUESSED NAMES: param, param_widget, param_widget_id, locals
void zNPCBossOmnidroid::leg_type::event_handler_callback(xBase* from, xBase* to, U32 event, const F32* param,
                                                         xBase* param_widget, U32 param_widget_id)
{
    S32 leg, segment;
    boss->get_leg_segment(leg, segment, to->id);
    boss->legs[leg].event_handler(from, to, event, param, param_widget, param_widget_id);
}

void zNPCBossOmnidroid::clawrang_type::setup()
{
#if !IN_JUL19
    flags = 0;
#endif
    claw_model = _load_model(HASH_omni_boomerang, tweak::scale[boss->variant]);
#if !IN_JUL19
    blur_model = _load_model(HASH_omni_blur, tweak::scale[boss->variant]);
#endif
    blur.create();
#if !IN_JUL19
    blur_model->Pipe.Flags &= ~eZBUFFER_MASK;
    blur_model->Pipe.Flags |= ePIPEZBUFFER_DISABLE;
    blur_model->Pipe.Layer = 25;
#endif

    S32 index = this - boss->clawrangs;
    S32 ankle_bone = tweak::legs::first_bone[index] + 6; // GUESSED NAME
#if IN_JUL19
    boss->set_facing(index, true);
#else
    boss->set_facing(index, 0.0f);
#endif

    xAnimState* remount_state = boss->anim_states[AS_BOOMERANG_CATCH_BEGIN];
    xAnimPlaySetState(boss->model->Anim->Single, remount_state, remount_state->Data->Duration);
    xModelUpdate(boss->model, 0.0f);
    xModelEval(boss->model);
#if IN_JUL19
    xMat4x3& remount_mat = ((xMat4x3*)boss->model->Mat)[ankle_bone]; // GUESSED NAME
    xMat3x3RMulVec(&remount_loc, &remount_mat, &tweak::clawrangs::bone_offset);
    remount_loc += remount_mat.pos;
#else
    remount_mat = ((xMat4x3*)boss->model->Mat)[ankle_bone];

    ribbon_center_right.create(0);
    ribbon_center_right.set_config(&tweak::clawrangs::ribbon_center::cfg);
    ribbon_center_up.create(0);
    ribbon_center_up.set_config(&tweak::clawrangs::ribbon_center::cfg);
    ribbon_wake[0].create(0);
    ribbon_wake[0].set_config(&tweak::clawrangs::ribbon_wake::cfg);
    ribbon_wake[1].create(0);
    ribbon_wake[1].set_config(&tweak::clawrangs::ribbon_wake::cfg);

    setup_collision();
    xShadowSimple_CacheInit_Expert(&shadow_cache, NULL, 0x96);
    refresh_shadow();

    spin_sound_group = xSndMgrGetSoundGroup(HASH_omni_clawrang_spin_loop);
    strafe_sound_group = xSndMgrGetSoundGroup(HASH_omni_clawrang_strafe_loop);
#endif
}

void zNPCBossOmnidroid::clawrang_type::reset()
{
#if !IN_JUL19
    if (boss->flag.fake_reset) {
        if (blur.active()) {
            blur.deactivate();
        }

        if (flags & 0x4000) {
            hurt_trail_emitter.stop();
            flags &= ~0x4000;
        }
    }
#endif

    flags = 0;
    state = STATE_INACTIVE;
#if !IN_JUL19
    memset(&emitted, 0, sizeof(emitted));
    hurt_fader = 0.0f;
    cebound.ent.chkby = k_XENT_COLLTYPE_NONE;
    cebound.ent.penby = k_XENT_COLLTYPE_NONE;
    zGridUpdateEnt(&cebound.ent);
    spin_sound = XSNDMGR_INVALID_SND_HANDLE;
    strafe_sound = XSNDMGR_INVALID_SND_HANDLE;
#endif
}

void zNPCBossOmnidroid::clawrang_type::death()
{
}

void zNPCBossOmnidroid::clawrang_type::update(F32 dt)
{
    switch (state) {
    case STATE_INACTIVE:
        break;
    case STATE_SPINUP:
        update_spinup(dt);
        break;
    case STATE_LAUNCH:
        update_launch(dt);
        break;
    case STATE_CHARGE:
        update_charge(dt);
        break;
    case STATE_ORBIT:
        update_orbit(dt);
        break;
    case STATE_RETURN:
        update_return(dt);
        break;
    case STATE_SPINDOWN:
        update_spindown(dt);
        break;
    }

    S32 index = this - boss->clawrangs;
    S32 ankle_bone = tweak::legs::first_bone[index] + 6;

#if !IN_JUL19
    if (flags & 0x2000) {
        hurt_fader += 1.0f;
        if (hurt_fader > 1.0f) {
            hurt_fader = 1.0f;
        }
    }
#endif

    if (flags & 0x4) {
        rot += dt * (0.5f * rot_accel * dt) + rot_vel * dt;
        rot_vel += rot_accel * dt;
        rot = xrmod(M_PI + rot) - M_PI;
    }

#if IN_JUL19
    if (flags & 0x2) {
        xModelGetBoneMatScaled(mat, *boss->model, ankle_bone);
        xVec3 offset; // GUESSED NAME
        xMat3x3RMulVec(&offset, &mat, &tweak::clawrangs::bone_offset);
        mat.pos += offset;
    }

    if (flags & 0x1) {
        xMat4x3& claw_mat = *(xMat4x3*)claw_model->Mat;
        if (rot != 0.0f) {
            xMat3x3 rot_mat;
            xMat3x3RotZ(&rot_mat, rot);
            xMat3x3Mul(&claw_mat, &rot_mat, &mat);
            claw_mat.pos = mat.pos;
        } else {
            claw_mat = mat;
        }
    }

    if (flags & 0x20) {
        apply_damage();
    }

    if ((flags & 0x40) && blur.active()) {
        blur.move(mat.pos);
    }
#else
    if (flags & 0x1) {
        xMat4x3 bank_mat;

        if (flags & 0x2) {
            xModelGetBoneMat((xMat3x3&)mat, *boss->model, ankle_bone);
            xMat4x3 scaled_mat;
            xModelGetBoneMatScaled(scaled_mat, *boss->model, ankle_bone);
            mat.pos = scaled_mat.pos;
            bank_mat = mat;
        } else {
            update_banking(dt);
            xMat3x3LookVec4(bank_mat, spin_axis, g_X3);
            bank_mat.pos = mat.pos;
        }

        apply_blend(bank_mat, blend_loc, blend_dir, blend);
        claw_model->Scale = scale;

        xMat3x3 rot_mat;
        xMat4x3& claw_mat = *(xMat4x3*)claw_model->Mat;
        xMat3x3RotZ(&rot_mat, rot);
        xMat3x3Mul(&claw_mat, &rot_mat, &bank_mat);
        claw_mat.pos = bank_mat.pos;
        refresh_vulnerability();
        refresh_collision();
    }

    if (flags & 0x40) {
        apply_damage();
    }

    xVec3 old_vel_dir = vel_dir;
    vel_dir = vel;
    vel_dir.safe_normalize(old_vel_dir);
    update_focus(dt);

    if ((flags & 0x5) == 0x5) {
        update_blur_spin(dt);
    }

    if (flags & 0x80) {
        update_blur_spacial(dt);
    }

    if (flags & 0x100) {
        update_streak_effects(dt);
    }

    if (flags & 0x1) {
        update_strafe_effects(dt);
    }

    if (flags & 0x4000) {
        hurt_trail_emitter.update(((xMat4x3*)claw_model->Mat)->pos, dt, 1.0f);
    }

    update_sounds(dt);
#endif
}

#if !IN_JUL19
// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::clawrang_type::transform_anim(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    xQuat old_quat = attach_quat;
    attach_quat = quat[tweak::legs::first_bone[this - boss->clawrangs] + 5];

    if ((flags & 0x3) == 0x3) {
        xQuat diff;
        xQuatDiff(&diff, &attach_quat, &old_quat);
        attach_drot = xQuatGetAngle(&diff);
    }
}
#endif

void zNPCBossOmnidroid::clawrang_type::render()
{
    if (flags & 0x1) {
        xModelRender(claw_model);

#if !IN_JUL19
        if (blur_model->Alpha >= 1.0f / 255.0f) {
            xModelRender(blur_model);
        }

        if (flags & 0x8000) {
            render_shadow();
        }
#endif
    }
}

#if !IN_JUL19
DECOMP_FORCEFLOAT(900.0f)
DECOMP_FORCEFLOAT(1.0471976f)
#endif

#if IN_JUL19
void zNPCBossOmnidroid::clawrang_type::replace_claw()
{
    boss->legs[this - boss->clawrangs].hide_claw();
    flags |= 0x23;
}
#else
// GUESSED NAMES: args
void zNPCBossOmnidroid::clawrang_type::replace_claw(bool damage, bool hurt)
{
    boss->legs[this - boss->clawrangs].hide_claw();
    flags |= 0x3;

    if (damage) {
        flags |= 0x40;
    }

    if (hurt) {
        flags |= 0x40000;
    }

    scale = tweak::scale[boss->variant];
}
#endif

void zNPCBossOmnidroid::clawrang_type::restore_claw()
{
    boss->legs[this - boss->clawrangs].show_claw();
#if IN_JUL19
    flags &= ~0x23;
#else
    flags &= ~0x40043;
#endif
}

#if IN_JUL19
// GUESSED NAMES: args
void zNPCBossOmnidroid::clawrang_type::blur_begin(F32 lifetime)
{
    if (!(flags & 0x40)) {
        flags |= 0x40;
        tweak::clawrangs::blur::cfg.radius = claw_model->Data->boundingSphere.radius;
        if (claw_model->Scale.x != 0.0f) {
            tweak::clawrangs::blur::cfg.radius *= claw_model->Scale.x;
        }

        if (lifetime < 0.0f) {
            lifetime = 0.1f;
        }

        blur.activate(lifetime, 1.0f, tweak::clawrangs::blur::cfg, claw_model);
    }
}
#else
// GUESSED NAMES: args
void zNPCBossOmnidroid::clawrang_type::set_blur_config(F32 lifetime, const xModelBlur::config_data& cfg)
{
    blur_lifetime = lifetime;
    blur_cfg = cfg;
    if (cfg.radius <= 0.0f) {
        blur_cfg.radius = claw_model->Data->boundingSphere.radius;
    } else {
        blur_cfg.radius = cfg.radius;
    }

    blur_cfg.radius *= scale;

    if (blur.active()) {
        blur.set_lifetime(blur_lifetime, 0.0f);
        blur.set_config(blur_cfg);
    }
}

void zNPCBossOmnidroid::clawrang_type::blur_begin()
{
    if (!(flags & 0x80)) {
        flags |= 0x80;
        blur.activate(blur_lifetime, 1.0f, blur_cfg, claw_model);
    }
}
#endif

void zNPCBossOmnidroid::clawrang_type::blur_end()
{
#if IN_JUL19
    if (flags & 0x40) {
        flags &= ~0x40;
#else
    if (flags & 0x80) {
        flags &= ~0x80;
#endif

        if (blur.active()) {
            blur.set_lifetime(0.0f, blur.get_lifetime_goal());
        }
    }
}

#if IN_JUL19
void zNPCBossOmnidroid::clawrang_type::start()
{
    flags = 0;
    spinup_time_left = flying_time_left = spindown_time_left = HUGE;
    charges = 5;
    start_spinup();
    boss->legs[this - boss->clawrangs].hide_claw();
    flags |= 0x21;
}
#else
void zNPCBossOmnidroid::clawrang_type::streak_begin()
{
    if (!(flags & 0x100)) {
        flags &= ~0x200;
        flags |= 0x100;
        vel_dir = vel;
        vel_dir.safe_normalize(((xMat4x3*)claw_model->Mat)->right);
    }
}

void zNPCBossOmnidroid::clawrang_type::streak_end()
{
    if (flags & 0x100) {
        flags &= ~0x100;
    }
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::clawrang_type::start(S32 charges)
{
    flags = 0;
    spinup_time_left = flying_time_left = spindown_time_left = HUGE;
    vel = 0.0f;
    accel = 0.0f;
    bank_vel = 0.0f;
    blend = 0.0f;
    hurt_fader = 0.0f;
    this->charges = charges;
    hits = 0;
    start_spinup();
    boss->legs[this - boss->clawrangs].hide_claw();
    flags |= 0x8041;
    flags &= ~0x800;
}
#endif

void zNPCBossOmnidroid::clawrang_type::stop()
{
#if !IN_JUL19
    if (flags & 0x4000) {
        hurt_trail_emitter.stop();
    }

    if (flags & 0x20000) {
        zCamGetDefault()->reset_secondary_target();
    }
#endif

    flags = 0;
    state = STATE_INACTIVE;
#if !IN_JUL19
    cebound.ent.chkby = k_XENT_COLLTYPE_NONE;
    zGridUpdateEnt(&cebound.ent);
#endif
    boss->legs[this - boss->clawrangs].show_claw();

    if (blur.active()) {
        blur.deactivate();
    }

#if !IN_JUL19
    blur_model->Alpha = 0.0f;
#endif
}

#if !IN_JUL19
void zNPCBossOmnidroid::clawrang_type::return_now()
{
    flags |= 0x800;

    if (state == STATE_ORBIT) {
        flying_time_left = calc_return_time();
    }
}
#endif

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::clawrang_type::get_remount_loc(xVec3& loc) const
{
#if IN_JUL19
    xMat4x3Toworld(&loc, &boss->mat, &remount_loc);
#else
    xMat4x3 scaled_mat;
    boss->get_scaled_matrix(scaled_mat);
    xMat4x3Toworld(&loc, &scaled_mat, &remount_mat.pos);
#endif
}

#if IN_JUL19
// GUESSED NAMES: args, locals
F32 zNPCBossOmnidroid::clawrang_type::get_orbit_goal(const xVec3& loc, const xVec3& dir) const
{
    xVec3 flat_dir = { dir.x, 0.0f, dir.z };
    const xVec3& center = boss->arena.center;
    flat_dir.right_normalize();

    F32 fx = flat_dir.x;
    F32 fz = flat_dir.z;
    F32 dx = loc.x - center.x;
    F32 dz = loc.z - center.z;
    F32 b = dx * fx + dz * fz;
    F32 disc = xsqr(25.0f) + (xsqr(b) - (xsqr(dx) + xsqr(dz)));
    F32 t;
    if (disc < 0.0f) {
        t = 0.0f;
    } else {
        t = -b + xsqrt(disc);
    }

    F32 ang = xatan2(dx + fx * t, dz + fz * t);
    F32 goal = xrmod(ang + DEG2RAD(60.0f) * (xurand() - 0.5f) - cyl_loc.x);
    if (cyl_vel.x < 0.0f) {
        goal -= 2.0f * M_PI;
    }

    return cyl_loc.x + goal;
}

// GUESSED NAMES: locals
F32 zNPCBossOmnidroid::clawrang_type::get_return_orbit_goal() const
{
    xVec3 loc;
    get_remount_loc(loc);
    xVec3 dir = loc;
    dir -= boss->mat.pos;
    dir.safe_normalize(boss->mat.at);
    return get_orbit_goal(loc, dir);
}

F32 zNPCBossOmnidroid::clawrang_type::get_charge_orbit_goal() const
{
    return get_orbit_goal(globals.cam->mat.pos, globals.cam->mat.at);
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::clawrang_type::apply_damage() const
{
    xVec3 scale = claw_model->Scale;
    if (scale.x == 0.0f) {
        scale = 1.0f;
    }

    xMat4x3 mat;
    xMat4x3& claw_mat = *(xMat4x3*)claw_model->Mat;
    xMat3x3 rot_mat;
    xMat3x3RotZ(&rot_mat, M_PI / 4.0f);
    xMat3x3Mul(&mat, &rot_mat, &claw_mat);
    mat.pos = claw_mat.pos;

    xVec3 offset = tweak::clawrangs::damage_offset;
    offset *= scale;
    xMat3x3RMulVec(&offset, &mat, &offset);
    mat.pos += offset;

    xVec3 lower = { -1.1f * scale.x, -1.1f * scale.y, -0.25f * scale.z };
    xVec3 upper = { 1.1f * scale.x, 1.1f * scale.y, 0.25f * scale.z };
    xBound bound;
    xBoundFromOBB(bound, lower, upper, &mat);
    boss->damage_all(bound, 1, 20.0f, vel.x, vel.z);
}
#endif

#if !IN_JUL19
// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::clawrang_type::get_remount_dir(xQuat& dir) const
{
    xMat3x3 rot_mat;
    xMat3x3Mul(&rot_mat, &remount_mat, &boss->mat);
    xQuatFromMat(&dir, &rot_mat);
}

// GUESSED NAMES: locals
bool zNPCBossOmnidroid::clawrang_type::too_close() const
{
    const xVec3& player_loc = xEntGetFrame(ZPLAYER)->pos;
    F32 dx = player_loc.x - mat.pos.x;
    F32 dz = player_loc.z - mat.pos.z;
    return xsqr(dx) + xsqr(dz) < xsqr(12.0f);
}

// GUESSED NAMES: locals
bool zNPCBossOmnidroid::clawrang_type::on_screen() const
{
    const xMat4x3& cam_mat = globals.cam->mat;
    F32 yaw = xatan2(mat.pos.x - cam_mat.pos.x, mat.pos.z - cam_mat.pos.z);
    F32 cam_yaw = xatan2(cam_mat.at.x, cam_mat.at.z);
    return xabs(xrmod(M_PI + (cam_yaw - yaw)) - M_PI) <= DEG2RAD(20.0f);
}

// GUESSED NAMES: locals
bool zNPCBossOmnidroid::clawrang_type::player_outside_orbit() const
{
    const xVec3& center = boss->arena.center;
    const xVec3& player_loc = xEntGetFrame(ZPLAYER)->pos;
    F32 dx = player_loc.x - center.x;
    F32 dz = player_loc.z - center.z;
    return xsqr(dx) + xsqr(dz) >= xsqr(20.0f);
}

// GUESSED NAMES: locals
bool zNPCBossOmnidroid::clawrang_type::at_far_side() const
{
    const xVec3& center = boss->arena.center;
    const xVec3& player_loc = xEntGetFrame(ZPLAYER)->pos;
    F32 claw_yaw = xatan2(mat.pos.x - center.x, mat.pos.z - center.z);
    F32 player_yaw = xatan2(center.x - player_loc.x, center.z - player_loc.z);
    return xabs(xrmod(M_PI + (player_yaw - claw_yaw)) - M_PI) <= DEG2RAD(20.0f);
}

// GUESSED NAMES: locals
F32 zNPCBossOmnidroid::clawrang_type::estimate_time_to_target() const
{
    const xVec3& player_loc = xEntGetFrame(ZPLAYER)->pos;
    F32 dx = player_loc.x - mat.pos.x;
    F32 dz = player_loc.z - mat.pos.z;
    F32 dist2 = xsqr(dx) + xsqr(dz);

    if (dist2 < xsqr(0.001f)) {
        return 0.0f;
    }

    F32 dist = xsqrt(dist2);
    return xAccelMoveTime2(dist, (1.0f / dist) * (vel.x * dx + vel.z * dz), 100.0f, 50.0f);
}

bool zNPCBossOmnidroid::clawrang_type::charge_ready() const
{
    if (!(flags & 0x10000)) {
        return false;
    }

    if (too_close()) {
        return false;
    }

    F32 time = -1.0f; // GUESSED NAME
    for (clawrang_type *clawrang = boss->clawrangs, *end_clawrang = clawrang + MAX_CLAWRANG; clawrang != end_clawrang;
         clawrang++) {
        if (clawrang != this && clawrang->state == STATE_CHARGE && !(clawrang->flags & 0x20)) {
            if (clawrang->timer < 0.5f) {
                return false;
            }

            if (time < 0.0f) {
                time = estimate_time_to_target();
            }

            if (time - clawrang->estimate_time_to_target() < 1.0f) {
                return false;
            }
        }
    }

    if (on_screen()) {
        return true;
    }

    if (player_outside_orbit() && at_far_side()) {
        return true;
    }

    return false;
}

// GUESSED NAMES: locals
bool zNPCBossOmnidroid::clawrang_type::in_slam_volume() const
{
    zMrIncrediblePlayer* player = (zMrIncrediblePlayer*)ZPLAYER;
    if (!player->SuperSlamming()) {
        return false;
    }

    const xVec3& center = *xEntGetCenter(player);
    F32 dx = center.x - mat.pos.x;
    F32 dz = center.z - mat.pos.z;
    F32 radius = 3.0f * scale;
    F32 dy = center.y - mat.pos.y;

    if (xsqr(dx) + xsqr(dz) > xsqr(radius)) {
        return false;
    }

    if (dy < -0.1f * scale || dy > 1.5f * scale) {
        return false;
    }

    return true;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::clawrang_type::apply_damage()
{
    if (!(flags & 0x1000) || !in_slam_volume()) {
        if (boss->bound_hits_player(cebound.ent.bound)) {
            bool hit;
            if (flags & 0x40000) {
                hit = boss->hurt_player(8, 20.0f, zHS_GENERAL);
            } else {
                hit = boss->hurt_player(8, 20.0f, vel.x, vel.z, zHS_GENERAL);
            }

            if (hit) {
                flags |= 0x20;
                hits++;
                if (hits >= 1) {
                    flags &= ~0x40;
                    charges = 0;
                }
            }
        }
    }

    boss->damage_scene(cebound.ent.bound, 8, zHS_GENERAL);
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::clawrang_type::refresh_shadow()
{
    RwTexture* texture = (RwTexture*)xSTFindAsset(HASH_clawrang_shadow);
    shadow_cache.ptr_raster = texture == NULL ? NULL : texture->raster;
    shadow_cache.flags |= 0x10;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::clawrang_type::render_shadow()
{
    xMat4x3& claw_mat = *(xMat4x3*)claw_model->Mat;
    xMat3x3RotY(&shadow_mat, M_PI / 4.0f + rot);
    shadow_mat.pos = claw_mat.pos;
    xShadowSimple_Add_Expert(&shadow_cache, &shadow_mat, 0x96, 2.5f * scale, 10.0f, 1.0f);
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::clawrang_type::refresh_vulnerability()
{
    F32 max_y = 4.45f + boss->arena.center.y;

    if ((flags & 0x40) && (state == STATE_CHARGE || state == STATE_ORBIT) && mat.pos.y < max_y) {
        flags |= 0x1000;
        cebound.ent.chkby = k_XENT_COLLTYPE_PC;
    } else {
        flags &= ~0x1000;
        cebound.ent.chkby = k_XENT_COLLTYPE_NONE;
    }
}

void zNPCBossOmnidroid::clawrang_type::setup_collision()
{
    init_bound_entity(cebound.ent, this - boss->clawrangs, &cebound.model, &cebound.mat);
    cebound.ent.baseType = eBaseTypeOmnidroidal;
    cebound.ent.eventFunc = event_handler_callback;
    cebound.ent.collLev = k_XENT_COLLLEV_OBB;
    xGridBoundInit(&cebound.ent.gridb, &cebound.ent);
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::clawrang_type::refresh_collision()
{
    xMat4x3& claw_mat = *(xMat4x3*)claw_model->Mat;
    xMat4x3& bound_mat = cebound.mat;
    xMat3x3 rot_mat;
    xMat3x3RotZ(&rot_mat, M_PI / 4.0f);
    xMat3x3Mul(&bound_mat, &rot_mat, &claw_mat);
    bound_mat.pos = claw_mat.pos;

    xVec3 offset = tweak::clawrangs::damage_offset;
    offset *= scale;
    xMat3x3RMulVec(&offset, &bound_mat, &offset);
    bound_mat.pos += offset;

    xVec3 lower = { -1.1f * scale, -1.1f * scale, -0.15f * scale };
    xVec3 upper = { 1.1f * scale, 1.1f * scale, 0.15f * scale };
    xBoundFromOBB(cebound.ent.bound, lower, upper, &bound_mat);
    zGridUpdateEnt(&cebound.ent);
}

// GUESSED NAMES: from, param, param_widget, param_widget_id, locals
void zNPCBossOmnidroid::clawrang_type::event_handler(xBase* from, xBase* to, U32 event, const F32* param,
                                                     xBase* param_widget, U32 param_widget_id)
{
    switch (event) {
    case eEventHit:
        if (from == boss) {
            break;
        }

        if (from != ZPLAYER) {
            break;
        }

        S32 damage = check_slam_hit();
        if (damage > 0) {
            apply_slam_hit(damage);
        }
        break;
    }
}

// GUESSED NAMES: param, param_widget, param_widget_id
void zNPCBossOmnidroid::clawrang_type::event_handler_callback(xBase* from, xBase* to, U32 event, const F32* param,
                                                              xBase* param_widget, U32 param_widget_id)
{
    boss->clawrangs[to->id].event_handler(from, to, event, param, param_widget, param_widget_id);
}

S32 zNPCBossOmnidroid::clawrang_type::check_slam_hit(const zCombatDamageInfo& info) const
{
    if (!(flags & 0x1000)) {
        return 0;
    }

    if (!((zMrIncrediblePlayer*)ZPLAYER)->SuperSlamming()) {
        return 0;
    }

    if (info.from != ZPLAYER) {
        return 0;
    }

    if (!in_slam_volume()) {
        return 0;
    }

    if (info.direction.y > -0.15f) {
        return 0;
    }

    return info.damage;
}

S32 zNPCBossOmnidroid::clawrang_type::check_slam_hit() const
{
    zCombatDamageInfo* info = zCombatGetActiveDamageInfo();
    return info == NULL ? 0 : check_slam_hit(*info);
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::clawrang_type::apply_slam_hit(S32 damage)
{
    flags &= ~0x1040;
    flags |= 0x2020;
    charges = 0;

    S32 boom_type = zExplosion::find_type(HASH_omni_clawrang_hit);
    if (boom_type != -1) {
        zExplosion::emit(boom_type, mat.pos);
    }

    S32 trail_type = zExplosion::find_type(HASH_omni_clawrang_hurt_trail);
    if (trail_type != -1) {
        flags |= 0x4000;
        hurt_trail_emitter.start(trail_type, mat.pos);
    }

    boss->hit(HIT_WHERE_CLAWRANG, damage, this - boss->clawrangs);
}
#endif

void zNPCBossOmnidroid::clawrang_type::start_spinup()
{
    state = STATE_SPINUP;
    flags |= 0x6;
    rot = 0.0f;
    rot_vel = 0.0f;
#if IN_JUL19
    rot_accel = 8.0f * M_PI;
#else
    rot_accel = 6.0f * M_PI;
#endif
    spinup_time_left = 1.0f;
#if !IN_JUL19
    spin_sound = xSndMgrFadeOn(spin_sound_group, spinup_time_left, xSnd_FOLLOW, &mat.pos, &vel, NULL, NULL, NULL);
#endif
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::clawrang_type::update_spinup(F32 dt)
{
    spinup_time_left -= dt;
#if !IN_JUL19
    scale = tweak::scale[boss->variant];
#endif

    if (spinup_time_left <= 0.0f) {
#if IN_JUL19
        rot_vel = 8.0f * M_PI;
#else
        rot_vel = 6.0f * M_PI;
#endif
        rot_accel = 0.0f;
        start_launch();
#if !IN_JUL19
    } else {
        F32 t = xSCurve(spinup_time_left);
        scale *= t + (1.0f - t);
#endif
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::clawrang_type::start_launch()
{
    state = STATE_LAUNCH;
    flags &= ~0x2;
#if IN_JUL19
    blur_begin(-1.0f);
#else
    blur_begin();
#endif
    vel = mat.at;
    vel.negate();

    F32 vscale = 7.745967f / vel.y;
    vel.x *= vscale;
    vel.y = 7.745967f;
    vel.z *= vscale;
#if !IN_JUL19
    accel.x = accel.z = 9.036961f * vscale;
    spin_axis = mat.at;
    spin_axis_mul = 1.0f;
    streak_begin();
#endif
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::clawrang_type::update_launch(F32 dt)
{
    mat.pos.x += vel.x * dt;
#if IN_JUL19
    mat.pos.y += vel.y * dt + -10.0f * dt * dt;
#else
    mat.pos.y += vel.y * dt + -35.0f * dt * dt;
#endif
    mat.pos.z += vel.z * dt;
#if IN_JUL19
    vel.y += -20.0f * dt;
#else
    vel.y += -70.0f * dt;
#endif

    if (vel.y <= 0.0f) {
#if IN_JUL19
        start_charge();
#else
        start_charge(true);
#endif
    }
}

#if IN_JUL19
void zNPCBossOmnidroid::clawrang_type::start_charge()
#else
// GUESSED NAMES: args
void zNPCBossOmnidroid::clawrang_type::start_charge(bool first)
#endif
{
    state = STATE_CHARGE;
#if IN_JUL19
    flags &= ~0x10;
#else
    flags &= ~0x30;
#endif
    timer = 0.0f;
#if !IN_JUL19
    flags |= 0x1000;

    if (first) {
        charge_ymove.accel_min = -70.0f;
        charge_ymove.accel_max = 20.0f;
        charge_ymove.maxv = 40.0f;
    } else {
        charge_ymove.accel_min = -40.0f;
        charge_ymove.accel_max = 20.0f;
        charge_ymove.maxv = 25.0f;
        spin_axis_mul = -spin_axis_mul;
    }
#endif

    charges--;
}

#if IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::clawrang_type::update_charge(F32 dt)
{
    timer += dt;
    if (timer >= 5.0f) {
        start_orbit();
        return;
    }

    xVec3 target = *xEntGetCenter(ZPLAYER);
    target.y = 1.0f + boss->arena.center.y;
    xAccelMoveRange(mat.pos.y, vel.y, -20.0f, 20.0f, dt, target.y, 20.0f);

    F32 dx = target.x - mat.pos.x;
    F32 dz = target.z - mat.pos.z;
    F32 xzdist2 = xsqr(dx) + xsqr(dz);

    if (xzdist2 <= xsqr(5.0f)) {
        flags |= 0x10;
    }

    if (flags & 0x10) {
        F32 xzvelmag2 = xsqr(vel.x) + xsqr(vel.z);
        F32 xzveldot = dx * vel.x + dz * vel.z;

        if (xzdist2 <= 1.0f || (xzvelmag2 >= xsqr(10.0f) && xzveldot < 0.0f)) {
            start_orbit();
            return;
        }
    }

    F32 ascale = 200.0f * xinvsqrt(xzdist2);
    vel.x += dx * ascale * dt;
    vel.z += dz * ascale * dt;

    if (xsqr(vel.x) + xsqr(vel.z) > xsqr(40.0f)) {
        F32 vscale = 40.0f * xinvsqrt(xsqr(vel.x) + xsqr(vel.z));
        vel.x *= vscale;
        vel.z *= vscale;
    }

    mat.pos.x += vel.x * dt;
    mat.pos.z += vel.z * dt;
}
#else
void zNPCBossOmnidroid::clawrang_type::update_charge(F32 dt)
{
    timer += dt;
    if (timer >= 5.0f) {
        start_orbit();
        return;
    }

    xVec3 target = *xEntGetCenter(ZPLAYER);
    target.y = 0.9f + boss->arena.center.y;
    xAccelMoveRange(mat.pos.y, vel.y, charge_ymove.accel_min, charge_ymove.accel_max, dt, target.y,
                    charge_ymove.maxv);

    F32 xzvelmag2 = xsqr(vel.x) + xsqr(vel.z);

    if (!(flags & 0x20)) {
        F32 dx = target.x - mat.pos.x;
        F32 dz = target.z - mat.pos.z;
        F32 xzdist2 = xsqr(dx) + xsqr(dz);

        if (!(flags & 0x10) && xzdist2 <= xsqr(5.0f)) {
            charge_neared_dx = dx;
            charge_neared_dz = dz;
            flags |= 0x10;
        }

        if (flags & 0x10) {
            F32 xzdot = charge_neared_dx * dx + charge_neared_dz * dz;
            F32 xzveldot = charge_neared_dx * vel.x + charge_neared_dz * vel.z;

            if (xzdist2 <= 1.0f || xzdot < 0.0f || (xzvelmag2 >= xsqr(12.5f) && xzveldot < 0.0f)) {
                flags |= 0x20;
            }
        }

        if (!(flags & 0x20)) {
            F32 ascale = 100.0f * xinvsqrt(xzdist2);
            accel.x = dx * ascale;
            accel.z = dz * ascale;
        }
    }

    if (flags & 0x20) {
        F32 ascale = 100.0f * xinvsqrt(xzvelmag2);
        accel.x = vel.x * ascale;
        accel.z = vel.z * ascale;
    }

    F32 decay = xexp(-2.5f * dt); // GUESSED NAME
    vel.x = decay * (vel.x + accel.x * dt);
    vel.z = decay * (vel.z + accel.z * dt);

    if (xsqr(vel.x) + xsqr(vel.z) > xsqr(50.0f)) {
        F32 vscale = 50.0f * xinvsqrt(xsqr(vel.x) + xsqr(vel.z));
        vel.x *= vscale;
        vel.z *= vscale;
    }

    mat.pos.x += vel.x * dt;
    mat.pos.z += vel.z * dt;

    if (flags & 0x20) {
        const xVec3& center = boss->arena.center;
        const xVec3& player_loc = xEntGetFrame(ZPLAYER)->pos;
        F32 adx = mat.pos.x - center.x;
        F32 adz = mat.pos.z - center.z;
        F32 pdx = mat.pos.x - player_loc.x;
        F32 pdz = mat.pos.z - player_loc.z;
        F32 pxzdist2 = xsqr(pdx) + xsqr(pdz);

        if (xsqr(adx) + xsqr(adz) >= xsqr(10.0f) && pxzdist2 >= xsqr(10.0f)) {
            start_orbit();
        }
    }
}
#endif

// GUESSED NAMES: locals
void zNPCBossOmnidroid::clawrang_type::start_orbit()
{
    state = STATE_ORBIT;
#if IN_JUL19
    flags &= ~0x8;
#else
    flags &= ~0x1008;
#endif
    timer = 0.0f;

    const xVec3& center = boss->arena.center;
    cart_to_cyl_point(cyl_loc, mat.pos, center);
    cart_to_cyl_vector(cyl_vel, vel, center, mat.pos);
#if !IN_JUL19
    orbit_accel = M_PI / 4.0f;

    if (xabs(cyl_vel.x) > M_PI / 8.0f) {
        xMATCH_SIGN(orbit_accel, cyl_vel.x);
    } else if (xrand_RandomInt32() & 0x100) {
        orbit_accel = -orbit_accel;
    }
#endif
}

void zNPCBossOmnidroid::clawrang_type::update_orbit(F32 dt)
{
    timer += dt;
#if IN_JUL19
    xAccelMove(cyl_loc.y, cyl_vel.y, 20.0f, dt, 6.0f, 10.0f);
    xAccelMove(cyl_loc.z, cyl_vel.z, 30.0f, dt, 25.0f, 30.0f);

    F32 orbit_accel = M_PI / 4.0f; // GUESSED NAME
    if (cyl_vel.x < 0.0f) {
        orbit_accel = -orbit_accel;
    }
#else
    xAccelMove(cyl_loc.y, cyl_vel.y, 20.0f, dt, 8.0f, 10.0f);
    xAccelMove(cyl_loc.z, cyl_vel.z, 30.0f, dt, 30.0f, 30.0f);
#endif
    xAccelMove(cyl_loc.x, cyl_vel.x, orbit_accel, dt, M_PI_2);

#if !IN_JUL19
    xVec3 prev_vel = vel;
#endif
    const xVec3& center = boss->arena.center;
    cyl_to_cart_point(mat.pos, cyl_loc, center);
    cyl_to_cart_vector(vel, cyl_vel, center, mat.pos);

#if !IN_JUL19
    F32 idt = 1.0f / dt;
    accel.x = idt * (vel.x - prev_vel.x);
    accel.z = idt * (vel.z - prev_vel.z);
#endif

    if (flags & 0x8) {
        if ((cyl_vel.x < 0.0f && cyl_loc.x <= orbit_goal) || (cyl_vel.x >= 0.0f && cyl_loc.x >= orbit_goal)) {
            if (charges <= 0) {
                start_return();
            } else {
#if IN_JUL19
                start_charge();
#else
                start_charge(false);
#endif
            }
        }
#if IN_JUL19
    } else if (cyl_loc.z >= 15.0f && timer >= 0.5f) {
        orbit_goal = charges <= 0 ? get_return_orbit_goal() : get_charge_orbit_goal();
        flags |= 0x8;
    }
#else
    } else if (timer >= 1.0f) {
        if (charges <= 0) {
            if (flags & 0x800) {
                start_return();
                flags |= 0x8;
            }
        } else if (charge_ready()) {
            start_charge(false);
        }
    }
#endif
}

#if !IN_JUL19
F32 zNPCBossOmnidroid::clawrang_type::calc_stop_time() const
{
    switch (state) {
    case STATE_ORBIT:
        return calc_return_time() + calc_spindown_time();
    case STATE_RETURN:
        return flying_time_left + calc_spindown_time();
    case STATE_SPINDOWN:
        return spindown_time_left;
    default:
        return HUGE;
    }
}

// GUESSED NAMES: locals
F32 zNPCBossOmnidroid::clawrang_type::calc_spindown_time() const
{
    F32 v = rot_vel;
    F32 a = 4.0f * -v;
    F32 x0 = rot;
    F32 x1 = x0 + (0.0625f * (0.5f * a) + 0.25f * v);
    x1 = 2.0f * M_PI * std::ceilf((1.0f / (2.0f * M_PI)) * x1);
    return -rot_vel / (0.5f * rot_vel * rot_vel / (rot - x1));
}

// GUESSED NAMES: locals
F32 zNPCBossOmnidroid::clawrang_type::calc_return_time() const
{
    F32 time = 1.0f - timer;
    xVec3 loc;

    if (time <= 0.0f) {
        time = 0.0f;
        loc = mat.pos;
    } else {
        xVec3 cloc = cyl_loc;
        xVec3 cvel = cyl_vel;
        xAccelMove(cloc.y, cvel.y, 20.0f, time, 8.0f, 10.0f);
        xAccelMove(cloc.z, cvel.z, 30.0f, time, 30.0f, 30.0f);
        xAccelMove(cloc.x, cvel.x, orbit_accel, time, M_PI_2);
        cyl_to_cart_point(loc, cloc, boss->arena.center);
    }

    xVec3 dloc;
    get_remount_loc(dloc);
    dloc -= loc;
    return time + dloc.length() / 20.0f;
}
#endif

// GUESSED NAMES: locals
void zNPCBossOmnidroid::clawrang_type::start_return()
{
    state = STATE_RETURN;

    xVec3 dloc;
    get_remount_loc(dloc);
    dloc -= mat.pos;
    flying_time_left = dloc.length() / 20.0f;
    return_itime = flying_time_left <= EPSILON ? 1.0f : 1.0f / flying_time_left;
}

void zNPCBossOmnidroid::clawrang_type::update_return(F32 dt)
{
    flying_time_left -= dt;

    F32 t = 1.0f - flying_time_left * return_itime;
    if (t >= 1.0f) {
        start_spindown();
        return;
    }

    xAccelStop(cyl_loc.x, cyl_vel.x, M_PI / 4.0f, dt);
    xAccelStop(cyl_loc.y, cyl_vel.y, 20.0f, dt);
    xAccelStop(cyl_loc.z, cyl_vel.z, 30.0f, dt);

#if IN_JUL19
    xVec3 orbit_loc; // GUESSED NAME
    cyl_to_cart_point(orbit_loc, cyl_loc, boss->arena.center);
    xVec3 dest_loc; // GUESSED NAME
    get_remount_loc(dest_loc);
    lerp(mat.pos, orbit_loc, dest_loc, xSCurve(t));
#else
    xVec3 prev_vel = vel;
    const xVec3& center = boss->arena.center;
    cyl_to_cart_point(mat.pos, cyl_loc, center);
    cyl_to_cart_vector(vel, cyl_vel, center, mat.pos);

    F32 idt = 1.0f / dt;
    accel.x = idt * (vel.x - prev_vel.x);
    accel.z = idt * (vel.z - prev_vel.z);

    blend = xSCurve(t);
    get_remount_loc(blend_loc);
    get_remount_dir(blend_dir);
#endif
}

#if !IN_JUL19
// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::clawrang_type::apply_blend(xMat4x3& mat, const xVec3& loc, const xQuat& dir, F32 blend) const
{
    if (blend <= 0.0f) {
        return;
    }

    if (blend >= 1.0f) {
        xQuatToMat(&dir, &mat);
        mat.pos = loc;
        return;
    }

    xQuat cur_dir;
    xQuatFromMat(&cur_dir, &mat);
    xQuat new_dir;
    xQuatSlerp(&new_dir, &cur_dir, &dir, blend);
    xQuatToMat(&new_dir, &mat);
    lerp(mat.pos, mat.pos, loc, blend);
}
#endif

void zNPCBossOmnidroid::clawrang_type::start_spindown()
{
    state = STATE_SPINDOWN;
    flags |= 0x2;
#if !IN_JUL19
    blend = 0.0f;
#endif
    blur_end();
#if IN_JUL19
    F32 x0 = rot;
    F32 v = rot_vel;
    F32 a = 4.0f * -v; // GUESSED NAME
    F32 x1 = x0 + (0.0625f * (0.5f * a) + 0.25f * v); // GUESSED NAME
    x1 = 2.0f * M_PI * std::ceilf((1.0f / (2.0f * M_PI)) * x1);
    rot_accel = 0.5f * v * v / (x0 - x1);
    spindown_time_left = -v / rot_accel;
#else
    streak_end();

    if (flags & 0x4000) {
        hurt_trail_emitter.stop();
        flags &= ~0x4000;
    }

    spindown_time_left = calc_spindown_time();
    spindown_itime = 1.0f / spindown_time_left;
    xSndMgrFadeOff(spin_sound, spindown_time_left);
#endif
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::clawrang_type::update_spindown(F32 dt)
{
    spindown_time_left -= dt;
#if !IN_JUL19
    scale = tweak::scale[boss->variant];
#endif

    if (spindown_time_left <= 0.0f) {
        stop();
#if !IN_JUL19
    } else {
        F32 t = xSCurve(spindown_time_left * spindown_itime);
        scale *= (1.0f - t) + t;
#endif
    }
}

#if !IN_JUL19
void zNPCBossOmnidroid::clawrang_type::update_banking(F32 dt)
{
    xVec3 accel;
    accel.x = this->accel.x + 0.3f * vel.x;
    accel.y = 60.0f;
    accel.z = this->accel.z + 0.3f * vel.z;

    F32 xzmag2 = xsqr(accel.x) + xsqr(accel.z);
    if (xzmag2 > xsqr(30.0f)) {
        F32 xzscale = 30.0f * xinvsqrt(xzmag2);
        accel.x *= xzscale;
        accel.z *= xzscale;
    }

    xVec3 goal_spin_axis = accel;
    goal_spin_axis.normalize();
    goal_spin_axis *= spin_axis_mul;

    xVec3 rot_axis;
    rot_axis.cross(spin_axis, goal_spin_axis);

    F32 mag2 = rot_axis.length2();
    if (mag2 > xsqr(0.0001f)) {
        F32 mag = xsqrt(mag2);
        F32 dang = xatan2(mag, spin_axis.dot(goal_spin_axis));
        F32 t = xexp(-4.0f * dt);
        dang *= t;
        rot_axis /= mag;

        xMat3x3 rot_mat;
        xMat3x3Rot(&rot_mat, &rot_axis, -dang);
        xMat3x3RMulVec(&spin_axis, &rot_mat, &goal_spin_axis);
    } else {
        bank_vel = 0.0f;
        spin_axis = goal_spin_axis;
    }
}

// GUESSED NAMES: locals
bool zNPCBossOmnidroid::clawrang_type::need_focus() const
{
    const clawrang_type* end_clawrang = boss->clawrangs + MAX_CLAWRANG;

    if (state != STATE_CHARGE) {
        return false;
    }

    if (flags & 0x30) {
        return false;
    }

    const xVec3& player = *xEntGetCenter(ZPLAYER);
    F32 dx = player.x - mat.pos.x;
    F32 dz = player.z - mat.pos.z;
    F32 dist2 = xsqr(dx) + xsqr(dz);
    if (dist2 <= xsqr(5.0f)) {
        return false;
    }

    for (const clawrang_type* clawrang = boss->clawrangs; clawrang != end_clawrang; clawrang++) {
        if (clawrang != this && clawrang->state == STATE_CHARGE) {
            if (clawrang->flags & 0x20000) {
                return false;
            }

            dx = player.x - clawrang->mat.pos.x;
            dz = player.z - clawrang->mat.pos.z;
            F32 other_dist2 = xsqr(dx) + xsqr(dz);
            if (other_dist2 > xsqr(5.0f) && other_dist2 < dist2) {
                return false;
            }
        }
    }

    return true;
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::clawrang_type::update_focus(F32 dt)
{
    zCamPlayer* cam = zCamGetDefault();

    if (need_focus()) {
        flags |= 0x20000;
        cam->set_secondary_target(mat.pos, 1.1f * scale, DEG2RAD(-15.0f));
    } else if (flags & 0x20000) {
        flags &= ~0x20000;
        cam->reset_secondary_target();
    }
}

void zNPCBossOmnidroid::clawrang_type::update_blur_spin(F32 dt)
{
    F32 rot_vel = 0.0f;
    if (flags & 0x4) {
        rot_vel += this->rot_vel;
    }

    if (flags & 0x2) {
        rot_vel += attach_drot / dt;
    }

    rot_vel = xabs(rot_vel);
    F32 alpha = (1.0f / (6.0f * M_PI)) * rot_vel;
    if (alpha > 1.0f) {
        alpha = 1.0f;
    }

    blur_model->Alpha = alpha;

    if (blur_model->Alpha >= 1.0f / 255.0f) {
        xMat4x3& imat = *(xMat4x3*)blur_model->Mat;
        xMat4x3& mat = *(xMat4x3*)claw_model->Mat;

        if (mat.at.dot(zCamGetMatrix().at) > 0.0f) {
            xMat4x3 tran_mat = g_I3;
            xMat4x3 itran_mat;
            xMat4x3 flip_mat = g_I3;
            tran_mat.pos = *(xVec3*)&blur_model->Data->boundingSphere.center;

            itran_mat = tran_mat;
            itran_mat.pos.negate();
            flip_mat.at.negate();

            xMat4x3 temp1_mat;
            xMat4x3Mul(&temp1_mat, &itran_mat, &flip_mat);
            xMat4x3 temp2_mat;
            xMat4x3Mul(&temp2_mat, &temp1_mat, &tran_mat);
            xMat4x3Mul(&imat, &temp2_mat, &mat);
        } else {
            imat = mat;
        }

        xVec3 offset = tweak::clawrangs::blur_spin::offset;
        offset *= scale;
        xMat3x3RMulVec(&offset, &mat, &offset);
        imat.pos += offset;
        blur_model->Scale = scale;
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::clawrang_type::update_blur_spacial(F32 dt)
{
    xMat4x3& mat = *(xMat4x3*)claw_model->Mat;

    if (blur.active()) {
        blur.move(mat.pos);
    }
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::clawrang_type::update_streak_effects(F32 dt)
{
    xMat4x3& mat = *(xMat4x3*)claw_model->Mat;
    S32 ribbon_flags = (flags & 0x200) ? 0 : 1;
    flags |= 0x200;

    xMat4x3 ribbon_mat;
    xMat3x3LookVec4(ribbon_mat, mat.at, vel_dir);
    ribbon_mat.pos = mat.pos;

    if (!(flags & 0x2000)) {
        xVec3 center_loc = tweak::clawrangs::ribbon_center::offset;
        center_loc *= scale;
        xMat4x3Toworld(&center_loc, &ribbon_mat, &center_loc);
        ribbon_center_right.insert(center_loc, ribbon_mat.up, 1.0f, 1.0f, ribbon_flags);
        ribbon_center_up.insert(center_loc, ribbon_mat.at, 1.0f, 1.0f, ribbon_flags);
    }

    F32 wake_alpha = 0.5f * hurt_fader + (1.0f - hurt_fader);
    xVec3 wake_loc[2];
    wake_loc[0] = tweak::clawrangs::ribbon_wake::offset;
    wake_loc[1] = tweak::clawrangs::ribbon_wake::offset;
    wake_loc[1].y = -wake_loc[1].y;

    for (S32 i = 0; i < 2; i++) {
        wake_loc[i] *= scale;
        xMat4x3Toworld(&wake_loc[i], &ribbon_mat, &wake_loc[i]);
        ribbon_wake[i].insert(wake_loc[i], ribbon_mat.at, 1.0f, wake_alpha, ribbon_flags);
    }
}

void zNPCBossOmnidroid::clawrang_type::update_strafe_effects(F32 dt)
{
    S32 was_started = flags & 0x400;
    flags &= ~0x400;

    F32 radius = 1.4f * scale;
    xMat4x3& mat = *(xMat4x3*)claw_model->Mat;
    xVec3 at = mat.at.y < 0.0f ? -mat.at : xVec3(mat.at);
    xVec3 forward = { at.y * at.x, xsqr(at.y) - 1.0f, at.y * at.z };
    if (forward.y > -0.0001f) {
        return;
    }

    forward.safe_normalize(mat.right);

    F32 max_ylower = boss->arena.center.y + 0.1f;
    if (mat.pos.y + forward.y * radius >= max_ylower) {
        return;
    }

    if (!boss->within_arena(mat.pos, radius)) {
        return;
    }

    xRay3 ray;
    ray.dir = forward;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
    ray.min_t = 0.0f;

    F32 start_t = (max_ylower - mat.pos.y) / forward.y;
    if (start_t <= 0.0f || start_t >= radius) {
        return;
    }

    ray.origin.assign(mat.pos.x + forward.x * start_t, mat.pos.y + forward.y * start_t,
                      mat.pos.z + forward.z * start_t);
    ray.max_t = radius - start_t;

    xCollis coll;
    coll.flags = 0;
    xRayHitsSceneFlags(globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_PC,
                       k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);

    if (!(coll.flags & k_HIT_IT)) {
        return;
    }

    F32 Ax = strafe_loc.x;
    F32 Az = strafe_loc.z;
    strafe_loc = ray.origin;
    flags |= 0x400;

    if (!was_started) {
        return;
    }

    F32 ABx = strafe_loc.x - Ax;
    F32 ABz = strafe_loc.z - Az;
    F32 dist = xsqrt(xsqr(ABx) + xsqr(ABz)); // GUESSED NAME
    F32 width = xsqrt(xsqr(radius) - xsqr(start_t)); // GUESSED NAME
    F32 Sx = at.y * forward.z - forward.y * at.z;
    F32 Sz = at.x * forward.y - forward.x * at.y;
    F32 idt = 1.0f / dt;
    F32 y = boss->arena.center.y;
    F32 k = 0.2f * tweak::scale[boss->variant]; // FAKEMATCH: fake temp
    F32 dot = Sx * ABx + Sz * ABz; // FAKEMATCH: fake temp
    F32 a = width * xabs(Sx * ABz - Sz * ABx); // FAKEMATCH: fake temp
    F32 b = k * (dot + width); // FAKEMATCH: fake temp
    F32 area = a + b;

    xVec3 vel_up = { ABx * idt, 100.0f, ABz * idt };
    vel_up.normalize();

    emit_sparks(Ax, Az, ABx, ABz, y, Sx, Sz, vel_up, width, dist, area, dt);
    emit_glints(Ax, Az, ABx, ABz, y, Sx, Sz, vel_up, width, dist, area, dt);
    emit_pebbles(Ax, Az, ABx, ABz, y, Sx, Sz, vel_up, width, dist, area, dt);
    emit_dust(Ax, Az, ABx, ABz, y, Sx, Sz, vel_up, width, dist, area, dt);
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::clawrang_type::update_sounds(F32 dt)
{
    bool strafing = (flags & 0x401) == 0x401;
    bool playing = strafe_sound != XSNDMGR_INVALID_SND_HANDLE;

    if (strafing != playing) {
        if (strafing) {
            strafe_sound = xSndMgrFadeOn(strafe_sound_group, 0.05f, xSnd_FOLLOW, &mat.pos, &vel, NULL, NULL, NULL);
        } else {
            xSndMgrFadeOff(strafe_sound, 0.2f);
        }
    }
}

// GUESSED NAMES: dist
void zNPCBossOmnidroid::clawrang_type::emit_sparks(F32 Ax, F32 Az, F32 ABx, F32 ABz, F32 y, F32 Sx, F32 Sz,
                                                    const xVec3& at, F32 width, F32 dist, F32 area, F32 dt)
{
    emitted.spark += dt * (100.0f * area);

    S32 amount = emitted.spark;
    if (amount <= 0) {
        return;
    }

    emitted.spark -= amount;

    F32 Ux = at.x;
    F32 Uy = at.y;
    F32 Uz = at.z;
    F32 ds = 1.0f / amount;
    F32 s = ds;
    xVec3* loc = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
    xVec3* vel = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));

    for (S32 i = 0; i < amount; i++) {
        F32 r = 1.0f - (2.0f / 4294967296.0f) * xrand_RandomInt32();
        F32 ru = 1.0f - xsqr(r);
        xMATCH_SIGN(ru, r);

        F32 sr = width * ru;
        loc[i].x = Ax + ABx * s + Sx * sr;
        loc[i].y = y;
        loc[i].z = Az + ABz * s + Sz * sr;

        F32 vel_side = ru * (7.0f + (3.0f / 4294967296.0f) * xrand_RandomInt32());
        F32 vel_up = 5.0f + (4.0f / 4294967296.0f) * xrand_RandomInt32();
        vel[i].x = Ux * vel_up + Sx * vel_side;
        vel[i].y = Uy * vel_up;
        vel[i].z = Uz * vel_up + Sz * vel_side;
        s += ds;
    }

    zParticleCustomEmitSpark(loc, vel, amount, 0.5f, 1.0f - 0.5f, 0.05f, 0.1f - 0.05f, dt);
    xMEMPOPTEMP(vel);
    xMEMPOPTEMP(loc);
}

// GUESSED NAMES: dist
void zNPCBossOmnidroid::clawrang_type::emit_glints(F32 Ax, F32 Az, F32 ABx, F32 ABz, F32 y, F32 Sx, F32 Sz,
                                                    const xVec3& at, F32 width, F32 dist, F32 area, F32 dt)
{
    emitted.glint += dt * (150.0f * area);

    S32 amount = emitted.glint;
    if (amount <= 0) {
        return;
    }

    emitted.glint -= amount;

    F32 Ux = at.x;
    F32 Uy = at.y;
    F32 Uz = at.z;
    F32 ds = 1.0f / amount;
    F32 s = ds;
    xVec3* loc = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
    xVec3* vel = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
    F32* length_vel = (F32*)xMEMPUSHTEMP(amount * sizeof(F32));

    for (S32 i = 0; i < amount; i++) {
        F32 r = 1.0f - (2.0f / 4294967296.0f) * xrand_RandomInt32();
        F32 ru = 1.0f - xsqr(r);
        xMATCH_SIGN(ru, r);

        F32 sr = width * ru;
        loc[i].x = Ax + ABx * s + Sx * sr;
        loc[i].y = y;
        loc[i].z = Az + ABz * s + Sz * sr;

        F32 vel_side = ru * (30.0f + (10.0f / 4294967296.0f) * xrand_RandomInt32());
        F32 vel_up = 10.0f + (5.0f / 4294967296.0f) * xrand_RandomInt32();
        vel[i].x = Ux * vel_up + Sx * vel_side;
        vel[i].y = Uy * vel_up;
        vel[i].z = Uz * vel_up + Sz * vel_side;
        length_vel[i] = xabs(vel_side);
        s += ds;
    }

    zParticleCustomEmitGlint(loc, vel, length_vel, amount, 0.15f, 0.25f - 0.15f, 0.04f, 0.025f - 0.04f, 0.25f,
                             0.5f - 0.25f, 3.0f, 5.0f - 3.0f, dt);
    xMEMPOPTEMP(length_vel);
    xMEMPOPTEMP(vel);
    xMEMPOPTEMP(loc);
}

// GUESSED NAMES: dist
void zNPCBossOmnidroid::clawrang_type::emit_pebbles(F32 Ax, F32 Az, F32 ABx, F32 ABz, F32 y, F32 Sx, F32 Sz,
                                                     const xVec3& at, F32 width, F32 dist, F32 area, F32 dt)
{
    emitted.pebble += dt * (20.0f * area);

    S32 amount = emitted.pebble;
    if (amount <= 0) {
        return;
    }

    emitted.pebble -= amount;

    F32 Ux = at.x;
    F32 Uy = at.y;
    F32 Uz = at.z;
    F32 ds = 1.0f / amount;
    F32 s = ds;
    xVec3* loc = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
    xVec3* vel = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));

    for (S32 i = 0; i < amount; i++) {
        F32 r = 1.0f - (2.0f / 4294967296.0f) * xrand_RandomInt32();
        F32 ru = 1.0f - xsqr(r);
        xMATCH_SIGN(ru, r);

        F32 sr = width * ru;
        loc[i].x = Ax + ABx * s + Sx * sr;
        loc[i].y = y;
        loc[i].z = Az + ABz * s + Sz * sr;

        F32 vel_side = ru * (4.0f + (1.0f / 4294967296.0f) * xrand_RandomInt32());
        F32 vel_up = 6.0f + (3.0f / 4294967296.0f) * xrand_RandomInt32();
        vel[i].x = Ux * vel_up + Sx * vel_side;
        vel[i].y = Uy * vel_up;
        vel[i].z = Uz * vel_up + Sz * vel_side;
        s += ds;
    }

    zParticleCustomEmitPebble(loc, vel, amount, boss->arena.center.y, 0.15f, 0.175f - 0.15f, dt);
    xMEMPOPTEMP(vel);
    xMEMPOPTEMP(loc);
}

// GUESSED NAMES: dist
void zNPCBossOmnidroid::clawrang_type::emit_dust(F32 Ax, F32 Az, F32 ABx, F32 ABz, F32 y, F32 Sx, F32 Sz,
                                                  const xVec3& at, F32 width, F32 dist, F32 area, F32 dt)
{
    emitted.dust += dt * (100.0f * area);

    S32 amount = emitted.dust;
    if (amount <= 0) {
        return;
    }

    emitted.dust -= amount;

    F32 Ux = at.x;
    F32 Uy = at.y;
    F32 Uz = at.z;
    F32 ds = 1.0f / amount;
    F32 s = ds;
    xVec3* loc = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
    xVec3* vel = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));

    for (S32 i = 0; i < amount; i++) {
        F32 r = 1.0f - (2.0f / 4294967296.0f) * xrand_RandomInt32();
        F32 ru = 1.0f - xsqr(r);
        xMATCH_SIGN(ru, r);

        F32 sr = width * ru;
        loc[i].x = Ax + ABx * s + Sx * sr;
        loc[i].y = y;
        loc[i].z = Az + ABz * s + Sz * sr;

        F32 vel_side = ru * (8.0f + (2.0f / 4294967296.0f) * xrand_RandomInt32());
        F32 vel_up = 0.0f + (0.0f / 4294967296.0f) * xrand_RandomInt32(); // GUESSED NAME
        vel[i].x = Ux * vel_up + Sx * vel_side;
        vel[i].y = Uy * vel_up;
        vel[i].z = Uz * vel_up + Sz * vel_side;
        s += ds;
    }

    zParticleCustomEmitDust(loc, vel, amount, 0.5f, 0.3f, 0.45f - 0.3f, 0.6f, 0.75f - 0.6f, 0.5f, dt);
    xMEMPOPTEMP(vel);
    xMEMPOPTEMP(loc);
}
#endif

#if IN_JUL19
zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::start_sequence_type::next_state()
{
    return STATE_IDLE;
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::v08_phase0_sequence_type::next_state()
{
    return STATE_IDLE;
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::v08_phase1_sequence_type::next_state()
{
    return STATE_IDLE;
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::v08_phase2_sequence_type::next_state()
{
    return STATE_IDLE;
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::v08_phase3_sequence_type::next_state()
{
    return STATE_IDLE;
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::v08_phase4_sequence_type::next_state()
{
    return STATE_IDLE;
}
#endif

void zNPCBossOmnidroid::idle_state_type::reset()
{
    delay = 0.0f;
}

void zNPCBossOmnidroid::idle_state_type::enter()
{
    boss->anim_set_state(AS_IDLE, -1.0f, false);
}

void zNPCBossOmnidroid::idle_state_type::update(F32 dt)
{
    delay -= dt;
    if (delay <= 0.0f) {
        boss->set_state(boss->next_state(), false);
    }
}

void zNPCBossOmnidroid::jump_state_type::reset()
{
#if IN_JUL19
    flags = 0;
#else
    memset(&flag, 0, sizeof(flag));
    wind_sound = XSNDMGR_INVALID_SND_HANDLE;
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::jump_state_type::enter()
{
#if IN_JUL19
    boss->flag.invulnerable = true;
#else
    boss->flag.legs_invulnerable = true;
#endif
    boss->flag.face_player = false;
#if !IN_JUL19
    flag.legs_damaging = false;
#endif

#if IN_JUL19
    if (!(flags & 0x1)) {
#else
    if (!flag.have_target) {
#endif
        set_target_perimeter();
    }

#if IN_JUL19
    flags &= ~0x1;
    substate = SS_WAIT;
    delay = 0.4f;
#else
    flag.have_target = false;
#endif
    S32 facing = boss->get_nearest_facing(target, 0.0f);
#if IN_JUL19
    boss->set_facing(facing, false);
    boss->anim_set_state(AS_HOP_BEGIN, -1.0f, false);
#else
    boss->set_facing(facing, -1.0f);
    delay = boss->gimme_throw_delay();
    substate = SS_WAIT;
#endif
}

void zNPCBossOmnidroid::jump_state_type::exit()
{
#if !IN_JUL19
    boss->flag.legs_invulnerable = false;
#endif
    boss->flag.invulnerable = false;
    boss->flag.face_player = true;
#if !IN_JUL19
    leg_damage_disable();
    boss->body_damage_disable();

    if (wind_sound != XSNDMGR_INVALID_SND_HANDLE) {
        xSndMgrFadeOff(wind_sound, 0.2f);
    }
#endif
}

void zNPCBossOmnidroid::jump_state_type::update(F32 dt)
{
    delay -= dt;

    switch (substate) {
    case SS_WAIT:
        if (delay > 0.0f) {
            break;
        }

        dt += delay;
#if IN_JUL19
        delay = air_time;
        substate = SS_FLY;
#else
        substate = SS_WINDUP;
        delay = 0.367f;
        boss->anim_set_state(AS_HOP_BEGIN, -1.0f, false);

    case SS_WINDUP:
        if (delay > 0.0f) {
            break;
        }

        dt += delay;
        delay = air_time;
        substate = SS_FLY;
        boss->flag.invulnerable = true;
        wind_sound = xSndMgrFadeOn(xSndMgrGetSoundGroup(HASH_omni_jump_wind_loop), 0.2f, xSnd_FOLLOW,
                                   &boss->bound.sph.center, NULL, NULL, NULL, NULL);
#endif

    case SS_FLY:
#if IN_JUL19
        if (delay > 0.2f) {
#else
        if (!flag.legs_damaging && air_time - delay >= 0.2f) {
            leg_damage_enable();
        }

        if (delay > 0.143f) {
#endif
            apply_motion(dt);
            break;
        }

        substate = SS_LAND;
        boss->anim_set_state(AS_HOP_END, -1.0f, false);
#if !IN_JUL19
        boss->body_damage_enable(6, 20.0f);

        if (wind_sound != XSNDMGR_INVALID_SND_HANDLE) {
            xSndMgrFadeOff(wind_sound, 0.2f);
        }
#endif

    case SS_LAND:
    {
#if !IN_JUL19
        F32 time = boss->anim_time_current();
        F32 next_time = time + dt;

        if (time <= 0.1f && next_time > 0.1f) {
            leg_damage_disable();
        }

        if (time <= 0.2f && next_time > 0.2f) {
            boss->body_damage_disable();
        }

        if (time <= 0.0f && next_time > 0.0f) {
            xCameraFXShake(1.0f, 0.5f, 0.05f, 4.0f, 30.0f, &target, NULL, true);
        }
#endif

        if (delay > 0.0f) {
            apply_motion(dt);
            break;
        }

        boss->mat.pos = target;

        if (boss->anim_get_state_id() == AS_HOP_END && boss->anim_time_remaining() <= dt) {
            boss->set_state(boss->next_state(), true);
        }
        break;
    }
    }
}

// GUESSED NAMES: args
#if IN_JUL19
void zNPCBossOmnidroid::jump_state_type::set_target(const xVec3& target)
#else
void zNPCBossOmnidroid::jump_state_type::set_target(const xVec3& target, bool clamp)
#endif
{
#if IN_JUL19
    flags |= 0x1;
#else
    flag.have_target = true;
#endif
    this->target = target;

#if !IN_JUL19
    if (clamp) {
        boss->clamp_by_arena_extent(this->target, -(9.0f * tweak::scale[boss->variant]));
    }
#endif

#if IN_JUL19
    air_time = compute_jump_velocity(vel, target);
#else
    air_time = compute_jump_velocity(vel, this->target);
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::jump_state_type::set_target_perimeter()
{
    const xVec3& loc = boss->mat.pos;
    const xVec3& center = boss->arena.center;
    F32 ang = xatan2(loc.x - center.x, loc.z - center.z);
    ang = 2.3561945f + ang + (M_PI_2 / 4294967296.0f) * xrand_RandomInt32();

    F32 r = boss->arena.radius;
    xVec3 target = { center.x + r * isin(ang), center.y, center.z + r * icos(ang) };
#if IN_JUL19
    set_target(target);
#else
    set_target(target, true);
#endif
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::jump_state_type::set_target_perch(S32 perch)
{
#if IN_JUL19
    set_target(boss->perches[perch].mat.pos);
#else
    set_target(boss->perches[perch].mat.pos, false);
#endif
}

void zNPCBossOmnidroid::jump_state_type::set_target_near()
{
#if IN_JUL19
    F32 near_dist = 4.0f;
#else
    F32 near_dist = 4.0f * tweak::scale[boss->variant];
#endif
    const xVec3& C = boss->mat.pos;
    const xVec3& center = boss->arena.center; // GUESSED NAME
    const xVec3& A = *xEntGetCenter(ZPLAYER);
    F32 dx = A.x - C.x;
    F32 dz = A.z - C.z;
    F32 dist = xsqrt(xsqr(dx) + xsqr(dz)); // GUESSED NAME
    F32 idist = 1.0f / dist;
    F32 xdir = dx * idist;
    F32 zdir = dz * idist;

    xVec3 target = { C.x + xdir * dist, center.y, C.z + zdir * dist };
    xVec3 vel;
    compute_jump_velocity(vel, target);
#if IN_JUL19
    ZPLAYER->Predict(&target, (dist - near_dist) / (vel.x * xdir + vel.z * zdir), 1.0f, true);
#else
    player_predict(target, (dist - near_dist) / (vel.x * xdir + vel.z * zdir), 1.0f, true);
#endif

#if IN_JUL19
    target.x -= near_dist * xdir;
    target.y = center.y;
    target.z -= near_dist * zdir;
#else
    target.x -= xdir * near_dist;
    target.y = center.y;
    target.z -= zdir * near_dist;
#endif
#if IN_JUL19
    boss->clamp_by_arena(target);
    set_target(target);
#else
    set_target(target, true);
#endif
}

#if IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::jump_state_type::set_target_away()
{
    const xVec3& loc = boss->mat.pos;
    const xVec3& C = boss->arena.center;
    const xVec3& A = *xEntGetCenter(ZPLAYER);
    F32 r = boss->arena.radius;
    F32 dx = loc.x - A.x;
    F32 dz = loc.z - A.z;
    F32 dist2 = xsqr(dx) + xsqr(dz);

    if (dist2 < 0.0001f) {
        dx = loc.x - C.x;
        dz = loc.z - C.z;
        dist2 = xsqr(dx) + xsqr(dz);
    }

    if (dist2 < 0.0001f) {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32() - M_PI;
        dx = isin(ang);
        dz = icos(ang);
    } else {
        F32 idist = xinvsqrt(dist2);
        dx *= idist;
        dz *= idist;
    }

    F32 t = intersect_ray_circle(C.x, C.z, r, loc.x, loc.z, dx, dz);
    xVec3 target = { C.x + t * dx, C.y, C.z + t * dz };

    if (t < 20.0f && !intersect_circle_circle(target.x, target.z, C.x, C.z, r, A.x, A.z, 20.0f)) {
        set_target_perimeter();
    } else {
        set_target(target);
    }
}
#else
void zNPCBossOmnidroid::jump_state_type::set_target_away()
{
    F32 expand = -9.0f * tweak::scale[boss->variant]; // GUESSED NAME
    F32 min_dist = tweak::state::jump::min_dist[boss->variant]; // GUESSED NAME
    F32 away_dist = tweak::state::jump::away_dist[boss->variant]; // GUESSED NAME
    F32 min_dist2 = xsqr(min_dist); // GUESSED NAME
    F32 away_dist2 = xsqr(away_dist); // GUESSED NAME
    const xVec3& loc = boss->mat.pos; // GUESSED NAME
    const xVec3& C = boss->arena.center;
    const xVec3& A = *xEntGetCenter(ZPLAYER);
    F32 x0 = loc.x - C.x; // GUESSED NAME
    F32 z0 = loc.z - C.z; // GUESSED NAME
    F32 px = A.x - C.x; // GUESSED NAME
    F32 pz = A.z - C.z; // GUESSED NAME

    F32 ang = xatan2(x0 - px, z0 - pz);
    ang += (DEG2RAD(20.0f) / 4294967296.0f) * xrand_RandomInt32() - DEG2RAD(10.0f);

    F32 xdir = isin(ang);
    F32 zdir = icos(ang);
    S32 extent; // GUESSED NAME
    F32 r = boss->clip_ray_by_arena_far(x0, z0, xdir, zdir, expand, &extent);
    F32 x = x0 + xdir * r; // GUESSED NAME
    F32 z = z0 + zdir * r; // GUESSED NAME
    F32 dx = x - px;
    F32 dz = z - pz;
    F32 dist2 = xsqr(dx) + xsqr(dz);

    if (r < min_dist || dist2 < away_dist2) {
        scan_arena_border(x, z, extent, x0, z0, min_dist2, px, pz, away_dist2, expand);

        F32 dx = x - px;
        F32 dz = z - pz;
        F32 bx = x - x0; // GUESSED NAME
        F32 bz = z - z0; // GUESSED NAME
        dist2 = xsqr(dx) + xsqr(dz);
        r = xsqrt(xsqr(bx) + xsqr(bz));

        F32 ir = 1.0f / r; // GUESSED NAME
        xdir = bx * ir;
        zdir = bz * ir;
    }

    F32 tx, tz; // GUESSED NAME
    if (r < min_dist || dist2 < away_dist2) {
        tx = x;
        tz = z;
    } else {
        F32 rmin = intersect_ray_circle(px, pz, away_dist, x0, z0, xdir, zdir); // GUESSED NAME
        rmin = MAX(rmin, min_dist);

        F32 d = rmin + (r - rmin) * xurand(); // GUESSED NAME
        tx = x0 + d * xdir;
        tz = z0 + d * zdir;

        if (!boss->within_arena(tx, tz, expand)) {
            tx = x;
            tz = z;
        }
    }

    flag.have_target = true;
    target.assign(C.x + tx, C.y, C.z + tz);
    air_time = compute_jump_velocity(vel, target);
}
#endif

F32 zNPCBossOmnidroid::jump_state_type::compute_jump_velocity(xVec3& vel, const xVec3& target) const
{
    const xVec3& loc = boss->mat.pos;
    F32 y0 = loc.y;
    F32 y1 = target.y;
    F32 det = xsqr(25.0f) - 2.0f * -45.0f * (y0 - y1);

    F32 time;
    if (det < 0.0f) {
        time = HUGE;
    } else {
        time = (1.0f / -45.0f) * (-25.0f - xsqrt(det));
    }

    F32 yvel, itime;
#if IN_JUL19
    if (time > 5.0f) {
        time = 5.0f;
        itime = 1.0f / time;
        yvel = 22.5f * time + (y1 - y0) * itime;
    } else if (time < 1.0f) {
        time = 1.0f;
        itime = 1.0f / time;
        yvel = 22.5f * time + (y1 - y0) * itime;
    }
#else
    if (time > 5.0f) {
        yvel = xsqrt(2.0f * -45.0f * (y0 - (3.0f + MAX(y0, y1))));
        time = (1.0f / -45.0f) * (-yvel - xsqrt(xsqr(yvel) - 2.0f * -45.0f * (y0 - y1)));
        itime = 1.0f / time;
    } else if (time < 1.0f) {
        yvel = 22.5f + (y1 - y0);
        time = 1.0f;
        itime = 1.0f;
    }
#endif
    else {
        itime = 1.0f / time;
        yvel = 25.0f;
    }

    F32 dx = target.x - loc.x; // GUESSED NAME
    F32 dz = target.z - loc.z;
    vel.assign(dx * itime, yvel, dz * itime);
    return time;
}

#if !IN_JUL19
// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::jump_state_type::scan_arena_border(F32& x, F32& z, S32 extent, F32 x0, F32 z0,
                                                           F32 min_dist2, F32 px, F32 pz, F32 away_dist2,
                                                           F32 expand) const
{
    arena_extent* extents = boss->arena.extents;
    S32 extents_size = boss->arena.extents_size;

    F32 bx, bz;
    boss->get_arena_point(bx, bz, extents[extent], expand);

    F32 dx = bx - x0;
    F32 dz = bz - z0;
    F32 pdx = bx - px;
    F32 pdz = bz - pz;
    F32 best_dist2 = xsqr(dx) + xsqr(dz);
    F32 best_pdist2 = xsqr(pdx) + xsqr(pdz);

    for (S32 i = 1; i < extents_size; i++) {
        S32 index;
        if (i & 1) {
            index = extent - (i + 1) / 2;
            if (index < 0) {
                index += extents_size;
            }
        } else {
            index = extent + (i + 1) / 2;
            if (index >= extents_size) {
                index -= extents_size;
            }
        }

        F32 cx, cz;
        boss->get_arena_point(cx, cz, extents[index], expand);

        F32 dx = cx - x0;
        F32 dz = cz - z0;
        F32 pdx = cx - px;
        F32 pdz = cz - pz;
        F32 dist2 = xsqr(dx) + xsqr(dz);
        F32 pdist2 = xsqr(pdx) + xsqr(pdz);

        if (dist2 < min_dist2) {
            if (dist2 > best_dist2) {
                best_dist2 = dist2;
                bx = cx;
                best_pdist2 = pdist2;
                bz = cz;
            }
        } else if (pdist2 < away_dist2) {
            if (pdist2 > best_pdist2) {
                best_dist2 = dist2;
                bx = cx;
                best_pdist2 = pdist2;
                bz = cz;
            }
        } else {
            bx = cx;
            bz = cz;
            break;
        }
    }

    x = bx;
    z = bz;
}
#endif

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::jump_state_type::apply_motion(F32 dt)
{
    xVec3& loc = boss->mat.pos;
    F32 dvel = -45.0f * dt;
    loc.x += vel.x * dt;
    loc.y += 0.5f * dvel * dt + vel.y * dt;
    loc.z += vel.z * dt;
    vel.y += dvel;
}

#if !IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::jump_state_type::leg_damage_disable()
{
    leg_type* it = boss->legs, * end = it + MAX_LEG;
    for (; it != end; ++it) {
        it->damage_disable();
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::jump_state_type::leg_damage_enable()
{
    flag.legs_damaging = true;

    leg_type* it = boss->legs, * end = it + MAX_LEG;
    for (; it != end; ++it) {
        it->damage_enable(6, 20.0f, 0.6f, NULL);
    }
}
#endif

#if IN_JUL19
void zNPCBossOmnidroid::hit_state_type::reset()
{
    where = HIT_WHERE_HEAVY;
    was_where = HIT_WHERE_HEAVY;
}

void zNPCBossOmnidroid::hit_state_type::enter()
{
    started = false;
    head_shutting = false;
    boss->flag.face_player = false;
    boss->flag.invulnerable = true;

    switch (where) {
    case HIT_WHERE_HEAVY:
        break;
    case HIT_WHERE_HEAD_TOP:
        boss->get_top_head().set_height(0.0f, 0.2f);
        head_shutting = true;
        break;
    case HIT_WHERE_HEAD_BOTTOM:
        boss->get_bottom_head().set_height(0.0f, 0.2f);
        head_shutting = true;
        break;
    case HIT_WHERE_LIGHT:
        boss->set_facing(index % MAX_LEG, false);
        boss->anim_set_state(AS_HIT_LEG, -1.0f, true);
        started = true;
        break;
    }

    was_where = where;
    ZPLAYER->pBossMeter->set_health(boss->hurt / tweak::max_health[boss->variant]);
}

void zNPCBossOmnidroid::hit_state_type::exit()
{
    boss->flag.face_player = true;
    boss->flag.invulnerable = false;

    switch (was_where) {
    case HIT_WHERE_HEAD_TOP:
        boss->get_top_head().reset_height(1.0f);
        break;
    case HIT_WHERE_HEAD_BOTTOM:
        boss->get_bottom_head().reset_height(1.0f);
        break;
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::hit_state_type::update(F32 dt)
{
    anim_state_enum anims[MAX_HIT_WHERE] = { AS_HIT_BALLS, AS_HIT_LEG, AS_HIT_HEAD_TOP, AS_HIT_HEAD_BOTTOM };
    F32 invulnerable_time[MAX_HIT_WHERE] = { 100.0f, 0.2f, 100.0f, 100.0f };

    if (head_shutting) {
        switch (was_where) {
        case HIT_WHERE_HEAD_TOP:
            if (boss->state_time >= 0.7f) {
                boss->get_top_head().reset_height(1.0f);
                head_shutting = false;
            }
            break;
        case HIT_WHERE_HEAD_BOTTOM:
            if (boss->state_time >= 0.7f) {
                boss->get_bottom_head().reset_height(1.0f);
                head_shutting = false;
            }
            break;
        }
    }

    if (!started && !boss->blending_facing()) {
        boss->anim_set_state(anims[was_where], -1.0f, true);
        started = true;
    }

    if (boss->state_time >= invulnerable_time[was_where]) {
        boss->flag.invulnerable = false;
    }

    if (started && boss->anim_time_remaining() <= dt) {
        boss->set_state(boss->next_state(), true);
    }
}
#else
void zNPCBossOmnidroid::hit_state_type::enter()
{
    boss->hit_respond();
}

void zNPCBossOmnidroid::hit_state_type::exit()
{
    boss->hit_cancel();
}

void zNPCBossOmnidroid::hit_state_type::update(F32 dt)
{
    if (boss->hit_finished()) {
        boss->set_state(boss->next_state(), true);
    }
}
#endif

void zNPCBossOmnidroid::bitch_slap_state_type::enter()
{
    started = false;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::bitch_slap_state_type::exit()
{
    boss->flag.face_player = true;

    leg_type& leg = boss->get_leg(1);
    leg.damage_disable();
#if !IN_JUL19
    leg.flag.invulnerable = false;
#endif
}

void zNPCBossOmnidroid::bitch_slap_state_type::update(F32 dt)
{
    if (boss->blending_facing()) {
        return;
    }

    if (!started) {
        boss->flag.face_player = false;
        boss->anim_set_state(AS_BITCH_SLAP, -1.0f, true);
#if !IN_JUL19
        boss->get_leg(1).flag.invulnerable = false;
#endif
        started = true;
        return;
    }

    if (boss->anim_time_remaining() <= dt) {
        boss->set_state(boss->next_state(), true);
        return;
    }

    F32 time = boss->anim_time_current();
    leg_type& leg = boss->get_leg(1); // GUESSED NAME

    if (!leg.damage_enabled() && time >= 0.1f && time < 0.9f) {
#if IN_JUL19
        leg.damage_enable(1, 20.0f, 1.0f, NULL);
#else
        leg.damage_enable(4, 20.0f, 1.5f, NULL);
#endif
    } else if (leg.damage_enabled() && time >= 0.9f) {
        leg.damage_disable();
    }
}

bool zNPCBossOmnidroid::bitch_slap_state_type::detect_player() const
{
    return boss->player_in_cylinder(6.0f * tweak::scale[boss->variant], 11.0f * tweak::scale[boss->variant], 0.1f);
}

#if !IN_JUL19
void zNPCBossOmnidroid::dervish_state_type::setup()
{
    setup_collision();
    boss->anim_states[AS_DERVISH_BEGIN]->Speed = 0.6f;
    boss->anim_states[AS_DERVISH_LOOP]->Speed = 0.6f;
    boss->anim_states[AS_DERVISH_END]->Speed = 0.6f;
}

void zNPCBossOmnidroid::dervish_state_type::reset()
{
    flag.damaging = false;
    refresh_collision();
}
#endif

void zNPCBossOmnidroid::dervish_state_type::enter()
{
    substate = SS_WINDUP;
#if !IN_JUL19
    memset(&flag, 0, sizeof(flag));
#endif
    delay = 0.1f;
    track_player = false;
    yaw_vel = 0.0f;
    vel = 0.0f;
#if !IN_JUL19
    blend_transform = 1.0f;
    spin_axis.assign(0.0f, 1.0f, 0.0f);
#endif
    yaw = boss->get_yaw_to_target(xEntGetFrame(ZPLAYER)->pos);

#if !IN_JUL19
    if (boss->action_chosen.action == ACTION_INVALID) {
        time_attack = 10.0f;
    } else {
        time_attack = boss->action_chosen.duration;
    }

    flag.damaging = false;
#endif
    damage_disable();
#if !IN_JUL19
    boss->flag.invulnerable = true;
#endif
    boss->anim_set_state(AS_DERVISH_BEGIN, -1.0f, true);
}

void zNPCBossOmnidroid::dervish_state_type::exit()
{
#if !IN_JUL19
    boss->flag.invulnerable = false;
    flag.damaging = false;
#endif
    damage_disable();
#if !IN_JUL19
    refresh_collision();
#endif
    blur_end();
}

#if IN_JUL19
void zNPCBossOmnidroid::dervish_state_type::update(F32 dt)
{
    delay -= dt;

    switch (substate) {
    case SS_WINDUP:
        if (delay > 0.0f) {
            break;
        }

        dt += delay;
        delay = 10.0f;
        damage_enable();
        track_player = true;
        blur_begin();
        substate = SS_SPIN;

    case SS_SPIN:
        if (delay > 0.0f) {
            break;
        }

        if (boss->anim_time_remaining() > dt) {
            break;
        }

        substate = SS_STOP;
        track_player = false;
        boss->anim_set_state(AS_DERVISH_END, 0.0f, false);
        damage_disable();
        blur_end();

    case SS_STOP:
        if (boss->anim_get_state_id() == AS_DERVISH_END && boss->anim_time_remaining() <= dt) {
            boss->set_state(boss->next_state(), true);
            return;
        }
        break;
    }

    update_motion(dt);
}
#else
void zNPCBossOmnidroid::dervish_state_type::update(F32 dt)
{
    F32 substate_dt = dt;
    delay -= dt;

    switch (substate) {
    case SS_WINDUP:
        if (delay > 0.0f) {
            break;
        }

        substate_dt += delay;
        delay = time_attack;
        damage_enable();
        track_player = true;
        blur_begin();
        substate = SS_SPIN;

    case SS_SPIN:
        flag.damaging = boss->anim_get_state_id() == AS_DERVISH_LOOP;

        if (delay < 1.0f) {
            blend_transform = delay;
        }

        if (delay > 0.0f) {
            break;
        }

        if (boss->anim_time_remaining() > substate_dt) {
            break;
        }

        substate = SS_STOP;
        track_player = false;
        blend_transform = 0.0f;
        boss->flag.invulnerable = false;
        boss->anim_set_state(AS_DERVISH_END, 0.0f, false);
        flag.damaging = false;
        damage_disable();
        blur_end();

    case SS_STOP:
        if (boss->anim_get_state_id() == AS_DERVISH_END && boss->anim_time_remaining() <= substate_dt) {
            boss->set_state(boss->next_state(), true);
            return;
        }
        break;
    }

    reprieve_time += dt;
    if (reprieve_time >= 3.0f) {
        flag.reprieve = false;
    }

    update_motion(dt);
}
#endif

#if !IN_JUL19
void zNPCBossOmnidroid::dervish_state_type::post_animate(F32 dt)
{
    refresh_damage_radius();
    repel_player(dt);
    refresh_collision();
    apply_damage();
}
#endif

// GUESSED NAMES: locals
void zNPCBossOmnidroid::dervish_state_type::blur_begin()
{
    clawrang_type* it = boss->clawrangs, * end = it + MAX_CLAWRANG;
    for (; it != end; ++it) {
#if IN_JUL19
        it->replace_claw();
        it->blur_begin(0.03f);
#else
        it->replace_claw(false, false);
        it->set_blur_config(tweak::state::dervish::blur::lifetime[boss->variant],
                            tweak::state::dervish::blur::cfg[boss->variant]);
        it->blur_begin();
#endif
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::dervish_state_type::blur_end()
{
    clawrang_type* it = boss->clawrangs, * end = it + MAX_CLAWRANG;
    for (; it != end; ++it) {
        it->restore_claw();
        it->blur_end();
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::dervish_state_type::damage_disable()
{
    leg_type* it = boss->legs, * end = it + MAX_LEG;
    for (; it != end; ++it) {
#if IN_JUL19
        it->damage_disable();
#else
        it->collision_enable();
#endif
    }
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::dervish_state_type::damage_enable()
{
    leg_type* it = boss->legs, * end = it + MAX_LEG;
    for (; it != end; ++it) {
#if IN_JUL19
        it->damage_enable(1, 10.0f, 1.0f, NULL);
#else
        it->collision_disable();
#endif
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::dervish_state_type::update_motion(F32 dt)
{
    if (track_player) {
        xVec3 target = xEntGetFrame(ZPLAYER)->pos;
#if IN_JUL19
        boss->clamp_by_arena(target);
#endif
        update_motion_follow(target, dt);
    } else {
        update_motion_halt(dt);
    }

#if !IN_JUL19
    update_banking(dt);
#endif
}

#if IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::dervish_state_type::update_motion_follow(const xVec3& target, F32 dt)
{
    xVec3& loc = boss->mat.pos;
    F32 dx = target.x - loc.x;
    F32 dz = target.z - loc.z;
    F32 yaw_goal = xatan2(dx, dz);
    F32 dyaw = xrmod(M_PI + (yaw_goal - yaw)) - M_PI; // GUESSED NAME
    xAccelMove(yaw, yaw_vel, DEG2RAD(45.0f), dt, yaw + dyaw, DEG2RAD(30.0f));
    yaw = xrmod(M_PI + yaw) - M_PI;

    F32 xdir = isin(yaw);
    F32 zdir = icos(yaw);
    F32 goal_dist = xdir * dx + zdir * dz;
    if (goal_dist < 0.0f) {
        goal_dist = 0.0f;
    }

    F32 dist = 0.0f;
    xAccelMove(dist, vel, 5.0f, dt, goal_dist, 7.5f);

    loc.x += xdir * dist;
    loc.z += zdir * dist;
}
#else
void zNPCBossOmnidroid::dervish_state_type::update_motion_follow(const xVec3& follow_target, F32 dt)
{
    F32 turn_accel, turn_max_vel, border_dist, move_accel, move_max_vel; // FAKEMATCH: declaration order
    if (flag.reprieve) {
        turn_accel = DEG2RAD(21.0f);
        turn_max_vel = DEG2RAD(10.0f);
        move_accel = 2.5f;
        move_max_vel = 3.75f;
        vel = constrain_velocity(vel, move_accel, move_max_vel, dt);
        yaw_vel = constrain_velocity(yaw_vel, turn_accel, turn_max_vel, dt);
    } else {
        turn_accel = DEG2RAD(21.0f);
        turn_max_vel = DEG2RAD(10.0f);
        move_accel = 5.0f;
        move_max_vel = 7.0f;
    }

    border_dist = -(7.0f * tweak::scale[boss->variant]);
    xVec3 target = follow_target;
    boss->clamp_by_arena_extent(target, border_dist);

    xVec3& loc = boss->mat.pos;
    F32 dx = target.x - loc.x;
    F32 dz = target.z - loc.z;
    F32 yaw_goal = xatan2(dx, dz); // GUESSED NAME
    xAccelMove(yaw, yaw_vel, turn_accel, dt, yaw + (xrmod(M_PI + (yaw_goal - yaw)) - M_PI), turn_max_vel);
    yaw = xrmod(M_PI + yaw) - M_PI;

    F32 xdir = isin(yaw); // GUESSED NAME
    F32 zdir = icos(yaw); // GUESSED NAME
    F32 goal_dist = xdir * dx + zdir * dz;
    if (goal_dist < 0.0f) {
        goal_dist = 0.0f;
    }

    F32 dist = 0.0f;
    F32 oldvel = vel;
    xAccelMove(dist, vel, move_accel, dt, goal_dist, move_max_vel);
    accel = xeq(vel, oldvel, 0.01f) ? 0.0f : move_accel;

    loc.x += xdir * dist;
    loc.z += zdir * dist;

    if (!boss->within_arena(loc, border_dist)) {
        xVec3 oldloc = loc;
        boss->nearest_arena_border_point(loc, border_dist);

        F32 clamp_vel = (xdir * (loc.x - oldloc.x) + zdir * (loc.z - oldloc.z)) / dt;
        vel += CLAMP(clamp_vel, 0.0f, move_max_vel);
    }
}
#endif

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::dervish_state_type::update_motion_halt(F32 dt)
{
    if (vel <= 0.0f) {
        return;
    }

    F32 dist = 0.0f;
#if IN_JUL19
    xAccelStop(yaw, yaw_vel, DEG2RAD(45.0f), dt);
#else
    xAccelStop(yaw, yaw_vel, DEG2RAD(21.0f), dt);
#endif
    xAccelStop(dist, vel, 30.0f, dt);
#if !IN_JUL19
    accel = -30.0f;
#endif

    F32 xdir = isin(yaw);
    F32 zdir = icos(yaw);
    xVec3& loc = boss->mat.pos;
    loc.x += dist * xdir;
    loc.z += dist * zdir;
}

#if !IN_JUL19
void zNPCBossOmnidroid::dervish_state_type::setup_collision()
{
    init_bound_entity(coll_ent, 0, NULL, NULL);
    coll_ent.baseType = eBaseTypeOmnidroidal;
    coll_ent.model = coll_ent.collModel = _load_model(0xA3BC1B47, 1.0f);
    coll_ent.collLev = k_XENT_COLLLEV_MODEL;
    coll_ent.bound.type = k_XBOUNDTYPE_SPHERE;
    xGridBoundInit(&coll_ent.gridb, &coll_ent);
}

void zNPCBossOmnidroid::dervish_state_type::refresh_damage_radius()
{
    if (!flag.damaging) {
        return;
    }

    boss->refresh_collision_volumes();

    F32 cx = boss->bound.sph.center.x;
    F32 cz = boss->bound.sph.center.z;
    F32 max_dist2 = 0.0f;

    for (S32 i = 0; i < MAX_LEG; i++) {
        xVec3 claw_loc;
        xModelGetBoneLocationScaled(claw_loc, *boss->model, tweak::legs::first_bone[i] + 6);

        F32 dx = claw_loc.x - cx;
        F32 dz = claw_loc.z - cz;
        F32 dist2 = xsqr(dx) + xsqr(dz);
        if (max_dist2 < dist2) {
            max_dist2 = dist2;
        }
    }

    damage_radius = xsqrt(max_dist2);
}

void zNPCBossOmnidroid::dervish_state_type::refresh_collision()
{
    if (flag.damaging && !flag.player_repelled) {
        F32 coll_radius = -0.5f * tweak::scale[boss->variant] + damage_radius;
        coll_ent.bound.sph.r = coll_ent.model->Data->boundingSphere.radius * coll_radius;
        coll_ent.bound.sph.center = boss->bound.sph.center;
        coll_ent.bound.sph.center.y += -4.8f * coll_radius;

        xMat4x3& coll_mat = *(xMat4x3*)coll_ent.model->Mat;
        xMat3x3MulScaleC(&coll_mat, &g_I3, coll_radius, coll_radius, coll_radius);
        coll_mat.pos = coll_ent.bound.sph.center;
        coll_ent.chkby = k_XENT_COLLTYPE_PC;
        coll_ent.penby = k_XENT_COLLTYPE_PC;
        xBoundUpdate(&coll_ent.bound);
    } else {
        coll_ent.chkby = k_XENT_COLLTYPE_NONE;
        coll_ent.penby = k_XENT_COLLTYPE_NONE;
    }

    zGridUpdateEnt(&coll_ent);
}

void zNPCBossOmnidroid::dervish_state_type::repel_player(F32 dt)
{
    flag.player_repelled = false;

    if (!flag.damaging || globals.player.bCheatMode) {
        return;
    }

    F32 coll_radius = -0.5f * tweak::scale[boss->variant] + damage_radius;
    xVec3 center = boss->bound.sph.center;
    xVec3& player_loc = *(xVec3*)&ZPLAYER->model->Mat->pos;
    F32 dx = player_loc.x - center.x;
    F32 dz = player_loc.z - center.z;
    F32 dist2 = xsqr(dx) + xsqr(dz);

    if (xfeq0(dist2) || dist2 >= xsqr(coll_radius)) {
        return;
    }

    F32 dist = xsqrt(dist2); // GUESSED NAME
    F32 idist = 1.0f / dist;
    F32 xdir = dx * idist;
    F32 zdir = dz * idist;

    xVec3& player_vel = ZPLAYER->frame->vel;
    F32 inmag = player_vel.x * xdir + player_vel.z * zdir;
    if (inmag < 0.0f) {
        player_vel.x -= xdir * inmag;
        player_vel.z -= zdir * inmag;
    }

    F32 depen_z; // FAKEMATCH: declaration order
    F32 depen_x; // FAKEMATCH: declaration order
    F32 depth; // FAKEMATCH: fake temp
    F32 depen_frac = 1.0f - xexp(-10.0f * dt);
    depth = coll_radius - dist; // FAKEMATCH: fake temp
    depen_x = xdir * depth;
    depen_x *= depen_frac;
    depen_z = zdir * depth;
    depen_z *= depen_frac;

    xVec3& player_frame_loc = ZPLAYER->frame->mat.pos;
    player_loc.x += depen_x;
    player_loc.z += depen_z;
    player_frame_loc.x += depen_x;
    player_frame_loc.z += depen_z;
    ((zPlayer*)ZPLAYER)->BoundUpdate(&player_loc);

    flag.player_repelled = true;
}

void zNPCBossOmnidroid::dervish_state_type::apply_damage()
{
    if (!flag.damaging) {
        return;
    }

    xSphere damage_sphere;
    damage_sphere.center = boss->bound.sph.center;
    damage_sphere.center.y += -1.0f * tweak::scale[boss->variant];
    damage_sphere.r = 0.5f * tweak::scale[boss->variant] + damage_radius;

    if (boss->sphere_hits_player(damage_sphere) && boss->hurt_player(10, 20.0f, zHS_GENERAL)) {
        flag.reprieve = true;
        reprieve_time = 0.0f;
    }

    xSphere claw_sphere; // GUESSED NAME
    claw_sphere.r = 2.0f * tweak::scale[boss->variant];

    for (S32 i = 0; i < MAX_LEG; i++) { // GUESSED NAME
        xModelGetBoneLocationScaled(claw_sphere.center, *boss->model, tweak::legs::first_bone[i] + 6);
        boss->damage_scene(claw_sphere, 10, zHS_GENERAL);
    }
}

void zNPCBossOmnidroid::dervish_state_type::update_banking(F32 dt)
{
    F32 xzaccel = 1.3f * vel + accel;
    xVec3 accel;
    accel.assign(xzaccel * isin(yaw), 30.0f, xzaccel * icos(yaw));

    F32 xzmag2 = xsqr(accel.x) + xsqr(accel.z);
    if (xzmag2 > xsqr(5.0f)) {
        F32 xzscale = 5.0f * xinvsqrt(xzmag2);
        accel.x *= xzscale;
        accel.z *= xzscale;
    }

    xVec3 goal_spin_axis = accel;
    goal_spin_axis.normalize();

    xVec3 rot_axis;
    rot_axis.cross(spin_axis, goal_spin_axis);

    F32 mag2 = rot_axis.length2();
    if (mag2 > xsqr(0.0001f)) {
        F32 mag = xsqrt(mag2);
        F32 dang = xatan2(mag, spin_axis.dot(goal_spin_axis));
        F32 t = xexp(-4.0f * dt);
        dang *= t;
        rot_axis /= mag;

        xMat3x3 rot_mat;
        xMat3x3Rot(&rot_mat, &rot_axis, -dang);
        xMat3x3RMulVec(&spin_axis, &rot_mat, &goal_spin_axis);
    } else {
        spin_axis = goal_spin_axis;
    }
}

// GUESSED NAMES: play, tran, boneCount
void zNPCBossOmnidroid::dervish_state_type::transform_anim(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    if (blend_transform <= 0.0f) {
        return;
    }

    xQuat& bone_quat = quat[1];
    xVec3 local_spin_axis;
    xMat3x3LMulVec(&local_spin_axis, &boss->mat, &spin_axis);

    xVec3 tilt_axis;
    tilt_axis.cross_ypos(local_spin_axis);
    tilt_axis.right_normalize();

    xQuat tilt_quat;
    xQuatFromAxisAngle(&tilt_quat, &tilt_axis, -xacos(local_spin_axis.y));

    xQuat result_quat;
    xQuatMul(&result_quat, &tilt_quat, &bone_quat);

    if (blend_transform >= 1.0f) {
        bone_quat = result_quat;
    } else {
        xQuatSlerp(&bone_quat, &bone_quat, &result_quat, xSCurve(blend_transform));
    }
}

bool zNPCBossOmnidroid::dervish_state_type::detect_player() const
{
    return boss->player_in_cylinder(15.0f * tweak::scale[boss->variant], 1000.0f, 0.0f);
}
#endif

#if IN_JUL19
void zNPCBossOmnidroid::ball_state_type::setup()
{
    blur_cfg.flags = 1;
    blur_cfg.radius = 2.4f;
    blur_cfg.radius *= tweak::scale[boss->variant];
    blur_cfg.color_red = 1.5f;
    blur_cfg.color_green = 1.5f;
    blur_cfg.color_blue = 1.5f;
    blur_cfg.color_alpha = 0.2f;
    blur_cfg.card_dist = 0.3f;
    blur_cfg.zbias = 0.0f;
    blur_cfg.max_card_renders = 32;
    xModelBlur::add_tweaks("NPC|boss|omnidroid|state|ball|blur|", blur_cfg);
    blur.create();
}
#else
void zNPCBossOmnidroid::ball_state_type::setup()
{
    blur.create();
    dust_ring.create();
    refresh_dust_ring_config();
}
#endif

#if !IN_JUL19
void zNPCBossOmnidroid::ball_state_type::reset()
{
    if (boss->flag.fake_reset) {
        if (blur.active()) {
            blur.deactivate();
        }

        if (dust_ring.active()) {
            dust_ring.deactivate();
        }

        if (roll_sound != XSNDMGR_INVALID_SND_HANDLE) {
            xSndMgrStop(roll_sound);
        }
    }

    roll_sound = XSNDMGR_INVALID_SND_HANDLE;
    dust_ring.reset();
}
#endif

#if IN_JUL19
void zNPCBossOmnidroid::ball_state_type::enter()
{
    substate = SS_WAIT;
    delay = 0.1f;
    track_player = false;
    boss->flag.face_player = false;
    roll = 0.0f;
    boss->anim_set_state(AS_BALL_BEGIN, -1.0f, true);
}
#else
void zNPCBossOmnidroid::ball_state_type::enter()
{
    boss->flag.face_player = false;
    blend_transform = 1.0f;
    roll = 0.0f;
    vel = 0.0f;
    xQuatIdent(&start_quat);

    charges = boss->action_chosen.action == ACTION_INVALID ? 1 : boss->action_chosen.repeats;

    flag.charge_blocked = false;
    substate = SS_WAIT;
    delay = boss->gimme_throw_delay();
}
#endif

#if IN_JUL19
void zNPCBossOmnidroid::ball_state_type::exit()
{
    blur.deactivate();
    boss->flag.face_player = true;
}
#else
void zNPCBossOmnidroid::ball_state_type::exit()
{
    roll = 0.0f;
    boss->flag.face_player = true;
    boss->flag.invulnerable = false;
    boss->active_model = NULL;

    if (blur.active()) {
        blur.deactivate();
    }

    if (dust_ring.active()) {
        dust_ring.deactivate();
    }

    if (roll_sound != XSNDMGR_INVALID_SND_HANDLE) {
        xSndMgrStop(roll_sound);
    }
}
#endif

#if IN_JUL19
void zNPCBossOmnidroid::ball_state_type::update(F32 dt)
{
    delay -= dt;

    switch (substate) {
    case SS_WAIT:
        if (delay > 0.0f) {
            break;
        }

        dt += delay;
        delay = 5.0f;
        begin_roll();
        blur.activate(0.2f, 1.0f, blur_cfg, boss->model);
        substate = SS_CHARGE;

    case SS_CHARGE:
        if (delay > 0.0f) {
            break;
        }

        if (boss->anim_time_remaining() > dt) {
            break;
        }

        substate = SS_STOP;
        begin_halt();

    case SS_STOP:
        if (boss->anim_get_state_id() != AS_BALL_END && goal.dist <= 0.0f && vel <= 0.0f && yaw_vel == 0.0f) {
            if (blur.active()) {
                blur.set_lifetime(0.0f, 0.15f);
                blur.set_alpha(0.0f, 0.15f);
            }

            boss->anim_set_state(AS_BALL_END, 0.0f, false);
        }

        if (boss->anim_get_state_id() == AS_BALL_END && boss->anim_time_remaining() <= dt) {
            boss->set_state(boss->next_state(), true);
            return;
        }
        break;
    }

    if (track_player) {
        update_motion_follow(dt);
    } else {
        update_motion_halt(dt);
    }

    check_damage_player();
    boss->damage_scene(boss->bound.sph, 1);

    if (blur.active()) {
        blur.move(boss->bound.sph.center);
    }
}
#else
void zNPCBossOmnidroid::ball_state_type::update(F32 dt)
{
    delay -= dt;

    switch (substate) {
    case SS_WAIT:
        if (delay > 0.0f) {
            break;
        }

        substate = SS_WINDUP;
        delay = 0.1f;
        boss->flag.invulnerable = true;
        boss->anim_set_state(AS_BALL_BEGIN, -1.0f, true);
        break;
    case SS_WINDUP:
        if (delay > 0.0f || boss->anim_time_remaining() > dt) {
            break;
        }

        delay = 5.0f;
        begin_roll();
        begin_charge();
        boss->active_model = boss->ball_model;

        if (tweak::state::ball::blur::lifetime[boss->variant] > 0.0f) {
            blur.activate(tweak::state::ball::blur::lifetime[boss->variant], 1.0f,
                          tweak::state::ball::blur::cfg[boss->variant], boss->ball_model);
        }
        break;
    case SS_CHARGE:
        update_charge(dt);

        if (goal.dist <= 0.01f && vel <= 0.01f && xabs(yaw_vel) <= 0.001f) {
            if (charges > 0 && total_dist > 0.1f) {
                begin_charge();
            } else {
                begin_prepare_stop();
            }
        }
        break;
    case SS_PREPARE_STOP:
        if (flag.halting) {
            update_halt(dt);
        } else {
            update_track(dt);
        }

        if (goal.dist <= 0.01f && vel <= 0.01f && xabs(yaw_vel) <= 0.001f) {
            substate = SS_STOP;

            if (blur.active()) {
                blur.deactivate();
            }

            boss->active_model = NULL;
            boss->anim_set_state(AS_BALL_END, 0.0f, false);
            boss->flag.invulnerable = false;
        }
        break;
    case SS_STOP:
        if (boss->anim_get_state_id() == AS_BALL_END) {
            if (boss->anim_time_remaining() <= dt) {
                boss->set_state(boss->next_state(), true);
                return;
            }

            F32 t = 1.0f - (1.0f / 0.15f) * boss->anim_time_current();
            if (t <= 0.0f) {
                blend_transform = 0.0f;
            } else {
                blend_transform = xSCurve(t);
            }
        }

        if (boss->anim_get_state_id() == AS_BALL_END && boss->anim_time_remaining() <= dt) {
            boss->set_state(boss->next_state(), true);
            return;
        }
        break;
    }

    if (roll_sound != XSNDMGR_INVALID_SND_HANDLE) {
        F32 pitch_frac = (1.0f / 30.0f) * xabs(vel); // GUESSED NAME
        F32 volume = 0.2f * xabs(vel); // GUESSED NAME
        xSndMgrSetVolume(roll_sound, CLAMP(volume, 0.0f, 1.0f), true);
        xSndMgrSetPitch(roll_sound, -24.0f * (1.0f - pitch_frac) + 12.0f * pitch_frac);
    }

    update_dust(dt);
}
#endif

#if !IN_JUL19
// GUESSED NAMES: args
void zNPCBossOmnidroid::ball_state_type::post_move(F32 dt)
{
    if (blur.active()) {
        blur.move(boss->bound.sph.center);
    }

    check_damage_player();
    boss->damage_scene(boss->bound.sph, 8, zHS_GENERAL);
}
#endif

// GUESSED NAMES: locals
void zNPCBossOmnidroid::ball_state_type::begin_roll()
{
#if IN_JUL19
    track_player = true;
#endif
    goal.xdir = boss->mat.at.x;
    goal.zdir = boss->mat.at.z;
    goal.yaw = xatan2(goal.xdir, goal.zdir);

    xVec3 target = xEntGetFrame(ZPLAYER)->pos;
#if IN_JUL19
    boss->clamp_by_arena(target);
#else
    boss->clamp_by_arena_circle(target);
#endif
    refresh_goal(target);

    yaw_vel = 0.0f;
    vel = 0.0f;
    yaw = goal.yaw;
    base_yaw = xatan2(boss->mat.at.x, boss->mat.at.z) - yaw;
    roll_axis.assign(goal.zdir, 0.0f, -goal.xdir);
    xMat3x3LMulVec(&roll_axis, &boss->mat, &roll_axis);

#if !IN_JUL19
    static const F32 zero = 0.0f;
    roll_sound =
        xSndMgrPlay(xSndMgrGetSoundGroup(HASH_omni_roll_loop), xSnd_FOLLOW, xEntGetCenter(boss), NULL, NULL, &zero);
#endif
}

#if IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::ball_state_type::begin_halt()
{
    track_player = false;

    F32 roll_left = 2.0f * M_PI - xrmod(roll);
    if (roll_left < 0.0f) {
        roll_left += 2.0f * M_PI;
    }

    F32 radius = boss->get_body_radius();
    goal.dist = roll_left * radius;

    F32 stop_time = vel / 30.0f;
    F32 stop_dist = 0.5f * -30.0f * stop_time * stop_time + vel * stop_time;
    if (goal.dist < stop_dist) {
        F32 circumference = 2.0f * M_PI * radius;
        F32 laps = std::ceilf(stop_dist / circumference);
        goal.dist += laps * circumference;
    }

    F32 x0 = boss->mat.pos.x;
    F32 z0 = boss->mat.pos.z;
    F32 cx = boss->arena.center.x;
    F32 cz = boss->arena.center.z;
    F32 cr = boss->arena.radius;
    F32 max_dist = intersect_ray_circle(cx, cz, cr, x0, z0, goal.xdir, goal.zdir);
    if (max_dist < 0.0f) {
        max_dist = 0.0f;
    }

    if (goal.dist > max_dist) {
        F32 x = x0 + max_dist * goal.xdir;
        F32 z = z0 + max_dist * goal.zdir;
        if (intersect_circle_circle(x, z, cx, cz, cr, x0, z0, goal.dist)) {
            F32 idist = 1.0f / goal.dist;
            goal.x = x;
            goal.z = z;
            goal.xdir = idist * (goal.x - x0);
            goal.zdir = idist * (goal.z - z0);
            goal.yaw = xatan2(goal.xdir, goal.zdir);
        }
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::ball_state_type::update_motion_follow(F32 dt)
{
    xVec3 target = xEntGetFrame(ZPLAYER)->pos;
    boss->clamp_by_arena(target);
    refresh_goal(target);

    xAccelMove(yaw, yaw_vel, DEG2RAD(90.0f), dt, yaw + (xrmod(M_PI + (goal.yaw - yaw)) - M_PI), DEG2RAD(90.0f));
    yaw = xrmod(M_PI + yaw) - M_PI;
    xMat3x3RotY(&boss->mat, yaw + base_yaw);

    F32 xdir = isin(yaw);
    F32 zdir = icos(yaw);
    F32 dist = 0.0f;
    F32 end_dist = goal.dist * (xdir * goal.xdir + zdir * goal.zdir);
    if (end_dist < 0.0f) {
        end_dist = 0.0f;
    }

    xAccelMove2(dist, vel, -30.0f, 10.0f, dt, end_dist, 30.0f);
    boss->mat.pos.x += xdir * dist;
    boss->mat.pos.z += zdir * dist;

    F32 radius = boss->get_body_radius();
    roll = xrmod(M_PI + (roll + dist / radius)) - M_PI;
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::ball_state_type::update_motion_halt(F32 dt)
{
    if (goal.dist <= 0.0f) {
        xAccelStop(yaw, yaw_vel, DEG2RAD(90.0f), dt);
    } else {
        xAccelMove(yaw, yaw_vel, DEG2RAD(90.0f), dt, yaw + (xrmod(M_PI + (goal.yaw - yaw)) - M_PI),
                   DEG2RAD(90.0f));
    }

    yaw = xrmod(M_PI + yaw) - M_PI;
    xMat3x3RotY(&boss->mat, yaw + base_yaw);

    F32 xdir = isin(yaw);
    F32 zdir = icos(yaw);
    F32 dist = 0.0f;
    xAccelMove2(dist, vel, -30.0f, 10.0f, dt, goal.dist, 30.0f);
    goal.dist -= dist;
    boss->mat.pos.x += xdir * dist;
    boss->mat.pos.z += zdir * dist;

    F32 radius = boss->get_body_radius();
    roll = xrmod(M_PI + (roll + dist / radius)) - M_PI;
}
#endif

#if !IN_JUL19
// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::ball_state_type::reset_roll(F32 xdir, F32 zdir)
{
    xQuat roll_quat;
    xQuatFromAxisAngle(&roll_quat, &roll_axis, roll);
    xQuatMul(&start_quat, &roll_quat, &start_quat);
    roll = 0.0f;

    goal.xdir = xdir;
    goal.zdir = zdir;
    goal.yaw = xatan2(xdir, zdir);

    yaw = goal.yaw;
    base_yaw = xatan2(boss->mat.at.x, boss->mat.at.z) - yaw;
    roll_axis.assign(zdir, 0.0f, -xdir);
    xMat3x3LMulVec(&roll_axis, &boss->mat, &roll_axis);
}

void zNPCBossOmnidroid::ball_state_type::begin_charge()
{
    substate = SS_CHARGE;
    flag.target_outside = false;
    flag.charge_neared = false;
    flag.charge_passed = false;
    total_dist = 0.0f;
    charges--;

    xVec3& loc = boss->mat.pos;
    const xVec3& player_loc = *xEntGetCenter(ZPLAYER); // GUESSED NAME
    F32 dx = player_loc.x - loc.x;
    F32 dz = player_loc.z - loc.z;
    F32 xzdist2 = xsqr(dx) + xsqr(dz);
    F32 xdir, zdir;

    if (xzdist2 < xsqr(0.1f)) {
        xdir = goal.xdir;
        zdir = goal.zdir;
    } else {
        F32 idist = xinvsqrt(xzdist2); // GUESSED NAME
        xdir = dx * idist;
        zdir = dz * idist;
    }

    reset_roll(xdir, zdir);
}

bool zNPCBossOmnidroid::ball_state_type::get_charge_target(xVec3& target) const
{
    const xVec3& loc = boss->mat.pos;
    const xVec3& player_loc = *xEntGetCenter(ZPLAYER); // GUESSED NAME
    F32 player_dx = player_loc.x - loc.x;
    F32 player_dz = player_loc.z - loc.z;
    F32 predict_time = xAccelMoveTime2(xsqrt(xsqr(player_dx) + xsqr(player_dz)), xabs(vel), 10.0f, 30.0f);
    if (predict_time > 12.0f) {
        predict_time = 12.0f;
    }

    player_predict(target, predict_time, 1.0f, true);

    F32 Cx = boss->arena.center.x;
    F32 Cz = boss->arena.center.z;
    F32 Tx = target.x - Cx;
    F32 Tz = target.z - Cz;
    F32 Px = player_loc.x - Cx;
    F32 Pz = player_loc.z - Cz;

    if (boss->within_arena(Tx, Tz, 0.0f)) {
        return true;
    }

    if (boss->within_arena(Px, Pz, 0.0f)) {
        F32 Vx = Tx - Px;
        F32 Vz = Tz - Pz;
        F32 dist2 = xsqr(Vx) + xsqr(Vz);

        if (dist2 < 0.0001f) {
            target = player_loc;
        } else {
            F32 dist = xsqrt(dist2); // GUESSED NAME
            F32 idist = 1.0f / dist;
            Vx *= idist;
            Vz *= idist;
            F32 clip_dist = boss->clip_ray_by_arena(Px, Pz, Vx, Vz, dist, 0.0f);
            target.x = Cx + Px + Vx * clip_dist;
            target.z = Cz + Pz + Vz * clip_dist;
        }

        return true;
    }

    target = player_loc;
    return false;
}

void zNPCBossOmnidroid::ball_state_type::update_charge(F32 dt)
{
    xVec3& loc = boss->mat.pos;
    F32 Cx = loc.x - boss->arena.center.x;
    F32 Cz = loc.z - boss->arena.center.z;
    F32 xdir = isin(yaw); // GUESSED NAME
    F32 zdir = icos(yaw); // GUESSED NAME

    if (!flag.charge_passed) {
        xVec3 target;
        if (get_charge_target(target)) {
            flag.target_outside = false;
        } else {
            if (!flag.target_outside) {
                givup_timer = 1.0f;
                flag.target_outside = true;
            }

            if (givup_timer <= 0.0f) {
                flag.charge_passed = true;

                if (flag.charge_blocked) {
                    charges = 0;
                } else {
                    flag.charge_blocked = true;
                }

                goto charge_passed;
            }

            givup_timer -= dt;
        }

        F32 dx = target.x - loc.x;
        F32 dz = target.z - loc.z;
        F32 xzdist2 = xsqr(dx) + xsqr(dz);

        if (!flag.charge_neared && (xzdist2 <= 100.0f || vel >= 15.0f)) {
            charge_neared_dx = dx;
            charge_neared_dz = dz;
            charge_neared_yaw = yaw;
            flag.charge_neared = true;
        }

        if (flag.charge_neared) {
            F32 xzdot = charge_neared_dx * dx + charge_neared_dz * dz;
            F32 dyaw = xrmod(M_PI + (yaw - charge_neared_yaw)) - M_PI;

            if (xzdist2 <= 8.0f || xzdot < 0.0f || xabs(dyaw) >= DEG2RAD(30.0f)) {
                flag.charge_passed = true;
                flag.charge_blocked = false;
                goto charge_passed;
            }
        }

        F32 dist = xsqrt(xzdist2);
        F32 ixzdist = 1.0f / dist;
        goal.xdir = dx * ixzdist;
        goal.zdir = dz * ixzdist;
        goal.dist = boss->clip_ray_by_arena(Cx, Cz, goal.xdir, goal.zdir, 2.5f + (25.0f + dist), 0.0f);
        goal.dist -= 2.5f;

        if (goal.dist <= 0.0f) {
            goal.dist = 0.0f;
        }

        goal.x = loc.x + goal.xdir * goal.dist;
        goal.z = loc.z + goal.zdir * goal.dist;
    }

charge_passed:
    if (flag.charge_passed) {
        goal.dist = goal.xdir * (goal.x - loc.x) + goal.zdir * (goal.z - loc.z);
    }

    goal.yaw = xatan2(goal.xdir, goal.zdir);
    xAccelMove(yaw, yaw_vel, DEG2RAD(75.0f), dt, yaw + (xrmod(M_PI + (goal.yaw - yaw)) - M_PI), DEG2RAD(75.0f));
    yaw = xrmod(M_PI + yaw) - M_PI;
    xMat3x3RotY(&boss->mat, yaw + base_yaw);

    xdir = isin(yaw);
    zdir = icos(yaw);

    F32 dist = 0.0f;
    F32 end_dist = goal.dist * (xdir * goal.xdir + zdir * goal.zdir);
    if (end_dist < 0.0f) {
        end_dist = 0.0f;
    }

    F32 stop_time = xabs(vel) / 40.0f;
    F32 stop_dist = xabs(vel) * stop_time - 20.0f * stop_time * stop_time;
    F32 max_stop_dist = boss->clip_ray_by_arena(Cx, Cz, xdir, zdir, stop_dist, 0.0f);
    F32 force_stop_accel = 40.0f;

    if (stop_dist > max_stop_dist) {
        if (end_dist > max_stop_dist) {
            end_dist = max_stop_dist;
        }

        if (max_stop_dist <= 0.001f) {
            end_dist = 0.0f;
            vel = 0.0f;
            goal.dist = 0.0f;
        } else {
            force_stop_accel = 0.5f * vel * vel / max_stop_dist;
        }
    }

    xAccelMove2(dist, vel, -force_stop_accel, 10.0f, dt, end_dist, 30.0f);
    total_dist += dist;
    loc.x += xdir * dist;
    loc.z += zdir * dist;
    F32 radius = boss->get_body_radius(); // GUESSED NAME
    roll = xrmod(M_PI + (roll + dist / radius)) - M_PI;
}

void zNPCBossOmnidroid::ball_state_type::update_track(F32 dt)
{
    refresh_goal(track_target);
    xAccelMove(yaw, yaw_vel, DEG2RAD(90.0f), dt, yaw + (xrmod(M_PI + (goal.yaw - yaw)) - M_PI), DEG2RAD(90.0f));
    yaw = xrmod(M_PI + yaw) - M_PI;
    xMat3x3RotY(&boss->mat, yaw + base_yaw);

    F32 xdir = isin(yaw); // GUESSED NAME
    F32 zdir = icos(yaw); // GUESSED NAME
    F32 dist = 0.0f;
    F32 end_dist = goal.dist * (xdir * goal.xdir + zdir * goal.zdir);
    if (end_dist < 0.0f) {
        end_dist = 0.0f;
    }

    xAccelMove2(dist, vel, -30.0f, 8.0f, dt, end_dist, 30.0f);
    boss->mat.pos.x += xdir * dist;
    boss->mat.pos.z += zdir * dist;

    F32 dx = boss->mat.pos.x - track_target.x;
    F32 dz = boss->mat.pos.z - track_target.z;
    if (xsqr(dx) + xsqr(dz) < xsqr(0.1f)) {
        goal.dist = 0.0f;
        flag.halting = true;
    }

    F32 radius = boss->get_body_radius(); // GUESSED NAME
    roll = xrmod(M_PI + (roll + dist / radius)) - M_PI;
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::ball_state_type::update_halt(F32 dt)
{
    xAccelStop(yaw, yaw_vel, DEG2RAD(90.0f), dt);
    yaw = xrmod(M_PI + yaw) - M_PI;
    xMat3x3RotY(&boss->mat, yaw + base_yaw);

    F32 xdir = isin(yaw);
    F32 zdir = icos(yaw);
    F32 dist = 0.0f;
    xAccelStop(dist, vel, 30.0f, dt);
    boss->mat.pos.x += xdir * dist;
    boss->mat.pos.z += zdir * dist;

    F32 radius = boss->get_body_radius();
    roll = xrmod(M_PI + (roll + dist / radius)) - M_PI;
}

void zNPCBossOmnidroid::ball_state_type::begin_prepare_stop()
{
    F32 border_dist_halt = 7.5f * tweak::scale[boss->variant];
    substate = SS_PREPARE_STOP;

    const xVec3& loc = boss->mat.pos;
    F32 dx = loc.x - boss->arena.center.x;
    F32 dz = loc.z - boss->arena.center.z;
    F32 dist = xsqrt(xsqr(dx) + xsqr(dz)); // GUESSED NAME

    if (dist < 1.0f) {
        flag.halting = true;
        return;
    }

    F32 idist = 1.0f / dist;
    F32 xdir = dx * idist;
    F32 zdir = dz * idist;
    F32 max_dist = boss->clip_ray_by_arena(0.0f, 0.0f, xdir, zdir, dist + border_dist_halt, 0.0f) - border_dist_halt;

    if (dist <= max_dist + 0.001f) {
        flag.halting = true;
        return;
    }

    flag.halting = false;
    track_target = boss->arena.center;
    track_target.x += xdir * max_dist;
    track_target.z += zdir * max_dist;
    reset_roll(-xdir, -zdir);
}
#endif

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::ball_state_type::refresh_goal(const xVec3& target)
{
    goal.x = target.x;
    goal.z = target.z;

    F32 dx = goal.x - boss->mat.pos.x;
    F32 dz = goal.z - boss->mat.pos.z;
    goal.dist = xsqrt(xsqr(dx) + xsqr(dz));

    if (goal.dist < 0.001f) {
        return;
    }

    F32 idist = 1.0f / goal.dist;
    goal.xdir = dx * idist;
    goal.zdir = dz * idist;
    goal.yaw = xatan2(dx, dz);
}

// GUESSED NAMES: play, tran, boneCount
void zNPCBossOmnidroid::ball_state_type::transform_anim(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
#if IN_JUL19
    if (roll != 0.0f) {
        xQuat& tilt_quat = quat[1];
        xQuat roll_quat;
        xQuatFromAxisAngle(&roll_quat, &roll_axis, roll);
        xQuatMul(&tilt_quat, &roll_quat, &tilt_quat);
    }
#else
    if (blend_transform <= 0.0f) {
        return;
    }

    xQuat& tilt_quat = quat[1];
    xQuat roll_quat;
    xQuatFromAxisAngle(&roll_quat, &roll_axis, roll);

    xQuat temp_quat;
    xQuatMul(&temp_quat, &roll_quat, &start_quat);

    xQuat result_quat;
    xQuatMul(&result_quat, &temp_quat, &tilt_quat);

    if (blend_transform >= 1.0f) {
        tilt_quat = result_quat;
    } else {
        xQuatSlerp(&tilt_quat, &tilt_quat, &result_quat, blend_transform);
    }
#endif
}

bool zNPCBossOmnidroid::ball_state_type::detect_player() const
{
#if IN_JUL19
    const xVec3& player_loc = *xEntGetCenter(ZPLAYER); // GUESSED NAME
    const xVec3& center = boss->bound.sph.center; // GUESSED NAME
    F32 dx = player_loc.x - center.x; // GUESSED NAME
    F32 dy = player_loc.y - center.y; // GUESSED NAME
    F32 dz = player_loc.z - center.z; // GUESSED NAME

    if (dy <= 0.0f) {
        return true;
    }

    F32 radius = 3.0f * tweak::scale[boss->variant]; // GUESSED NAME
    return xsqr(dx) + xsqr(dz) >= xsqr(radius);
#else
    return boss->player_in_cylinder(12.0f * tweak::scale[boss->variant], 1000.0f, 0.0f);
#endif
}

#if IN_JUL19
// GUESSED NAMES: locals
void zNPCBossOmnidroid::ball_state_type::check_damage_player()
{
    if (this->vel < 10.0f) {
        return;
    }

    xSphere& body_sphere = boss->bound.sph;
    xVec3 vel_dir = { isin(yaw), 0.0f, icos(yaw) };
    xVec3 vel = { this->vel * vel_dir.x, 0.0f, this->vel * vel_dir.z };

    const xSphere* player_spheres[zPlayer::MAX_EXTRA_SPHERES];
    S32 player_spheres_size = ((zPlayer*)ZPLAYER)->GetCollisionSpheres(player_spheres);
    const xSphere** o = player_spheres;
    const xSphere** endo = player_spheres + player_spheres_size;
    for (; o != endo; ++o) {
        const xSphere& player_sphere = **o;
        if (!sphere_hits_sphere(player_sphere, body_sphere)) {
            continue;
        }

        xVec3 offset = player_sphere.center;
        offset -= body_sphere.center;

        xVec3 dir = offset;
        dir.safe_normalize(vel_dir);

        if (dir.dot(vel) < 10.0f) {
            continue;
        }

        zCombatDamageInfo bramage;
        bramage.from = boss;
        bramage.damage = 1;
        bramage.source = zHS_KNOCKBACK;
        bramage.target = zHT_GENERAL;
        bramage.hitLocation = player_sphere.center;

        xVec3 side = { vel_dir.z, 0.0f, -vel_dir.x };
        F32 knockyaw = DEG2RAD(55.0f);
        if (side.dot(offset) < 0.0f) {
            knockyaw = -knockyaw;
        }

        knockyaw += yaw;
        F32 xdir = isin(knockyaw);
        F32 zdir = icos(knockyaw);
        F32 sin_pitch = isin(DEG2RAD(40.0f));
        F32 cos_pitch = icos(DEG2RAD(40.0f));
        bramage.knockback.assign(xdir * cos_pitch, sin_pitch, zdir * cos_pitch);
        bramage.knockback *= 20.0f;
        ZPLAYER->Damage(bramage);
    }
}
#else
void zNPCBossOmnidroid::ball_state_type::check_damage_player()
{
    xSphere& body_sphere = boss->bound.sph;
    xVec3 vel_dir = { isin(yaw), 0.0f, icos(yaw) };
    xVec3 vel = { this->vel * vel_dir.x, 0.0f, this->vel * vel_dir.z };
    xVec3* hit_center = NULL;

    const xSphere* player_spheres[zPlayer::MAX_EXTRA_SPHERES];
    S32 player_spheres_size = ((zPlayer*)ZPLAYER)->GetCollisionSpheres(player_spheres);
    const xSphere** o = player_spheres;
    const xSphere** endo = player_spheres + player_spheres_size;
    for (; o != endo; ++o) {
        const xSphere& player_sphere = **o;
        if (sphere_hits_sphere(player_sphere, body_sphere)) {
            xVec3 offset = player_sphere.center;
            offset -= body_sphere.center;

            xVec3 dir = offset;
            dir.safe_normalize(vel_dir);

            if (dir.dot(vel) >= 10.0f) {
                hit_center = (xVec3*)&player_sphere.center;
                break;
            }
        }
    }

    if (!hit_center) {
        F32 squeesh_dist = tweak::state::ball::squeesh[boss->variant].x;
        F32 squeesh_yoffset_lower = tweak::state::ball::squeesh[boss->variant].y;
        F32 squeesh_yoffset_upper = tweak::state::ball::squeesh[boss->variant].z;
        F32 dx = player_spheres[0]->center.x - body_sphere.center.x;
        F32 dy = player_spheres[0]->center.y - body_sphere.center.y;
        F32 dz = player_spheres[0]->center.z - body_sphere.center.z;

        if (xsqr(dx) + xsqr(dz) <= xsqr(squeesh_dist) && dy >= squeesh_yoffset_lower &&
            dy <= squeesh_yoffset_upper) {
            hit_center = (xVec3*)&player_spheres[0]->center;
        }
    }

    if (hit_center) {
        F32 knockyaw = DEG2RAD(55.0f);
        if (vel_dir.z * (hit_center->x - body_sphere.center.x) < vel_dir.x * (hit_center->z - body_sphere.center.z)) {
            knockyaw = -knockyaw;
        }

        knockyaw += yaw;
        F32 xdir = isin(knockyaw); // GUESSED NAME
        F32 zdir = icos(knockyaw); // GUESSED NAME
        boss->hurt_player(8, 20.0f, xdir, zdir, zHS_GENERAL);
        flag.charge_passed = true;
        flag.charge_blocked = false;
    }
}
#endif

#if !IN_JUL19
void zNPCBossOmnidroid::ball_state_type::refresh_dust_ring_config()
{
    zDustRingEmitter::load_default_config(dust_ring_cfg);
    dust_ring_cfg.radius_inner = 0.5f * tweak::scale[boss->variant];
    dust_ring_cfg.radius_outer = tweak::scale[boss->variant];
    dust_ring_cfg.intensity = 0.4f;
    dust_ring_cfg.alpha = 0.3f;
    dust_ring_cfg.rate_scale = 0.5f;
    dust_ring.set_config(&dust_ring_cfg);
}

void zNPCBossOmnidroid::ball_state_type::update_dust(F32 dt)
{
    F32 force = 0.075f * xabs(vel);
    if (force > 1.5f) {
        force = 1.5f;
    }

    if (boss->anim_get_state_id() == AS_BALL_BEGIN && boss->anim_time_current() >= 0.42f &&
        boss->anim_time_current() <= 0.52f) {
        force += 1.5f;
        dust_ring_cfg.rate_scale = 4.0f;
    } else {
        dust_ring_cfg.rate_scale = 0.5f;
    }

    dust_ring.set_config(&dust_ring_cfg);

    if (force < 0.0f) {
        if (dust_ring.active()) {
            dust_ring.deactivate();
        }
    } else if (!dust_ring.active()) {
        dust_ring.activate();
    }

    if (dust_ring.active()) {
        dust_ring.kickup(boss->mat.pos, force, dt);
    }
}
#endif

void zNPCBossOmnidroid::smash_rock_state_type::setup()
{
    boss->anim_slam_state(AS_SMASH_ROCK, 2.05f);
    boss->eval_leg_points(epicenter, 0, 6);
#if !IN_JUL19
    boss->refresh_impact_decal(decal, 6.0f);
    refresh_debris();
    grab.shrap_rate_curve.reset(1, tweak::state::smash_rock::grab::shrap_rate_curve, 5);
    grab.debris_rate_curve.reset(1, tweak::state::smash_rock::grab::debris_rate_curve, 2);
    grab.puff_rate_curve.reset(1, tweak::state::smash_rock::grab::puff_rate_curve, 2);
    grab.trail_rate_curve.reset(1, tweak::state::smash_rock::grab::trail_rate_curve, 2);
#endif
}

void zNPCBossOmnidroid::smash_rock_state_type::enter()
{
    rocked = false;
    fling = false;
    started = false;
    bomb = boss->rubble_system.rubble_bombs.end();
#if !IN_JUL19
    boss->start_rock_grab_effects(grab.shrap_rate_curve, grab.debris_rate_curve, grab.puff_rate_curve,
                                  grab.trail_rate_curve);
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::smash_rock_state_type::exit()
{
    boss->flag.face_player = true;

    leg_type& leg = boss->get_leg(0);
    leg.damage_disable();
#if !IN_JUL19
    leg.flag.invulnerable = false;
#endif

    if (bomb != boss->rubble_system.rubble_bombs.end()) {
#if IN_JUL19
        bomb->value.deactivate();
        boss->rubble_system.rubble_bombs.erase(bomb);
#else
        bomb->value.blur_end();
        bomb->value.set_smash_ring_config(&tweak::state::smash_rock::smash_ring::cfg);
        bomb->value.explode(-HUGE);
#endif
    }

#if !IN_JUL19
    boss->stop_rock_grab_effects();
#endif
}

void zNPCBossOmnidroid::smash_rock_state_type::update(F32 dt)
{
    if (boss->blending_facing()) {
        return;
    }

    if (!started) {
        boss->flag.face_player = false;
        boss->anim_set_state(AS_SMASH_ROCK, -1.0f, true);
#if !IN_JUL19
        boss->get_leg(0).flag.invulnerable = true;
#endif
        started = true;
        return;
    }

    if (boss->anim_time_remaining() <= dt) {
        boss->set_state(boss->next_state(), true);
        return;
    }

    F32 time = boss->anim_time_current();
    leg_type& leg = boss->get_leg(0); // GUESSED NAME

#if IN_JUL19
    if (!leg.damage_enabled() && time >= 0.1f && time < 2.2f) {
        leg.damage_enable(1, 20.0f, 1.0f, NULL);
#else
    if (!leg.damage_enabled() && time >= 1.1f && time < 2.2f) {
        leg.damage_enable(10, 20.0f, 1.0f, NULL);
#endif
    } else if (leg.damage_enabled() && time >= 2.2f) {
        leg.damage_disable();
    }

    if (!rocked && time >= 0.3f && time < 2.05f) {
        create_rock();
    }

    if (time >= 1.8f && time < 2.05f) {
        start_fling();
    } else {
        stop_fling();
    }

#if !IN_JUL19
    boss->update_rock_grab_effects(time, dt);
#endif
}

bool zNPCBossOmnidroid::smash_rock_state_type::detect_player() const
{
    xVec3 target;
#if IN_JUL19
    ZPLAYER->Predict(&target, 2.05f, 1.0f, true);
#else
    player_predict(target, 2.05f, 1.0f, true);
#endif

    F32 tx = target.x;
    F32 tz = target.z;
#if IN_JUL19
    F32 max_xzdist = 5.0f * tweak::scale[boss->variant] + ZPLAYER->bound.sph.r;
#else
    F32 max_xzdist = 6.0f * tweak::scale[boss->variant] + ZPLAYER->bound.sph.r;
#endif
    F32 max_xzdist2 = xsqr(max_xzdist);

    for (S32 i = 0; i < 5; i++) {
        xVec3 center;
        xMat4x3Toworld(&center, &boss->mat, &epicenter[i]);

        F32 dx = tx - center.x;
        F32 dz = tz - center.z;
        F32 xzdist2 = xsqr(dx) + xsqr(dz);
        if (xzdist2 <= max_xzdist2) {
            return true;
        }
    }

    return false;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::smash_rock_state_type::create_rock()
{
    rocked = true;
    boss->rubble_system.rubble_bombs.push_front();
    bomb = boss->rubble_system.rubble_bombs.begin();
#if IN_JUL19
    bomb->value.activate();
#else
    bomb->value.activate(&tweak::state::smash_rock::bomb::cfg[boss->variant], &tweak::state::smash_rock::smash_ring::cfg,
                         &decal, bomb_exploded, &debris);
#endif
    S32 leg = boss->get_leg_index(0);
    bomb->value.track_bone(tweak::legs::first_bone[leg] + 6, tweak::state::smash_rock::rock_offset);
    bomb->value.show();
}

void zNPCBossOmnidroid::smash_rock_state_type::start_fling()
{
    if (fling || !rocked) {
        return;
    }

    fling = true;
    bomb->value.damage_enable(true);
    bomb->value.blur_begin();
}

void zNPCBossOmnidroid::smash_rock_state_type::stop_fling()
{
    if (!fling || !rocked) {
        return;
    }

    fling = false;
#if IN_JUL19
    bomb->value.damage_disable();
#endif
    bomb->value.blur_end();
#if IN_JUL19
    bomb->value.explode(&boss->rubble_system);
#else
    bomb->value.set_smash_ring_config(&tweak::state::smash_rock::smash_ring::cfg);
    bomb->value.explode(boss->mat.pos.y);
#endif
    bomb = boss->rubble_system.rubble_bombs.end();
}

#if !IN_JUL19
void zNPCBossOmnidroid::smash_rock_state_type::refresh_debris()
{
    debris.emit_min = 10;
    debris.emit_max = 15;
    debris.radius = 2.0f * tweak::scale[boss->variant];
    debris.radius_range = 0.75f * tweak::scale[boss->variant];
}
#endif

void zNPCBossOmnidroid::throw_rock_state_type::setup()
{
#if !IN_JUL19
    boss->refresh_impact_decal(decal, 4.0f);
    refresh_debris();
    grab.shrap_rate_curve.reset(1, tweak::state::throw_rock::grab::shrap_rate_curve, 5);
    grab.debris_rate_curve.reset(1, tweak::state::throw_rock::grab::debris_rate_curve, 2);
    grab.puff_rate_curve.reset(1, tweak::state::throw_rock::grab::puff_rate_curve, 2);
    grab.trail_rate_curve.reset(1, tweak::state::throw_rock::grab::trail_rate_curve, 2);
#endif
}

void zNPCBossOmnidroid::throw_rock_state_type::enter()
{
    rocked = false;
    fling = false;
    started = false;
    bomb = boss->rubble_system.rubble_bombs.end();
#if !IN_JUL19
    boss->start_rock_grab_effects(grab.shrap_rate_curve, grab.debris_rate_curve, grab.puff_rate_curve,
                                  grab.trail_rate_curve);
#endif
}

void zNPCBossOmnidroid::throw_rock_state_type::exit()
{
    boss->flag.face_player = true;
    boss->get_leg(0).damage_disable();

    if (bomb != boss->rubble_system.rubble_bombs.end()) {
        bomb->value.deactivate();
        boss->rubble_system.rubble_bombs.erase(bomb);
    }

#if !IN_JUL19
    boss->stop_rock_grab_effects();
#endif
}

void zNPCBossOmnidroid::throw_rock_state_type::update(F32 dt)
{
    if (boss->blending_facing()) {
        return;
    }

    if (!started) {
        boss->flag.face_player = false;
        boss->anim_set_state(AS_THROW_ROCK, -1.0f, true);
        started = true;
        return;
    }

    if (boss->anim_time_remaining() <= dt) {
        boss->set_state(boss->next_state(), true);
        return;
    }

    F32 time = boss->anim_time_current();
    leg_type& leg = boss->get_leg(0); // GUESSED NAME

    if (!leg.damage_enabled() && time >= 0.1f && time < 2.2f) {
#if IN_JUL19
        leg.damage_enable(1, 20.0f, 1.0f, NULL);
#else
        leg.damage_enable(8, 20.0f, 1.0f, NULL);
#endif
    } else if (leg.damage_enabled() && time >= 2.2f) {
        leg.damage_disable();
    }

    if (!rocked && time >= 0.4f && time < 1.3f) {
        create_rock();
    }

    if (time >= 1.2f && time < 1.3f) {
        start_fling();
    } else {
        stop_fling();
    }

#if !IN_JUL19
    boss->update_rock_grab_effects(time, dt);
#endif
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::throw_rock_state_type::create_rock()
{
    rocked = true;
    boss->rubble_system.rubble_bombs.push_front();
    bomb = boss->rubble_system.rubble_bombs.begin();
#if IN_JUL19
    bomb->value.activate();
#else
    bomb->value.activate(&tweak::state::throw_rock::bomb::cfg[boss->variant], &tweak::state::throw_rock::smash_ring::cfg,
                         &decal, bomb_exploded, &debris);
#endif

    S32 leg = boss->get_leg_index(0);
    bomb->value.track_bone(tweak::legs::first_bone[leg] + 6, tweak::state::throw_rock::rock_offset);
    bomb->value.show();
}

void zNPCBossOmnidroid::throw_rock_state_type::start_fling()
{
    if (fling || !rocked) {
        return;
    }

    fling = true;
    bomb->value.damage_enable(false);
    bomb->value.blur_begin();
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::throw_rock_state_type::stop_fling()
{
    if (!fling || !rocked) {
        return;
    }

    fling = false;
#if IN_JUL19
    bomb->value.launch_at_player(30.0f);
#else
    bomb->value.set_smash_ring_config(&tweak::state::throw_rock::smash_ring::cfg);

    xVec3 target = *xEntGetCenter(ZPLAYER);
    boss->clamp_by_arena_extent(target, -0.1f * tweak::scale[boss->variant]);
    bomb->value.launch_at(target, 30.0f);
#endif
    bomb = boss->rubble_system.rubble_bombs.end();
}

#if !IN_JUL19
void zNPCBossOmnidroid::throw_rock_state_type::refresh_debris()
{
    debris.emit_min = 6;
    debris.emit_max = 10;
    debris.radius = tweak::scale[boss->variant];
    debris.radius_range = 0.2f * tweak::scale[boss->variant];
}

void zNPCBossOmnidroid::boomerang_state_type::reset()
{
    charges = 1;
    launch_left = 1;
    substate = SS_NONE;

    for (S32 i = 0; i < MAX_CLAWRANG; i++) {
        boss->clawrangs[i].stop();
    }
}
#endif

#if IN_JUL19
void zNPCBossOmnidroid::boomerang_state_type::setup()
{
}
#endif

void zNPCBossOmnidroid::boomerang_state_type::enter()
{
#if IN_JUL19
    substate = SS_STARTING;
    active_clawrang = -1;
#else
    catch_substate = CSS_TURN;
    catch_size = 0;
    catch_first = 0;
    start_launch();
#endif
}

void zNPCBossOmnidroid::boomerang_state_type::exit()
{
    boss->flag.face_player = true;
#if IN_JUL19
    if (active_clawrang != -1) {
        boss->get_clawrang(active_clawrang).stop();
    }
#else
    boss->flag.camera_focus = true;

    for (S32 i = 0; i < MAX_CLAWRANG; i++) {
        boss->clawrangs[i].stop();
    }
#endif
}

void zNPCBossOmnidroid::boomerang_state_type::update(F32 dt)
{
#if !IN_JUL19
    launch_timer += dt;
#endif

    switch (substate) {
    case SS_STARTING:
        if (boss->blending_facing()) {
            break;
        }

#if IN_JUL19
        boss->flag.face_player = false;
#endif
        boss->anim_set_state(AS_BOOMERANG_SHOOT_BEGIN, -1.0f, true);
        time = 0.0f;
        substate = SS_WARMUP;
        break;
    case SS_WARMUP:
        time += dt;
        if (time >= 0.65f) {
            substate = SS_SPINUP;
#if IN_JUL19
            active_clawrang = boss->get_clawrang_index(0);
            boss->clawrangs[active_clawrang].start();
#else
            clawrang_type& clawrang = boss->clawrangs[active_clawrang];
            clawrang.set_blur_config(0.15f, tweak::state::boomerang::blur::cfg);
            clawrang.start(charges);
#endif
        }
        break;
    case SS_SPINUP:
        if (boss->clawrangs[active_clawrang].get_spinup_time_left() <= dt) {
#if IN_JUL19
            boss->anim_set_state(AS_BOOMERANG_SHOOT_END, 0.0f, false);
            substate = SS_WAIT;
#else
            start_wait();
#endif
        }
        break;
#if IN_JUL19
    case SS_WAIT: {
        F32 catch_time = boss->anim_states[AS_BOOMERANG_CATCH_BEGIN]->Data->Duration; // GUESSED NAME
        if (boss->clawrangs[active_clawrang].get_flying_time_left() - dt <= catch_time) {
            boss->anim_set_state(AS_BOOMERANG_CATCH_BEGIN, -1.0f, false);
            substate = SS_SPINDOWN;
        }
        break;
    }
    case SS_SPINDOWN:
        if (boss->clawrangs[active_clawrang].get_spindown_time_left() <= dt) {
            boss->anim_set_state(AS_BOOMERANG_CATCH_END, -1.0f, false);
            substate = SS_STOPPING;
        }
        break;
    case SS_STOPPING:
        if (boss->anim_time_remaining() <= dt) {
            boss->set_state(boss->next_state(), true);
        }
        break;
#else
    case SS_WAIT:
        if (launch_left > 0) {
            if (launch_timer >= 0.0f &&
                (boss->anim_get_state_id() == AS_IDLE || boss->anim_time_remaining() <= dt)) {
                start_launch();
            }
        } else {
            S32 which = find_catchable(); // GUESSED NAME
            if (which != -1) {
                start_catch(which);
            }

            update_catching(dt);

            if (get_clawrangs_started() <= 0 &&
                (boss->anim_get_state_id() == AS_IDLE || boss->anim_time_remaining() <= dt)) {
                boss->set_state(boss->next_state(), true);
            }
        }
        break;
#endif
    }
}

#if !IN_JUL19
bool zNPCBossOmnidroid::boomerang_state_type::override_hit()
{
    F32 max_time;

    switch (substate) {
    case SS_STARTING:
    case SS_WARMUP:
    case SS_SPINUP:
    case SS_SPINDOWN:
        max_time = 0.0f;
        break;
    case SS_STOPPING:
        max_time = HUGE;
        break;
    case SS_WAIT:
        if (catch_size > 0) {
            S32 which = catching[catch_first]; // GUESSED NAME
            max_time = boss->clawrangs[which].get_flying_time_left() -
                       boss->anim_duration(AS_BOOMERANG_CATCH_BEGIN);

            if (active_clawrang != boss->get_facing()) {
                max_time += (1.0f - boss->facing.blend) * boss->facing.blend_time + boss->facing.blend_time;
            } else {
                max_time += boss->get_facing_blend_time();
            }
        } else {
            max_time = 0.0f;
        }
        break;
    }

    if (boss->hit_response_time() < max_time) {
        boss->hit_respond();
    } else {
        boss->get_top_head().play_hit_anim();
    }

    return true;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::boomerang_state_type::phase_change()
{
    launch_left = 0;

    for (clawrang_type *clawrang = boss->clawrangs, *end_clawrang = clawrang + MAX_CLAWRANG; clawrang != end_clawrang;
         clawrang++) {
        clawrang->set_charges(0);
    }
}

void zNPCBossOmnidroid::boomerang_state_type::start_launch()
{
    active_clawrang = -1;

    S32 facing = boss->get_nearest_facing(xEntGetFrame(ZPLAYER)->pos, -M_PI / MAX_LEG); // GUESSED NAME
    if (boss->clawrangs[facing].started()) {
        for (S32 i = 0; i < 2; i++) {
            S32 facing_prev = facing - (i + 1);
            if (facing_prev < 0) {
                facing_prev += MAX_LEG;
            }

            if (!boss->clawrangs[facing_prev].started()) {
                active_clawrang = facing_prev;
                break;
            }

            S32 facing_next = facing + (i + 1);
            if (facing_next >= MAX_LEG) {
                facing_next -= MAX_LEG;
            }

            if (!boss->clawrangs[facing_next].started()) {
                active_clawrang = facing_next;
                break;
            }
        }
    } else {
        active_clawrang = facing;
    }

    boss->flag.face_player = false;
    boss->set_facing(active_clawrang, -1.0f);
    substate = SS_STARTING;
    launch_left--;
    launch_timer = 0.0f;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::boomerang_state_type::start_wait()
{
    active_clawrang = -1;
    boss->flag.camera_focus = false;
    zCamGetDefault()->reset_secondary_target();

    S32 state = boss->anim_get_state_id();
    switch (boss->anim_get_state_id()) {
    case AS_BOOMERANG_SHOOT_LOOP:
        boss->anim_set_state(AS_BOOMERANG_SHOOT_END, 0.0f, false);
        break;
    case AS_BOOMERANG_SHOOT_BEGIN:
        boss->anim_set_state(AS_BOOMERANG_SHOOT_END, -1.0f, false);
        break;
    default:
        boss->anim_set_state(AS_IDLE, -1.0f, false);
        break;
    }

    substate = SS_WAIT;

    if (launch_left > 0) {
        return;
    }

    for (clawrang_type *clawrang = boss->clawrangs, *end_clawrang = clawrang + MAX_CLAWRANG; clawrang != end_clawrang;
         clawrang++) {
        if (clawrang->started()) {
            clawrang->set_autocharge(true);
        }
    }
}

// GUESSED NAMES: locals
F32 zNPCBossOmnidroid::boomerang_state_type::get_catch_finish_time() const
{
    if (catch_size <= 0) {
        if (boss->anim_get_state_id() == AS_IDLE) {
            return 0.0f;
        }

        return boss->anim_time_remaining();
    }

    clawrang_type& clawrang = boss->clawrangs[catching[(catch_first + catch_size - 1) % MAX_CLAWRANG]];
    return clawrang.calc_stop_time() + boss->anim_duration(AS_BOOMERANG_CATCH_END);
}

// GUESSED NAMES: locals
S32 zNPCBossOmnidroid::boomerang_state_type::find_catchable() const
{
    F32 best_time = HUGE;
    S32 best = -1;
    F32 catch_time = boss->facing.blend_time + boss->anim_duration(AS_BOOMERANG_CATCH_BEGIN);
    F32 finish_time = get_catch_finish_time();

    for (S32 i = 0; i < MAX_CLAWRANG; i++) {
        clawrang_type& clawrang = boss->clawrangs[i];
        if (!clawrang.can_return() || clawrang.get_charges() > 0) {
            continue;
        }

        F32 time = clawrang.calc_return_time() - catch_time;
        if (time < finish_time) {
            continue;
        }

        if (time < best_time) {
            best = i;
            best_time = time;
        }
    }

    return best;
}

// GUESSED NAMES: locals
S32 zNPCBossOmnidroid::boomerang_state_type::get_clawrangs_started() const
{
    S32 total = 0;

    for (clawrang_type *clawrang = boss->clawrangs, *end_clawrang = clawrang + MAX_CLAWRANG; clawrang != end_clawrang;
         clawrang++) {
        if (clawrang->started()) {
            total++;
        }
    }

    return total;
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::boomerang_state_type::start_catch(S32 which)
{
    catching[(catch_first + catch_size) % MAX_CLAWRANG] = which;
    catch_size++;
    boss->clawrangs[which].return_now();
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::boomerang_state_type::update_catching(F32 dt)
{
    if (catch_size <= 0) {
        return;
    }

    S32 which = catching[catch_first];
    clawrang_type& clawrang = boss->clawrangs[which];

    switch (catch_substate) {
    case CSS_TURN: {
        F32 time_left = clawrang.get_flying_time_left() - dt;
        F32 catch_time = boss->anim_duration(AS_BOOMERANG_CATCH_BEGIN);

        if (which != boss->get_facing()) {
            F32 turn_time = (1.0f - boss->facing.blend) * boss->facing.blend_time + boss->facing.blend_time;
            if (time_left <= turn_time + catch_time) {
                boss->flag.face_player = false;
                boss->set_facing(which, -1.0f);
            }
        }

        if (which == boss->get_facing() && !boss->blending_facing() && time_left <= catch_time) {
            boss->anim_set_state(AS_BOOMERANG_CATCH_BEGIN, -1.0f, false);
            catch_substate = CSS_BEGIN;
        }
        break;
    }
    case CSS_BEGIN:
        if (clawrang.get_spindown_time_left() <= dt) {
            boss->anim_set_state(AS_BOOMERANG_CATCH_END, -1.0f, false);
            catch_substate = CSS_END;
        }
        break;
    case CSS_END:
        if (boss->anim_time_remaining() <= dt) {
            catch_first = (catch_first + 1) % MAX_CLAWRANG;
            catch_size--;
            if (catch_size <= 0) {
                boss->flag.face_player = true;
            }

            catch_substate = CSS_TURN;
        }
        break;
    }
}
#endif

void zNPCBossOmnidroid::beam_state_type::setup()
{
#if IN_JUL19
    RwTexture* laser_texture = (RwTexture*)xSTFindAsset(HASH_red_laser);
#else
    RwTexture* laser_texture = (RwTexture*)xSTFindAsset(HASH_omni_laser);
#endif
    laser_raster = !laser_texture ? NULL : RwTextureGetRaster(laser_texture);

#if !IN_JUL19
    ensys.setup(&tweak::state::beam::ensys_cfg, true);
    ensys.add_tweaks("NPC|boss|omnidroid|state|beam|");

    static const flare_curve_node flare_nodes[3] = {
        { 0.0f, { 15.0f, 1.5f, 0.0f, 0.0f } },
        { 1.0f, { 4.0f, 0.3f, 1.0f, 0.7f } },
        { 2.0f, { 4.0f, 0.0f, 0.0f, 0.0f } }
    };
    flare_curve.reset(4, flare_nodes, ARRAY_LENGTH(flare_nodes));

    eye_sound_group = xSndMgrGetSoundGroup(HASH_omni_beam_eye_loop);
    impact_sound_group = xSndMgrGetSoundGroup(HASH_omni_beam_impact_loop);
    charge_sound_group = xSndMgrGetSoundGroup(HASH_omni_beam_charge);
    fire_sound_group = xSndMgrGetSoundGroup(HASH_FIRE_SGRP);
#endif
}

void zNPCBossOmnidroid::beam_state_type::reset()
{
#if !IN_JUL19
    charge_sound = XSNDMGR_INVALID_SND_HANDLE;
    impact_sound = XSNDMGR_INVALID_SND_HANDLE;
    eye_sound = XSNDMGR_INVALID_SND_HANDLE;
#endif
}

void zNPCBossOmnidroid::beam_state_type::enter()
{
    substate = SS_STOP;
    flags = 0;
#if IN_JUL19
    charges = 0;
#endif
    delay = 0.0f;
    path_start = 0;
    path_size = 0;
#if !IN_JUL19
    flare.width = 0.0f;
    charges = boss->action_chosen.action == ACTION_INVALID ? 1 : boss->action_chosen.repeats;
    focus_time = 0.8f;
#endif
    boss->get_top_head().set_height(0.5f, -1.0f);
#if !IN_JUL19
    boss->anim_set_state(AS_IDLE, -1.0f, false);
#endif
    lock_launch_point();
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::beam_state_type::exit()
{
    head_type& head = boss->get_top_head();
    head.reset_height(-1.0f);
    head.face_player(false);
#if !IN_JUL19
    xSndMgrStop(eye_sound);
    xSndMgrStop(impact_sound);
    xSndMgrStop(charge_sound);
#endif
}

void zNPCBossOmnidroid::beam_state_type::update(F32 dt)
{
    delay += dt;

#if !IN_JUL19
    head_type& head = boss->get_top_head();
    head.get_eye_surface_loc(start_loc);
#endif

    switch (substate) {
    case SS_STOP:
        update_stop(dt);
        break;
    case SS_FOCUS:
        update_focus(dt);
        break;
    case SS_FIRE:
        update_fire(dt);
        break;
    case SS_UNFOCUS:
        update_unfocus(dt);
        break;
    case SS_DONE:
        boss->set_state(boss->next_state(), true);
        return;
    }

    if (flags & 0x1) {
#if IN_JUL19
        boss->get_top_head().face_target(last_loc, true);
#else
        head.face_target(last_loc, true);
#endif
    }

    update_path(dt);

#if !IN_JUL19
    if (substate == SS_FOCUS) {
        xMat4x3 eye_mat;
        head.get_eye_matrix_scaled(eye_mat);
        ensys.emit(start_loc, eye_mat, dt, NULL);
    }
#endif

    if (flags & 0x2) {
        apply_beam_damage();
    }

#if !IN_JUL19
    update_flare(dt);
#endif
}

void zNPCBossOmnidroid::beam_state_type::render_extra()
{
#if IN_JUL19
    render_beam();
#else
    bool flare_visible = flare.width != 0.0f;
    bool beam_visible = path_size > 0;

    if (!flare_visible && !beam_visible) {
        return;
    }

    SDRenderState oldrs = zRenderStateCurrent();
    zRenderState(SDRS_LaserBeam);
    xFXHighDynamicRangeBrighten(true);

    if (flare_visible) {
        boss->get_top_head().render_flare(flare.width, flare.height, flare.alpha, flare.glow);
    }

    if (beam_visible) {
        render_beam();
    }

    xFXHighDynamicRangeBrighten(false);
    zRenderState(oldrs);
#endif
}

#if !IN_JUL19
bool zNPCBossOmnidroid::beam_state_type::detect_player() const
{
    return boss->player_in_cylinder(12.0f * tweak::scale[boss->variant], 37.0f * tweak::scale[boss->variant], 0.8f);
}
#endif

// GUESSED NAMES: args
void zNPCBossOmnidroid::beam_state_type::update_stop(F32 dt)
{
    if (boss->get_top_head().turning()) {
        return;
    }

    substate = SS_FOCUS;
    delay = 0.0f;
    laser_alpha = 0.0f;
    ribbon_flags = 1;
#if !IN_JUL19
    ensys.start();
    charge_sound = xSndMgrPlay(charge_sound_group, 0, &boss->get_top_head().eye_loc);
#endif
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::beam_state_type::update_focus(F32 dt)
{
    head_type& head = boss->get_top_head(); // GUESSED NAME
    aim_beam(launch_point);

#if IN_JUL19
    F32 frac = delay / 0.5f;
#else
    F32 frac = delay / focus_time;
#endif
    F32 frac2 = xsqr(frac);

    if (frac >= 1.0f) {
        laser_alpha = 1.0f;
        delay = 0.0f;
#if !IN_JUL19
        segments_size = 0;
#endif
        substate = SS_FIRE;
#if !IN_JUL19
        blast_count = xrand_RandomInt32() & 3;
#endif
        lock_target();
        refresh_beam();
        flags |= 0x2;
#if !IN_JUL19
        ensys.end();
#endif
    } else {
        laser_alpha = frac2;
#if !IN_JUL19
        path_size = 1;
        segments_size = 0;
        xVec3 to = { launch_point.x, 1.0f + boss->mat.pos.y, launch_point.z };
        extend_to_ground(path[0].loc, start_loc, to);
        path[0].life = 0.25f;
#endif
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::beam_state_type::update_fire(F32 dt)
{
    update_beam(dt);

    F32 end_dist = tweak::state::beam::end_dist[boss->variant];
    if (xfeq0(spiral.vel) && xeq(last_dist / end_dist, 1.0f, EPSILON)) {
        delay = 0.0f;
        substate = SS_UNFOCUS;
        flags &= ~0x2;
    }
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::beam_state_type::update_unfocus(F32 dt)
{
    head_type& head = boss->get_top_head();

#if IN_JUL19
    F32 frac = 1.0f - delay / 0.5f;
#else
    F32 frac = 1.0f - 20.0f * delay;
#endif
    F32 frac2 = xsqr(frac);

    if (frac <= 0.0f) {
#if IN_JUL19
        charges++;

        if (charges < 3) {
#else
        charges--;
        focus_time = 0.8f;
        xSndMgrStop(eye_sound);
        xSndMgrStop(impact_sound);

        if (charges > 0 && detect_player()) {
#endif
            lock_launch_point();
            substate = SS_STOP;
        } else {
            substate = SS_DONE;
        }
    } else {
        laser_alpha = frac2;
#if !IN_JUL19
        xSndMgrSetVolume(eye_sound, frac, true);
        xSndMgrSetVolume(impact_sound, frac, true);
#endif
    }
}

#if !IN_JUL19
// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::beam_state_type::extend_to_ground(xVec3& loc, const xVec3& start, const xVec3& end) const
{
    F32 x0 = start.x, y0 = start.y, z0 = start.z;
    F32 dx = end.x - x0, dy = end.y - y0, dz = end.z - z0;
    F32 t = (dy - 1.0f) / dy;

    loc.x = x0 + dx * t;
    loc.y = y0 + dy * t;
    loc.z = z0 + dz * t;
}
#endif

void zNPCBossOmnidroid::beam_state_type::lock_launch_point()
{
#if IN_JUL19
    launch_point.y = boss->get_ground_y();
#else
    launch_point.y = boss->arena.center.y;
#endif

    xVec3& A = boss->mat.pos;
    const xVec3& player_loc = *xEntGetCenter(ZPLAYER); // GUESSED NAME
    F32 ABx = player_loc.x - A.x;
    F32 ABz = player_loc.z - A.z;
    F32 radius = tweak::state::beam::launch_radius[boss->variant];
    F32 ABmag2 = xsqr(ABx) + xsqr(ABz);

    if (ABmag2 <= EPSILON) {
        launch_point.x = radius;
        launch_point.z = 0.0f;
    } else {
        F32 xzscale = radius * xinvsqrt(ABmag2);
        launch_point.x = ABx * xzscale;
        launch_point.z = ABz * xzscale;
    }

    launch_point.x += A.x;
    launch_point.z += A.z;

    boss->get_top_head().face_target(launch_point, false);
    flags &= ~0x1;
}

void zNPCBossOmnidroid::beam_state_type::lock_target()
{
#if IN_JUL19
    xVec3 target = *xEntGetCenter(ZPLAYER);
#else
    xVec3 target = xEntGetFrame(ZPLAYER)->pos;
#endif
    xVec3& center = boss->mat.pos;

    F32 dx0 = launch_point.x - center.x;
    F32 dz0 = launch_point.z - center.z;
    F32 radius0 = xsqrt(xsqr(dx0) + xsqr(dz0)); // GUESSED NAME
    F32 theta0 = xatan2(dx0, dz0); // GUESSED NAME
    F32 end_dist = tweak::state::beam::end_dist[boss->variant];

    for (S32 i = 0; i < 2; i++) {
        F32 dx1 = target.x - center.x;
        F32 dz1 = target.z - center.z;
        F32 radius1 = xsqrt(xsqr(dx1) + xsqr(dz1)); // GUESSED NAME
        F32 theta1 = theta0 + (xrmod(M_PI + (xatan2(dx1, dz1) - theta0)) - M_PI); // GUESSED NAME
        F32 dist = xabs(spiral_arclength(radius0, theta0, radius1, theta1)); // GUESSED NAME
#if IN_JUL19
        F32 time = xAccelMoveTime(dist, 120.0f, end_dist, 60.0f);
        ZPLAYER->Predict(&target, time, 1.0f, true);
#else
        F32 time = xAccelMoveTime(dist, 100.0f, end_dist, 50.0f);
        player_predict(target, time, 1.0f, true);
#endif
    }

    F32 dx1 = target.x - center.x;
    F32 dz1 = target.z - center.z;
    spiral.radius = radius0;
    spiral.theta = theta0;
    spiral.dradius = xsqrt(xsqr(dx1) + xsqr(dz1)) - radius0;
    spiral.dtheta = xrmod(M_PI + (xatan2(dx1, dz1) - theta0)) - M_PI;

    if (spiral.dradius < 2.0f) {
        spiral.dradius = 2.0f;
    }

    spiral.dist = 0.0f;
    spiral.t = 0.0f;
    flags |= 0x1;
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::beam_state_type::aim_beam(const xVec3& target)
{
    head_type& head = boss->get_top_head();
    last_loc = target;
    last_dist = 0.0f;
    spiral.vel = 0.0f;
}

void zNPCBossOmnidroid::beam_state_type::update_beam(F32 dt)
{
    head_type& head = boss->get_top_head(); // GUESSED NAME
#if IN_JUL19
    start_effects(dt);
#else
    segments_size = 0;
#endif

    F32 dist = last_dist;
    F32 vel = spiral.vel;
#if IN_JUL19
    xAccelMove(dist, vel, 120.0f, dt, tweak::state::beam::end_dist[boss->variant], 60.0f);
#else
    xAccelMove(dist, vel, 100.0f, dt, tweak::state::beam::end_dist[boss->variant], 50.0f);
#endif

    F32 diff = dist - last_dist;
    F32 ddt;

    if (diff >= 0.3f) {
        S32 iterations = (S32)(diff / 0.2f + 0.5f) - 1;
        if (iterations > 15) {
            iterations = 15;
        }

        F32 d = 1.0f / (iterations + 1);
        ddt = d * dt;
        F32 ddist = d * diff;
        F32 subdt = ddt;

        for (S32 i = 0; i < iterations; i++) {
            last_dist += ddist;
            refresh_beam();
            add_segment(ddt, subdt);
            subdt += ddt;
        }
    } else {
        ddt = dt;
    }

    last_dist = dist;
    spiral.vel = vel;
    refresh_beam();
    add_segment(ddt, dt);
}

// GUESSED NAMES: locals
F32 zNPCBossOmnidroid::beam_state_type::get_path_length() const
{
    F32 length = 0.0f;

    for (S32 i = 1; i < path_size; i++) {
        const xVec3& p0 = path[(i + path_start - 1) & 63].loc;
        const xVec3& p1 = path[(i + path_start) & 63].loc;
        F32 d;
        xVec3DistMacro(&p1, &p0, &d);
        length += d;
    }

    return length;
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::beam_state_type::update_path(F32 dt)
{
    S32 i = 0;
    while (i < path_size) {
        path_node& node = path[(path_start + i) & 63];
        node.life -= dt;
        if (node.life <= 0.0f) {
            path_start = (path_start + 1) & 63;
            path_size--;
        } else {
            i++;
        }
    }
}

void zNPCBossOmnidroid::beam_state_type::refresh_beam()
{
    F32 t0 = spiral.t;
    F32 dist = last_dist - spiral.dist;
    if (dist < 0.0f) {
        return;
    }

    F32 dradius = spiral.dradius;
    F32 dtheta = spiral.dtheta;
    F32 radius0 = spiral.radius + dradius * t0;
    F32 theta0 = spiral.theta + dtheta * t0;
    F32 t1 = spiral_time(dist, radius0, theta0, dradius, dtheta);
    spiral.t = t0 + t1;
    F32 radius1 = radius0 + dradius * t1;
    F32 theta1 = theta0 + dtheta * t1;
    spiral.dist = last_dist;

    xVec3& center = boss->mat.pos;
#if IN_JUL19
    last_loc.x = center.x + radius1 * isin(theta1);
    last_loc.y = boss->get_ground_y();
    last_loc.z = center.z + radius1 * icos(theta1);
#else
    xVec3 to = { center.x + radius1 * isin(theta1), 1.0f + center.y, center.z + radius1 * icos(theta1) };
    extend_to_ground(last_loc, start_loc, to);

    impact_sound_loc = last_loc;

    if (eye_sound == XSNDMGR_INVALID_SND_HANDLE) {
        eye_sound = xSndMgrPlay(eye_sound_group, xSnd_FOLLOW, &boss->get_top_head().eye_loc);
    }

    if (impact_sound == XSNDMGR_INVALID_SND_HANDLE) {
        impact_sound = xSndMgrPlay(impact_sound_group, xSnd_FOLLOW, &impact_sound_loc);
    }
#endif
}

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::beam_state_type::add_segment(F32 dt, F32 t)
{
    xVec3& segment = segments[segments_size];
    segment = last_loc;
    segments_size++;
#if IN_JUL19
    xVec3 offset = last_loc - boss->arena.center; // GUESSED NAME
#endif
    add_blast_effects(segment, dt);

    if (path_size >= 64) {
        path_start = (path_start + 1) & 63;
        path_size--;
    }

    path_node& node = path[(path_start + path_size) & 63];
    node.loc = last_loc;
#if IN_JUL19
    node.life = 0.15f + t;
#else
    node.life = 0.25f + t;
#endif
    path_size++;
}

#if IN_JUL19
// GUESSED NAMES: args
void zNPCBossOmnidroid::beam_state_type::start_effects(F32 dt)
{
    boss->get_top_head().get_eye_surface_loc(start_loc);
    segments_size = 0;
}
#endif

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::beam_state_type::add_blast_effects(const xVec3& loc, F32 dt)
{
    head_type& head = boss->get_top_head();

    static zFire::property_set fire_props;
#if IN_JUL19
    fire_props.damage = 0.0f;
#else
    fire_props.damage = 4.0f;
#endif
    fire_props.knockback = 0.0f;
#if !IN_JUL19
    fire_props.sound_group = xSndMgrGetSoundGroup(HASH_FIRE_SGRP);
#endif

    zFire::spawn_data sd;
#if IN_JUL19
    sd.flags = 0x61;
#else
    sd.flags = 0x461;
    if (blast_count >= 4) {
        sd.flags |= 0x200;
    }
#endif

    sd.loc = loc;
    sd.loc.y += 1.0f;
    sd.up.assign(0.0f, 1.0f, 0.0f);
    sd.radius = 0.3f;
#if IN_JUL19
    sd.fuel = 3.0f;
#else
    sd.fuel = 2.0f;
#endif
    sd.heat = 0.0f;
    sd.heat_absorb = 0.0f;
    sd.props = &fire_props;

#if IN_JUL19
    zFire::emit(sd);
#else
    bool success;
    zFire::emit(sd, &success);

    if (success) {
        if (sd.flags & 0x200) {
            blast_count = 0;
        } else {
            blast_count++;
        }
    }
#endif
}

void zNPCBossOmnidroid::beam_state_type::render_beam()
{
    if (path_size <= 0) {
        return;
    }

#if IN_JUL19
    SDRenderState oldrs = zRenderStateCurrent(); // GUESSED NAME
    zRenderState(SDRS_LaserBeam);
    xFXHighDynamicRangeBrighten(true);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, laser_raster);

    RxObjSpace3DVertex* verts = (RxObjSpace3DVertex*)xMEMPUSHTEMP(72 * sizeof(RxObjSpace3DVertex)); // GUESSED NAME
    RxObjSpace3DVertex* vert = verts;
    RxObjSpace3DVertex* end_vert = verts + 72; // GUESSED NAME

    F32 path_dist = xfmod(0.25f - get_path_length(), 0.25f);
    if (path_dist < 0.0f) {
        path_dist += 0.25f;
    }

    F32 alpha_scale = 1699.9999f * laser_alpha;
    F32 glow_min = xFXHighDynamicRangeGetBackgroundGlow();
    F32 glow_scale = 155.0f - glow_min;

    for (S32 i = 1; i < path_size; i++) {
        path_node* p0 = &path[(i + path_start - 1) & 63];
        path_node* p1 = &path[(i + path_start) & 63];
        const xVec3& A = p0->loc;
        F32 ABx = p1->loc.x - A.x;
        F32 ABy = p1->loc.y - A.y;
        F32 ABz = p1->loc.z - A.z;
        F32 length = xsqrt(xsqr(ABx) + xsqr(ABy) + xsqr(ABz)); // GUESSED NAME
        if (length < 0.001f) {
            path_dist += length;
            continue;
        }

        F32 idist = 1.0f / length;
        F32 alpha0 = p0->life * alpha_scale;
        F32 dlife = p1->life - p0->life;
        F32 dalpha = dlife * alpha_scale;
        F32 glow0 = p0->life * glow_scale + glow_min;
        F32 dglow = dlife * glow_scale;
        F32 dist = -path_dist;
        path_dist += length;

        while (true) {
            if (path_dist < 0.25f) {
                break;
            }

            dist += 0.25f;
            path_dist -= 0.25f;

            F32 t = dist * idist;
            F32 alpha = dalpha * t + alpha0;
            if (alpha < 0.0f) {
                continue;
            }

            F32 glow = dglow * t + glow0;
            if (alpha > 255.0f) {
                alpha = 255.0f;
            }

            if (glow > 155.0f) {
                glow = 155.0f;
            }

            xVec3 loc = { A.x + ABx * t, A.y + ABy * t, A.z + ABz * t }; // GUESSED NAME
            render_beam(vert, loc, alpha, glow);
            vert += 6;

            if (vert == end_vert) {
                RwIm3DTransform(verts, vert - verts, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
                RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
                RwIm3DEnd();
                vert = verts;
            }
        }
    }

    if (vert != verts) {
        RwIm3DTransform(verts, vert - verts, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
        RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
        RwIm3DEnd();
    }

    xMEMPOPTEMP(verts);
    xFXHighDynamicRangeBrighten(false);
    zRenderState(oldrs);
#else
    F32 total_dist = get_path_length();
    S32 cards_size = std::floorf(2.5f * total_dist);
    S32 verts_size = (cards_size + 1) * 6;

    xIMLockParameters params;
    params.flags = 0;
    xIMLockContext lock;
    xIMLock(lock, XIM_TRILIST, verts_size, params);

    xVec3* pos = lock.pos;
    xVec2* uv = lock.uv;
    U32* color = (U32*)lock.color;
    xVec3* end_pos = pos + verts_size;

    F32 path_dist = xfmod(0.4f - total_dist, 0.4f);
    if (path_dist <= 0.0f) {
        path_dist += 0.4f;
    }
    path_dist += 0.0001f;

    xMat4x3& view_mat = *(xMat4x3*)&globals.screen->icam->viewMatrix;
    xVec3 start_screen_loc;
    xMat4x3Toworld(&start_screen_loc, &view_mat, &start_loc);
    F32 start_rz = xfeq0(start_screen_loc.z) ? 1.0f : 1.0f / start_screen_loc.z;
    F32 start_screen_x = start_screen_loc.x * start_rz;
    F32 start_screen_y = start_screen_loc.y * start_rz;
    F32 alpha_scale = 1023.6f * laser_alpha;
    F32 glow_min = xFXHighDynamicRangeGetBackgroundGlow();
    F32 glow_scale = 255.0f - glow_min;
    F32 Cx = start_loc.x, Cy = start_loc.y, Cz = start_loc.z;

    path_node* p0 = &path[path_start];
    path_node* p1;
    S32 i;
    for (i = path_size == 1 ? 0 : 1; i < path_size; i++) {
        p1 = &path[(i + path_start) & 63];
        const xVec3& A = p0->loc;
        F32 ABx = p1->loc.x - A.x;
        F32 ABy = p1->loc.y - A.y;
        F32 ABz = p1->loc.z - A.z;
        F32 length = xsqrt(xsqr(ABx) + xsqr(ABy) + xsqr(ABz)); // GUESSED NAME
        F32 idist = length < 0.0001f ? 0.0f : 1.0f / length;
        F32 alpha0 = p0->life * alpha_scale;
        F32 dlife = p1->life - p0->life;
        F32 dalpha = dlife * alpha_scale;
        F32 glow0 = p0->life * glow_scale + glow_min;
        F32 dglow = dlife * glow_scale;
        F32 dist = -path_dist;
        path_dist += length;

        while (true) {
            if (path_dist < 0.4f) {
                break;
            }

            dist += 0.4f;
            path_dist -= 0.4f;

            F32 t = dist * idist;
            S32 alpha = dalpha * t + alpha0;
            alpha = CLAMP(alpha, 0, 255);
            S32 glow = dglow * t + glow0;
            if (glow > 255) {
                glow = 255;
            }

            U32 ucolor = glow + (alpha << 8) + (alpha << 16) + (alpha << 24);
            F32 Dx = A.x + ABx * t;
            F32 Dy = A.y + ABy * t;
            F32 Dz = A.z + ABz * t;

            xVec3 end_loc = { Dx, Dy, Dz };
            xVec3 end_screen_loc;
            xMat4x3Toworld(&end_screen_loc, &view_mat, &end_loc);
            F32 end_rz = xfeq0(end_screen_loc.z) ? 1.0f : 1.0f / end_screen_loc.z;
            F32 screen_dx = end_screen_loc.x * end_rz - start_screen_x;
            F32 screen_dy = end_screen_loc.y * end_rz - start_screen_y;

            xVec3 screen_right = { screen_dy, -screen_dx, 0.0f };
            xVec3 right;
            xMat3x3LMulVec(&right, &view_mat, &screen_right);
            right.right_normalize();

            F32 Rx = 0.075f * right.x;
            F32 Ry = 0.075f * right.y;
            F32 Rz = 0.075f * right.z;

            pos[0].assign(Cx - Rx, Cy - Ry, Cz - Rz);
            uv[0].assign(0.0f, 0.0f);
            color[0] = ucolor;
            pos[1].assign(Dx - Rx, Dy - Ry, Dz - Rz);
            uv[1].assign(1.0f, 0.0f);
            color[1] = ucolor;
            pos[2].assign(Cx + Rx, Cy + Ry, Cz + Rz);
            uv[2].assign(0.0f, 1.0f);
            color[2] = ucolor;
            pos[3].assign(Cx + Rx, Cy + Ry, Cz + Rz);
            uv[3].assign(0.0f, 1.0f);
            color[3] = ucolor;
            pos[4].assign(Dx - Rx, Dy - Ry, Dz - Rz);
            uv[4].assign(1.0f, 0.0f);
            color[4] = ucolor;
            pos[5].assign(Dx + Rx, Dy + Ry, Dz + Rz);
            pos += 6;
            uv[5].assign(1.0f, 1.0f);
            uv += 6;
            color[5] = ucolor;
            color += 6;
            if (pos == end_pos) {
                goto done;
            }
        }

        p0 = p1;
    }

done:
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, laser_raster);
    xIMRender(lock, NULL);
    xIMUnlock(lock);
#endif
}

#if IN_JUL19
// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::beam_state_type::render_beam(RxObjSpace3DVertex* verts, const xVec3& loc, F32 alpha, F32 glow)
{
    xVec3 dir = { loc.x - start_loc.x, loc.y - start_loc.y, loc.z - start_loc.z };
    dir.normalize();

    xVec3 start_screen_loc;
    globals.screen->world_to_screen(start_screen_loc, start_loc);
    xVec3 end_screen_loc;
    globals.screen->world_to_screen(end_screen_loc, loc);

    F32 screen_dz = 0.0f; // GUESSED NAME
    xVec3 screen_dir = { end_screen_loc.x - start_screen_loc.x, end_screen_loc.y - start_screen_loc.y, screen_dz };
    screen_dir.up_normalize();

    xVec3 screen_right = { screen_dir.y, -screen_dir.x, 0.0f };
    xVec3 right;
    xMat3x3LMulVec(&right, (xMat3x3*)&globals.screen->icam->viewMatrix, &screen_right);
    right.right_normalize();

    xVec3 offset = { 0.1f * right.x, 0.1f * right.y, 0.1f * right.z };
    set_beam_verts(verts, start_loc, loc, (U8)(0.5f + alpha), (U8)(0.5f + glow), offset);
}
#endif

#if !IN_JUL19
// GUESSED NAMES: args
void zNPCBossOmnidroid::beam_state_type::update_flare(F32 dt)
{
    F32 t;

    switch (substate) {
    case SS_FOCUS:
        t = delay / focus_time;
        break;
    case SS_FIRE:
        t = 1.0f;
        break;
    case SS_UNFOCUS:
        t = 20.0f * delay;
        t += 1.0f;
        break;
    case SS_STOP:
    case SS_DONE:
    default:
        flare.width = 0.0f;
        return;
    }

    flare_curve.eval_linear(t, (F32*)&flare);

    if (flare.height == 0.0f || (flare.alpha <= 0.0f && flare.glow <= 0.0f)) {
        flare.width = 0.0f;
    }
}
#endif

void zNPCBossOmnidroid::beam_state_type::apply_beam_damage()
{
    xRay3 ray;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
    ray.origin = start_loc;
    ray.min_t = 0.0f;

#if IN_JUL19
    if (segments_size > 0) {
        ray.dir = segments[segments_size - 1];
        ray.dir -= ray.origin;
        ray.max_t = ray.dir.length();

        if (ray.max_t > EPSILON) {
            ray.dir /= ray.max_t;
            boss->damage_all(ray, 1, 10.0f, boss->mat.pos);
        }
    }
#else
    S32 start_index = segments_size / 2;
    S32 step = segments_size - 1 - start_index;
    if (step <= 0) {
        step = 1;
    }

    for (S32 i = start_index; i < segments_size; i += step) {
        ray.dir = segments[i];
        ray.dir -= ray.origin;
        ray.max_t = ray.dir.length();

        if (ray.max_t > EPSILON) {
            ray.dir /= ray.max_t;

            const xVec3& player_loc = xEntGetFrame(ZPLAYER)->pos;
            F32 Ax = ray.origin.x;
            F32 Az = ray.origin.z;
            F32 Bx = segments[i].x;
            F32 Bz = segments[i].z;
            F32 Px = player_loc.x;
            F32 Pz = player_loc.z;
            F32 xdir = Bx - Ax;
            F32 zdir = Bz - Az;
            F32 Sx = zdir;
            F32 Sz = -xdir;
            F32 t = xMath2NearestPointOnLine(Px, Pz, Ax, Az, Bx, Bz); // GUESSED NAME
            F32 Fx = Ax + xdir * t;
            F32 Fz = Az + zdir * t;

            if (Sx * (Px - Fx) + Sz * (Pz - Fz) < 0.0f) {
                Sx = -Sx;
                Sz = -Sz;
            }

            boss->damage_all(ray, 8, 10.0f, xdir + Sx, zdir + Sz, zHS_LASER);
        }
    }
#endif
}

#if !IN_JUL19
void zNPCBossOmnidroid::bolt_state_type::setup()
{
    static const flare_curve_node flare_nodes[2] = {
        { 0.0f, { 3.0f, 0.4f, 1.0f, 0.7f } },
        { 1.0f, { 2.0f, 0.0f, 0.0f, 0.0f } }
    };
    flare_curve.reset(4, flare_nodes, ARRAY_LENGTH(flare_nodes));
}
#endif

void zNPCBossOmnidroid::bolt_state_type::enter()
{
    time = 0.0f;
#if IN_JUL19
    emitted = 0.0f;
    xMat3x3RotX(&pitch_mat, DEG2RAD(-3.0f));
    boss->get_bottom_head().set_height(0.5f, -1.0f);
    boss->anim_set_state(AS_IDLE, -1.0f, false);
#else
    flare_time = 0.0f;
    emitted = 0.0f;
    end_time = 0.5f + (boss->action_chosen.action == ACTION_INVALID ? 5.0f : boss->action_chosen.duration);
    cooldown = boss->action_chosen.cooldown;
    boss->action_chosen.cooldown = 0.0f;
    waiting = true;
    delay = boss->gimme_throw_delay();
#endif
}

void zNPCBossOmnidroid::bolt_state_type::exit()
{
#if IN_JUL19
    boss->get_bottom_head().reset_height(-1.0f);
#else
    if (!boss->get_top_head().protruded()) {
        xSndMgrPlay(xSndMgrGetSoundGroup(HASH_omni_head_extend), xSnd_FOLLOW, &boss->get_top_head().eye_loc);
    }

    if (boss->get_bottom_head().protruded()) {
        xSndMgrPlay(xSndMgrGetSoundGroup(HASH_omni_head_retract), xSnd_FOLLOW, &boss->get_bottom_head().eye_loc);
    }

    boss->get_top_head().reset_height(-1.0f);
    boss->get_bottom_head().reset_turn_speed();
    boss->get_bottom_head().reset_height(-1.0f);
    boss->get_bottom_head().face_player(false);
    boss->hit_cancel();
#endif
}

void zNPCBossOmnidroid::bolt_state_type::update(F32 dt)
{
#if IN_JUL19
    time += dt;

    if (time >= 2.5f) {
        boss->set_state(boss->next_state(), true);
        return;
    }

    if (time >= 0.5f) {
        emit_bolts(dt);
    }
#else
    if (waiting) {
        delay -= dt;
        if (delay <= 0.0f) {
            start_firing();
        } else {
            return;
        }
    }

    hit_time -= dt;
    if (hit_time > 0.0f) {
        boss->get_bottom_head().set_turn_speed(4.0f * M_PI, 8.0f * M_PI, 4.0f * M_PI, 8.0f * M_PI);
    } else {
        boss->get_bottom_head().set_turn_speed(M_PI_2, M_PI, 2.0f * M_PI, 4.0f * M_PI);
    }

    if (boss->bolt.hit_player_timer >= 0.75f) {
        refresh_target();
    }

    boss->get_bottom_head().face_target(target, false);
    time += dt;
    flare_time -= dt;

    if (time >= end_time + cooldown && flare_time <= 0.0f) {
        boss->set_state(boss->next_state(), true);
        return;
    }

    if (time >= 0.5f && time < end_time) {
        emit_bolts(dt);
    }
#endif
}

#if !IN_JUL19
void zNPCBossOmnidroid::bolt_state_type::render_extra()
{
    if (flare_time <= 0.0f) {
        return;
    }

    flare_data fd;
    flare_curve.eval_linear(flare_curve.clamp_t(1.0f - (1.0f / 0.35f) * flare_time), (F32*)&fd);

    SDRenderState oldrs = zRenderStateCurrent();
    zRenderState(SDRS_LaserBeam);
    boss->get_bottom_head().render_flare(fd.width, fd.height, fd.alpha, fd.glow);
    zRenderState(oldrs);
}

bool zNPCBossOmnidroid::bolt_state_type::override_hit()
{
    switch (boss->hit_context.where) {
    case HIT_WHERE_LEG:
        boss->hit_respond();
        return true;
    case HIT_WHERE_BALLS:
        hit_time = 2.0f;
        boss->hit_respond();
        return true;
    }

    return false;
}

void zNPCBossOmnidroid::bolt_state_type::start_firing()
{
    waiting = false;
    hit_time = 0.0f;

    if (!boss->get_bottom_head().protruded()) {
        xSndMgrPlay(xSndMgrGetSoundGroup(HASH_omni_head_extend), xSnd_FOLLOW, &boss->get_bottom_head().eye_loc);
    }

    if (boss->get_top_head().protruded()) {
        xSndMgrPlay(xSndMgrGetSoundGroup(HASH_omni_head_retract), xSnd_FOLLOW, &boss->get_top_head().eye_loc);
    }

    xMat3x3RotX(&pitch_mat, 0.0f);
    boss->get_top_head().set_height(0.0f, -1.0f);
    boss->get_bottom_head().set_height(0.5f, -1.0f);
    boss->get_bottom_head().set_turn_speed(M_PI_2, M_PI, 2.0f * M_PI, 4.0f * M_PI);
    boss->anim_set_state(AS_IDLE, -1.0f, false);
    refresh_target();
    boss->get_bottom_head().face_target(target, false);
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::bolt_state_type::refresh_target()
{
    F32 lead = 0.0f;
    if (hit_time > 0.0f) {
        lead = 1.0f;
    }

    const xVec3& player_loc = xEntGetFrame(ZPLAYER)->pos;
    F32 dy = -0.25f + (xEntGetCenter(ZPLAYER)->y - player_loc.y);

    if (lead <= 0.0f) {
        target = player_loc;
    } else {
        xVec3 offset = boss->get_bottom_head().eye_loc;
        offset -= player_loc;
        player_predict(target, offset.length() / boss->bolt.laser.cfg.vel, lead, true);
    }

    target.y += dy;
}
#endif

// GUESSED NAMES: args, locals
void zNPCBossOmnidroid::bolt_state_type::emit_bolts(F32 dt)
{
#if IN_JUL19
    emitted += 10.0f * dt;
#else
    emitted += 2.0f * dt;
#endif

    S32 count = (S32)emitted;
    if (count <= 0) {
        return;
    }

    emitted -= count;
    if (emitted > 1.0f) {
        emitted = 1.0f;
    }

    head_type& head = boss->get_bottom_head();
#if IN_JUL19
    xMat4x3 eye_mat;
    head.get_eye_matrix(eye_mat);

    xVec3 loc = { eye_mat.pos.x + -0.2f * eye_mat.up.x, eye_mat.pos.y + -0.2f * eye_mat.up.y,
                  eye_mat.pos.z + -0.2f * eye_mat.up.z };
    xMat3x3 dir_mat;
    xMat3x3Mul(&dir_mat, &pitch_mat, &eye_mat);
    boss->bolt.emit(loc, dir_mat.at);
#else
    xMat3x3 eye_mat;
    head.get_eye_matrix(eye_mat);
    xMat4x3 eye_mat_scaled;
    head.get_eye_matrix_scaled(eye_mat_scaled);

    xVec3 loc;
    xVec3 dir;
    xMat3x3RMulVec(&dir, &eye_mat, &pitch_mat.at);
    xMat4x3Toworld(&loc, &eye_mat_scaled, &tweak::state::bolt::offset);
    boss->bolt.laser.emit(loc, dir);
    flare_time = 0.35f;
#endif
}

void zNPCBossOmnidroid::claw_swing_state_type::enter()
{
    started = false;
}

void zNPCBossOmnidroid::claw_swing_state_type::exit()
{
    boss->flag.face_player = true;

    S32 index0 = boss->get_leg_index(0); // GUESSED NAME
    S32 index1 = boss->get_leg_index(1); // GUESSED NAME
    leg_type& leg0 = boss->legs[index0];
    leg_type& leg1 = boss->legs[index1];
    leg0.damage_disable();
    leg1.damage_disable();
#if !IN_JUL19
    leg0.flag.invulnerable = leg1.flag.invulnerable = false;
#endif

    clawrang_type& clawrang0 = boss->clawrangs[index0];
    clawrang_type& clawrang1 = boss->clawrangs[index1];
    clawrang0.restore_claw();
    clawrang0.blur_end();
    clawrang1.restore_claw();
    clawrang1.blur_end();

#if !IN_JUL19
    xSndMgrFadeOff(swing_sound, 0.15f);
#endif
}

void zNPCBossOmnidroid::claw_swing_state_type::update(F32 dt)
{
    if (boss->blending_facing()) {
        return;
    }

    if (!started) {
        boss->flag.face_player = false;
        boss->anim_set_state(AS_CLAW_SWING, -1.0f, true);
#if !IN_JUL19
        swing_sound = xSndMgrPlay(xSndMgrGetSoundGroup(HASH_omni_claw_swing), 0, &boss->bound.sph.center);

        S32 index0 = boss->get_leg_index(0); // GUESSED NAME
        S32 index1 = boss->get_leg_index(1); // GUESSED NAME
        leg_type& leg0 = boss->legs[index0];
        leg_type& leg1 = boss->legs[index1];
        leg0.flag.invulnerable = leg1.flag.invulnerable = true;
#endif
        started = true;
        return;
    }

    if (boss->anim_time_remaining() <= dt) {
        boss->set_state(boss->next_state(), true);
        return;
    }

    F32 time = boss->anim_time_current();
    S32 index0 = boss->get_leg_index(0); // GUESSED NAME
    S32 index1 = boss->get_leg_index(1); // GUESSED NAME
    leg_type& leg0 = boss->legs[index0];
    leg_type& leg1 = boss->legs[index1];

    if (!leg0.damage_enabled() && time >= 0.5f && time < 4.9f) {
#if IN_JUL19
        leg0.damage_enable(1, 20.0f, 1.0f, NULL);
        leg1.damage_enable(1, 20.0f, 1.0f, NULL);
#else
        leg0.damage_enable(10, 20.0f, 1.0f, NULL);
        leg1.damage_enable(10, 20.0f, 1.0f, NULL);
#endif
    } else if (leg0.damage_enabled() && time >= 4.9f) {
        leg0.damage_disable();
        leg1.damage_disable();
    }

    clawrang_type& clawrang0 = boss->clawrangs[index0];
    clawrang_type& clawrang1 = boss->clawrangs[index1];

    if (!clawrang0.visible() && time >= 0.86f && time < 4.9f) {
#if IN_JUL19
        clawrang0.replace_claw();
        clawrang0.blur_begin(-1.0f);
        clawrang1.replace_claw();
        clawrang1.blur_begin(-1.0f);
#else
        clawrang0.replace_claw(true, true);
        clawrang0.set_blur_config(0.04f, tweak::state::claw_swing::blur::cfg);
        clawrang0.blur_begin();
        clawrang1.replace_claw(true, true);
        clawrang1.set_blur_config(0.04f, tweak::state::claw_swing::blur::cfg);
        clawrang1.blur_begin();
#endif
    } else if (clawrang0.visible() && time >= 4.9f) {
        clawrang0.restore_claw();
        clawrang0.blur_end();
        clawrang1.restore_claw();
        clawrang1.blur_end();
    }
}

bool zNPCBossOmnidroid::claw_swing_state_type::detect_player() const
{
#if IN_JUL19
    return boss->player_in_cylinder(4.0f * tweak::scale[boss->variant], 10.0f * tweak::scale[boss->variant], 0.5f);
#else
    return boss->player_in_cylinder(7.0f * tweak::scale[boss->variant], 13.0f * tweak::scale[boss->variant], 0.5f);
#endif
}

void zNPCBossOmnidroid::stab_state_type::setup()
{
#if IN_JUL19
    boss->anim_slam_state(AS_STAB, 0.827f);
#else
    boss->anim_slam_state(AS_STAB, 0.817f);
#endif
    boss->eval_leg_matrices(pivot_mat, 0, 0);

    xVec3 ankle_loc[MAX_LEG];
    boss->eval_leg_points(ankle_loc, 0, 6);

    for (S32 i = 0; i < MAX_LEG; i++) {
        xMat3x3 hip_mat;
        xMat3x3LookAt(&hip_mat, &ankle_loc[i], &pivot_mat[i].pos);
        xMat3x3 pivot_imat;
        xMat3x3Transpose(&pivot_imat, &pivot_mat[i]);
        xMat3x3Mul(&hip_mat, &hip_mat, &pivot_imat);
        xQuatFromMat(&hip_quat[i], &hip_mat);
    }
}

void zNPCBossOmnidroid::stab_state_type::enter()
{
    xVec3 target;
#if IN_JUL19
    ZPLAYER->Predict(&target, 1.227f, 1.0f, true);
#else
    player_predict(target, 1.017f, 1.0f, true);
#endif

    xMat4x3 root_mat;
    boss->get_scaled_matrix(root_mat);

    S32 best_orientation;
    F32 best_dist2 = HUGE;
    for (S32 orientation = 0; orientation < MAX_LEG; orientation++) {
        xVec3 offset;
        xMat4x3Toworld(&offset, &root_mat, &pivot_mat[orientation].pos);
        offset -= target;
        F32 dist2 = offset.length2(); // GUESSED NAME
        if (dist2 < best_dist2) {
            best_orientation = orientation;
            best_dist2 = dist2;
        }
    }

    boss->flag.face_player = false;
#if IN_JUL19
    boss->set_facing(best_orientation, false);
#else
    boss->set_facing(best_orientation, 0.2f);
#endif
    started = false;
    aimed = false;
    returned = false;
}

void zNPCBossOmnidroid::stab_state_type::exit()
{
    xQuat ident_quat;
    xQuatIdent(&ident_quat);

#if IN_JUL19
    boss->get_leg(0).set_hip_pivot(ident_quat, 0.0f);
    boss->flag.face_player = true;
    boss->get_leg(0).damage_disable();
#else
    leg_type& leg = boss->get_leg(0); // GUESSED NAME
    leg.set_hip_pivot(ident_quat, 0.0f);
    boss->flag.face_player = true;
    leg.damage_disable();
    leg.flag.invulnerable = false;
#endif
}

void zNPCBossOmnidroid::stab_state_type::update(F32 dt)
{
#if IN_JUL19
    if (!started && boss->state_time >= 0.4f && !boss->blending_facing()) {
        boss->anim_set_state(AS_STAB, -1.0f, true);
        started = true;
    }
#else
    if (!started && !boss->blending_facing()) {
        boss->anim_set_state(AS_STAB, -1.0f, true);
        boss->get_leg(0).flag.invulnerable = true;
        started = true;
    }
#endif

    if (!started) {
        return;
    }

#if IN_JUL19
    if (boss->anim_time_remaining() <= dt) {
#else
    if (boss->anim_time_remaining() <= 0.3f + dt) {
#endif
        boss->set_state(boss->next_state(), true);
        return;
    }

    F32 time = boss->anim_time_current();
    leg_type& leg = boss->get_leg(0); // GUESSED NAME

    if (!leg.damage_enabled() && time >= 0.7f && time < 1.0f) {
#if IN_JUL19
        leg.damage_enable(1, 20.0f, 0.6f, NULL);
#else
        leg.damage_enable(6, 20.0f, 0.5f, NULL);
#endif
    } else if (leg.damage_enabled() && time >= 1.0f) {
        leg.damage_disable();
    }

    if (!aimed && time >= 0.088f) {
        start_aim();
    }

    if (!returned && time >= 1.083f) {
        returned = true;
        xQuat ident_quat;
        xQuatIdent(&ident_quat);
        boss->get_leg(0).set_hip_pivot(ident_quat, 1.25f - time);
    }
}

bool zNPCBossOmnidroid::stab_state_type::detect_player() const
{
#if IN_JUL19
    return boss->player_in_cylinder(4.5f * tweak::scale[boss->variant], 13.0f * tweak::scale[boss->variant], 1.227f);
#else
    return boss->player_in_cylinder(4.5f * tweak::scale[boss->variant], 13.0f * tweak::scale[boss->variant], 1.017f);
#endif
}

void zNPCBossOmnidroid::stab_state_type::start_aim()
{
    F32 time;
    F32 impact_time;
    xVec3 target;
    S32 facing;
    xMat4x3 world_mat;
    xVec3 hip_loc;
    xMat3x3 aim_mat;
    xMat3x3 world_aim_mat;
    xMat3x3 world_pivot_mat;
    xMat3x3 world_pivot_imat;
    xVec3 world_aim_euler;
    F32 dyaw;
    xQuat aim_quat;

    aimed = true;

    time = boss->anim_time_current();
#if IN_JUL19
    impact_time = 0.827f - time;
    ZPLAYER->Predict(&target, impact_time, 1.0f, true);
#else
    impact_time = 0.817f - time;
    player_predict(target, impact_time, 1.0f, true);
#endif

    facing = boss->get_facing();
    boss->get_scaled_matrix(world_mat);
    xMat4x3Toworld(&hip_loc, &world_mat, &pivot_mat[facing].pos);

    xMat3x3LookAt(&world_aim_mat, &target, &hip_loc);
    xMat3x3GetEuler(&world_aim_mat, &world_aim_euler);

    F32 yaw = xatan2(hip_loc.x - boss->mat.pos.x, hip_loc.z - boss->mat.pos.z); // GUESSED NAME
    dyaw = xrmod(M_PI + (world_aim_euler.x - yaw)) - M_PI;
    F32 limited_dyaw = CLAMP(dyaw, -DEG2RAD(60.0f), DEG2RAD(60.0f)); // GUESSED NAME
    F32 limited_pitch = CLAMP(world_aim_euler.y, -DEG2RAD(45.0f), DEG2RAD(45.0f)); // GUESSED NAME
    if (limited_dyaw != dyaw || limited_pitch != world_aim_euler.y) {
        xMat3x3Euler(&world_aim_mat, yaw + limited_dyaw, limited_pitch, 0.0f);
    }

    xMat3x3Mul(&world_pivot_mat, &pivot_mat[facing], &boss->mat);
    xMat3x3Transpose(&world_pivot_imat, &world_pivot_mat);
    xMat3x3Mul(&aim_mat, &world_aim_mat, &world_pivot_imat);

    xQuatFromMat(&aim_quat, &aim_mat);
    xQuatDiff(&aim_quat, &aim_quat, &hip_quat[facing]);
    boss->get_leg(0).set_hip_pivot(aim_quat, 0.7f - time);
}

void zNPCBossOmnidroid::beatit_state_type::enter()
{
    const xVec3& cam_dir = globals.cam->mat.at;
    S32 best;
    F32 best_dot = -HUGE;

    for (S32 i = 0; i < MAX_LEG; i++) {
        xVec3 dir;
        xMat3x3RMulVec(&dir, &boss->mat, &boss->legs[i % MAX_LEG].base_mat.at);

        F32 dot = dir.dot(cam_dir); // GUESSED NAME
        if (dot > best_dot) {
            best_dot = dot;
            best = i;
            knockback_dir.assign(-dir.x, -dir.y, -dir.z);
        }
    }

    boss->flag.face_player = false;
#if IN_JUL19
    boss->set_facing(best, false);
#else
    boss->set_facing(best, -1.0f);
#endif
    started = false;
}

// GUESSED NAMES: locals
void zNPCBossOmnidroid::beatit_state_type::exit()
{
    boss->flag.face_player = true;

#if IN_JUL19
    boss->get_leg(0).damage_disable();
#else
    leg_type& leg = boss->get_leg(0);
    leg.damage_disable();
    leg.flag.invulnerable = false;
#endif
}

void zNPCBossOmnidroid::beatit_state_type::update(F32 dt)
{
    if (boss->blending_facing()) {
        return;
    }

    if (!started) {
        boss->anim_set_state(AS_BEATIT, -1.0f, true);
        started = true;
#if !IN_JUL19
        boss->get_leg(0).flag.invulnerable = true;
#endif
        return;
    }

    if (boss->anim_time_remaining() <= dt) {
        boss->set_state(boss->next_state(), true);
        return;
    }

    F32 time = boss->anim_time_current();
    leg_type& leg = boss->get_leg(0); // GUESSED NAME

    if (!leg.damage_enabled() && time >= 0.6f && time < 0.95f) {
#if IN_JUL19
        leg.damage_enable(1, 20.0f, 1.0f, &knockback_dir);
#else
        leg.damage_enable(6, 20.0f, 1.0f, &knockback_dir);
#endif
    } else if (leg.damage_enabled() && time >= 0.95f) {
        leg.damage_disable();
    }
}

// GUESSED NAMES: locals
bool zNPCBossOmnidroid::beatit_state_type::detect_player() const
{
    const xVec3& player_loc = *xEntGetCenter(ZPLAYER);
    const xVec3& center = boss->bound.sph.center;
    xVec3 offset = { player_loc.x - center.x, player_loc.y - center.y, player_loc.z - center.z };

    if (offset.y >= 0.0f) {
        return false;
    }

    F32 radius = 3.0f * tweak::scale[boss->variant];
    return xsqr(offset.x) + xsqr(offset.z) <= xsqr(radius);
}

#if !IN_JUL19
void zNPCBossOmnidroid::death_state_type::enter()
{
    boss->flag.face_player = false;
    boss->flag.invulnerable = true;

    if (tweak::play_death_animation[boss->variant]) {
        started = false;
    } else {
        finished = true;
        boss->flag.ready_to_die = true;
    }
}

void zNPCBossOmnidroid::death_state_type::exit()
{
    boss->flag.face_player = true;
    boss->flag.invulnerable = false;
}

void zNPCBossOmnidroid::death_state_type::update(F32 dt)
{
    if (!finished && !boss->blending_facing()) {
        if (!started) {
            boss->anim_set_state(AS_DEATH, -1.0f, true);
            started = true;
        } else if (boss->anim_time_remaining() <= dt) {
            finished = true;
            boss->flag.ready_to_die = true;
        }
    }
}
#endif

#if !IN_JUL19
F32 zNPCBossOmnidroid::action_type::adjust_probability(F32 prob) const
{
    return prob * boss->get_historical_probability(id);
}
#endif

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::idle_action_type::get_state() const
{
    return STATE_IDLE;
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::jump_action_type::get_state() const
{
    return STATE_JUMP;
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::hit_action_type::get_state() const
{
    return STATE_HIT;
}

bool zNPCBossOmnidroid::bitch_slap_action_type::ready() const
{
    return boss->bitch_slap_state.detect_player();
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::bitch_slap_action_type::get_state() const
{
    return STATE_BITCH_SLAP;
}

#if !IN_JUL19
bool zNPCBossOmnidroid::dervish_action_type::ready() const
{
    return boss->dervish_state.detect_player();
}

// GUESSED NAMES: locals
F32 zNPCBossOmnidroid::dervish_action_type::adjust_probability(F32 prob) const
{
    prob *= boss->get_historical_probability(id);

    S32 balls = 0;
    S32 i;
    for (i = 0; i < boss->action_history_size; i++) {
        action_enum action = boss->action_history[(i + boss->action_history_start) & 63].action;
        if (action == ACTION_DERVISH) {
            break;
        }

        if (action == ACTION_BALL) {
            balls++;
        }
    }

    if (i >= 8 && balls >= 2) {
        prob *= 5.0f * (balls - 1);
    }

    return prob;
}
#endif

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::dervish_action_type::get_state() const
{
    return STATE_DERVISH;
}

bool zNPCBossOmnidroid::ball_action_type::ready() const
{
    return boss->ball_state.detect_player();
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::ball_action_type::get_state() const
{
    return STATE_BALL;
}

#if IN_JUL19
bool zNPCBossOmnidroid::smash_rock_action_type::ready() const
{
    return boss->smash_rock_state.detect_player();
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::smash_rock_action_type::get_state() const
{
    return STATE_SMASH_ROCK;
}
#else
// GUESSED NAMES: locals
void zNPCBossOmnidroid::smash_rock_action_type::refresh()
{
    S32 chunks = boss->rubble_system.rubble_chunks.size();

    _priority = 0;
    _ready = boss->smash_rock_state.detect_player();
    prob_min = 0.0f;
    prob_mul = boss->get_historical_probability(id);

    if (chunks < 5) {
        _priority = 1;
        _ready = true;
        prob_min = 100.0f;
        prob_mul = 0.0f;
    } else if (chunks < 10) {
        prob_min = 5.0f;
        prob_mul *= 2.0f;
    } else if (chunks >= 60) {
        prob_mul *= 0.25f;
    }
}

F32 zNPCBossOmnidroid::smash_rock_action_type::adjust_probability(F32 prob) const
{
    return prob * prob_mul + prob_min;
}
#endif

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::throw_rock_action_type::get_state() const
{
    return STATE_THROW_ROCK;
}

#if !IN_JUL19
void zNPCBossOmnidroid::boomerang_action_type::reset()
{
    locked = false;
}

void zNPCBossOmnidroid::boomerang_action_type::initiate(action_choice_data& choice)
{
    if (boss->at_perch() < 0) {
        boss->jump_state.set_target_perch(boss->perches_size <= 0 ? -1 : xrand_RandomInt32() % boss->perches_size);
        state = STATE_JUMP;
        locked = true;
        boss->flag.phase_locked = true;
        boss->boomerang_state.launch_left = std::ceilf(choice.difficulty);
        boss->boomerang_state.charges = choice.repeats;
    } else {
        state = STATE_BOOMERANG;
        if (!locked) {
            boss->boomerang_state.launch_left = std::ceilf(choice.difficulty);
            boss->boomerang_state.charges = choice.repeats;
        } else {
            locked = false;
            boss->flag.phase_locked = false;
        }
    }
}

S32 zNPCBossOmnidroid::boomerang_action_type::priority() const
{
    return locked ? 100 : 0;
}
#endif

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::boomerang_action_type::get_state() const
{
#if IN_JUL19
    return STATE_BOOMERANG;
#else
    return state;
#endif
}

#if !IN_JUL19
bool zNPCBossOmnidroid::beam_action_type::ready() const
{
    return boss->beam_state.detect_player();
}
#endif

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::beam_action_type::get_state() const
{
    return STATE_BEAM;
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::bolt_action_type::get_state() const
{
    return STATE_BOLT;
}

bool zNPCBossOmnidroid::claw_swing_action_type::ready() const
{
    return boss->claw_swing_state.detect_player();
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::claw_swing_action_type::get_state() const
{
    return STATE_CLAW_SWING;
}

bool zNPCBossOmnidroid::stab_action_type::ready() const
{
    return boss->stab_state.detect_player();
}

#if !IN_JUL19
F32 zNPCBossOmnidroid::stab_action_type::adjust_probability(F32 prob) const
{
    if (boss->balls_ache_timer > 0.0f) {
        prob *= 10.0f;
    } else {
        prob *= boss->get_historical_probability(id);
    }

    return prob;
}
#endif

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::stab_action_type::get_state() const
{
    return STATE_STAB;
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::beatit_action_type::get_state() const
{
    return STATE_BEATIT;
}

#if !IN_JUL19
void zNPCBossOmnidroid::cooldown_action_type::refresh()
{
    cooldown = boss->action_chosen.cooldown;
}

// GUESSED NAMES: args
void zNPCBossOmnidroid::cooldown_action_type::initiate(action_choice_data& choice)
{
    boss->idle_state.set_delay(cooldown);
}
#endif

bool zNPCBossOmnidroid::near_beatit_action_type::ready() const
{
    return boss->beatit_state.detect_player();
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::near_beatit_action_type::get_state() const
{
    return STATE_BEATIT;
}

void zNPCBossOmnidroid::jump_near_action_type::reset()
{
    delay = 0.0f;
}

void zNPCBossOmnidroid::jump_near_action_type::update(F32 dt)
{
    delay -= dt;
}

#if IN_JUL19
void zNPCBossOmnidroid::jump_near_action_type::initiate()
#else
// GUESSED NAMES: args
void zNPCBossOmnidroid::jump_near_action_type::initiate(action_choice_data& choice)
#endif
{
    delay_action();
    boss->jump_away_action.delay_action();
    boss->jump_state.set_target_near();
}

S32 zNPCBossOmnidroid::jump_near_action_type::priority() const
{
#if IN_JUL19
    return boss->at_perch() == -1 ? 0 : 100;
#else
    return boss->at_perch() == -1 ? 0 : 99;
#endif
}

bool zNPCBossOmnidroid::jump_near_action_type::ready() const
{
#if IN_JUL19
    return (delay <= 0.0f && !boss->near_player()) || boss->at_perch() != -1;
#else
    return !boss->near_player() || boss->at_perch() != -1;
#endif
}

#if !IN_JUL19
F32 zNPCBossOmnidroid::jump_near_action_type::adjust_probability(F32 prob) const
{
    return delay <= 0.0f ? prob : 0.01f;
}
#endif

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::jump_near_action_type::get_state() const
{
    return STATE_JUMP;
}

void zNPCBossOmnidroid::jump_near_action_type::delay_action()
{
#if IN_JUL19
    delay = 7.5f + 7.5f * (1.0f / 4294967296.0f) * xrand_RandomInt32();
#else
    delay = 20.0f + 5.0f * (1.0f / 4294967296.0f) * xrand_RandomInt32();
#endif
}

void zNPCBossOmnidroid::jump_away_action_type::reset()
{
    delay_action();
}

void zNPCBossOmnidroid::jump_away_action_type::update(F32 dt)
{
    delay -= dt;
}

#if IN_JUL19
void zNPCBossOmnidroid::jump_away_action_type::initiate()
#else
// GUESSED NAMES: args
void zNPCBossOmnidroid::jump_away_action_type::initiate(action_choice_data& choice)
#endif
{
    delay_action();
    boss->jump_near_action.delay_action();
    boss->jump_state.set_target_away();
}

bool zNPCBossOmnidroid::jump_away_action_type::ready() const
{
#if IN_JUL19
    return delay <= 0.0f && boss->near_player();
#else
    return boss->near_player();
#endif
}

#if !IN_JUL19
F32 zNPCBossOmnidroid::jump_away_action_type::adjust_probability(F32 prob) const
{
    if (boss->balls_ache_timer > 0.0f && boss->get_last_usage(ACTION_STAB, 1) == 0) {
        return boss->balls_hits * (5.0f * prob);
    }

    return delay <= 0.0f ? prob : 0.01f;
}
#endif

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::jump_away_action_type::get_state() const
{
    return STATE_JUMP;
}

void zNPCBossOmnidroid::jump_away_action_type::delay_action()
{
#if IN_JUL19
    delay = 10.0f + 10.0f * (1.0f / 4294967296.0f) * xrand_RandomInt32();
#else
    delay = 15.0f + 5.0f * (1.0f / 4294967296.0f) * xrand_RandomInt32();
#endif
}

void zNPCBossOmnidroid::intermission_action_type::reset()
{
    last_phase = -1;
    stage_index = 0;
    rock_throws = 0;
    state = STATE_IDLE;
    next_perch = boss->perches_size <= 0 ? -1 : xrand_RandomInt32() % boss->perches_size;
}

void zNPCBossOmnidroid::intermission_action_type::refresh()
{
    if (last_phase != boss->phase) {
        stage_index = 0;
        rock_throws = 0;
        state = STATE_IDLE;
        last_phase = boss->phase;
        next_perch = boss->perches_size <= 0 ? -1 : xrand_RandomInt32() % boss->perches_size;
    }

    if (boss->at_perch() < 0) {
        state = STATE_JUMP;
    } else if (rock_throws > 0) {
        state = STATE_THROW_ROCK;
    } else {
        state = intermission_sequence[boss->variant][boss->phase / 2][stage_index].state;
    }
}

#if IN_JUL19
void zNPCBossOmnidroid::intermission_action_type::initiate()
#else
void zNPCBossOmnidroid::intermission_action_type::initiate(action_choice_data& choice)
#endif
{
    S32 perch = boss->at_perch(); // GUESSED NAME
    if (perch < 0) {
        boss->jump_state.set_target_perch(next_perch);
        return;
    }

    if (rock_throws > 0) {
        rock_throws--;
        return;
    }

    const intermission_stage* seq = intermission_sequence[boss->variant][boss->phase / 2];
    const intermission_stage& stage = seq[stage_index];

    switch (stage.state) {
    case STATE_IDLE:
        boss->idle_state.set_delay(stage.duration);
        break;
    case STATE_JUMP:
        next_perch = perch - 1 + (S32)(xrand_RandomInt32() & 1) * 2;
        if (next_perch < 0) {
            next_perch = boss->perches_size - 1;
        } else if (next_perch >= boss->perches_size) {
            next_perch = 0;
        }
        boss->jump_state.set_target_perch(next_perch);
        break;
    case STATE_THROW_ROCK:
#if IN_JUL19
        rock_throws = (S32)(0.5f + stage.duration);
#else
        rock_throws = stage.repeats;
#endif
        rock_throws--;
        break;
#if !IN_JUL19
    case STATE_BOOMERANG:
        choice.duration = stage.duration;
        choice.difficulty = stage.difficulty;
        choice.repeats = stage.repeats;
        boss->boomerang_state.launch_left = std::ceilf(choice.difficulty);
        boss->boomerang_state.charges = choice.repeats;
        break;
#endif
    }

    stage_index++;
    if (seq[stage_index].state == STATE_INVALID) {
        stage_index = 0;
    }
}

zNPCBossOmnidroid::state_enum zNPCBossOmnidroid::intermission_action_type::get_state() const
{
    return state;
}

#if IN_JUL19
void zNPCBossOmnidroid::death_action_type::initiate()
{
    boss->flag.ready_to_die = true;
}

void zNPCBossOmnidroid::rubble_system_type::damage(const xVec3& pos, S32 flags)
{
    xSphere sphere;
    sphere.center = pos;
    sphere.r = 1.5f;

    if (flags & 0x40) {
        boss->damage_all(sphere, 1, 20.0f);
    } else {
        boss->damage_all(sphere, 1, 20.0f, pos);
    }
}

bool zNPCBossOmnidroid::rubble_system_type::collide_with(const xEnt& ent)
{
    return !boss->ownedbyme(ent);
}
#endif

#if !IN_JUL19
// GUESSED NAMES: args, locals
void hack_nj03_lava_damage_player(const xSurface& surface, const zCombatDamageInfo& info)
{
    zNPCBossOmnidroid* b = boss;
    const xVec3& player_loc = ZPLAYER->frame->mat.pos;

    ((zPlayer*)ZPLAYER)->Clear_floor_collision();
    boss->hurt_player(10, 20.0f, b->arena.center.x - player_loc.x, b->arena.center.z - player_loc.z, zHS_FIRE,
                      M_SQRT1_2, M_SQRT1_2);

    zFire::spawn_data sd;
    sd.flags = 0x261;
    sd.loc = player_loc;
    sd.up = g_Y3;
    sd.radius = 0.6f;
    sd.fuel = 6.0f;
    sd.heat = 0.0f;
    sd.heat_absorb = 0.0f;
    sd.driver = NULL;
    sd.props = &tweak::lava::burn::props;
    ((zFire::property_set*)sd.props)->sound_group = xSndMgrGetSoundGroup(HASH_FIRE_SGRP);
    zFire::emit(sd);

    xSndMgrPlay(xSndMgrGetSoundGroup(HASH_omni_player_immolate), 0, &player_loc);
}

// GUESSED NAMES: args, locals
void hack_ni03_mine_damage_player(const xVec3& pos)
{
    const xVec3& player_loc = ZPLAYER->frame->mat.pos;
    boss->hurt_player(10, 30.0f, boss->arena.center.x - player_loc.x, boss->arena.center.z - player_loc.z,
                      zHS_EXPLOSION, M_SQRT1_2, M_SQRT1_2);
}

// GUESSED NAMES: args
bool hack_omnidroid_check_hit_connect(xEnt& ent, zCombatDamageInfo& info)
{
    return boss->check_hit_connect(ent, info);
}
#endif
