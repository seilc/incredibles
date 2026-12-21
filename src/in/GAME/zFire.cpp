#include "xCommon.h"
#include "zFire.h"

#include "xCam.h"
#include "xCollideSweptSphere.h"
#include "xDebugTweak.h"
#include "xFXHighDynamicRange.h"
#include "xGrid.h"
#include "xIM.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#if IN_JUL19
#include "xRenderBuffer.h"
#endif
#include "xScreenWarp.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xTransient.h"
#include "xutil.h"
#include "zBase.h"
#include "zCheat.h"
#include "zEntSimpleObj.h"
#include "zExplosion.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zMain.h"
#include "zParticleCustom.h"
#include "zPlatform.h"
#include "zRenderState.h"
#include "zScene.h"
#include "zSmoke.h"
#include "zTransient.h"

#include "decomp.h"

class card_animator
{
public:
    struct cell_data
    {
        xVec2 uv[2];
    };

    struct card_data
    {
        xMat4x3 mat;
        xColor color;
        U32 pad1;
        U32 pad2;
        U32 pad3;
    };

    struct handle_link;

    struct handle
    {
    private:
        handle_link* link;
    };

    struct icard_data : card_data
    {
        handle h;
    };

    struct group_data
    {
        icard_data* cards;
        U32 used;
    };

    struct handle_link
    {
        handle_link* next;
        handle_link* prev;
        icard_data* card;
    };

    F32 frame_rate;

private:
    RwTexture** textures;
    cell_data* cells;
    S32 cells_size;
    group_data* groups;
    U32 groups_size;
    U32 cards_per_group;
    U8* group_choices;
    U32 group_choices_size;
    U32 _frame;
    F32 _frame_time;
    handle_link head_link;
    handle_link tail_link;
};

namespace {

    namespace tweak {

        xTWEAKABLE F32 alpha = 0.85f;
        xTWEAKABLE F32 flame_tall_width = 2.0f;
        xTWEAKABLE F32 flame_tall_height = 6.0f;
        xTWEAKABLE F32 flame_short_width = 2.0f;
        xTWEAKABLE F32 flame_short_height = 1.5f;
        xTWEAKABLE F32 rand_offset = 0.0f;
        xTWEAKABLE F32 overlap_max = 0.75f;
        xTWEAKABLE F32 overlap_normal = 1.0f;
        xTWEAKABLE F32 heat_spread_radius = 2.0f;
        xTWEAKABLE F32 shrink_heat = 0.25f;
        xTWEAKABLE F32 hot = 0.25f;
        xTWEAKABLE F32 card_frame_rate = 30.0f;
        xTWEAKABLE F32 heat_decay = 1.0f;
        xTWEAKABLE F32 heat_rate_death = 0.25f;
        xTWEAKABLE F32 heat_rate_growth = 1.0f;
        xTWEAKABLE F32 heat_rate_decay = 0.3f;
        xTWEAKABLE F32 heat_rate_spread = 1.0f;
        xTWEAKABLE F32 heat_growth_max = 0.5f;
        xTWEAKABLE F32 blend_rate_down = 2.0f;
        xTWEAKABLE F32 blend_rate_up = 4.0f;
        xTWEAKABLE F32 ground_dist_max = 10.0f;
        xTWEAKABLE F32 ground_dist_bias = 0.1f;
        xTWEAKABLE F32 ground_max_tilt = M_SQRT1_2;
#if IN_JUL19
        xTWEAKABLE F32 clip_scale_radius = 1.4f;
#else
        xTWEAKABLE F32 clip_scale_radius = 2.0f;
#endif
        xTWEAKABLE F32 reblast_delay = 0.25f;
        xTWEAKABLE S32 brightness = 20;

        namespace smoke {

            xTWEAKABLE U32 emitter = HASH_FIRE_SMOKE_EMITTER;
#if IN_JUL19
            xTWEAKABLE F32 rate_scale_heat = 2.0f;
            xTWEAKABLE F32 rate_scale_dheat = 40.0f;
#else
            xTWEAKABLE F32 rate_scale_heat = 4.0f;
            xTWEAKABLE F32 rate_scale_dheat = 30.0f;
#endif
            xTWEAKABLE F32 rate_max = 40.0f;
            xTWEAKABLE F32 emit_width = 0.2f;
            xTWEAKABLE F32 y_min = -0.2f;
            xTWEAKABLE F32 y_max = 0.0f;
            xTWEAKABLE F32 vel_min = 1.2f;
            xTWEAKABLE F32 vel_max = 1.4f;
            xTWEAKABLE F32 life_min = 1.3f;
            xTWEAKABLE F32 life_max = 1.5f;
            xTWEAKABLE F32 size_min = 0.6f;
            xTWEAKABLE F32 size_max = 0.8f;

        }

        namespace wisp {

            xTWEAKABLE U32 texture = 0;

        }

        namespace warp {

            xTWEAKABLE F32 intensity = 1.0f;
            xTWEAKABLE F32 freq = 1.0f;

        }

        namespace flaming_feet {

            xTWEAKABLE F32 radius = 0.3f;
            xTWEAKABLE F32 fuel = 3.0f;

        }

        void add_tweaks(const char*) {}

    }

}

namespace zFire {

    bool _enabled;
    bool frame_changed;
    zFlame* flames;
    U32 flames_size;
    U32 flames_used;

    struct card_info
    {
        U32 textures;
        const char* format;
        S32 start_index;
        S32 rows;
        S32 cols;
        F32 bias_v0;
        F32 bias_v1;
    };

    static const card_info short_card_info = { 1, "FireShort_4volume", 0, 8, 4, 1.0f / 128.0f, -1.0f / 512.0f };
    static const card_info tall_card_info = { 1, "FireLong4Volume", 0, 8, 4, 1.0f / 1024.0f, 0.0f };

}

#if IN_JUL19
#define MAX_IM_FLAMES 48 // GUESSED NAME
#else
#define MAX_IM_FLAMES 64 // GUESSED NAME
#endif

namespace {

    RwTexture* face_texture;
    RwTexture* floor_texture;
    F32 anim_frame_time;
    S32 anim_frame;
    zFlame* im_flames[MAX_IM_FLAMES];
    S32 im_flames_size;
    S32 last_brightness;
    S32 last_background_glow;

    struct cb_flame_sphere_check
    {
        zFlame** found;
        U32 max_found;
        const xVec3* loc;
        F32 r;
#if IN_JUL19
        U32& total;
#else
        U32 total;
#endif

#if IN_JUL19
        cb_flame_sphere_check(zFlame** found, U32 max_found, const xVec3& loc, F32 r, U32& total) : found(found), max_found(max_found), loc(&loc), r(r), total(total) {}
#else
        cb_flame_sphere_check(zFlame** found, U32 max_found, const xVec3& loc, F32 r) : found(found), max_found(max_found), loc(&loc), r(r), total(0) {}
#endif

        bool operator()(xSpacePartitionTree2D::entry_data* entry)
        {
            if (entry->type != k_ZTRANSIENT_TYPE_FLAME) {
                return true;
            }
            if (total >= max_found) return false;
            zFlame* flame = (zFlame*)entry->value;
            xVec3 offset = *loc;
            offset -= flame->mat.pos;
            F32 max_dist = r + flame->radius;
            F32 dist2 = offset.length2();
            if (dist2 <= xsqr(max_dist)) {
                found[total] = flame;
                total++;
            }
            return total < max_found;
        }
    };

#if !IN_JUL19
    struct cb_flame_circle_check
    {
        zFlame** found;
        U32 max_found;
        F32 x;
        F32 z;
        F32 r;
        U32 total;
        cb_flame_circle_check(zFlame** found, U32 max_found, F32 x, F32 z, F32 r) : found(found), max_found(max_found), x(x), z(z), r(r), total(0) {}
        bool operator()(xSpacePartitionTree2D::entry_data* entry)
        {
            if (entry->type != k_ZTRANSIENT_TYPE_FLAME) {
                return true;
            }
            if (total >= max_found) return false;
            zFlame* flame = (zFlame*)entry->value;
            F32 dx = x - flame->mat.pos.x;
            F32 dz = z - flame->mat.pos.z;
            F32 max_dist = r + flame->radius;
            F32 dist2 = xsqr(dx) + xsqr(dz);
            if (dist2 <= xsqr(max_dist)) {
                found[total] = flame;
                total++;
            }
            return total < max_found;
        }
    };
#endif

    zSmokeEmitter* smoke_emitter;
    RwTexture* wisp_texture;
    S32 wisp_system_id;
    S32 spawn_explosion_type;
    void refresh_smoke_emitter()
    {
        smoke_emitter = tweak::smoke::emitter == 0 ? NULL : (zSmokeEmitter*)zSceneFindObject(tweak::smoke::emitter);
    }

    zFlame* alloc_flame()
    {
        if (zFire::flames_used >= zFire::flames_size)
            return NULL;
        zFlame& flame = zFire::flames[zFire::flames_used];
        zFire::flames_used++;
        return &flame;
    }

    void free_flame(zFlame& flame)
    {
        zFire::flames_used--;
        zFlame* moved = zFire::flames + zFire::flames_used;
        if (&flame != moved) {
            flame = *moved;
            flame.relink_nearby(moved);

            flame.h.node->value = &flame;
        }
    }

    DECOMP_FORCEFLOAT(30.0f)

    void spread_heat(F32 dt)
    {
        F32 spread_delta = dt * tweak::heat_rate_spread;
        zFlame* flame = zFire::flames;
        zFlame* end_flame = flame + zFire::flames_used;
        for (; flame != end_flame; flame++) {
            if (flame->nearby_size != 0) {
                F32 spread = spread_delta / flame->nearby_size;
                zFlame** n = flame->nearby, **endn = n + flame->nearby_size;
                for (; n != endn; n++)
                    (*n)->heat_nearby += spread;
            }
        }
    }

    inline void apply_heat_scale(zFlame& flame)
    {
        flame.scale.x = flame.radius * (2.0f * tweak::flame_tall_width);
        flame.scale.y = 2.0f * tweak::flame_tall_height * (flame.radius * flame.effects_heat);
    }

    void update_flames(F32 dt)
    {
        F32 heat_decay = xexp(-tweak::heat_decay * dt);
        zFlame* flame = zFire::flames, *end_flame = flame + zFire::flames_used;
        while (flame != end_flame) {
            flame->update(dt, heat_decay);
            flame->update_effects(dt);
            if (zFire::frame_changed) {
                apply_heat_scale(*flame);
            }

            if (flame->ready_to_die()) {
                xTransient::space_tree.erase(flame->h.node);
                flame->destroy();
                free_flame(*flame);
                end_flame--;
                continue;
            }

            flame++;
        }
    }

    struct wisp_particle
    {
        xVec3 loc;
        F32 size;
        xVec3 vel;
        F32 life;
        F32 dsize;
        F32 alpha;
        F32 dalpha;
        F32 pad1;
        F32 rot;
        F32 drot;
        F32 pad2;
        F32 pad3;
    };

    S32 update_wisp_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)apool;

        F32 glow = (1.0f / 255.0f) * tweak::brightness;

        wisp_particle* p = (wisp_particle*)mem, *end = p + count;

        while (p != end) {
            p->life -= dt;

            if (p->life <= 0.0f) {
                *p = *--end;
                continue;
            }

            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt;
            p->loc.z += p->vel.z * dt;
            p->size += p->dsize * dt;
            p->alpha += p->dalpha * dt;
            p->rot += p->drot * dt;
            if (p->rot > M_PI) {
                p->rot -= 2.0f * M_PI;
            }
            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                U8 intensity = (U8)(0.5f + p->alpha);
                pool.color->r = intensity;
                pool.color->g = intensity;
                pool.color->b = intensity;
                pool.color->a = (U8)(glow * p->alpha + 0.5f);
                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
                pool.SetRot(p->rot);
            }

            p++;
        }

        return end - (wisp_particle*)mem;
    }

    void create_wisp_system()
    {
        wisp_texture = tweak::wisp::texture == 0 ? NULL : (RwTexture*)xSTFindAsset(tweak::wisp::texture);

        xParticleBatchSystem system;
        system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        system.rs.texture = wisp_texture;
        system.rs.src_blend = rwBLENDONE;
        system.rs.dst_blend = rwBLENDONE;
        system.rs.flags = ptank_pool::FLAG_ORDERED | ptank_pool::FLAG_BRIGHT;
        system.order_group = 'HOBO';
        system.order_index = 5;
        system.stride = sizeof(wisp_particle);
        system.update = update_wisp_particles;
        system.context = NULL;
        wisp_system_id = xPARTICLEBATCHADDSYSTEM(system);
    }

    void tune_textures()
    {
        S32 min_alpha = xFXHighDynamicRangeGetBackgroundGlow();
        if (tweak::brightness == last_brightness && min_alpha == last_background_glow) {
            return;
        }

        F32 base_alpha = (1.0f / 255.0f) * tweak::brightness;
        xFXHighDynamicRangeTunePalette(RwTextureGetRaster(face_texture), base_alpha);
        xFXHighDynamicRangeTunePalette(RwTextureGetRaster(floor_texture), base_alpha);
        if (wisp_texture)
            xFXHighDynamicRangeTunePalette(RwTextureGetRaster(wisp_texture), base_alpha);
        last_brightness = tweak::brightness;
        last_background_glow = min_alpha;
    }

    void emit_spawn_blast(const xVec3& center, F32)
    {
        zExplosion::emit(spawn_explosion_type, center);
    }

    inline void add_status_tweaks() {}
    inline void debug_update(F32) {}

}

namespace zFire {

    void scene_enter()
    {
        char buffer[128];
        sprintf(buffer, short_card_info.format, short_card_info.start_index);
        _enabled = xSTFindAsset(xStrHash(buffer)) != NULL;

        if (!_enabled) {
            return;
        }
        tweak::add_tweaks("FX|Fire|");
        add_status_tweaks();

        flames_size = 500;
        flames_used = 0;
        flames = (zFlame*)xMEMALLOC(flames_size * sizeof(zFlame), 0);

        anim_frame_time = 0.0f;
        anim_frame = 0;
        face_texture = (RwTexture*)xSTFindAsset(xStrHash(tall_card_info.format));
        floor_texture = (RwTexture*)xSTFindAsset(xStrHash(short_card_info.format));

        last_brightness = last_background_glow = -1;

        create_wisp_system();
    }

    void scene_exit()
    {
        if (_enabled)
            xTWEAK_REMOVE("FX|Fire");
    }

    void setup()
    {
        if (!_enabled)
            return;
        refresh_smoke_emitter();

        spawn_explosion_type = zExplosion::find_type(HASH_Spawn_Fire_Blast);
    }

    void reset()
    {
        if (_enabled)
            flames_used = 0;
    }

    void update(F32 dt)
    {
        if (!_enabled)
            return;
        debug_update(dt);

#if !IN_JUL19
        if (gCheats.flamingFeet) {
            static const property_set debug_props = { 0.0f, 0.0f };
            spawn_data sd = { 0x161, xEntGetFrame(ZPLAYER)->pos, { 0.0f, 1.0f, 0.0f }, tweak::flaming_feet::radius, tweak::flaming_feet::fuel, 0.0f, 0.0f, NULL, &debug_props };
            emit(sd);
        }
#endif

        anim_frame_time += tweak::card_frame_rate * dt;
        if (anim_frame_time >= 1.0f) {
            anim_frame++; anim_frame_time -= 1.0f;
            frame_changed = true;
        } else {
            frame_changed = false;
        }

        spread_heat(dt);
        update_flames(dt);
    }

    void pre_render()
    {
        im_flames_size = 0;
        if (!_enabled) return;
        tune_textures();

        S32 rs_flags = 0;
        if (tweak::brightness > xFXHighDynamicRangeGetBackgroundGlow())
            rs_flags |= ptank_pool::FLAG_BRIGHT;
#if IN_JUL19
        U8 min_glow = xFXHighDynamicRangeGetBackgroundGlow();
#else
        S32 min_glow = xFXHighDynamicRangeGetBackgroundGlow();
#endif

        ptank_pool__color_mat_uv2 face_pool;
        face_pool.rs.flags = rs_flags;
        face_pool.rs.src_blend = rwBLENDONE;
        face_pool.rs.dst_blend = rwBLENDONE;
        face_pool.rs.texture = face_texture;
        face_pool.order_group = 'HOBO';
        face_pool.order_index = 5;
        face_pool.reset();
        ptank_pool__color_mat_uv2 floor_pool;
        floor_pool.rs.flags = rs_flags;
        floor_pool.rs.src_blend = rwBLENDONE;
        floor_pool.rs.dst_blend = rwBLENDONE;
        floor_pool.rs.texture = floor_texture;
        floor_pool.order_group = 'HOBO';
        floor_pool.order_index = 5;
        floor_pool.reset();

        const xMat4x3& cam_mat = globals.cam->mat;
#if !IN_JUL19
        F32 Cx = cam_mat.pos.x, Cy = cam_mat.pos.y, Cz = cam_mat.pos.z;
#endif

        zFlame* flame = flames;
        zFlame* end_flame = flame + flames_used;
        while (flame != end_flame) {
#if IN_JUL19
            F32 effect_radius = 0.5f * flame->scale.y;
            xVec3 effect_center = { flame->mat.pos.x, flame->mat.pos.y + effect_radius, flame->mat.pos.z };
            F32 cx = effect_center.x - cam_mat.pos.x, cz = effect_center.z - cam_mat.pos.z;
            if (xsqr(cx) + xsqr(cz) < xsqr(effect_radius) * xsqr(tweak::clip_scale_radius) && im_flames_size < MAX_IM_FLAMES) {
                im_flames[im_flames_size] = flame;
                im_flames_size++;
            } else {
                xIF_SPHERE_VISIBLE(effect_center.m_RwV3d, effect_radius) {
                    face_pool.next();
                    if (!face_pool.valid()) {
                        break;
                    }

                    xColor color;
                    color.r = color.g = color.b = (U8)(255.99f * flame->alpha);
                    color.a = (U8)(tweak::brightness * flame->alpha + 0.5f);
                    if (color.a < min_glow)
                        color.a = min_glow;
                    *face_pool.color = color;
                    S32 uvindex = (flame->face_frame + anim_frame) & 31;
                    F32 u = 0.25f * (uvindex & 3U), v = 0.125f * (uvindex / 4);
                    face_pool.uv[0].x = u;
                    face_pool.uv[0].y = 1.0f / 1024.0f + v;
                    face_pool.uv[1].x = 0.25f + u;
                    face_pool.uv[1].y = 0.125f + v;

                    xMat4x3& face_mat = *face_pool.mat;
                    face_mat.at = flame->mat.pos;
                    face_mat.at -= cam_mat.pos;
                    face_mat.up.assign(0.0f, 1.0f, 0.0f);
                    face_mat.right.cross(flame->mat.up, face_mat.at);
                    face_mat.right.right_normalize();

                    floor_pool.next();
                    if (floor_pool.valid()) {
                        F32 floor_width = flame->scale.x * (tweak::flame_short_width / tweak::flame_tall_width);
                        F32 floor_height = (tweak::flame_short_height / tweak::flame_tall_width) * flame->scale.x;
                        *floor_pool.color = color;
                        uvindex = (flame->floor_frame + anim_frame) & 31;
                        u = 0.25f * (uvindex & 3U);
                        v = 0.125f * (uvindex / 4);
                        floor_pool.uv[0].x = u;
                        floor_pool.uv[0].y = 1.0f / 128.0f + v;
                        floor_pool.uv[1].x = 0.25f + u;
                        floor_pool.uv[1].y = 0.125f - 1.0f / 512.0f + v;
                        floor_pool.mat->at = face_mat.at;
                        floor_pool.mat->right = face_mat.right;
                        floor_pool.mat->up.cross(floor_pool.mat->at, floor_pool.mat->right);
                        floor_pool.mat->up.up_normalize();
                        floor_pool.mat->right *= floor_width;
                        floor_pool.mat->up *= floor_height;
                        floor_pool.mat->pos.x = flame->mat.pos.x + 0.5f * floor_pool.mat->up.x;
                        floor_pool.mat->pos.y = flame->mat.pos.y + 0.5f * floor_pool.mat->up.y;
                        floor_pool.mat->pos.z = flame->mat.pos.z + 0.5f * floor_pool.mat->up.z;

                        floor_pool.next();
                        if (floor_pool.valid()) {
                            *floor_pool.color = color;
                            floor_pool.uv[0].x = u;
                            floor_pool.uv[0].y = 1.0f / 128.0f + v;
                            floor_pool.uv[1].x = 0.25f + u;
                            floor_pool.uv[1].y = 0.125f - 1.0f / 512.0f + v;
                            floor_pool.mat->right = face_mat.right;
                            floor_pool.mat->at = flame->mat.up;
                            floor_pool.mat->up.cross(floor_pool.mat->at, floor_pool.mat->right);
                            floor_pool.mat->right *= floor_width;
                            floor_pool.mat->up *= floor_height;
                            floor_pool.mat->pos.x = flame->mat.pos.x + 0.5f * floor_pool.mat->up.x;
                            floor_pool.mat->pos.y = flame->mat.pos.y + 0.5f * floor_pool.mat->up.y;
                            floor_pool.mat->pos.z = flame->mat.pos.z + 0.5f * floor_pool.mat->up.z;
                        }
                    }

                    face_mat.right *= flame->scale.x;
                    face_mat.up *= flame->scale.y;
                    face_mat.pos.x = flame->mat.pos.x;
                    face_mat.pos.y = flame->mat.pos.y + 0.5f * flame->scale.y;
                    face_mat.pos.z = flame->mat.pos.z;
                }
            }
#else
            F32 Px = flame->mat.pos.x, Py = flame->mat.pos.y, Pz = flame->mat.pos.z;
            F32 PCx = Cx - Px, PCy = Cy - Py, PCz = Cz - Pz;
            F32 effect_radius = 0.5f * flame->scale.y;
            F32 xzdist2 = xsqr(PCx) + xsqr(PCz);
            F32 min_xzdist2 = xsqr(effect_radius) * xsqr(tweak::clip_scale_radius);
            static xTWEAKABLE bool always_render_im = false;
            xVec4 effect_loc = { Px, Py + effect_radius, Pz, effect_radius };
            if ((always_render_im || xzdist2 < min_xzdist2) && im_flames_size < MAX_IM_FLAMES) {
                im_flames[im_flames_size] = flame;
                im_flames_size++;
            } else {
                xIF_SPHERE_VISIBLE((RwV3d&)effect_loc, effect_loc.w) {
                    face_pool.next();
                    if (!face_pool.valid()) {
                        break;
                    }
                    S32 intensity = (S32)(255.99f * flame->alpha);
                    S32 alpha = (S32)(flame->alpha * tweak::brightness);
                    if (alpha < min_glow)
                        alpha = min_glow;
                    U32 color = alpha + (intensity << 8) + (intensity << 16) + (intensity << 24);
                    *(U32*)face_pool.color = color;
                    S32 uvindex = (flame->face_frame + anim_frame) & 31;
                    F32 u = 0.25f * (uvindex & 3U), v = 0.125f * (uvindex / 4);
                    face_pool.uv[0].assign(u, 1.0f / 1024.0f + v);
                    face_pool.uv[1].assign(0.25f + u, 0.125f + v);

                    F32 Ux = flame->mat.up.x, Uy = flame->mat.up.y, Uz = flame->mat.up.z;
                    F32 PCxUx = PCy * Uz - Uy * PCz;
                    F32 PCxUy = PCz * Ux - Uz * PCx;
                    F32 PCxUz = PCx * Uy - Ux * PCy;
                    F32 PCxUmag2 = xsqr(PCxUx) + xsqr(PCxUy) + xsqr(PCxUz);
                    F32 Rscale = PCxUmag2 < EPSILON ? 0.0f : xinvsqrt(PCxUmag2);
                    F32 Rx = PCxUx * Rscale, Ry = PCxUy * Rscale, Rz = PCxUz * Rscale;
                    F32 width = flame->scale.x, height = flame->scale.y;
                    F32 face_width = width * flame->face_flip;
                    face_pool.mat->up.assign(0.0f, height, 0.0f);
                    face_pool.mat->right.assign(Rx * face_width, Ry * face_width, Rz * face_width);
                    face_pool.mat->pos.assign(Px, Py + 0.5f * height, Pz);

                    floor_pool.next();
                    if (floor_pool.valid()) {
                        F32 floor_width = flame->floor_flip * width * (tweak::flame_short_width / tweak::flame_tall_width);
                        F32 floor_height = width * (tweak::flame_short_height / tweak::flame_tall_width);
                        *(U32*)floor_pool.color = color;
                        uvindex = (flame->floor_frame + anim_frame) & 31;
                        u = 0.25f * (uvindex & 3U);
                        v = 0.125f * (uvindex / 4);
                        floor_pool.uv[0].assign(u, 1.0f / 128.0f + v);
                        floor_pool.uv[1].assign(0.25f + u, 0.125f - 1.0f / 512.0f + v);
                        F32 PCxRx = Ry * PCz - PCy * Rz;
                        F32 PCxRy = Rz * PCx - PCz * Rx;
                        F32 PCxRz = Rx * PCy - PCx * Ry;
                        F32 PCxRmag2 = xsqr(PCxRx) + xsqr(PCxRy) + xsqr(PCxRz);
                        F32 Vscale = floor_height * (PCxRmag2 < EPSILON ? 0.0f : xinvsqrt(PCxRmag2));
                        F32 Vx = PCxRx * Vscale, Vy = PCxRy * Vscale, Vz = PCxRz * Vscale;
                        floor_pool.mat->right.assign(Rx * floor_width, Ry * floor_width, Rz * floor_width);
                        floor_pool.mat->up.assign(Vx, Vy, Vz);
                        floor_pool.mat->pos.assign(Px + 0.5f * Vx, Py + 0.5f * Vy,
                                                   Pz + 0.5f * Vz);

                        floor_pool.next();
                        if (floor_pool.valid()) {
                            *(U32*)floor_pool.color = color;
                            floor_pool.uv[0].assign(u, 1.0f / 128.0f + v);
                            floor_pool.uv[1].assign(0.25f + u, 0.125f - 1.0f / 512.0f + v);

                            F32 Wx = floor_height * (Uy * Rz - Ry * Uz);
                            F32 Wy = floor_height * (Uz * Rx - Rz * Ux);
                            F32 Wz = floor_height * (Ux * Ry - Rx * Uy);
                            floor_pool.mat->right.assign(Rx * floor_width, Ry * floor_width, Rz * floor_width);
                            floor_pool.mat->up.assign(Wx, Wy, Wz);
                            floor_pool.mat->pos.assign(Px + 0.5f * Wx, Py + 0.5f * Wy, Pz + 0.5f * Wz);
                        }
                    }
                }
            }
#endif

            flame++;
        }

        face_pool.flush();
        floor_pool.flush();
    }

#if IN_JUL19
    namespace {

        inline void set_vert(RwIm3DVertex& vert, F32 x, F32 y, F32 z, F32 u, F32 v, xColor color)
        {
            RwIm3DVertexSetPos(&vert, x, y, z);
            RwIm3DVertexSetU(&vert, u);
            RwIm3DVertexSetV(&vert, v);
            RwIm3DVertexSetRGBA(&vert, color.r, color.g, color.b, color.a);
        }

    }

    void render()
    {
        if (!_enabled)
            return;
        if (im_flames_size <= 0) {
            return;
        }

        S32 min_alpha = xFXHighDynamicRangeGetBackgroundGlow();
        xColor color = g_WHITE;
        if (tweak::brightness > min_alpha) {
            xFXHighDynamicRangeBrighten(true);
            color.a = tweak::brightness;
        }

        const xMat4x3& cam_mat = globals.cam->mat;
        RwIm3DVertex* begin_face_vert = gRenderBuffer.m_vertex;
        RwIm3DVertex* face_vert = begin_face_vert;
        RwIm3DVertex* begin_floor_vert = begin_face_vert + im_flames_size * 4;
        RwIm3DVertex* floor_vert = begin_floor_vert;
        zFlame** it = im_flames;
        zFlame** end = it + im_flames_size;
        for (; it != end; it++) {
            zFlame* flame = *it;
            S32 uvindex;
            F32 u0, v0, u1, v1;
            F32 s;
            F32 hrx, hry, hrz;
            F32 ux, uy, uz;
            const F32 px = flame->mat.pos.x, py = flame->mat.pos.y, pz = flame->mat.pos.z;
            xVec3 at = { flame->mat.pos.x - cam_mat.pos.x, flame->mat.pos.y - cam_mat.pos.y, flame->mat.pos.z - cam_mat.pos.z };
            xVec3 right;
            xVec3 up;
            right.cross(flame->mat.up, at);
            right.right_normalize();

            uvindex = (flame->face_frame + anim_frame) & 31;
            u0 = 0.25f * (uvindex & 3U);
            v0 = 0.125f * (uvindex / 4);
            u1 = 0.25f + u0;
            v1 = 0.125f + v0;
            v0 += 1.0f / 1024.0f;
            s = 0.5f * flame->scale.x;
            hrx = s * right.x;
            hry = s * right.y;
            hrz = s * right.z;
            uy = flame->scale.y;
            set_vert(*face_vert++, px + hrx, uy + (py + hry), pz + hrz, u0, v0, color);
            set_vert(*face_vert++, px + hrx, py + hry, pz + hrz, u0, v1, color);
            set_vert(*face_vert++, px - hrx, uy + (py - hry), pz - hrz, u1, v0, color);
            set_vert(*face_vert++, px - hrx, py - hry, pz - hrz, u1, v1, color);

            uvindex = (flame->floor_frame + anim_frame) & 31;
            u0 = 0.25f * (uvindex & 3U);
            v0 = 0.125f * (uvindex / 4);
            u1 = 0.25f + u0;
            v1 = 0.125f - 1.0f / 512.0f + v0;
            v0 += 1.0f / 128.0f;
            s = 0.5f * flame->scale.x * (tweak::flame_short_width / tweak::flame_tall_width);
            hrx = s * right.x;
            hry = s * right.y;
            hrz = s * right.z;
            s = (tweak::flame_short_height / tweak::flame_tall_width) * flame->scale.x;
            set_vert(*floor_vert++, px + hrx, py + hry, pz + hrz, u0, v1, color);
            set_vert(*floor_vert++, px - hrx, py - hry, pz - hrz, u1, v1, color);
            up.cross(at, right).up_normalize();
            ux = s * up.x;
            uy = s * up.y;
            uz = s * up.z;
            set_vert(*floor_vert++, ux + (px + hrx), uy + (py + hry), uz + (pz + hrz), u0, v0, color);
            set_vert(*floor_vert++, ux + (px - hrx), uy + (py - hry), uz + (pz - hrz), u1, v0, color);
            up.cross(flame->mat.up, right);
            ux = s * up.x;
            uy = s * up.y;
            uz = s * up.z;
            set_vert(*floor_vert++, ux + (px + hrx), uy + (py + hry), uz + (pz + hrz), u0, v0, color);
            set_vert(*floor_vert++, ux + (px - hrx), uy + (py - hry), uz + (pz - hrz), u1, v0, color);
        }

        RwImVertexIndex* begin_face_index = gRenderBuffer.m_index;
        RwImVertexIndex* begin_floor_index = begin_face_index + im_flames_size * 6;
        RwImVertexIndex* end_face_index = begin_face_index + im_flames_size * 6;
        RwImVertexIndex* face_index = begin_face_index;
        RwImVertexIndex* floor_index = end_face_index;
        S32 face_verts_used = 0, floor_verts_used = 0;
        while (face_index != end_face_index) {
            *face_index++ = face_verts_used;
            *face_index++ = face_verts_used + 1;
            *face_index++ = face_verts_used + 2;
            *face_index++ = face_verts_used + 1;
            *face_index++ = face_verts_used + 3;
            *face_index++ = face_verts_used + 2;
            *floor_index++ = floor_verts_used + 2;
            *floor_index++ = floor_verts_used;
            *floor_index++ = floor_verts_used + 3;
            *floor_index++ = floor_verts_used;
            *floor_index++ = floor_verts_used + 1;
            *floor_index++ = floor_verts_used + 3;
            *floor_index++ = floor_verts_used + 5;
            *floor_index++ = floor_verts_used + 1;
            *floor_index++ = floor_verts_used + 4;
            *floor_index++ = floor_verts_used;
            *floor_index++ = floor_verts_used + 1;
            *floor_index++ = floor_verts_used + 4;
            face_verts_used += 4;
            floor_verts_used += 6;
        }

        zRenderState(SDRS_FireCards);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)RwTextureGetRaster(face_texture));
        RwIm3DTransform(begin_face_vert, im_flames_size * 4, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
        RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, begin_face_index, im_flames_size * 6);
        RwIm3DEnd();
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)RwTextureGetRaster(floor_texture));
        RwIm3DTransform(begin_floor_vert, im_flames_size * 6, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
        RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, begin_floor_index, im_flames_size * 12);
        RwIm3DEnd();

        xFXHighDynamicRangeBrighten(false);
    }
#else
    void render()
    {
        if (!_enabled)
            return;
        if (im_flames_size <= 0) {
            return;
        }

        zRenderState(SDRS_FireCards);
        S32 min_alpha = xFXHighDynamicRangeGetBackgroundGlow();
        if (tweak::brightness > min_alpha) {
            xFXHighDynamicRangeBrighten(true);
            xFXHighDynamicRangeSetGlowClamp(min_alpha + 1);
        }

        const xMat4x3& cam_mat = globals.cam->mat;
        S32 face_verts = im_flames_size * 6;
        S32 floor_verts = (im_flames_size - 1) * 8 + 6;
        xIMLockContext face_lock;
        xIMLock(face_lock, XIM_TRILIST, face_verts);

        xIMLockContext floor_lock;
        xIMLock(floor_lock, XIM_TRISTRIP, floor_verts);

        xVec3* face_pos = face_lock.pos, *floor_pos = floor_lock.pos;
        xVec2* face_uv = face_lock.uv;
        xVec2* floor_uv = floor_lock.uv;
        U32* face_color = (U32*)face_lock.color;
        U32* floor_color = (U32*)floor_lock.color;
        F32 Cx = cam_mat.pos.x, Cy = cam_mat.pos.y, Cz = cam_mat.pos.z;
        S32 i = 0;
        while (true) {
            zFlame* flame = im_flames[i];
            F32 s, Ex, Ey, Ez;
            F32 Px = flame->mat.pos.x, Py = flame->mat.pos.y, Pz = flame->mat.pos.z;
            F32 CPx = Px - Cx, CPy = Py - Cy, CPz = Pz - Cz;

            F32 Ux = flame->mat.up.x, Uy = flame->mat.up.y, Uz = flame->mat.up.z;
            F32 UxCPx = Uy * CPz - CPy * Uz;
            F32 UxCPy = Uz * CPx - CPz * Ux;
            F32 UxCPz = Ux * CPy - CPx * Uy;
            F32 UxCPmag2 = xsqr(UxCPx) + xsqr(UxCPy) + xsqr(UxCPz);
            F32 Rscale = UxCPmag2 < EPSILON ? 0.0f : xinvsqrt(UxCPmag2);
            F32 Rx = Rscale * UxCPx, Ry = Rscale * UxCPy, Rz = Rscale * UxCPz;
            s = 0.5f * flame->scale.x * flame->face_flip;
            F32 h = flame->scale.y;
            Ex = s * Rx;
            Ey = s * Ry;
            Ez = s * Rz;
            face_pos->assign(Px + Ex, h + (Py + Ey), Pz + Ez); face_pos++;
            face_pos->assign(Px + Ex, Py + Ey, Pz + Ez); face_pos++;
            face_pos->assign(Px - Ex, h + (Py - Ey), Pz - Ez); face_pos++;
            face_pos->assign(Px + Ex, Py + Ey, Pz + Ez); face_pos++;
            face_pos->assign(Px - Ex, Py - Ey, Pz - Ez); face_pos++;
            face_pos->assign(Px - Ex, h + (Py - Ey), Pz - Ez);
            face_pos++;
            F32 Vx, Vy, Vz, Vscale;
            s = flame->scale.x * (0.5f * tweak::flame_short_width / tweak::flame_tall_width);

            F32 Escale = s * flame->floor_flip;
            Ex = Escale * Rx;
            Ey = Escale * Ry;
            Ez = Escale * Rz;
            Vx = CPy * Rz - Ry * CPz;
            Vy = CPz * Rx - Rz * CPx;
            Vz = CPx * Ry - Rx * CPy;
            Vscale = xsqr(Vx) + xsqr(Vy) + xsqr(Vz);

            Vscale = s * (Vscale < EPSILON ? 0.0f : xinvsqrt(Vscale));
            Vx *= Vscale;
            Vy *= Vscale;
            Vz *= Vscale;
            if (i != 0) {
                floor_pos->assign(Px + Ex + Vx, Py + Ey + Vy, Pz + Ez + Vz); floor_pos++;
            }

            floor_pos->assign(Px + Ex + Vx, Py + Ey + Vy, Pz + Ez + Vz); floor_pos++;
            floor_pos->assign(Px - Ex + Vx, Py - Ey + Vy, Pz - Ez + Vz); floor_pos++;
            floor_pos->assign(Px + Ex, Py + Ey, Pz + Ez); floor_pos++;

            Vx = Uy * Rz - Ry * Uz;
            Vy = Uz * Rx - Rz * Ux;
            Vz = Ux * Ry - Rx * Uy;
            Vscale = xsqr(Vx) + xsqr(Vy) + xsqr(Vz);
            s = flame->scale.x * (tweak::flame_short_height / tweak::flame_tall_width);

            Vscale = s * (Vscale < EPSILON ? 0.0f : xinvsqrt(Vscale));
            Vx *= Vscale;
            Vy *= Vscale;
            Vz *= Vscale;
            floor_pos->assign(Px - Ex, Py - Ey, Pz - Ez);
            floor_pos++;
            floor_pos->assign(Px + Ex + Vx, Py + Ey + Vy, Pz + Ez + Vz); floor_pos++;
            floor_pos->assign(Px - Ex + Vx, Py - Ey + Vy, Pz - Ez + Vz); floor_pos++;

            i++;
            if (i >= im_flames_size) {
                break;
            }

            floor_pos->assign(Px - Ex + Vx, Py - Ey + Vy, Pz - Ez + Vz); floor_pos++;
        }

        i = 0;
        while (true) {
            zFlame* flame = im_flames[i];

            S32 uvindex = (flame->face_frame + anim_frame) & 31;
            F32 u0 = 0.25f * (uvindex & 3U), v0 = 0.125f * (uvindex / 4);
            F32 u1 = 0.25f + u0, v1 = 0.125f + v0;
            v0 += 1.0f / 1024.0f;

            face_uv->assign(u0, v0); face_uv++;
            face_uv->assign(u0, v1); face_uv++;
            face_uv->assign(u1, v0); face_uv++;
            face_uv->assign(u0, v1); face_uv++;
            face_uv->assign(u1, v1); face_uv++;
            face_uv->assign(u1, v0);
            face_uv++;

            if (i != 0)
                floor_uv++;

            uvindex = (flame->floor_frame + anim_frame) & 31;
            u0 = 0.25f * (uvindex & 3U);
            v0 = 0.125f * (uvindex / 4);
            u1 = 0.25f + u0;
            v1 = 0.125f - 1.0f / 512.0f + v0;
            v0 += 1.0f / 128.0f;
            floor_uv->assign(u0, v0); floor_uv++;
            floor_uv->assign(u1, v0); floor_uv++;
            floor_uv->assign(u0, v1); floor_uv++;
            floor_uv->assign(u1, v1);
            floor_uv++;
            floor_uv->assign(u0, v0); floor_uv++;
            floor_uv->assign(u1, v0); floor_uv++;

            i++;
            if (i >= im_flames_size) {
                break;
            }

            floor_uv++;
        }

        i = 0;
        while (true) {
            zFlame* flame = im_flames[i];
            S32 intensity = (S32)(255.99f * flame->alpha);
            S32 alpha = (S32)(flame->alpha * tweak::brightness);
            if (alpha < min_alpha)
                alpha = min_alpha;
            U32 color = alpha + (intensity << 8) + (intensity << 16) + (intensity << 24);
            *face_color = color; face_color++;
            *face_color = color; face_color++;
            *face_color = color; face_color++;
            *face_color = color; face_color++;
            *face_color = color; face_color++;
            *face_color = color;
            face_color++;

            if (i != 0)
                floor_color++;

            *floor_color = color; floor_color++;
            *floor_color = color; floor_color++;
            *floor_color = color; floor_color++;
            *floor_color = color;
            floor_color++;
            *floor_color = color; floor_color++;
            *floor_color = color; floor_color++;

            i++;
            if (i >= im_flames_size) {
                break;
            }

            floor_color++;
        }

        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)RwTextureGetRaster(face_texture));
        xIMRender(face_lock, NULL);
        xIMUnlock(face_lock);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)RwTextureGetRaster(floor_texture));
        xIMRender(floor_lock, NULL);
        xIMUnlock(floor_lock);

        if (tweak::brightness > min_alpha) {
            xFXHighDynamicRangeBrighten(false);
            xFXHighDynamicRangeResetGlowClamp();
        }
    }
#endif

#if !IN_JUL19
    namespace {

        struct cb_sss
        {
            xSweptSphere& sws;
            xRay3& ray;

            cb_sss(xSweptSphere& sws, xRay3& ray) : sws(sws), ray(ray) {}
            bool operator()(xEnt& ent)
            {
                if (!xEntIsVisible(&ent)) {
                    return true;
                }
                S32 type = ent.baseType;
                if (type == eBaseTypeStatic) {
                    if (((zEntSimpleObj&)ent).destructible) {
                        return true;
                    }
                } else if (type == eBaseTypePlatform) {
                    if (((zPlatform&)ent).destructible) {
                        return true;
                    }
                } else {
                    return true;
                }
                if (ent.moreFlags & k_MORE_FLAGS_HITTABLE) {
                    return true;
                }
                xSweptSphereToEnt(&sws, &ent, &ray);
                return true;
            }
        };

        struct cb_ss
        {
            xSweptSphere& sws;
            xRay3& ray;
            cb_ss(xSweptSphere& sws, xRay3& ray) : sws(sws), ray(ray) {}
            bool operator()(xEnt& ent)
            {
                if (!xEntIsVisible(&ent)) {
                    return true;
                }
                S32 type = ent.baseType;
                if (type != eBaseTypeStatic && type != eBaseTypePlatform)
                    return true;
                xSweptSphereToEnt(&sws, &ent, &ray);
                return true;
            }
        };

        bool collide_swept_sphere_statics(xSweptSphere& sws, bool check_destructibles)
        {
            xScene* scene = globals.sceneCur;
            xSweptSphereToEnv(&sws, scene->env);

            xBound bound;
            bound.type = k_XBOUNDTYPE_BOX;
            bound.box.box = sws.box;
            bound.qcd = sws.qcd;
            xVec3Add(&bound.box.center, &sws.box.lower, &sws.box.upper); xVec3SMul(&bound.box.center, &bound.box.center, 0.5f);

            xRay3 ray;
            ray.origin = sws.start;
            ray.dir = sws.dir;
            ray.min_t = 0.0f;
            ray.max_t = sws.curdist;
            ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

            if (check_destructibles) {
                cb_ss cb(sws, ray);
                xGridCheckBound(colls_grid, bound, bound.qcd, cb);
                xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
            } else {
                cb_sss cb(sws, ray);
                xGridCheckBound(colls_grid, bound, bound.qcd, cb);
                xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
            }

            return sws.curdist < sws.dist;
        }

    }
#endif

#if IN_JUL19
    handle emit(const spawn_data& params)
#else
    handle emit(const spawn_data& params, bool* success)
#endif
    {
        handle h;
        h.invalidate();

#if !IN_JUL19
        if (success) {
            *success = false;
        }
#endif

        if (!_enabled) return h;

        spawn_data d = params;

#if !IN_JUL19
        if ((d.flags & 0x402) == 0x400) {
            F32 overlap_radius = d.radius * tweak::overlap_max;
            if (d.flags & 0x40) {
                zFlame* nearbies[6];
                S32 nearbies_size = find_in_circle(nearbies, 6, d.loc.x, d.loc.z, overlap_radius);

                if (nearbies_size > 0) {
                    zFlame** nearby = nearbies, **end_nearby = nearby + nearbies_size;
                    for (; nearby != end_nearby; nearby++)
                        (*nearby)->refuel(d.fuel, d.flags);
                    return h;
                }
            } else {
                zFlame* nearby;
                if (find_in_circle(&nearby, 1, d.loc.x, d.loc.z, overlap_radius)) {
                    return h;
                }
            }
        }
#endif

        if (d.flags & 0x1) {
            xVec3 start = d.loc;
            start.y += d.radius;
            xVec3 end = start;
            end.y -= tweak::ground_dist_max;
            xSweptSphere sws;
            xSweptSpherePrepare(&sws, &start, &end, d.radius);
#if IN_JUL19
            xSweptSphereToNonMoving(&sws, globals.sceneCur, NULL, 0x10, 0);
#else
            collide_swept_sphere_statics(sws, params.flags & 0x100);
#endif
            if (sws.curdist >= sws.dist)
                return h;
            xSweptSphereGetResults(&sws);
            d.loc = sws.worldContact;
            d.loc.y += tweak::ground_dist_bias;
            d.up = sws.worldNormal;
            if (d.up.y < tweak::ground_max_tilt) {
                d.up.y = tweak::ground_max_tilt;
                F32 iy2 = 1.0f - xsqr(tweak::ground_max_tilt);
                F32 ixz = xsqrt(iy2 / (xsqr(d.up.x) + xsqr(d.up.z)));
                d.up.x *= ixz;
                d.up.z *= ixz;
            }
        }
#if IN_JUL19
        if (!(d.flags & 0x2)) {
#else
        if (!(d.flags & 0x402)) {
#endif
            F32 overlap_radius = d.radius * tweak::overlap_max;
            if (d.flags & 0x40) {
                zFlame* nearbies[6];
                S32 nearbies_size = find_in_sphere(nearbies, 6, d.loc, overlap_radius);

                if (nearbies_size > 0) {
                    zFlame** nearby = nearbies, **end_nearby = nearby + nearbies_size;
                    for (; nearby != end_nearby; nearby++)
                        (*nearby)->refuel(d.fuel, d.flags);
                    return h;
                }
            } else {
                zFlame* nearby;
                if (find_in_sphere(&nearby, 1, d.loc, overlap_radius)) {
                    return h;
                }
            }
        }

        if (xTransient::space_tree.full()) {
            return h;
        }
        zFlame* flame = alloc_flame();
        if (!flame) return h;

        if (!flame->create(d)) {
            free_flame(*flame);
            return h;
        }

#if !IN_JUL19
        if (d.flags & 0x200) {
            if (flame->props && flame->props->sound_group) {
                flame->sound = xSndMgrPlay(flame->props->sound_group, 0, &d.loc);
            } else {
                flame->sound = XSNDMGR_INVALID_SND_HANDLE;
            }
        }
#endif

        flame->refresh_nearby();

        xSpacePartitionTree2D::entry_data* node = xTransient::space_tree.insert(flame, k_ZTRANSIENT_TYPE_FLAME, flame->mat.pos.x, flame->mat.pos.z, flame->radius);
        flame->h.node = node;

        if (d.flags & 0x20) {
            emit_spawn_blast(flame->mat.pos, flame->radius);
        }

#if !IN_JUL19
        if (success) {
            *success = true;
        }
#endif

        return (d.flags & 0xc) ? flame->h : h;
    }

    void emit_sphere(const spawn_data& params, const xVec3& center, F32 radius)
    {
        if (!_enabled) {
            return;
        }
        spawn_data d = params;

        F32 maxr = d.radius * tweak::overlap_normal;
        F32 minr = d.radius * (0.5f * tweak::overlap_max + 0.5f);
        if (maxr < minr) maxr = minr;
        S32 min_fit = (S32)(radius / maxr);
        S32 max_fit = (S32)(radius / minr);
        if (max_fit <= 0) {
            return;
        }
        S32 fit = min_fit;
        F32 r = maxr;
        F32 totalr = fit * r;
        if (max_fit > fit && totalr < radius) {
            fit++;
            totalr = radius;
            r = totalr / fit;
        }
        F32 start_theta = 2.0f * M_PI * xurand();

        xVec3 origin = center;
        if (fit % 2 == 0) {
            origin.x += r * isin(start_theta);
            origin.z += r * icos(start_theta);
        }

        S32 max_ring = fit / 2 + 1;
        F32 max_dist = 0.01f + (radius - r), max_dist2 = xsqr(max_dist);
        const F32 rr = 2.0f * r * tweak::rand_offset;
        F32 diam = 0.0f;
        S32 ring = 0;
        S32 total = 1;
        while (ring < max_ring) {
            S32 amount = 0;
            F32 theta = start_theta;
            while (amount < total) {
                xVec3 v = { origin.x + diam * isin(theta), origin.y, origin.z + diam * icos(theta) };
                theta += M_PI / 3.0f;
                xVec3 endv = { origin.x + diam * isin(theta), origin.y, origin.z + diam * icos(theta) };

                xVec3 dv;
                if (ring > 0) {
                    dv = (endv - v) / ring;
                }

                S32 i = 0;
                while (true) {
                    xVec3 voff = { v.x - center.x, v.y - center.y, v.z - center.z };
                    if (voff.length2() <= max_dist2) {
                        d.loc = v;
                        d.loc.x += rr * (xurand() - 0.5f);
                        d.loc.z += rr * (xurand() - 0.5f);
                        emit(d);
                    }

                    i++; amount++;
                    if (i >= ring) break;
                    v += dv;
                }
            }

            ring++;
            total = ring * 6;
            diam += 2.0f * r;
        }
    }

    void destroy(handle h)
    {
        if (!_enabled)
            return;
        zFlame& flame = *h;
        xTransient::space_tree.erase(h.node);
        flame.destroy();
        free_flame(flame);
    }

    U32 find_in_sphere(zFlame** found, U32 max_found, const xVec3& loc, F32 r)
    {
        if (!max_found) return 0;
#if IN_JUL19
        U32 total = 0;
        cb_flame_sphere_check cb(found, max_found, loc, r, total);
#else
        cb_flame_sphere_check cb(found, max_found, loc, r);
#endif
        xTransient::space_tree.intersect_circle(loc.x, loc.z, r, cb);
#if IN_JUL19
        return total;
#else
        return cb.total;
#endif
    }

#if !IN_JUL19
    U32 find_in_circle(zFlame** found, U32 max_found, F32 x, F32 z, F32 r)
    {
        if (!max_found) return 0;
        cb_flame_circle_check cb(found, max_found, x, z, r);
        xTransient::space_tree.intersect_circle(x, z, r, cb);
        return cb.total;
    }
#endif

}

#if !IN_JUL19
F32 zFlame::get_damage() const
{
    if (flags & 0x800) {
        F32 end_heat = heat + heat_nearby;
        if (end_heat < tweak::hot)
            return 0.0f;
    }
    return props->damage;
}
#endif

void zFlame::refuel(F32 fuel, S32 flags)
{
    if (this->flags & 0x8)
        return;
    if (this->fuel > fuel)
        return;

#if IN_JUL19
    this->flags &= ~0x100;
#else
    this->flags &= ~0x800;
#endif
    if (flags & 0x20) {
        F32 dfuel = fuel - this->fuel;
        if (dfuel >= tweak::reblast_delay)
            emit_spawn_blast(mat.pos, radius);
    }
    this->fuel = fuel;
}

void zFlame::update(F32 dt, F32 heat_decay)
{
    F32 add_heat = heat_nearby;
    heat_nearby = 0.0f;

    if (!(flags & 0x8)) {
        fuel -= dt;
        if (fuel <= 0.0f) {
            fuel = 0.0f;
#if IN_JUL19
            flags |= 0x100;
#else
            flags |= 0x800;
#endif
        }
    }

#if IN_JUL19
    if (flags & 0x100) {
#else
    if (flags & 0x800) {
#endif
        F32 dh = dt * tweak::heat_rate_death;
        heat_nearby -= dh;
        if (heat_nearby <= 0.0f) {
            heat += heat_nearby;
            heat_nearby = 0.0f;
            if (heat <= 0.0f)
                heat = 0.0f;
        }
        return;
    }

    if (heat < tweak::heat_growth_max) {
        F32 dh = dt * tweak::heat_rate_growth;
        if (heat + dh > tweak::heat_growth_max)
            dh = tweak::heat_growth_max - heat;
        add_heat += dh;
    }

    heat += absorb_heat(add_heat);

    if (heat > tweak::heat_growth_max) {
        F32 dh = dt * -tweak::heat_rate_decay + (heat_decay - 1.0f) * heat;
        heat += dh;
        if (heat < tweak::heat_growth_max) {
            heat = tweak::heat_growth_max;
        }
    }
    if (heat > 1.0f)
        heat = 1.0f;
}

void zFlame::update_effects(F32 dt)
{
    F32 end_heat = heat + heat_nearby;
    F32 dh = 0.0f;
    F32 diff = end_heat - effects_heat;
    if (diff < 0.0f) {
        dh = dt * -tweak::blend_rate_down;
        if (dh <= diff) {
            dh = diff;
            effects_heat = end_heat;
        } else {
            effects_heat += dh;
        }
    }
    else if (diff > 0.0f) {
        dh = dt * tweak::blend_rate_up;
        if (dh >= diff) {
            dh = diff;
            effects_heat = end_heat;
        } else {
            effects_heat += dh;
        }
    }

    if (diff != 0.0f)
    if (warp) {
        xVec3 warp_loc = { mat.pos.x, mat.pos.y + radius, mat.pos.z };
        F32 warp_intensity = effects_heat * tweak::warp::intensity;
        xScreenWarp::modify(warp, warp_loc, 2.0f * radius, 1.0f, xScreenWarp::TYPE_HEAT_SHIMMER,
                            warp_intensity, tweak::warp::freq, xScreenWarp::FLAG_INFINITE);
    }

#if IN_JUL19
    if (end_heat < tweak::shrink_heat)
        alpha = end_heat / tweak::shrink_heat;
#else
    alpha = end_heat * (tweak::alpha / tweak::shrink_heat);
    if (alpha > tweak::alpha) {
        alpha = tweak::alpha;
    }
#endif

    emit_smoke(dh, dt);
}

bool zFlame::create(const zFire::spawn_data& info)
{
    mat.pos = info.loc;
    mat.up = info.up;

    flags = info.flags & 0xFF;
    radius = info.radius;
    fuel = info.fuel;
    heat = info.heat;
    heat_absorb = info.heat_absorb;
    effects_heat = info.heat;
#if !IN_JUL19
    alpha = 1.0f;
#endif
    heat_nearby = 0.0f;
    props = info.props;

#if IN_JUL19
    smoke_emitted = xurand();
#else
    U32 rval = xrand_RandomInt32();
    face_flip = 1 - (rval & 2);
    floor_flip = 1 - ((rval >> 1) & 2);
    smoke_emitted = (1.0f / 0xFFFF0000) * (rval & 0xFFFF0000);
#endif

    if (info.flags & 0x80) {
        warp = NULL;
    } else {
        xVec3 warp_loc = { mat.pos.x, mat.pos.y + radius, mat.pos.z };
        F32 warp_intensity = effects_heat * tweak::warp::intensity;
        warp = xScreenWarp::emit(warp_loc, 2.0f * radius, 1.0f, xScreenWarp::TYPE_HEAT_SHIMMER,
                                 warp_intensity, tweak::warp::freq, xScreenWarp::FLAG_INFINITE);
    }

    nearby_size = 0;
    apply_heat_scale(*this);

    face_frame = xrand_RandomInt32() & 31;
    floor_frame = xrand_RandomInt32() & 31;
    return true;
}

void zFlame::destroy()
{
#if !IN_JUL19
    if (sound != XSNDMGR_INVALID_SND_HANDLE) {
        xSndMgrStop(sound);
    }
#endif

    if (warp)
        xScreenWarp::remove(warp);
    unlink_nearby();
}

F32 zFlame::absorb_heat(F32 dh)
{
    if (dh >= heat_absorb) {
        dh -= heat_absorb;
        heat_absorb = 0.0f;
        return dh;
    }

    heat_absorb -= dh;
    return 0.0f;
}

void zFlame::emit_smoke(F32 dheat, F32 dt)
{
    if (!smoke_emitter) {
        return;
    }
    F32 rate = tweak::smoke::rate_scale_heat * (1.0f - effects_heat) + -tweak::smoke::rate_scale_dheat * dheat;
    if (rate <= 0.0f)
        return;
    if (rate > tweak::smoke::rate_max)
        rate = tweak::smoke::rate_max;
    smoke_emitted += rate * dt;

    S32 emit = (S32)smoke_emitted;
    if (emit <= 0)
        return;
    smoke_emitted -= emit;

#if IN_JUL19
    zSmokeSphereVolume volume;
    smoke_emitter->prepare_volume(volume);
    volume.center = mat.pos;
    volume.radius = tweak::smoke::emit_width * scale.x;
    volume.size_min *= scale.x;
    volume.size_max *= scale.x;
    zSmokeEmitSphere(smoke_emitter->system_id, volume, emit);
#else
    xVec3* buffer = (xVec3*)xMEMPUSHTEMP(emit * (2 * sizeof(xVec3)));

    xVec3* loc = buffer;
    xVec3* vel = buffer + emit;
    F32 cx = mat.pos.x, cy = mat.pos.y, cz = mat.pos.z;
    F32 x_min = cx + scale.x * (-0.5f * tweak::smoke::emit_width);
    F32 y_min = cy + scale.x * tweak::smoke::y_min;
    F32 z_min = cz + scale.x * (-0.5f * tweak::smoke::emit_width);
    F32 xz_range = scale.x * ((1.0f / 4294967296.0f) * tweak::smoke::emit_width);
    F32 y_range = scale.x * ((1.0f / 4294967296.0f) * (tweak::smoke::y_max - tweak::smoke::y_min));
    F32 vel_min = tweak::smoke::vel_min * scale.x;
    F32 vel_range = (1.0f / 4294967296.0f) * (tweak::smoke::vel_max * scale.x - vel_min);
    for (S32 i = 0; i < emit; i++) {
        loc[i].x = x_min + xz_range * xrand_RandomInt32();
        loc[i].y = y_min + y_range * xrand_RandomInt32();
        loc[i].z = z_min + xz_range * xrand_RandomInt32();
        vel[i].assign(0.0f, vel_min + vel_range * xrand_RandomInt32(), 0.0f);
    }

    F32 size_min = tweak::smoke::size_min * scale.x;
    F32 size_max = tweak::smoke::size_max * scale.x;
    zParticleCustomEmitFireSmoke(loc, vel, emit, tweak::smoke::life_min,
                                 tweak::smoke::life_max - tweak::smoke::life_min, size_min, size_max - size_min, dt);
    xMEMPOPTEMP(buffer);
#endif
}

namespace {

    struct flame_distance_pair
    {
        F32 dist;
        zFlame* flame;
    };

}

void zFlame::unlink_nearby()
{
    zFlame** n = nearby, **endn = n + nearby_size;
    for (; n != endn; n++) {
        zFlame& nf = **n;

        zFlame** m = nf.nearby;
        for (; *m != this; m++) {
        }

        nf.nearby_size--;
        *m = nf.nearby[nf.nearby_size];
    }
    nearby_size = 0;
}

void zFlame::relink_nearby(zFlame* old_addr)
{
    zFlame** n = nearby, **endn = n + nearby_size;
    for (; n != endn; n++) {
        zFlame& bro = **n;
        zFlame** m = bro.nearby;
        for (; *m != old_addr; m++) {
        }
        *m = this;
    }
}

void zFlame::refresh_nearby()
{
    unlink_nearby();

    zFlame* found[16];
    S32 found_size = zFire::find_in_sphere(found, 16, mat.pos, radius * tweak::heat_spread_radius);
    zFlame** n, **endn;

    if (found_size > MAX_NEARBY) {
        flame_distance_pair pairs[16];
        flame_distance_pair* p = pairs;
        for (n = found, endn = n + found_size; n != endn; n++) {
            zFlame& bro = **n;
            if (bro.nearby_size >= MAX_NEARBY)
                continue;
            F32 dx = mat.pos.x - bro.mat.pos.x;
            F32 dy = mat.pos.y - bro.mat.pos.y;
            F32 dz = mat.pos.z - bro.mat.pos.z;
            p->flame = &bro;
            p->dist = xsqrt(xsqr(dx) + xsqr(dy) + xsqr(dz)) - bro.radius;
            p++;
        }

        found_size = p - pairs;
        if (found_size >= MAX_NEARBY) {
            isort_float(pairs, found_size, sizeof(flame_distance_pair), 0);
            found_size = MAX_NEARBY;
        }
        for (n = found, endn = n + found_size, p = pairs; n != endn; n++, p++)
            *n = p->flame;
    }

    for (n = found, endn = n + found_size; n != endn; n++) {
        zFlame& bro = **n;
        if (bro.nearby_size >= MAX_NEARBY)
            continue;
        nearby[nearby_size] = &bro;
        nearby_size++;
        bro.nearby[bro.nearby_size] = this;
        bro.nearby_size++;
    }
}
