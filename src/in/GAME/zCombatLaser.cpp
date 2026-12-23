#include "xCommon.h"
#include "zCombatLaser.h"

#include "xBound.h"
#include "xCam.h"
#include "xFXHighDynamicRange.h"
#include "xHierarchyBound.h"
#include "xIM.h"
#include "xMath.h"
#include "xRenderBuffer.h"
#include "xScrFx.h"
#include "xScrPulseGlare.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xSurface.h"
#include "zBase.h"
#include "zBulletMarkAsset.h"
#include "zCombat.h"
#include "zExplosion.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zMain.h"
#include "zParticleFXCommon.h"
#include "zPlayer.h"
#include "zReactiveAnimation.h"
#include "zSplash.h"
#include "zSurface.h"
#include "zTimeHandler.h"

namespace z
{
    static const F32 RAY_CHECK_FREQUENCY = 0.04f;

    static xSndGroupHandle laser_soundgroup = ISND_INVALID_SND_GROUP_HANDLE;
#if !IN_JUL19
    static xSndGroupHandle laser_splash_soundgroup = ISND_INVALID_SND_GROUP_HANDLE;
#endif
    static xSndGroupHandle impact_laser_soundgroup = ISND_INVALID_SND_GROUP_HANDLE;

    S32 laser::splash;
    S32 laser::laser_count;
    RwRaster* laser::laser_raster;
    RwIm3DVertex* laser::vert;
    xDecal::emit_context laser::context;

    static void zLaserLavaEmit(F32 dt, zTimeHandlerStruct* handler)
    {
        handler->num_particles += 35.0f * dt;
        zParticleFXCommon_EmitLavaDrip(handler->num_particles, handler->pos, handler->normal, 1.5f);
    }

    void laser::setup()
    {
        splash = zSplashFindType("Laser Water Splash");
        laser_soundgroup = ISND_INVALID_SND_GROUP_HANDLE;
        vert = gRenderBuffer.m_vertex;

        RwTexture* laser_texture = (RwTexture*)xSTFindAsset(HASH_laser_beam_white_blue);
        if (laser_texture == NULL) {
            laser_raster = NULL;
            return;
        }

        laser_raster = laser_texture->raster;
        xFXHighDynamicRangeTunePalette(laser_texture->raster, 1.0f);

        U32 laser_soundgroup_id = xStrHash("COMBAT_LASER_FLYBY_SOUND");
#if IN_JUL19
        laser_soundgroup = xSndMgrGetSoundGroup(xStrHash("COMBAT_LASER_FLYBY_SOUND"));
#else
        laser_soundgroup = xSndMgrGetSoundGroup(laser_soundgroup_id);
#endif
        laser_soundgroup_id = xStrHash("COMBAT_LASER_IMPACT_SOUND");
#if IN_JUL19
        impact_laser_soundgroup = xSndMgrGetSoundGroup(xStrHash("COMBAT_LASER_IMPACT_SOUND"));
#else
        impact_laser_soundgroup = xSndMgrGetSoundGroup(laser_soundgroup_id);
        laser_soundgroup_id = xStrHash("COMBAT_LASER_SPLASH_SOUND");
        laser_splash_soundgroup = xSndMgrGetSoundGroup(laser_soundgroup_id);
#endif

        static const xDecal::curve_node burn_curve[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.6f, 1.0f, 1.0f } },
#if IN_JUL19
            { 0.7f, { 1.0f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f } },
#else
            { 0.8f, { 1.0f, 1.0f, 1.0f, 0.5f, 1.0f, 1.0f } },
#endif
            { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } }
        };
        static xResponseCurve curve;
        curve.reset(6, burn_curve, 3);

#if !IN_JUL19
        xDecal::set_default_emit_context(context);
        context.owner = IDTAG('C','L','S','R');
#endif
        context.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        context.curve = &curve;
        context.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
#if IN_JUL19
        context.life = 1.0f;
#else
        context.hard_max_owned = 5;
        context.max_owned = 3;
        context.life = 4.0f;
        context.accel_aging = 8.0f;
#endif
        context.max_dist = 1.0f;
        context.size.assign(0.4f, 0.4f);

        RwTexture* burn_mark_texture = (RwTexture*)xSTFindAsset(xStrHash("fx_scortch_laser_mr_I"));
        context.texture = burn_mark_texture;
        context.uv[0].x = 0.0f;
        context.uv[0].y = 0.0f;
        context.uv[1].x = 1.0f;
        context.uv[1].y = 1.0f;
    }

    laser::laser() : lightweight<laser, MAX_LASERS>(false)
    {
        have_reached_hit = false;
    }

    laser::laser(xBase* firing_entity, const xVec3& start, const xVec3& direction, F32 speed, F32 length,
                 F32 thickness, S32 damage, F32 shake, F32 max_laser_distance, F32 knockback_speed, U32 markID,
                 bool use_glare, const xColor& color)
        : lightweight<laser, MAX_LASERS>(true), have_returned_hit(false), has_emit_splash(false), hit_character(false),
          max_length(length), current_length(length), speed(speed), thickness(thickness), time_till_ray_check(0.0f),
          shake(shake), knockback_speed(knockback_speed), damage(damage),
#if !IN_JUL19
          explosion_id(-1),
#endif
          start(start),
          direction(direction), firing_entity(firing_entity), hitmarktextureid(markID), color(color)
    {
        has_emit_hit_fx = false;
        flyby_sound = XSNDMGR_INVALID_SND_HANDLE;
        velocity = direction * speed;

        if (use_glare) {
            glare_id = xScrFXGlareAdd(&start, 1.0f, 1.0f, 1.0f, color.r, color.g, color.b, color.a, NULL);
        } else {
            glare_id = -1;
        }

        calc_predicted_lifetime(max_laser_distance);
        have_reached_hit = false;
    }

    void laser::calc_predicted_lifetime(F32 max_laser_distance)
    {
        xRay3 ray;
        ray.origin = start;
        ray.dir = direction;
        ray.min_t = 0.0f;
        ray.max_t = max_laser_distance;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        collision_record.flags = k_HIT_IGNORE_INVISIBLE;
        collision_record.dist = HUGE;
        collision_record.optr = NULL;
        collision_record.mptr = NULL;

        xRayHitsSceneFlags(globals.sceneCur, &ray, &collision_record, k_XENT_COLLTYPE_NPC,
                           k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);

        if (collision_record.flags & k_HIT_IT) {
            hit_entity = (xEnt*)collision_record.optr;
            if (collision_record.dist > max_laser_distance) {
                collision_record.dist = max_laser_distance;
            }
            total_lifetime = collision_record.dist / speed;
        } else {
            hit_entity = NULL;
            total_lifetime = max_laser_distance / speed;
            max_length = 0.0f;
        }
    }

    void laser::ground_effects(F32)
    {
        xVec3 info_pos = start + direction * current_length;
        xSurface* impact_surface = zSurfaceGetSurface(&collision_record);

        if (zSurfaceGetProps(impact_surface)->asset->swimmable_surface) {
#if IN_JUL19
            xSndMgrPlay(xSndMgrGetSoundGroup("splash"), 0, &info_pos);
#endif
            if (!has_emit_splash) {
                zSplashEmit(splash, info_pos);
                has_emit_splash = true;
            }
            return;
        }

#if IN_JUL19
        xSndMgrPlay(xSndMgrGetSoundGroup("impact"), 0, &info_pos);
#endif

        if (shake) {
            shake = 0.0f;
        }

        if (hitmarktextureid) {
            xVec3 dir = -direction;
            xVec3Normalize(&dir, &dir);
            dir *= 0.05f;
            xVec3 pos = info_pos + dir;

            S32 glareIdx = xScrFX_PulseGlaresAdd(hitmarktextureid);
            if (glareIdx > -1) {
                zBulletMarkAsset* mark = bulletmark_mgr.get(hitmarktextureid);
                xScrFX_PulseGlaresUpdateDir(glareIdx, &dir);
                xScrFX_PulseGlaresUpdatePos(glareIdx, &pos);
                xScrFX_PulseGlaresUpdateSize(glareIdx, mark->size);
                xScrFX_PulseGlaresSetLifetime(glareIdx, mark->lifetime);
                xScrFX_PulseGlaresSetFlag(glareIdx, 0x1, false);
                xScrFX_PulseGlaresSetFlag(glareIdx, 0x2, false);
                xScrFX_PulseGlaresSetFlag(glareIdx, 0x4, false);
                xScrFX_PulseGlaresSetFlag(glareIdx, 0x8, true);
                xScrFX_PulseGlaresSetFlag(glareIdx, 0x20, true);
                xScrFX_PulseGlaresSetFlag(glareIdx, 0x40, true);
                xScrFX_PulseGlaresSetFlag(glareIdx, 0x80, true);
            }

            hitmarktextureid = 0;
        }

        if (!has_emit_hit_fx) {
            has_emit_hit_fx = true;

            xVec3 normal;
            normal.assign(-direction.x, -direction.y, -direction.z);

            zParticleFXCommon_EmitRubble(4.0f, info_pos, normal, 2.0f, -9.8f, DEG2RAD(81.0f), 1.4f, 0.05f, 0.3f);
            zParticleFXCommon_EmitFlameCone(5.0f, info_pos, xVec3::m_UnitAxisY, 2.0f, DEG2RAD(45.0f), 1.0f);
            zParticleFXCommon_EmitFlameCone(2.0f, info_pos, xVec3::m_UnitAxisY, 0.5f, DEG2RAD(45.0f), 2.0f);

            zTimeHandlerStruct hit;
            hit.cb = zLaserLavaEmit;
            hit.elapsed = 0.0f;
            hit.period = 0.75f;
            hit.pos = info_pos;
            hit.normal = normal;
            hit.num_particles = 0.0f;
            timehandler_mgr.add_queue(hit);
        }
    }

    void laser::entity_hit_effects()
    {
    }

#if !IN_JUL19
    void laser::destroy()
    {
        if (glare_id != -1) {
            xScrFXGlareDisable(glare_id);
        }
    }
#endif

    void laser::update(F32 dt)
    {
#if !IN_JUL19
        xSurface* impact_surface;
        zSurfAssetIN* asset;
#endif

        if (flyby_sound == XSNDMGR_INVALID_SND_HANDLE) {
            flyby_sound = xSndMgrPlay(laser_soundgroup, xSnd_FOLLOW, &start, &velocity);
        }

        if (current_length < max_length) {
            if (!have_reached_hit) {
#if IN_JUL19
                have_reached_hit = true;
#endif
                impact_point = start + direction * current_length;
#if IN_JUL19
                xSndMgrPlay(impact_laser_soundgroup, xSnd_FOLLOW, &impact_point);
#else
                have_reached_hit = true;

                impact_surface = zSurfaceGetSurface(&collision_record);
                asset = zSurfaceGetProps(impact_surface)->asset;
                if (asset && asset->swimmable_surface) {
                    xSndMgrPlay(laser_splash_soundgroup, 0, &impact_point);
                } else {
                    xSndMgrPlay(impact_laser_soundgroup, 0, &impact_point);
                    if (explosion_id != -1) {
                        zExplosion::emit(explosion_id, impact_point);
                        has_emit_hit_fx = true;
                    }
                }
#endif
            }

            if (!hit_character) {
                ground_effects(dt);
            } else {
                entity_hit_effects();
            }
        }

        start += direction * speed * dt;
        total_lifetime -= dt;

#if IN_JUL19
        if (glare_id != -1) {
            xVec3 glare_position = start + direction * (current_length - 0.1f);
            xScrFXGlareChange(glare_id, &glare_position, 1.0f, -1.0f);
        }
#endif

        if (total_lifetime < 0.0f) {
            have_reached_hit = false;
            if (glare_id != -1) {
                xScrFXGlareDisable(glare_id);
            }
            set_used(false);
            xSndMgrStop(flyby_sound);

#if IN_JUL19
            if (hit_entity) {
#else
            if (hit_entity && (ZPLAYER != hit_entity || !globals.player.ControlOff)) {
#endif
                zCombatDamage(hit_entity, zCombatDamageInfo(firing_entity, damage, zHS_LASER, zHT_GENERAL,
                                                            xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
            }
            return;
        }

        if (total_lifetime < current_length / speed) {
            current_length = total_lifetime * speed;
        }

        time_till_ray_check -= dt;
        if (time_till_ray_check > 0.0f) {
            return;
        }

        while (time_till_ray_check <= 0.0f) {
            time_till_ray_check += RAY_CHECK_FREQUENCY;
        }

        if (time_till_ray_check > total_lifetime) {
            time_till_ray_check = total_lifetime;
        }

        if (have_reached_hit) {
            current_length -= current_length + speed * time_till_ray_check;
            total_lifetime = current_length / speed;
            return;
        }

        xRay3 ray;
        ray.origin = start - direction * speed * time_till_ray_check;
        ray.dir = direction;
        ray.min_t = 0.0f;
        ray.max_t = current_length + speed * time_till_ray_check;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        xCollis coll;
        coll.flags = 0;
        coll.dist = HUGE;
        coll.optr = NULL;
        coll.mptr = NULL;

        xRayHitsSceneFlags(globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_NPC,
                           k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_UNK_0x80);

        if (coll.optr == firing_entity) {
            coll.dist = HUGE;
            coll.flags &= ~k_HIT_IT;
        }

#if !IN_JUL19
        if (firing_entity != ZPLAYER) {
#endif
            zCombat* combat = ZPLAYER->GetCombat();
            if (combat) {
                xIsect isect;
                U16 userData;
                if (xHierarchyBoundIsValid(&combat->bounds) &&
                    xHierarchyBoundTest(&combat->bounds, &ray, &userData, &isect, NULL) && isect.dist < coll.dist) {
                    coll.optr = ZPLAYER;
                    coll.mptr = ZPLAYER->model;
                    coll.dist = isect.dist;
                    max_length = 0.0f;
                }
            } else {
                xRayHitsBound(&ray, &ZPLAYER->bound, &coll);
                if (coll.flags & k_HIT_IT) {
                    max_length = 0.0f;
                }
            }
#if !IN_JUL19
        }
#endif

        if (coll.dist < HUGE && coll.optr) {
            if (have_returned_hit) {
                return;
            }

            if (coll.optr == ZPLAYER || ((xBase*)coll.optr)->baseType == eBaseTypeNPC) {
                hit_character = true;

                xMat4x3 mat;
                xMat3x3LookAt(&mat, &direction, &g_O3);
                mat.pos = ray.origin + ray.dir * (coll.dist - 0.4f);
                xDecal::emit(context, mat, k_XENT_COLLTYPE_PC);
            }

            if (!zReactiveIsReactive(*(xEnt*)coll.optr)) {
#if IN_JUL19
                have_reached_hit = true;
#else
                if (!have_reached_hit) {
                    impact_point = start + direction * current_length;
                    have_reached_hit = true;

                    impact_surface = zSurfaceGetSurface(&collision_record);
                    asset = zSurfaceGetProps(impact_surface)->asset;
                    if (asset && asset->swimmable_surface) {
                        xSndMgrPlay(laser_splash_soundgroup, 0, &impact_point);
                    } else {
                        xSndMgrPlay(impact_laser_soundgroup, 0, &impact_point);
                        if (explosion_id != -1) {
                            zExplosion::emit(explosion_id, impact_point);
                            has_emit_hit_fx = true;
                        }
                    }
                }
#endif

                have_returned_hit = true;
                collision_record = coll;
                current_length -= current_length + speed * time_till_ray_check - coll.dist;
                total_lifetime = current_length / speed;
#if IN_JUL19
                if (glare_id != -1) {
                    xVec3 glare_position = ray.origin + ray.dir * (coll.dist - 0.1f);
                    xScrFXGlareChange(glare_id, &glare_position, 0.2f, -1.0f);
                    glare_id = -1;
                }
#endif
            }

            impact_point = ray.origin + ray.dir * coll.dist;
#if IN_JUL19
            xSndMgrPlay(impact_laser_soundgroup, xSnd_FOLLOW, &impact_point);
#endif

            xVec3 knockback = direction;
            knockback.y = 0.0f;
            knockback.safe_normalize(xVec3::m_Null);
            knockback *= knockback_speed;

            zCombatDamage((xEnt*)coll.optr, zCombatDamageInfo(firing_entity, damage, zHS_LASER, zHT_GENERAL, knockback,
                                                              impact_point, xVec3::m_Null));
        }

        zEntSimpleObj* reactive_hits[8];
        S32 reactive_hits_size = zReactiveHitTestRay(reactive_hits, 8, ray);
        for (S32 i = 0; i < reactive_hits_size; i++) {
            zReactiveDamage(*reactive_hits[i], zHS_LASER, damage);
        }
    }

    static U32 oldsrcblend;
    static U32 olddestblend;
    static U32 oldcullmode;
#if !IN_JUL19
    static U32 oldvertexalphaenable;
#endif

    void laser::post_render_start()
    {
        laser_count = 0;

        RwRenderStateGet(rwRENDERSTATESRCBLEND, &oldsrcblend);
        RwRenderStateGet(rwRENDERSTATEDESTBLEND, &olddestblend);
#if !IN_JUL19
        RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &oldvertexalphaenable);
#endif
        RwRenderStateGet(rwRENDERSTATECULLMODE, &oldcullmode);

        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
#if !IN_JUL19
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
#endif
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)laser_raster);

        xFXHighDynamicRangeBrighten(true);
    }

    inline void set_vert(RwIm3DVertex& vert, const xVec3& loc, F32 u, F32 v, const xColor& color)
    {
        RwIm3DVertexSetPos(&vert, loc.x, loc.y, loc.z);
        RwIm3DVertexSetU(&vert, u);
        RwIm3DVertexSetV(&vert, v);
        RwIm3DVertexSetRGBA(&vert, color.r, color.g, color.b, color.a);
    }

    void laser::post_render_2d() const
    {
#if !IN_JUL19
        if (glare_id != -1) {
            xVec3 glare_position = start + direction * (current_length - 0.1f);
            xScrFXGlareChange(glare_id, &glare_position, 1.0f, -1.0f);
        }
#endif

        xVec3 end_loc = start + direction * current_length;
        const xMat4x3& cam_mat = globals.cam->mat;
        const xVec3& dir = direction;
        xVec3 right = dir.cross(cam_mat.at);
        F32 right_mag2 = right.length2();

        if (right_mag2 < 0.01f) {
            right.assign(1.0f, 0.0f, 0.0f);
        } else {
            right *= 1.0f / xsqrt(right_mag2);
        }

        xVec3 half_right = right * (0.5f * thickness);

        set_vert(vert[laser_count * 6], start - half_right, 0.001f, 0.001f, color);
        set_vert(vert[laser_count * 6 + 1], end_loc - half_right, 0.999f, 0.001f, color);
        set_vert(vert[laser_count * 6 + 2], start + half_right, 0.001f, 0.999f, color);

        vert[laser_count * 6 + 3] = vert[laser_count * 6 + 2];
        vert[laser_count * 6 + 4] = vert[laser_count * 6 + 1];

        set_vert(vert[laser_count * 6 + 5], end_loc + half_right, 0.999f, 0.999f, color);

        laser_count++;
    }

    void laser::post_render_end()
    {
        if (laser_count > 0) {
#if IN_JUL19
            RwIm3DTransform(vert, laser_count * 6, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
            RwError error;
            RwErrorGet(&error);
            RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
            RwIm3DEnd();
#else
            size_t size = laser_count * 6;
            xIMRenderLegacy(vert, size, NULL, rwPRIMTYPETRILIST);
#endif
        }

#if !IN_JUL19
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)oldcullmode);
#endif
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)oldsrcblend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)olddestblend);
#if IN_JUL19
        // BUG: restores DESTBLEND from oldsrcblend, not the cull mode
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)oldsrcblend);
#else
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)oldvertexalphaenable);
#endif

        xFXHighDynamicRangeBrighten(false);
    }
} // namespace z
