#include "xCommon.h"
#include "zExplosion.h"

#include "iFile.h"
#include "xCam.h"
#include "xDecal.h"
#include "xFXHighDynamicRange.h"
#include "xIni.h"
#include "xMath.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xScreenWarp.h"
#include "xScrFx.h"
#include "xSndMgr.h"
#include "xSpacePartitionTree.h"
#include "xString.h"
#include "xTransient.h"
#include "xutil.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zReactiveAnimation.h"
#include "zTransient.h"

#include <stdlib.h>
#include <string.h>

namespace {
    const char ini_filename[] = "EXPLODE.INI";

    namespace tweak {
        namespace debug {
            xTWEAKABLE bool render_fire = true;
            xTWEAKABLE bool render_smoke_backface = true;
            xTWEAKABLE bool render_smoke_frontface = true;
            xTWEAKABLE bool render_streaks = true;
            xTWEAKABLE bool render_sparks = true;
            xTWEAKABLE bool invert_front_back = false;
        }
    }

    enum
    {
        MAX_MOTES = 511,
        MAX_STREAKS = 128,
        MAX_STREAK_EMITTERS = 16,
        MAX_SPARKS = 128,
        MAX_SPARK_EMITTERS = 16,
        MAX_EXPLOSIONS = 32
    };

    enum
    {
        DECAL_TYPE_NONE,
        DECAL_TYPE_IMPACT,
        DECAL_TYPE_BURN,
        DECAL_TYPE_PLASMA,
        MAX_DECAL_TYPE
    };

    // UNUSED: needed to match (speculative code)
    const char* decal_type_labels[MAX_DECAL_TYPE] = { "None", "Impact", "Burn", "Plasma" };
    const U32 decal_type_ids[MAX_DECAL_TYPE] = { HASH_None, HASH_Impact, HASH_Burn, HASH_Plasma };
    const S32 decal_blend_mode[MAX_DECAL_TYPE - 1] = {
        xDecal::BLEND_MODE_AVERAGE,
        xDecal::BLEND_MODE_AVERAGE,
        xDecal::BLEND_MODE_BRIGHT
    };
    const S32 decal_flags[MAX_DECAL_TYPE - 1] = {
        xDecal::emit_context::FLAG_ANIM_COLOR,
        xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV,
        xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV
    };

    const xDecal::curve_node decal_anim_impact[3] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } }
    };
    const xDecal::curve_node decal_anim_burn[7] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f } },
        { 0.05f, { 1.0f, 1.0f, 0.6f, 1.0f, 1.0f, 1.0f } },
        { 0.15f, { 0.8f, 0.6f, 0.2f, 1.0f, 1.0f, 1.0f } },
        { 0.3f, { 0.6f, 0.2f, 0.0f, 1.0f, 1.0f, 1.0f } },
        { 0.45f, { 0.2f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f } },
        { 0.65f, { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f } }
    };
    const xDecal::curve_node decal_anim_plasma[3] = {
        { 0.0f, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } },
        { 0.05f, { 1.0f, 1.0f, 1.0f, 1.0f, 0.5f, 0.5f } },
        { 1.0f, { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f } }
    };
    xResponseCurve decal_curve[MAX_DECAL_TYPE - 1];

    struct anim_data
    {
        F32 alpha;
        F32 scale;
        F32 heat;
        F32 rise;
        F32 glow;
    };

    struct mote
    {
        U8 type;
        U8 material_index;
        U8 pad1;
        U8 pad2;
        xVec3 loc;
        xVec3 dir;
        F32 age;
        F32 age_rate;
        F32 scale;
        F32 vel;
        anim_data anim;
    };

    mote* motes;
    S32 motes_used;

    struct ordered_mote
    {
        xVec3 loc;
        F32 scale_fire;
        U32 sort_key;
        F32 scale_smoke;
        U8 type;
        U8 material_index;
        U8 alpha_fire;
        U8 alpha_smoke;
        U8 dirsign;
        U8 glow;
        U8 pad1;
        U8 pad2;
    };

    struct streak_particle
    {
        xVec3 loc;
        F32 width;
        xVec3 vel;
        F32 length;
        U8 group_index;
        U8 pad1;
        U8 pad2;
        U8 pad3;
        F32 life;
        F32 alpha;
        F32 alpha_vel;
        F32 length_vel;
        F32 length_max;
        F32 gravity;
        U32 pad4;
    };

    streak_particle* streaks;
    S32 streaks_used;

    struct streak_emitter
    {
        S32 type;
        xVec3 loc;
        F32 emitted;
        F32 life;
        F32 delay;
    };

    streak_emitter* streak_emitters;
    S32 streak_emitters_used;

    struct streak_group
    {
        RwTexture* texture;
        U16 start;
        U16 size;
    };

    streak_group* streak_groups;
    S32 streak_groups_used;

    struct spark_particle
    {
        xVec3 loc;
        F32 scale;
        xVec3 vel;
        F32 life;
        U8 group_index;
        U8 pad1;
        U8 pad2;
        U8 pad3;
        F32 alpha;
        F32 alpha_vel;
        F32 gravity;
    };

    spark_particle* sparks;
    S32 sparks_used;

    struct spark_emitter
    {
        S32 type;
        xVec3 loc;
        F32 emitted;
        F32 life;
        F32 delay;
    };

    spark_emitter* spark_emitters;
    S32 spark_emitters_used;

    struct spark_group
    {
        RwTexture* texture;
        U16 start;
        U16 size;
    };

    spark_group* spark_groups;
    S32 spark_groups_used;

    struct curve_node
    {
        F32 t;
        anim_data anim;
    };

    struct glare_config
    {
        F32 life;
        F32 scale;
        xColor color;
    };

    struct streak_config
    {
        F32 life;
        F32 rate;
        F32 emit_delay;
        F32 emit_time;
        F32 width;
        F32 length;
        F32 vel;
        F32 radius;
        F32 gravity;
        F32 alpha;
    };

    struct spark_config
    {
        F32 life;
        F32 rate;
        F32 emit_delay;
        F32 emit_time;
        F32 scale;
        F32 vel_min;
        F32 vel_max;
        F32 radius;
        F32 gravity;
        F32 alpha;
    };

    struct shake_config
    {
        F32 time;
        F32 mag;
        F32 cycle;
        F32 rot_mag;
        F32 radius;
    };

    struct presence_config
    {
        U32 hurt_whom;
        F32 delay;
        F32 life;
        F32 knockback;
        F32 radius_begin;
        F32 radius_end;
        F32 damage_player;
        F32 damage_npc;
        F32 damage_other;
    };

    struct decal_config
    {
        S32 type;
        F32 radius;
        F32 life;
        F32 width;
        F32 max_dist;
    };

    struct ini_config
    {
        char name[64];
        F32 vel_decay;
        F32 emit_radius;
        U32 motes_min;
        U32 motes_max;
        F32 life_min;
        F32 life_max;
        F32 scale_min;
        F32 scale_max;
        F32 scale_fire;
        F32 scale_smoke;
        F32 vel_min;
        F32 vel_max;
        U32 sound;
        curve_node* anim;
        U32 anim_size;
        glare_config glare;
        struct
        {
            U32 type;
            F32 radius;
            F32 duration;
            F32 intensity;
            F32 freq;
        } warp;
        streak_config streak;
        spark_config spark;
        shake_config shake;
        presence_config presence;
        decal_config decal;
        struct
        {
            U32 fire;
            U32 smoke;
            U32 streak;
            U32 spark;
            U32 glare;
            U32 decal;
        } texture;
    };

    ini_config* ini_configs;

    struct runtime_config
    {
        U32 id;
        F32 vel_decay;
        F32 emit_radius;
        U32 motes_min;
        U32 motes_max;
        F32 life_min;
        F32 life_max;
        F32 scale_min;
        F32 scale_max;
        F32 scale_fire;
        F32 scale_smoke;
        F32 vel_min;
        F32 vel_max;
        xSndGroupHandle sound;
        S32 material_index;
        S32 streak_group_index;
        S32 spark_group_index;
        xResponseCurve anim;
        glare_config glare;
        struct
        {
            S32 type;
            F32 radius;
            F32 duration;
            F32 intensity;
            F32 freq;
        } warp;
        streak_config streak;
        spark_config spark;
        shake_config shake;
        presence_config presence;
        decal_config decal;
        struct
        {
            RwTexture* fire;
            RwTexture* smoke;
            RwTexture* streak;
            RwTexture* spark;
            RwTexture* glare;
            RwTexture* decal;
        } texture;
        F32 vel_decay_mult;
    };

    runtime_config* runtime_configs;

    struct material_group
    {
        RwTexture* texture_fire;
        RwTexture* texture_smoke;
    };

    material_group* materials;
    U32 configs_size;
    S32 materials_used;

    struct presence_node : zExplosion::presence_volume
    {
        // flags
        enum
        {
            FLAG_INFINITE = 0x1
        };

        S32 flags;
        F32 delay;
        F32 time;
        F32 end_time;
        F32 radius_vel;
        xSpacePartitionTree2D::entry_data* space_entry;
        zExplosion::trail_emitter* trail;
    };

    presence_node presi[MAX_EXPLOSIONS];
    S32 presi_size;

    S32 find_decal_type(U32 id)
    {
        const U32* it = decal_type_ids, * end = it + MAX_DECAL_TYPE;
        for (; it != end; ++it) {
            if (id == *it)
                return it - decal_type_ids;
        }
        return 0;
    }

    inline streak_particle* alloc_streak(S32 group_index)
    {
        streak_group& group = streak_groups[group_index];
        streak_particle* streak = streaks + group.start + group.size;
        group.size++;
        streak_particle* tail = streaks + streaks_used;
        streak_group* mg = streak_groups + streak_groups_used - 1;
        streak_group* endmg = streak_groups + group_index;
        for (; mg > endmg; mg--) {
            streak_particle* next = streaks + mg->start;
            *tail = *next;
            tail = next;
            mg->start++;
        }
        streaks_used++;
        streak->group_index = group_index;
        return streak;
    }

    inline void free_streak(streak_particle* streak)
    {
        streak_group& group = streak_groups[streak->group_index];
        group.size--;
        streak_particle* tail = streaks + group.start + group.size;
        *streak = *tail;
        streak_group* mg = &group + 1;
        streak_group* endmg = streak_groups + streak_groups_used;
        for (; mg < endmg; mg++) {
            mg->start--;
            streak_particle* next = streaks + mg->start + mg->size;
            *tail = *next;
            tail = next;
        }
        streaks_used--;
    }

    inline streak_emitter* alloc_streak_emitter()
    {
        streak_emitter* se = streak_emitters + streak_emitters_used;
        streak_emitters_used++;
        return se;
    }

    inline void free_streak_emitter(streak_emitter* se)
    {
        streak_emitters_used--;
        memcpy(se, streak_emitters + streak_emitters_used, sizeof(streak_emitter));
    }

    void spawn_streak_emitter(S32 type, const xVec3& loc)
    {
        if (streak_emitters_used >= MAX_STREAK_EMITTERS) return;
        const runtime_config& cfg = runtime_configs[type];
        if (cfg.streak_group_index < 0 || cfg.streak.rate <= 0.0f || cfg.streak.life <= 0.0f)
            return;
        streak_emitter* emitter = alloc_streak_emitter();
        emitter->type = type;
        emitter->loc = loc;
        emitter->emitted = 0.0f;
        emitter->delay = cfg.streak.emit_delay;
        emitter->life = cfg.streak.emit_time;
    }

    inline spark_particle* alloc_spark(S32 group_index)
    {
        spark_group& group = spark_groups[group_index];
        spark_particle* spark = sparks + group.start + group.size;
        group.size++;
        spark_particle* tail = sparks + sparks_used;
        spark_group* mg = spark_groups + spark_groups_used - 1;
        spark_group* endmg = spark_groups + group_index;
        for (; mg > endmg; mg--) {
            spark_particle* next = sparks + mg->start;
            *tail = *next;
            tail = next;
            mg->start++;
        }
        sparks_used++;
        spark->group_index = group_index;
        return spark;
    }

    inline void free_spark(spark_particle* spark)
    {
        spark_group& group = spark_groups[spark->group_index];
        group.size--;
        spark_particle* tail = sparks + group.start + group.size;
        *spark = *tail;
        spark_group* mg = &group + 1;
        spark_group* endmg = spark_groups + spark_groups_used;
        for (; mg < endmg; mg++) {
            mg->start--;
            spark_particle* next = sparks + mg->start + mg->size;
            *tail = *next;
            tail = next;
        }
        sparks_used--;
    }

    inline spark_emitter* alloc_spark_emitter()
    {
        spark_emitter* se = spark_emitters + spark_emitters_used;
        spark_emitters_used++;
        return se;
    }

    inline void free_spark_emitter(spark_emitter* se)
    {
        spark_emitters_used--;
        memcpy(se, spark_emitters + spark_emitters_used, sizeof(spark_emitter));
    }

    void spawn_spark_emitter(S32 type, const xVec3& loc)
    {
        if (spark_emitters_used >= MAX_SPARK_EMITTERS) return;
        const runtime_config& cfg = runtime_configs[type];
        if (cfg.spark_group_index < 0 || cfg.spark.rate <= 0.0f || cfg.spark.life <= 0.0f)
            return;
        spark_emitter* emitter = alloc_spark_emitter();
        emitter->type = type;
        emitter->loc = loc;
        emitter->emitted = 0.0f;
        emitter->delay = cfg.spark.emit_delay;
        emitter->life = cfg.spark.emit_time;
    }

    void random_direction(xVec3& dir)
    {
        F32 ang = 2.0f * M_PI * xurand();
        F32 uz = 2.0f * xurand() - 1.0f;
        F32 r = xsqrt(1.0f - uz * uz);
        dir.assign(r * icos(ang), r * isin(ang), uz);
    }

    inline bool fast_cull(ordered_mote* om)
    {
        xIF_SPHERE_VISIBLE(om->loc.m_RwV3d, om->scale_fire) {
            return false;
        }
        return true;
    }

    void launch_sphere(S32 type, S32 size, const xVec3& loc)
    {
        const runtime_config& cfg = runtime_configs[type];
        mote* m = motes + motes_used;
        motes_used += size;
        mote* endm = m + size;
        for (; m != endm; ++m) {
            m->age = 0.0f;
            m->type = type;
            m->material_index = cfg.material_index;

            random_direction(m->dir);

            F32 r = cfg.emit_radius * xurand();
            m->loc.x = loc.x + r * m->dir.x;
            m->loc.y = loc.y + r * m->dir.y;
            m->loc.z = loc.z + r * m->dir.z;

            m->scale = cfg.scale_min + (cfg.scale_max - cfg.scale_min) * xurand();

            F32 rv = xurand();
            m->vel = cfg.vel_min + rv * (cfg.vel_max - cfg.vel_min);
            F32 life = cfg.life_min + (1.0f - rv) * (cfg.life_max - cfg.life_min);
            m->age_rate = 1.0f / life;
        }
    }

    void launch_line(S32 type, S32 size, const xVec3& loc0, const xVec3&, const xVec3& offset, F32 age_delta)
    {
        const runtime_config& cfg = runtime_configs[type];

        xMat3x3 lookmat;
        xMat3x3LookVec(&lookmat, &offset);

        mote* m = motes + motes_used, * endm = m + size;
        motes_used += size;
        for (; m != endm; ++m) {
            m->type = type;
            m->material_index = cfg.material_index;

            F32 s = xurand();

            F32 theta = 2.0f * M_PI * xurand();
            xMat3x3 rotmat;
            xMat3x3Rot(&rotmat, &lookmat.at, theta);
            xMat3x3RMulVec(&m->dir, &rotmat, &lookmat.right);

            F32 r = cfg.emit_radius * xurand();
            m->loc.x = loc0.x + s * offset.x + r * m->dir.x;
            m->loc.y = loc0.y + s * offset.y + r * m->dir.y;
            m->loc.z = loc0.z + s * offset.z + r * m->dir.z;

            m->scale = cfg.scale_min + (cfg.scale_max - cfg.scale_min) * xurand();

            F32 rv = xurand();
            m->vel = cfg.vel_min + rv * (cfg.vel_max - cfg.vel_min);
            F32 life = cfg.life_min + (1.0f - rv) * (cfg.life_max - cfg.life_min);
            m->age_rate = 1.0f / life;
            m->age = m->age_rate * ((1.0f - s) * age_delta);

            if (m->age > 0.0001f && m->age < 1.0f) {
                cfg.anim.eval_linear(m->age, &m->anim.alpha);

                F32 vel_decay_mult = xexp(-cfg.vel_decay * m->age);
                m->vel *= vel_decay_mult;

                F32 dloc = m->vel * m->age;
                m->loc.x += dloc * m->dir.x;
                m->loc.y += dloc * m->dir.y + m->anim.rise * m->age;
                m->loc.z += dloc * m->dir.z;
            }
        }
    }

    void emit_streaks(const runtime_config& cfg, const xVec3& loc, S32 amount)
    {
        S32 remaining = MAX_STREAKS - streaks_used;
        if (amount > remaining) {
            amount = remaining;
        }

        S32 group = cfg.streak_group_index;
        if (group < 0) {
            return;
        }

        F32 alpha_vel = -cfg.streak.alpha / cfg.streak.life;
        for (S32 i = 0; i < amount; i++) {
            streak_particle* streak = alloc_streak(group);
            streak->width = cfg.streak.width;
            streak->life = cfg.streak.life;
            streak->length = 0.0f;
            streak->length_max = cfg.streak.length;
            streak->length_vel = cfg.streak.vel;
            streak->alpha = cfg.streak.alpha;
            streak->alpha_vel = alpha_vel;
            streak->gravity = cfg.streak.gravity;
            random_direction(streak->vel);

            streak->loc = loc;
            if (cfg.streak.radius > 0.0f) {
                F32 r = cfg.streak.radius * xurand();
                streak->loc.x += r * streak->vel.x;
                streak->loc.y += r * streak->vel.y;
                streak->loc.z += r * streak->vel.z;
            }

            streak->vel *= cfg.streak.vel;
        }
    }

    void emit_sparks(const runtime_config& cfg, const xVec3& loc, S32 amount)
    {
        S32 remaining = MAX_SPARKS - sparks_used;
        if (amount > remaining) {
            amount = remaining;
        }

        S32 group = cfg.spark_group_index;
        if (group < 0) {
            return;
        }

        F32 alpha_vel = -cfg.spark.alpha / cfg.spark.life;
        F32 velrange = cfg.spark.vel_max - cfg.spark.vel_min;
        for (S32 i = 0; i < amount; i++) {
            spark_particle* spark = alloc_spark(group);
            spark->scale = cfg.spark.scale;
            spark->life = cfg.spark.life;
            spark->alpha = cfg.spark.alpha;
            spark->alpha_vel = alpha_vel;
            spark->gravity = cfg.spark.gravity;
            random_direction(spark->vel);
            spark->loc = loc;
            if (cfg.spark.radius > 0.0f) {
                F32 r = cfg.spark.radius * xurand();
                spark->loc.x += r * spark->vel.x;
                spark->loc.y += r * spark->vel.y;
                spark->loc.z += r * spark->vel.z;
            }

            F32 velmag = cfg.spark.vel_min + velrange * xurand();
            spark->vel *= velmag;
        }
    }

    ordered_mote* transform_motes(ordered_mote* om)
    {
        RwFrame* cam_frame = RwCameraGetFrame(globals.screen->icam);
        const xMat4x3& cam_mat = *(const xMat4x3*)RwFrameGetMatrix(cam_frame);
        F32 dx = cam_mat.at.x, dy = cam_mat.at.y, dz = cam_mat.at.z;
        F32 cam_depth = cam_mat.pos.dot(cam_mat.at);

        mote* m = motes;
        mote* endm = motes + motes_used;
        for (; m != endm; ++m) {
            const runtime_config& cfg = runtime_configs[m->type];
            om->loc = m->loc;

            F32 scale = m->scale * m->anim.scale;
            if (m->anim.heat <= 0.0f) {
                om->scale_fire = scale * cfg.scale_smoke;
                xIF_SPHERE_VISIBLE(om->loc.m_RwV3d, om->scale_fire) {
                    om->scale_smoke = om->scale_fire;
                    om->alpha_fire = 0;
                    F32 alpha = (1.0f - m->anim.heat) * m->anim.alpha;
                    om->alpha_smoke = 255.99f * alpha;
                } else continue;
            } else if (m->anim.heat >= 1.0f) {
                om->scale_fire = scale * cfg.scale_fire;
                xIF_SPHERE_VISIBLE(om->loc.m_RwV3d, om->scale_fire) {
                    om->alpha_smoke = 0;
                    F32 alpha = m->anim.heat * m->anim.alpha;
                    om->alpha_fire = 255.99f * alpha;
                    F32 glow = m->anim.heat * m->anim.glow;
                    om->glow = 255.99f * glow;
                } else continue;
            } else {
                om->scale_fire = scale * cfg.scale_smoke;
                if (fast_cull(om))
                    *(U32*)&om->alpha_smoke = 0;
                else {
                    om->scale_smoke = om->scale_fire;
                    F32 alpha = (1.0f - m->anim.heat) * m->anim.alpha;
                    om->alpha_smoke = 255.99f * alpha;
                }

                om->scale_fire = scale * cfg.scale_fire;
                if (fast_cull(om))
                    *(U32*)&om->alpha_fire = 0;
                else {
                    F32 alpha = m->anim.heat * m->anim.alpha;
                    om->alpha_fire = 255.99f * alpha;
                    F32 glow = m->anim.heat * m->anim.glow;
                    om->glow = 255.99f * glow;
                }
            }

            if (!om->alpha_fire && !om->alpha_smoke) {
                continue;
            }

            F32 dirdot = m->dir.x * dx + m->dir.y * dy + m->dir.z * dz;
            om->dirsign = xsignbit(dirdot);
            om->type = m->type;
            om->material_index = m->material_index;

            F32 zdepth = om->loc.x * dx + om->loc.y * dy + om->loc.z * dz - cam_depth;
            om->sort_key = *(U32*)&zdepth;
            om->sort_key = ~((om->sort_key >> 4) | ((U32)m->material_index << 27));

            om++;
        }

        return om;
    }

    inline void ptank_render_smoke_backface(ptank_pool__pos_color_size& pool, const ordered_mote* om, const ordered_mote* end_om)
    {
        pool.rs.flags &= ~ptank_pool::FLAG_BRIGHT;
        pool.rs.texture = NULL;
        pool.rs.src_blend = rwBLENDSRCALPHA;
        pool.rs.dst_blend = rwBLENDINVSRCALPHA;
        pool.order_index = 4;

        S32 material_index = -1;
        for (; om != end_om; ++om) {
            if (!om->alpha_smoke) {
                continue;
            }

            if (tweak::debug::invert_front_back) {
                if (!om->dirsign)
                    continue;
            } else {
                if (om->dirsign) {
                    continue;
                }
            }

            if (material_index != om->material_index) {
                const runtime_config& cfg = runtime_configs[om->type];
                if (material_index == -1) {
                    pool.rs.texture = cfg.texture.smoke;
                    pool.reset();
                }
                else if (pool.rs.texture != cfg.texture.smoke) {
                    pool.flush();
                    pool.rs.texture = cfg.texture.smoke;
                    pool.reset();
                }
                material_index = om->material_index;
            }

            pool.next();
            if (!pool.valid()) {
                break;
            }

            *pool.pos = om->loc;
            pool.color->r = pool.color->g = pool.color->b = 255;
            pool.color->a = om->alpha_smoke;
            pool.size->assign(om->scale_smoke);
        }

        if (material_index != -1)
            pool.flush();
    }

    inline void ptank_render_fire(ptank_pool__pos_color_size& pool, const ordered_mote* om, const ordered_mote* end_om)
    {
        pool.rs.flags |= ptank_pool::FLAG_BRIGHT;
        pool.rs.texture = NULL;
        pool.rs.src_blend = rwBLENDONE;
        pool.rs.dst_blend = rwBLENDONE;
        pool.order_index = 5;

        S32 material_index = -1;
        U8 min_glow = xFXHighDynamicRangeGetBackgroundGlow();

        for (; om != end_om; ++om) {
            if (!om->alpha_fire) {
                continue;
            }

            if (material_index != om->material_index) {
                const runtime_config& cfg = runtime_configs[om->type];
                if (material_index == -1) {
                    pool.rs.texture = cfg.texture.fire;
                    pool.reset();
                }
                else if (pool.rs.texture != cfg.texture.fire) {
                    pool.flush();
                    pool.rs.texture = cfg.texture.fire;
                    pool.reset();
                }
                material_index = om->material_index;
            }

            pool.next();
            if (!pool.valid()) {
                break;
            }

            *pool.pos = om->loc;
            pool.color->r = pool.color->g = pool.color->b = om->alpha_fire;
            pool.color->a = MAX(om->glow, min_glow);
            pool.size->assign(om->scale_fire);
        }

        if (material_index != -1)
            pool.flush();
    }

    inline void ptank_render_smoke_frontface(ptank_pool__pos_color_size& pool, const ordered_mote* om, const ordered_mote* end_om)
    {
        pool.rs.flags &= ~ptank_pool::FLAG_BRIGHT;
        pool.rs.texture = NULL;
        pool.rs.src_blend = rwBLENDSRCALPHA;
        pool.rs.dst_blend = rwBLENDINVSRCALPHA;
        pool.order_index = 6;

        S32 material_index = -1;
        for (; om != end_om; ++om) {
            if (!om->alpha_smoke) {
                continue;
            }

            if (tweak::debug::invert_front_back) {
                if (om->dirsign)
                    continue;
            } else {
                if (!om->dirsign) {
                    continue;
                }
            }

            if (material_index != om->material_index) {
                const runtime_config& cfg = runtime_configs[om->type];
                if (material_index == -1) {
                    pool.rs.texture = cfg.texture.smoke;
                    pool.reset();
                }
                else if (pool.rs.texture != cfg.texture.smoke) {
                    pool.flush();
                    pool.rs.texture = cfg.texture.smoke;
                    pool.reset();
                }
                material_index = om->material_index;
            }

            pool.next();
            if (!pool.valid()) {
                break;
            }

            *pool.pos = om->loc;
            pool.color->r = pool.color->g = pool.color->b = 255;
            pool.color->a = om->alpha_smoke;
            pool.size->assign(om->scale_smoke);
        }

        if (material_index != -1)
            pool.flush();
    }

    void ptank_render_streaks()
    {
        if (streaks_used <= 0) {
            return;
        }

        RwFrame* cam_frame = RwCameraGetFrame(globals.screen->icam);
        const xMat4x3& cam_mat = *(const xMat4x3*)RwFrameGetMatrix(cam_frame);

        ptank_pool__color_mat pool;
        pool.rs.flags = ptank_pool::FLAG_ORDERED | ptank_pool::FLAG_BRIGHT;
        pool.rs.src_blend = rwBLENDONE;
        pool.rs.dst_blend = rwBLENDONE;
        pool.order_group = 'HOBO';
        pool.order_index = 5;

        U8 min_alpha = xFXHighDynamicRangeGetBackgroundGlow();

#if !IN_JUL19
        F32 Ax = cam_mat.at.x, Ay = cam_mat.at.y, Az = cam_mat.at.z;
#endif

        streak_group* group = streak_groups;
        streak_group* end_group = group + streak_groups_used;
        for (; group != end_group; ++group) {
            if (!group->size) continue;
            pool.rs.texture = group->texture;
            pool.reset();

#if !IN_JUL19
            FPTANK_BEGIN(color_mat, pool);
#endif

            streak_particle* streak = streaks + group->start, * end_streak = streak + group->size;
            while (streak != end_streak) {
                xIF_SPHERE_VISIBLE(streak->loc.m_RwV3d, streak->width) {
#if IN_JUL19
                    pool.next();
                    if (!pool.valid())
                        break;

                    pool.mat->up = streak->vel;
                    pool.mat->at = cam_mat.at;
                    pool.mat->right.cross(pool.mat->up, pool.mat->at);
                    pool.mat->right.safe_normalize(cam_mat.right);
                    pool.mat->up.safe_normalize(cam_mat.up);
                    pool.mat->pos = streak->loc;
                    pool.mat->up *= streak->length;
                    pool.mat->right *= streak->width;
                    pool.mat->pos.x -= 0.5f * pool.mat->up.x;
                    pool.mat->pos.y -= 0.5f * pool.mat->up.y;
                    pool.mat->pos.z -= 0.5f * pool.mat->up.z;

                    U8 alpha;
                    if (streak->alpha >= 1.0f)
                        alpha = 255;
                    else
                        alpha = (U8)(255.0f * streak->alpha + 0.5f);
                    pool.color->b = alpha;
                    pool.color->g = alpha;
                    pool.color->r = alpha;
                    pool.color->a = MAX(alpha, min_alpha);
#else
                    FPTANK_NEXT(color_mat);

                    F32 Vx = streak->vel.x, Vy = streak->vel.y, Vz = streak->vel.z;
                    F32 Vmag2 = Vx * Vx + Vy * Vy + Vz * Vz;
                    F32 Uscale = streak->length * ((Vmag2 < EPSILON) ? 0.0f : xinvsqrt(Vmag2));
                    F32 Ux = Vx * Uscale, Uy = Vy * Uscale, Uz = Vz * Uscale;

                    F32 Rx = Vy * Az - Ay * Vz, Ry = Vz * Ax - Az * Vx, Rz = Vx * Ay - Ax * Vy;
                    F32 Rmag2 = Rx * Rx + Ry * Ry + Rz * Rz;
                    F32 Rscale = streak->width * ((Rmag2 < EPSILON) ? 0.0f : xinvsqrt(Rmag2));

                    pool_mat->right.assign(Rx * Rscale, Ry * Rscale, Rz * Rscale);
                    pool_mat->up.assign(Ux, Uy, Uz);
                    pool_mat->pos.x = streak->loc.x - 0.5f * Ux;
                    pool_mat->pos.y = streak->loc.y - 0.5f * Uy;
                    pool_mat->pos.z = streak->loc.z - 0.5f * Uz;

                    S32 alpha = (streak->alpha >= 1.0f) ? 255 : (S32)(255.9f * streak->alpha);
                    *(U32*)pool_color = alpha + (alpha << 8) + (alpha << 16) + (alpha << 24);
#endif
                }

                ++streak;
            }

#if !IN_JUL19
            FPTANK_END(color_mat);
#endif
            pool.flush();
        }
    }

    void ptank_render_sparks()
    {
        if (sparks_used <= 0) {
            return;
        }

        RwFrame* cam_frame = RwCameraGetFrame(globals.screen->icam);
        const xMat4x3& cam_mat = *(const xMat4x3*)RwFrameGetMatrix(cam_frame);

        ptank_pool__pos_color_size pool;
        pool.rs.flags = ptank_pool::FLAG_ORDERED | ptank_pool::FLAG_BRIGHT;
        pool.rs.src_blend = rwBLENDONE;
        pool.rs.dst_blend = rwBLENDONE;
        pool.order_group = 'HOBO';
        pool.order_index = 8;

        U8 min_alpha = xFXHighDynamicRangeGetBackgroundGlow();

        spark_group* group = spark_groups;
        spark_group* end_group = group + spark_groups_used;
        for (; group != end_group; ++group) {
            if (!group->size) continue;
            pool.rs.texture = group->texture;
            pool.reset();

            spark_particle* spark = sparks + group->start, * end_spark = spark + group->size;
            while (spark != end_spark) {
                xIF_SPHERE_VISIBLE(spark->loc.m_RwV3d, spark->scale) {
                    pool.next();
                    if (!pool.valid()) {
                        break;
                    }

                    *pool.pos = spark->loc;
                    pool.size->assign(spark->scale);

                    U8 alpha = (spark->alpha >= 1.0f) ? (U8)255 : (U8)(255.0f * spark->alpha + 0.5f);
                    pool.color->r = pool.color->g = pool.color->b = alpha;
                    pool.color->a = MAX(alpha, min_alpha);
                }

                spark++;
            }

            pool.flush();
        }
    }

    void ptank_render()
    {
        ordered_mote* om_buffer = (ordered_mote*)xMemScratchPush(0x4000, 16);
        if (!om_buffer) {
            return;
        }

        const ordered_mote* end_om = transform_motes(om_buffer);

        S32 total = end_om - om_buffer;
        quicksort_int(om_buffer, total, sizeof(ordered_mote), (U8*)&om_buffer->sort_key - (U8*)om_buffer);

        ptank_pool__pos_color_size pool;
        pool.rs.flags = ptank_pool::FLAG_ORDERED;
        pool.order_group = 'HOBO';
        pool.rs.src_blend = rwBLENDSRCALPHA;

        if (tweak::debug::render_smoke_backface)
            ptank_render_smoke_backface(pool, om_buffer, end_om);
        if (tweak::debug::render_fire)
            ptank_render_fire(pool, om_buffer, end_om);
        if (tweak::debug::render_streaks)
            ptank_render_streaks();
        if (tweak::debug::render_smoke_frontface)
            ptank_render_smoke_frontface(pool, om_buffer, end_om);
        if (tweak::debug::render_sparks) {
            ptank_render_sparks();
        }

        xMemScratchPop(om_buffer);
    }

    S32 compare_ini_sections(const void* e1, const void* e2)
    {
        const xIniSection& s1 = *(const xIniSection*)e1;
        const xIniSection& s2 = *(const xIniSection*)e2;
        return stricmp(s1.sec, s2.sec);
    }

    S32 compare_ini_values(const void* e1, const void* e2)
    {
        const xIniValue& v1 = *(const xIniValue*)e1;
        const xIniValue& v2 = *(const xIniValue*)e2;
        return stricmp(v1.tok, v2.tok);
    }

    void reset_config(ini_config& cfg)
    {
        cfg.vel_decay = 10.0f;
        cfg.emit_radius = 0.1f;
        cfg.motes_min = 32;
        cfg.motes_max = 32;
        cfg.life_min = 1.0f;
        cfg.life_max = 2.0f;
        cfg.scale_min = 1.0f;
        cfg.scale_max = 2.0f;
        cfg.scale_fire = 1.0f;
        cfg.scale_smoke = 1.0f;
        cfg.vel_min = 1.0f;
        cfg.vel_max = 2.0f;
        cfg.sound = 0;
        cfg.anim = NULL;
        cfg.anim_size = 0;
        cfg.glare.life = 0.0f;
        cfg.glare.scale = 1.0f;
        xColorInit(cfg.glare.color, 0, 0, 0, 0);
        cfg.warp.type = 0;
        cfg.warp.radius = 1.0f;
        cfg.warp.duration = 1.0f;
        cfg.warp.intensity = 1.0f;
        cfg.warp.freq = 1.0f;
        cfg.streak.life = 1.0f;
        cfg.streak.rate = 0.0f;
        cfg.streak.emit_delay = 0.0f;
        cfg.streak.emit_time = 0.0f;
        cfg.streak.width = 0.1f;
        cfg.streak.length = 1.0f;
        cfg.streak.vel = 10.0f;
        cfg.streak.radius = 0.1f;
        cfg.streak.gravity = -9.8f;
        cfg.streak.alpha = 1.0f;
        cfg.spark.life = 1.0f;
        cfg.spark.rate = 0.0f;
        cfg.spark.emit_delay = 0.0f;
        cfg.spark.emit_time = 0.0f;
        cfg.spark.scale = 1.0f;
        cfg.spark.vel_min = 1.0f;
        cfg.spark.vel_max = 1.0f;
        cfg.spark.radius = 0.1f;
        cfg.spark.gravity = -9.8f;
        cfg.spark.alpha = 1.0f;
        cfg.shake.time = 0.0f;
        cfg.shake.mag = 0.0f;
        cfg.shake.cycle = 1.0f;
        cfg.shake.rot_mag = 1.0f;
        cfg.shake.radius = 1.0f;
        cfg.presence.delay = 0.0f;
        cfg.presence.life = 0.0f;
        cfg.presence.damage_player = 0.0f;
        cfg.presence.damage_npc = 0.0f;
        cfg.presence.damage_other = 0.0f;
        cfg.presence.knockback = 0.0f;
        cfg.presence.radius_begin = 0.0f;
        cfg.presence.radius_end = 0.0f;
        cfg.decal.type = DECAL_TYPE_NONE;
        cfg.decal.radius = 0.0f;
        cfg.decal.life = 0.0f;
        cfg.decal.width = 0.0f;
        cfg.decal.max_dist = 0.0f;

        cfg.texture.fire = 0;
        cfg.texture.smoke = 0;
        cfg.texture.streak = 0;
        cfg.texture.spark = 0;
        cfg.texture.glare = 0;
        cfg.texture.decal = 0;
    }

    inline xIniValue* get_value(const char* name, const xIniValue* values, S32 values_size)
    {
        xIniValue key = { name };
        return (xIniValue*)bsearch(&key, values, values_size, sizeof(xIniValue), compare_ini_values);
    }

    inline void read_value(F32& v, const char* name, const xIniValue* values, S32 values_size)
    {
        const xIniValue* iv = get_value(name, values, values_size);
        if (iv)
            v = atof(iv->val);
    }

    inline void read_value(U32& v, const char* name, const xIniValue* values, S32 values_size)
    {
        const xIniValue* iv = get_value(name, values, values_size);
        if (iv)
            v = atoi(iv->val);
    }

    inline void read_value(xColor& v, const char* name, const xIniValue* values, S32 values_size)
    {
        const xIniValue* iv = get_value(name, values, values_size);
        if (iv) {
            char* nextoken;
            char* s = xStrTok((char*)iv->val, " \t,;{}", &nextoken);
            for (U8* c = (U8*)&v, * endc = c + 4; c != endc && s; ++c) {
                *c = atoi(s);
                s = xStrTok(NULL, " \t,;{}", &nextoken);
            }
        }
    }

    inline void read_hashed_text(U32& v, const char* name, const xIniValue* values, S32 values_size)
    {
        const xIniValue* iv = get_value(name, values, values_size);
        if (iv)
            v = xStrHash(iv->val);
    }

    inline U32 read_list(F32* v, U32 vsize, const char* name, const xIniValue* values, S32 values_size)
    {
        const xIniValue* iv = get_value(name, values, values_size);
        if (!iv) return 0;

        char* nextoken;
        char* s = xStrTok((char*)iv->val, " \t,;{}", &nextoken);
        U32 total = 0;
        for (; total < vsize && s; ++total) {
            v[total] = atof(s);
            s = xStrTok(NULL, " \t,;{}", &nextoken);
        }
        return total;
    }

    void load_config(ini_config& cfg, xIniSection& sec, xIniFile& ini)
    {
        xIniValue* values = ini.Values + sec.first;
        qsort(values, sec.count, sizeof(xIniValue), compare_ini_values);

        read_value(cfg.vel_decay, "vel_decay", values, sec.count);
        read_value(cfg.emit_radius, "emit_radius", values, sec.count);
        read_value(cfg.motes_min, "motes_min", values, sec.count);
        read_value(cfg.motes_max, "motes_max", values, sec.count);
        read_value(cfg.life_min, "life_min", values, sec.count);
        read_value(cfg.life_max, "life_max", values, sec.count);
        read_value(cfg.scale_min, "scale_min", values, sec.count);
        read_value(cfg.scale_max, "scale_max", values, sec.count);
        read_value(cfg.scale_fire, "scale_fire", values, sec.count);
        read_value(cfg.scale_smoke, "scale_smoke", values, sec.count);
        read_value(cfg.vel_min, "vel_min", values, sec.count);
        read_value(cfg.vel_max, "vel_max", values, sec.count);
        read_hashed_text(cfg.sound, "sound", values, sec.count);
        read_value(cfg.glare.life, "glare.life", values, sec.count);
        read_value(cfg.glare.scale, "glare.scale", values, sec.count);
        read_value(cfg.glare.color, "glare.color", values, sec.count);

        read_hashed_text(cfg.warp.type, "warp.type", values, sec.count);
        read_value(cfg.warp.radius, "warp.radius", values, sec.count);
        read_value(cfg.warp.duration, "warp.duration", values, sec.count);
        read_value(cfg.warp.intensity, "warp.intensity", values, sec.count);
        read_value(cfg.warp.freq, "warp.freq", values, sec.count);

        read_value(cfg.streak.life, "streak.life", values, sec.count);
        read_value(cfg.streak.rate, "streak.rate", values, sec.count);
        read_value(cfg.streak.emit_delay, "streak.emit_delay", values, sec.count);
        read_value(cfg.streak.emit_time, "streak.emit_time", values, sec.count);
        read_value(cfg.streak.width, "streak.width", values, sec.count);
        read_value(cfg.streak.length, "streak.length", values, sec.count);
        read_value(cfg.streak.vel, "streak.vel", values, sec.count);
        read_value(cfg.streak.radius, "streak.radius", values, sec.count);
        read_value(cfg.streak.gravity, "streak.gravity", values, sec.count);
        read_value(cfg.streak.alpha, "streak.alpha", values, sec.count);

        read_value(cfg.spark.life, "spark.life", values, sec.count);
        read_value(cfg.spark.rate, "spark.rate", values, sec.count);
        read_value(cfg.spark.emit_delay, "spark.emit_delay", values, sec.count);
        read_value(cfg.spark.emit_time, "spark.emit_time", values, sec.count);
        read_value(cfg.spark.scale, "spark.scale", values, sec.count);
        read_value(cfg.spark.vel_min, "spark.vel_min", values, sec.count);
        read_value(cfg.spark.vel_max, "spark.vel_max", values, sec.count);
        read_value(cfg.spark.radius, "spark.radius", values, sec.count);
        read_value(cfg.spark.gravity, "spark.gravity", values, sec.count);
        read_value(cfg.spark.alpha, "spark.alpha", values, sec.count);

        read_value(cfg.shake.time, "shake.time", values, sec.count);
        read_value(cfg.shake.mag, "shake.mag", values, sec.count);
        read_value(cfg.shake.cycle, "shake.cycle", values, sec.count);
        read_value(cfg.shake.rot_mag, "shake.rot_mag", values, sec.count);
        read_value(cfg.shake.radius, "shake.radius", values, sec.count);

        read_value(cfg.presence.delay, "presence.delay", values, sec.count);
        read_value(cfg.presence.life, "presence.life", values, sec.count);
        read_value(cfg.presence.knockback, "presence.knockback", values, sec.count);
        read_value(cfg.presence.radius_begin, "presence.radius_begin", values, sec.count);
        read_value(cfg.presence.radius_end, "presence.radius_end", values, sec.count);
        read_value(cfg.presence.damage_player, "presence.damage_player", values, sec.count);
        read_value(cfg.presence.damage_npc, "presence.damage_npc", values, sec.count);
        read_value(cfg.presence.damage_other, "presence.damage_other", values, sec.count);

        U32 decal_type_hash;
        read_hashed_text(decal_type_hash, "decal.type", values, sec.count);
        cfg.decal.type = find_decal_type(decal_type_hash);
        read_value(cfg.decal.radius, "decal.radius", values, sec.count);
        read_value(cfg.decal.life, "decal.life", values, sec.count);
        read_value(cfg.decal.width, "decal.width", values, sec.count);
        read_value(cfg.decal.max_dist, "decal.max_dist", values, sec.count);

        read_hashed_text(cfg.texture.fire, "texture.fire", values, sec.count);
        read_hashed_text(cfg.texture.smoke, "texture.smoke", values, sec.count);
        read_hashed_text(cfg.texture.streak, "texture.streak", values, sec.count);
        read_hashed_text(cfg.texture.spark, "texture.spark", values, sec.count);
        read_hashed_text(cfg.texture.glare, "texture.glare", values, sec.count);
        read_hashed_text(cfg.texture.decal, "texture.decal", values, sec.count);

        char buffer[32];
        U32 total = 0;
        for (; total < 10; ++total) {
            sprintf(buffer, "anim %d", total);
            if (!get_value(buffer, values, sec.count))
                break;
        }

        if (total > 0) {
#if IN_JUL19
            cfg.anim = new (eMemStaticType_0, 0) curve_node[total];
            cfg.anim_size = total;
#else
            cfg.anim_size = (total == 1) ? 2 : total;
            cfg.anim = new (eMemStaticType_0, 0) curve_node[cfg.anim_size];
#endif
            memset(cfg.anim, 0, total * sizeof(curve_node));
            for (U32 i = 0; i < total; ++i) {
                curve_node& n = cfg.anim[i];
                sprintf(buffer, "anim %d", i);
                read_list((F32*)&cfg.anim[i], 6, buffer, values, sec.count);
            }

#if !IN_JUL19
            if (total == 1)
                cfg.anim[1] = cfg.anim[0];
#endif
        }
    }

    void load_default_config_fire(ini_config& cfg)
    {
        static curve_node anim[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f } },
            { 0.18f, { 1.0f, 2.0f, 1.0f, 0.0f, 1.0f } },
            { 0.5f, { 1.0f, 2.5f, 0.2f, 0.4f, 1.0f } },
            { 1.0f, { 0.0f, 3.0f, 0.0f, 0.4f, 1.0f } }
        };

        cfg.vel_decay = 18.0f;
        cfg.emit_radius = 0.1f;
        cfg.motes_min = 32;
        cfg.motes_max = 32;
        cfg.life_min = 0.6f;
        cfg.life_max = 1.3f;
        cfg.scale_min = 0.4f;
        cfg.scale_max = 0.5f;
        cfg.scale_fire = 1.1f;
        cfg.scale_smoke = 1.4f;
        cfg.vel_min = 3.0f;
        cfg.vel_max = 14.0f;
        cfg.sound = 0;
        cfg.anim = anim;
        cfg.anim_size = ARRAY_LENGTH(anim);

        cfg.glare.life = 0.5f;
        cfg.glare.scale = 8.0f;
        xColorInit(cfg.glare.color, 0xff, 0xff, 0xff, 0xc8);

        cfg.warp.type = xStrHash("Shockwave");
        cfg.warp.radius = 1.0f;
        cfg.warp.duration = 0.5f;
        cfg.warp.intensity = 1.0f;
        cfg.warp.freq = 1.0f;

        cfg.streak.life = 0.15f;
        cfg.streak.rate = 200.0f;
        cfg.streak.emit_delay = 0.0f;
        cfg.streak.emit_time = 0.2f;
        cfg.streak.width = 0.02f;
        cfg.streak.length = 1.5f;
        cfg.streak.vel = 15.0f;
        cfg.streak.radius = 1.0f;
        cfg.streak.gravity = -30.0f;
        cfg.streak.alpha = 2.0f;

        cfg.spark.life = 0.75f;
        cfg.spark.rate = 50.0f;
        cfg.spark.emit_delay = 0.0f;
        cfg.spark.emit_time = 0.2f;
        cfg.spark.scale = 0.15f;
        cfg.spark.vel_min = 2.0f;
        cfg.spark.vel_max = 15.0f;
        cfg.spark.radius = 1.0f;
        cfg.spark.gravity = -9.8f;
        cfg.spark.alpha = 2.0f;

        cfg.shake.time = 1.0f;
        cfg.shake.mag = 0.2f;
        cfg.shake.cycle = 0.05f;
        cfg.shake.rot_mag = 0.2f;
        cfg.shake.radius = 10.0f;

        cfg.presence.delay = 0.0f;
        cfg.presence.life = 0.0f;
        cfg.presence.knockback = 0.0f;
        cfg.presence.radius_begin = 1.0f;
        cfg.presence.radius_end = 1.0f;
        cfg.presence.damage_player = 0.0f;
        cfg.presence.damage_npc = 0.0f;
        cfg.presence.damage_other = 1.0f;

        cfg.decal.type = DECAL_TYPE_IMPACT;
        cfg.decal.radius = 1.0f;
        cfg.decal.life = 5.0f;
        cfg.decal.width = 0.5f;
        cfg.decal.max_dist = 2.0f;

        cfg.texture.fire = xStrHash("ExplosionFlash_Tan_64");
        cfg.texture.smoke = xStrHash("ExplosionFlash_Smoke_tan_64");
        cfg.texture.streak = xStrHash("spark_single2");
        cfg.texture.spark = xStrHash("spark_single2");
        cfg.texture.glare = xStrHash("LensFlare01");
        cfg.texture.decal = xStrHash("WallCrackDecal");
    }

    void load_default_config_plasma(ini_config& cfg)
    {
        static curve_node anim[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f } },
            { 0.03f, { 1.0f, 2.0f, 1.0f, 0.0f, 1.0f } },
            { 0.5f, { 1.0f, 2.5f, 0.2f, 0.4f, 1.0f } },
            { 1.0f, { 0.0f, 3.0f, 0.0f, 0.4f, 1.0f } }
        };

        cfg.vel_decay = 10.0f;
        cfg.emit_radius = 0.1f;
        cfg.motes_min = 32;
        cfg.motes_max = 32;
        cfg.life_min = 0.5f;
        cfg.life_max = 1.5f;
        cfg.scale_min = 0.4f;
        cfg.scale_max = 0.5f;
        cfg.scale_fire = 1.1f;
        cfg.scale_smoke = 1.4f;
        cfg.vel_min = 2.0f;
        cfg.vel_max = 10.0f;
        cfg.sound = 0;
        cfg.anim = anim;
        cfg.anim_size = ARRAY_LENGTH(anim);

        cfg.glare.life = 0.4f;
        cfg.glare.scale = 9.0f;
        xColorInit(cfg.glare.color, 0xff, 0xff, 0xff, 0x80);

        cfg.warp.type = xStrHash("Shockwave");
        cfg.warp.radius = 1.0f;
        cfg.warp.duration = 0.5f;
        cfg.warp.intensity = 1.0f;
        cfg.warp.freq = 1.0f;

        cfg.streak.life = 0.2f;
        cfg.streak.rate = 200.0f;
        cfg.streak.emit_delay = 0.0f;
        cfg.streak.emit_time = 0.1f;
        cfg.streak.width = 0.05f;
        cfg.streak.length = 2.0f;
        cfg.streak.vel = 15.0f;
        cfg.streak.radius = 0.2f;
        cfg.streak.gravity = -9.8f;
        cfg.streak.alpha = 2.0f;

        cfg.spark.life = 0.75f;
        cfg.spark.rate = 0.0f;
        cfg.spark.emit_delay = 0.0f;
        cfg.spark.emit_time = 0.0f;
        cfg.spark.scale = 0.2f;
        cfg.spark.vel_min = 2.0f;
        cfg.spark.vel_max = 15.0f;
        cfg.spark.radius = 1.0f;
        cfg.spark.gravity = -9.8f;
        cfg.spark.alpha = 2.0f;

        cfg.shake.time = 0.0f;
        cfg.shake.mag = 0.0f;
        cfg.shake.cycle = 0.05f;
        cfg.shake.rot_mag = 0.2f;
        cfg.shake.radius = 7.0f;

        cfg.presence.delay = 0.0f;
        cfg.presence.life = 0.0f;
        cfg.presence.knockback = 0.0f;
        cfg.presence.radius_begin = 1.0f;
        cfg.presence.radius_end = 1.0f;
        cfg.presence.damage_player = 0.0f;
        cfg.presence.damage_npc = 0.0f;
        cfg.presence.damage_other = 1.0f;

        cfg.decal.type = DECAL_TYPE_PLASMA;
        cfg.decal.radius = 1.0f;
        cfg.decal.life = 5.0f;
        cfg.decal.width = 0.5f;
        cfg.decal.max_dist = 2.0f;

        cfg.texture.fire = xStrHash("ExplosionFlash_Tan_64");
        cfg.texture.smoke = xStrHash("ExplosionFlash_Smoke_tan_64");
        cfg.texture.streak = 0;
        cfg.texture.spark = 0;
        cfg.texture.glare = xStrHash("LensFlare01");
        cfg.texture.decal = xStrHash("WallCrackDecal");
    }

    void load_default_config_fire_trail(ini_config& cfg)
    {
        static curve_node anim[] = {
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f } },
            { 0.18f, { 1.0f, 2.0f, 0.6f, 0.0f, 1.0f } },
            { 0.5f, { 1.0f, 2.5f, 0.3f, 0.4f, 1.0f } },
            { 0.75f, { 1.0f, 3.0f, 0.0f, 0.4f, 1.0f } },
            { 1.0f, { 0.0f, 3.5f, 0.0f, 0.4f, 1.0f } }
        };

        cfg.vel_decay = 12.0f;
        cfg.emit_radius = 0.0f;
        cfg.motes_min = 50;
        cfg.motes_max = 60;
        cfg.life_min = 0.6f;
        cfg.life_max = 1.3f;
        cfg.scale_min = 0.4f;
        cfg.scale_max = 0.5f;
        cfg.scale_fire = 0.5f;
        cfg.scale_smoke = 0.7f;
        cfg.vel_min = 1.0f;
        cfg.vel_max = 2.0f;
        cfg.sound = 0;
        cfg.anim = anim;
        cfg.anim_size = ARRAY_LENGTH(anim);

        cfg.glare.life = 1.0f;
        cfg.glare.scale = 4.0f;
        xColorInit(cfg.glare.color, 0xff, 0xff, 0xff, 0x64);

        cfg.warp.type = 0;
        cfg.warp.radius = 0.6f;
        cfg.warp.duration = 0.5f;
        cfg.warp.intensity = 0.3f;
        cfg.warp.freq = 1.0f;

        cfg.streak.life = 0.15f;
        cfg.streak.rate = 40.0f;
        cfg.streak.emit_delay = 0.0f;
        cfg.streak.emit_time = 0.0f;
        cfg.streak.width = 0.015f;
        cfg.streak.length = 6.0f;
        cfg.streak.vel = 7.5f;
        cfg.streak.radius = 0.0f;
        cfg.streak.gravity = -9.8f;
        cfg.streak.alpha = 1.0f;

        cfg.spark.life = 0.75f;
        cfg.spark.rate = 0.0f;
        cfg.spark.emit_delay = 0.0f;
        cfg.spark.emit_time = 0.0f;
        cfg.spark.scale = 0.2f;
        cfg.spark.vel_min = 2.0f;
        cfg.spark.vel_max = 15.0f;
        cfg.spark.radius = 1.0f;
        cfg.spark.gravity = -9.8f;
        cfg.spark.alpha = 2.0f;

        cfg.shake.time = 0.0f;
        cfg.shake.mag = 0.0f;
        cfg.shake.cycle = 0.05f;
        cfg.shake.rot_mag = 0.2f;
        cfg.shake.radius = 7.0f;

        cfg.presence.delay = 0.0f;
        cfg.presence.life = 0.0f;
        cfg.presence.knockback = 0.0f;
        cfg.presence.radius_begin = 0.0f;
        cfg.presence.radius_end = 0.0f;
        cfg.presence.damage_player = 0.0f;
        cfg.presence.damage_npc = 0.0f;
        cfg.presence.damage_other = 0.0f;

        cfg.decal.type = DECAL_TYPE_NONE;
        cfg.decal.radius = 0.0f;
        cfg.decal.life = 0.0f;
        cfg.decal.width = 0.0f;
        cfg.decal.max_dist = 0.0f;

        cfg.texture.fire = xStrHash("ExplosionFlash_Tan_64");
        cfg.texture.smoke = xStrHash("ExplosionFlash_Smoke_tan_64");
        cfg.texture.streak = xStrHash("spark_single2");
        cfg.texture.spark = xStrHash("spark_single2");
        cfg.texture.glare = xStrHash("LensFlare01");
        cfg.texture.decal = 0;
    }

#if IN_JUL19
    void load_default_config_gauntlet_boom(ini_config& cfg)
    {
        load_default_config_plasma(cfg);

        cfg.texture.fire = xStrHash("ExplosionFlash_Tan_64");
        cfg.texture.smoke = xStrHash("ExplosionFlash_Smoke_tan_64");
        cfg.texture.streak = xStrHash("spark_single2");
        cfg.texture.spark = xStrHash("spark_single2");
        cfg.texture.glare = xStrHash("LensFlare01");
        cfg.texture.decal = 0;

        cfg.spark.life = 0.75f;
        cfg.spark.rate = 50.0f;
        cfg.spark.emit_delay = 0.0f;
        cfg.spark.emit_time = 0.2f;
        cfg.spark.scale = 0.15f;
        cfg.spark.vel_min = 2.0f;
        cfg.spark.vel_max = 15.0f;
        cfg.spark.radius = 1.0f;
        cfg.spark.gravity = -9.8f;
        cfg.spark.alpha = 2.0f;

        memset(&cfg.shake, 0, sizeof(cfg.shake));
    }

    void load_default_config_just_sparks(ini_config& cfg)
    {
        load_default_config_fire(cfg);

        cfg.vel_decay = 0.0f;
        cfg.emit_radius = 0.0f;
        cfg.motes_min = 50;
        cfg.motes_max = 60;
        cfg.life_min = 0.6f;
        cfg.life_max = 1.3f;
        cfg.scale_min = 0.4f;
        cfg.scale_max = 0.5f;
        cfg.scale_fire = 0.0f;
        cfg.scale_smoke = 0.0f;
        cfg.vel_min = 1.0f;
        cfg.vel_max = 2.0f;
        cfg.sound = 0;

        cfg.glare.life = 0.0f;
        cfg.glare.scale = 0.0f;
        xColorInit(cfg.glare.color, 0xff, 0xff, 0xff, 0);

        memset(&cfg.warp, 0, sizeof(cfg.warp));
        memset(&cfg.streak, 0, sizeof(cfg.streak));
        memset(&cfg.shake, 0, sizeof(cfg.shake));
        memset(&cfg.presence, 0, sizeof(cfg.presence));
        memset(&cfg.decal, 0, sizeof(cfg.decal));
        memset(&cfg.texture, 0, sizeof(cfg.texture));

        cfg.texture.spark = xStrHash("spark_single2");

        cfg.spark.life = 0.75f;
        cfg.spark.rate = 40.0f;
        cfg.spark.emit_delay = 0.0f;
        cfg.spark.emit_time = 0.2f;
        cfg.spark.scale = 0.15f;
        cfg.spark.vel_min = 1.0f;
        cfg.spark.vel_max = 0.5f;
        cfg.spark.radius = 0.2f;
        cfg.spark.gravity = -9.8f;
        cfg.spark.alpha = 2.0f;
    }
#else
    void load_default_config_gauntlet_boom(ini_config& cfg);
    void load_default_config_just_sparks(ini_config& cfg);
#endif

    struct default_type_loader
    {
        const char* name;
        void (*load)(ini_config&);
    };

    const default_type_loader default_types[] = {
        { "Default Fire", load_default_config_fire },
        { "Default Plasma", load_default_config_plasma },
#if IN_JUL19
        { "Default Fire Trail", load_default_config_fire_trail },
        { "Gauntlet Boom", load_default_config_gauntlet_boom },
        { "Just Sparks", load_default_config_just_sparks }
#else
        { "Default Fire Trail", load_default_config_fire_trail }
#endif
    };

    void load_ini_configs()
    {
        xIniFile* ini = NULL;
        xIniSection* sections = NULL;
        configs_size = ARRAY_LENGTH(default_types);

        U32 memsize;
        void* mem = iFileLoad(ini_filename, NULL, &memsize);
        if (mem) {
            ini = xIniParse((char*)mem, memsize);

            U32 max_sections = ini->NumSections + ARRAY_LENGTH(default_types);
            sections = (xIniSection*)RwMalloc(max_sections * sizeof(xIniSection), rwMEMHINTDUR_NADURATION);
            memset(sections, 0, ARRAY_LENGTH(default_types) * sizeof(xIniSection));

            qsort(ini->Sections, ini->NumSections, sizeof(xIniSection), compare_ini_sections);

            xIniSection* isec = ini->Sections;
            xIniSection* end_isec = isec + ini->NumSections;
            xIniSection* osec = sections + ARRAY_LENGTH(default_types);
            for (; isec != end_isec; ++isec) {
                if (isec > ini->Sections && !stricmp(isec->sec, isec[-1].sec)) {
                    continue;
                }
                bool is_default = false;
                const default_type_loader* dtl = default_types, * end_dtl = dtl + ARRAY_LENGTH(default_types);
                for (; dtl != end_dtl; ++dtl) {
                    if (!stricmp(isec->sec, dtl->name)) {
                        is_default = true;
                        sections[dtl - default_types] = *isec;
                        break;
                    }
                }

                if (is_default)
                    continue;

                *osec = *isec;
                ++osec;
                ++configs_size;
            }
        }

        ini_configs = new (eMemStaticType_0, 0) ini_config[configs_size];

        ini_config* cfg = ini_configs;
        ini_config* end_cfg = cfg + configs_size;
        for (; cfg != end_cfg; ++cfg)
            reset_config(*cfg);
        for (S32 i = 0; i < ARRAY_LENGTH(default_types); ++i) {
            strcpy(ini_configs[i].name, default_types[i].name);
            default_types[i].load(ini_configs[i]);
        }

        if (ini) {
            ini_config* cfg = ini_configs;
            ini_config* end_cfg = cfg + configs_size;
            xIniSection* sec = sections;
            for (; cfg != end_cfg; ++cfg, ++sec) {
                if (sec->sec) {
                    strcpy(cfg->name, sec->sec);
                    load_config(*cfg, *sec, *ini);
                }
            }
        }
        if (mem)
            RwFree(mem);
        if (ini)
            xIniDestroy(ini);
        if (sections) {
            RwFree(sections);
        }
    }

    void load_config_textures(runtime_config& ocfg, const ini_config& icfg)
    {
        ocfg.texture.fire = !icfg.texture.fire ? NULL : (RwTexture*)xSTFindAsset(icfg.texture.fire);
        ocfg.texture.smoke = !icfg.texture.smoke ? NULL : (RwTexture*)xSTFindAsset(icfg.texture.smoke);
        ocfg.texture.streak = !icfg.texture.streak ? NULL : (RwTexture*)xSTFindAsset(icfg.texture.streak);
        ocfg.texture.spark = !icfg.texture.spark ? NULL : (RwTexture*)xSTFindAsset(icfg.texture.spark);
        ocfg.texture.glare = !icfg.texture.glare ? NULL : (RwTexture*)xSTFindAsset(icfg.texture.glare);
        ocfg.texture.decal = !icfg.texture.decal ? NULL : (RwTexture*)xSTFindAsset(icfg.texture.decal);

        if (ocfg.texture.fire)
            xFXHighDynamicRangeTunePalette(RwTextureGetRaster(ocfg.texture.fire), 1.0f);
        if (ocfg.texture.streak)
            xFXHighDynamicRangeTunePalette(RwTextureGetRaster(ocfg.texture.streak), 1.0f);
        if (ocfg.texture.spark)
            xFXHighDynamicRangeTunePalette(RwTextureGetRaster(ocfg.texture.spark), 1.0f);
    }

    void refresh_materials()
    {
        materials_used = 0;

        runtime_config* cfg = runtime_configs;
        runtime_config* end_cfg = cfg + configs_size;
        for (; cfg != end_cfg; ++cfg) {
            S32 mat_index = 0;
            for (; mat_index < materials_used; ++mat_index) {
                if (cfg->texture.fire == materials[mat_index].texture_fire &&
                    cfg->texture.smoke == materials[mat_index].texture_smoke) {
                    cfg->material_index = mat_index;
                    break;
                }
            }
            if (mat_index >= materials_used) {
                cfg->material_index = materials_used;
                materials[materials_used].texture_fire = cfg->texture.fire;
                materials[materials_used].texture_smoke = cfg->texture.smoke;
                ++materials_used;
            }
        }
    }

    void refresh_streak_groups()
    {
        streak_groups_used = 0;
        runtime_config* cfg = runtime_configs, * end_cfg = cfg + configs_size;
        for (; cfg != end_cfg; ++cfg) {
            if (!cfg->texture.streak) {
                cfg->streak_group_index = -1;
                continue;
            }

            S32 i = 0;
            for (; i < streak_groups_used; ++i) {
                if (cfg->texture.streak == streak_groups[i].texture) {
                    cfg->streak_group_index = i;
                    break;
                }
            }

            if (i == streak_groups_used) {
                cfg->streak_group_index = i;
                streak_groups[i].texture = cfg->texture.streak;
                ++streak_groups_used;
            }
        }
        streaks_used = 0;
        streak_group* sg = streak_groups;
        streak_group* endsg = sg + streak_groups_used;
        for (; sg != endsg; ++sg)
            sg->start = sg->size = 0;
    }

    void refresh_spark_groups()
    {
        spark_groups_used = 0;
        runtime_config* cfg = runtime_configs, * end_cfg = cfg + configs_size;
        for (; cfg != end_cfg; ++cfg) {
            if (!cfg->texture.spark) {
                cfg->spark_group_index = -1;
                continue;
            }

            S32 i = 0;
            for (; i < spark_groups_used; ++i) {
                if (cfg->texture.spark == spark_groups[i].texture) {
                    cfg->spark_group_index = i;
                    break;
                }
            }

            if (i == spark_groups_used) {
                cfg->spark_group_index = i;
                spark_groups[i].texture = cfg->texture.spark;
                ++spark_groups_used;
            }
        }
        sparks_used = 0;
        spark_group* sg = spark_groups;
        spark_group* endsg = sg + spark_groups_used;
        for (; sg != endsg; ++sg)
            sg->start = sg->size = 0;
    }

    void update_configs(F32 dt)
    {
        runtime_config* cfg = runtime_configs, * end_cfg = cfg + configs_size;
        for (; cfg != end_cfg; ++cfg)
            cfg->vel_decay_mult = xexp(-cfg->vel_decay * dt);
    }

    presence_node* alloc_presence()
    {
        presence_node* presence = presi + presi_size;
        presi_size++;
        return presence;
    }

    void free_presence(presence_node* presence)
    {
        presi_size--;
        presence_node* tail_presence = presi + presi_size;
        if (presence != tail_presence) {
            *presence = *tail_presence;
            presence->space_entry->value = presence;
            if (presence->trail) {
                presence->trail->presence = presence;
            }
        }
    }

    void destroy_presence(presence_node* presence)
    {
        if (presence->trail)
            presence->trail->presence = NULL;
        xTransient::space_tree.erase(presence->space_entry);
#if !IN_JUL19
        presence->space_entry = NULL;
#endif
        free_presence(presence);
    }

    presence_node* create_presence(const xVec3& center, F32 delay, F32 life, F32 knockback, F32 radius_begin,
                                   F32 radius_end, F32 damage_player, F32 damage_npc, F32 damage_other, bool infinite,
                                   zExplosion::trail_emitter* trail)
    {
        if (presi_size >= MAX_EXPLOSIONS)
            return NULL;
        if (xTransient::space_tree.full())
            return NULL;
        F32 total_damage = damage_player + damage_npc + damage_other;
        if (total_damage <= 0.0f)
            return NULL;
        presence_node* presence = alloc_presence();
        presence->flags = 0;
        presence->knockback = knockback;
        presence->radius = radius_begin;
        presence->center = center;
        presence->delay = delay;
        presence->time = 0.0f;
        presence->end_time = life;
        if (life > 0.0f)
            presence->radius_vel = (radius_end - radius_begin) / life;
        presence->damage_player = damage_player;
        presence->damage_npc = damage_npc;
        presence->damage_other = damage_other;
        presence->trail = trail;
        if (infinite) presence->flags |= presence_node::FLAG_INFINITE;
        presence->space_entry = xTransient::space_tree.insert(presence, k_ZTRANSIENT_TYPE_EXPLOSION, center.x, center.z,
                                                              MAX(radius_begin, radius_end));
        return presence;
    }

    void move_presence(presence_node* presence, const xVec3& center, F32 radius)
    {
        presence->center = center;
        presence->radius = radius;
        xTransient::space_tree.move(presence->space_entry, center.x, center.z, radius);
    }

    void damage_reactives(presence_node& presence)
    {
        zEntSimpleObj* reactive_hits[16];
        xSphere sphere;
        sphere.center = presence.center;
        sphere.r = presence.radius;
        S32 reactive_hits_size = zReactiveHitTestSphere(reactive_hits, 16, sphere);
        for (S32 i = 0; i < reactive_hits_size; ++i)
            zReactiveDamage(*reactive_hits[i], zHS_EXPLOSION, presence.damage_other);
    }

    void update_presence(F32 dt)
    {
        presence_node* presence = presi, * end = presi + presi_size;
        while (presence != end) {
            damage_reactives(*presence);

            if (!(presence->flags & presence_node::FLAG_INFINITE)) {
                presence->delay -= dt;
                if (presence->delay > 0.0f) {
                    ++presence;
                    continue;
                }

                presence->time += dt;
                if (presence->time >= presence->end_time) {
                    destroy_presence(presence);
                    --end;
                    continue;
                }

                presence->radius += presence->radius_vel * dt;
            }

            ++presence;
        }
    }

    void update_motes(F32 dt)
    {
        mote* m = motes, * endm = m + motes_used;
        while (m != endm) {
            m->age += m->age_rate * dt;
            if (m->age >= 1.0f) {
                motes_used--;
                --endm;
                memcpy(m, endm, sizeof(mote));
                continue;
            }

            const runtime_config& cfg = runtime_configs[m->type];
            cfg.anim.eval_linear(m->age, (F32*)&m->anim);
            m->vel *= cfg.vel_decay_mult;
            F32 dloc = m->vel * dt;
            m->loc.x += dloc * m->dir.x;
            m->loc.y += dloc * m->dir.y + m->anim.rise * dt;
            m->loc.z += dloc * m->dir.z;

            ++m;
        }
    }

    void update_streak_emitters(F32 dt)
    {
        streak_emitter* emitter = streak_emitters, * end_emitter = emitter + streak_emitters_used;

        while (emitter != end_emitter) {
            emitter->delay -= dt;
            // BUG: skips ++emitter: the delay runs out in one frame
            if (emitter->delay >= 0.0f) {
                continue;
            }

            F32 time = dt;
            emitter->life -= dt;
            if (emitter->life < 0.0f) {
                time = dt - emitter->life;
            }

            const runtime_config& cfg = runtime_configs[emitter->type];
            emitter->emitted += cfg.streak.rate * time;
            S32 emit = (S32)emitter->emitted;
            if (emit > 0)
                emit_streaks(cfg, emitter->loc, emit);
            emitter->emitted -= emit;

            if (emitter->life > 0.0f)
                ++emitter;
            else {
                free_streak_emitter(emitter);
                --end_emitter;
            }
        }
    }

    void update_streaks(F32 dt)
    {
        streak_particle* streak = streaks, * end_streak = streak + streaks_used;
        while (streak != end_streak) {
            streak->life -= dt;
            if (streak->life <= 0.0f) {
                --end_streak;
                free_streak(streak);
                continue;
            }

            streak->vel.y += streak->gravity * dt;
            streak->loc.x += streak->vel.x * dt;
            streak->loc.y += streak->vel.y * dt;
            streak->loc.z += streak->vel.z * dt;
            streak->alpha += streak->alpha_vel * dt;
            streak->length += streak->length_vel * dt;
            if (streak->length > streak->length_max) {
                streak->length = streak->length_max;
            }

            ++streak;
        }
    }

    void update_spark_emitters(F32 dt)
    {
        spark_emitter* emitter = spark_emitters, * end_emitter = emitter + spark_emitters_used;

        while (emitter != end_emitter) {
            emitter->delay -= dt;
            // BUG: skips ++emitter: the delay runs out in one frame
            if (emitter->delay >= 0.0f) {
                continue;
            }

            F32 time = dt;
            emitter->life -= dt;
            if (emitter->life < 0.0f) {
                time = dt - emitter->life;
            }

            const runtime_config& cfg = runtime_configs[emitter->type];
            emitter->emitted += cfg.spark.rate * time;
            S32 emit = (S32)emitter->emitted;
            if (emit > 0)
                emit_sparks(cfg, emitter->loc, emit);
            emitter->emitted -= emit;

            if (emitter->life > 0.0f)
                ++emitter;
            else {
                free_spark_emitter(emitter);
                --end_emitter;
            }
        }
    }

    void update_sparks(F32 dt)
    {
        spark_particle* spark = sparks, * end_spark = spark + sparks_used;
        while (spark != end_spark) {
            spark->life -= dt;
            if (spark->life <= 0.0f) {
                --end_spark;
                free_spark(spark);
                continue;
            }

            spark->vel.y += spark->gravity * dt;
            spark->loc.x += spark->vel.x * dt;
            spark->loc.y += spark->vel.y * dt;
            spark->loc.z += spark->vel.z * dt;
            spark->alpha += spark->alpha_vel * dt;

            ++spark;
        }
    }

    inline void add_config_tweaks(runtime_config&, ini_config&)
    {
    }

    void load_runtime_configs()
    {
        runtime_configs = new (eMemStaticType_0, 0) runtime_config[configs_size];

        ini_config* icfg = ini_configs;
        ini_config* end_icfg = icfg + configs_size;
        runtime_config* ocfg = runtime_configs;
        for (; icfg != end_icfg; ++icfg, ++ocfg) {
            ocfg->id = xStrHash(icfg->name);
            ocfg->vel_decay = icfg->vel_decay;
            ocfg->emit_radius = icfg->emit_radius;
            ocfg->motes_min = icfg->motes_min;
            ocfg->motes_max = icfg->motes_max;
            ocfg->life_min = icfg->life_min;
            ocfg->life_max = icfg->life_max;
            ocfg->scale_min = icfg->scale_min;
            ocfg->scale_max = icfg->scale_max;
            ocfg->scale_fire = icfg->scale_fire;
            ocfg->scale_smoke = icfg->scale_smoke;
            ocfg->vel_min = icfg->vel_min;
            ocfg->vel_max = icfg->vel_max;
            ocfg->sound = !icfg->sound ? ISND_INVALID_SND_GROUP_HANDLE : xSndMgrGetSoundGroup(icfg->sound);

            ocfg->glare = icfg->glare;
            ocfg->warp.type = xScreenWarp::find_type(icfg->warp.type);
            ocfg->warp.radius = icfg->warp.radius;
            ocfg->warp.duration = icfg->warp.duration;
            ocfg->warp.intensity = icfg->warp.intensity;
            ocfg->warp.freq = icfg->warp.freq;
            ocfg->streak = icfg->streak;
            ocfg->spark = icfg->spark;
            ocfg->shake = icfg->shake;
            ocfg->presence = icfg->presence;
            ocfg->decal = icfg->decal;

            load_config_textures(*ocfg, *icfg);
            ocfg->anim.reset(sizeof(anim_data) / sizeof(F32), icfg->anim, icfg->anim_size);
            add_config_tweaks(*ocfg, *icfg);
        }

        materials = new (eMemStaticType_0, 0) material_group[configs_size];
        refresh_materials();

        streak_groups = new (eMemStaticType_0, 0) streak_group[configs_size];
        spark_groups = new (eMemStaticType_0, 0) spark_group[configs_size];
    }

    void init_decals()
    {
        decal_curve[0].reset(sizeof(xDecal::animix) / sizeof(F32), decal_anim_impact, ARRAY_LENGTH(decal_anim_impact));

        decal_curve[0].add_tweaks("FX|Explosion|\001Globals|Decal Curves|Impact|", (const char**)xDecal::animix_labels);

        decal_curve[1].reset(sizeof(xDecal::animix) / sizeof(F32), decal_anim_burn, ARRAY_LENGTH(decal_anim_burn));

        decal_curve[1].add_tweaks("FX|Explosion|\001Globals|Decal Curves|Burn|", (const char**)xDecal::animix_labels);

        decal_curve[2].reset(sizeof(xDecal::animix) / sizeof(F32), decal_anim_plasma, ARRAY_LENGTH(decal_anim_plasma));

        decal_curve[2].add_tweaks("FX|Explosion|\001Globals|Decal Curves|Plasma|", (const char**)xDecal::animix_labels);
    }

    void paint_decals(const xVec3& loc, const runtime_config& cfg)
    {
        if (!cfg.texture.decal)
            return;

        xDecal::emit_context ec;
        memset(&ec, 0, sizeof(ec));
        ec.owner = IDTAG('X','P','L','D');
        ec.flags = decal_flags[cfg.decal.type - 1];
        ec.priority = 0;
        ec.life = cfg.decal.life;
        ec.max_dist = cfg.decal.max_dist;
        ec.size = cfg.decal.width;
        ec.blend_mode = decal_blend_mode[cfg.decal.type - 1];
        ec.texture = cfg.texture.decal;
        ec.uv[0] = 0.0f;
        ec.uv[1] = 1.0f;
        ec.curve = &decal_curve[cfg.decal.type - 1];

        xDecal::sphere_emit(ec, loc, cfg.decal.radius,
                            k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC |
                                k_XENT_COLLTYPE_ENV);
    }

    inline void debug_init() {}
    inline void debug_update(F32) {}
    inline void debug_render() {}
} // namespace

void zExplosion::startup()
{
    load_ini_configs();
}

void zExplosion::scene_enter()
{
    motes = new (eMemStaticType_0, 0) mote[MAX_MOTES];
    streaks = new (eMemStaticType_0, 0) streak_particle[MAX_STREAKS];
    streak_emitters = new (eMemStaticType_0, 0) streak_emitter[MAX_STREAK_EMITTERS];
    sparks = new (eMemStaticType_0, 0) spark_particle[MAX_SPARKS];
    spark_emitters = new (eMemStaticType_0, 0) spark_emitter[MAX_SPARK_EMITTERS];

#if !IN_JUL19
    presi_size = 0;
#endif

    init_decals();
    load_runtime_configs();
    reset();
    debug_init();
}

void zExplosion::scene_exit()
{
}

void zExplosion::reset()
{
#if !IN_JUL19
    presence_node* pres = presi, * end_pres = pres + presi_size;
    for (; pres != end_pres; ++pres) {
        if (pres->trail)
            pres->trail->presence = NULL;
        pres->space_entry = NULL;
    }
#endif

    motes_used = 0;
    streak_emitters_used = 0;
    presi_size = 0;
    refresh_streak_groups();
    spark_emitters_used = 0;
    refresh_spark_groups();
}

void zExplosion::update(F32 dt)
{
    debug_update(dt);

    update_configs(dt);
    update_presence(dt);
    update_motes(dt);
    update_streak_emitters(dt);
    update_streaks(dt);
    update_spark_emitters(dt);
    update_sparks(dt);
}

void zExplosion::pre_render()
{
    ptank_render();
}

void zExplosion::render()
{
    debug_render();
}

S32 zExplosion::find_type(U32 id)
{
    for (S32 i = 0; i < (S32)configs_size; ++i) {
        if (runtime_configs[i].id == id)
            return i;
    }
    return 0;
}

void zExplosion::emit(S32 type, const xVec3& loc)
{
    const ini_config& icfg = ini_configs[type];
    const char* name = icfg.name;

    const runtime_config& cfg = runtime_configs[type];

    U32 motes_available = MAX_MOTES - motes_used;
    if (cfg.motes_min > motes_available) {
        return;
    }

    create_presence(loc, cfg.presence.delay, cfg.presence.life, cfg.presence.knockback, cfg.presence.radius_begin,
                    cfg.presence.radius_end, cfg.presence.damage_player, cfg.presence.damage_npc,
                    cfg.presence.damage_other, false, NULL);

    U32 motes_required;
    if (cfg.motes_min >= cfg.motes_max)
        motes_required = cfg.motes_min;
    else
        motes_required = cfg.motes_min + xrand_RandomInt32() % (cfg.motes_max - cfg.motes_min);
    if (motes_required > motes_available) {
        motes_required = motes_available;
    }

    launch_sphere(type, motes_required, loc);

    spawn_streak_emitter(type, loc);
    spawn_spark_emitter(type, loc);

    if (cfg.warp.type != xScreenWarp::TYPE_INVALID)
        xScreenWarp::emit(loc, cfg.warp.radius, cfg.warp.duration, (xScreenWarp::type_enum)cfg.warp.type,
                          cfg.warp.intensity, cfg.warp.freq, 0);

#if IN_JUL19
    if (cfg.glare.life > 0.0f && cfg.texture.glare)
        xScrFXGlareAdd(&loc, cfg.glare.life, 1.0f, cfg.glare.scale, (1.0f / 255.0f) * cfg.glare.color.r,
                       (1.0f / 255.0f) * cfg.glare.color.g, (1.0f / 255.0f) * cfg.glare.color.b,
                       (1.0f / 255.0f) * cfg.glare.color.a, RwTextureGetRaster(cfg.texture.glare));
#endif

    if (cfg.shake.time > 0.0f && cfg.shake.mag > 0.0f)
        xCameraFXShake(cfg.shake.time, cfg.shake.mag, cfg.shake.cycle, cfg.shake.rot_mag, cfg.shake.radius, &loc,
                       NULL, false);

    if (cfg.sound != ISND_INVALID_SND_GROUP_HANDLE) {
        xSndMgrPlay(cfg.sound, 0, &loc);
    }

    if (cfg.decal.type != DECAL_TYPE_NONE)
        paint_decals(loc, cfg);
}

void zExplosion::trail_emitter::start(S32 type, const xVec3& loc)
{
    this->type = type;
    this->loc = loc;
    emitted = 0.0f;
    glare_id = -1;

    const runtime_config& cfg = runtime_configs[type];
    streak_delay = cfg.streak.emit_delay;
    streaks_emitted = 0.0f;
    spark_delay = cfg.spark.emit_delay;
    sparks_emitted = 0.0f;

    presence = create_presence(loc, cfg.presence.delay, cfg.presence.life, cfg.presence.knockback,
                               cfg.presence.radius_begin, cfg.presence.radius_begin, cfg.presence.damage_player,
                               cfg.presence.damage_npc, cfg.presence.damage_other, true, this);

#if IN_JUL19
    if (cfg.glare.life > 0.0f && cfg.texture.glare)
        glare_id = xScrFXGlareAdd(&loc, HUGE, 1.0f, cfg.glare.scale, (1.0f / 255.0f) * cfg.glare.color.r,
                                  (1.0f / 255.0f) * cfg.glare.color.g, (1.0f / 255.0f) * cfg.glare.color.b,
                                  (1.0f / 255.0f) * cfg.glare.color.a, RwTextureGetRaster(cfg.texture.glare));
#endif

    if (cfg.sound != ISND_INVALID_SND_GROUP_HANDLE)
        tracking_sound = xSndMgrPlay(cfg.sound, xSnd_FOLLOW, &loc);
    else
        tracking_sound = XSNDMGR_INVALID_SND_HANDLE;
}

void zExplosion::trail_emitter::stop()
{
    if (presence) {
        destroy_presence((presence_node*)presence);
    }

    if (glare_id >= 0) {
        xScrFXGlareDisable(glare_id);
    }

    if (tracking_sound != XSNDMGR_INVALID_SND_HANDLE) {
        xSndMgrStop(tracking_sound);
    }

    type = -1;
}

void zExplosion::trail_emitter::update(const xVec3& loc, F32 dt, F32 intensity)
{
    const runtime_config& cfg = runtime_configs[type];

    if (presence) {
        move_presence((presence_node*)presence, loc, cfg.presence.radius_begin);
    }

    S32 emit_rand;
    if (cfg.motes_min >= cfg.motes_max)
        emit_rand = cfg.motes_min;
    else
        emit_rand = cfg.motes_min + xrand_RandomInt32() % (cfg.motes_max - cfg.motes_min);
    emitted += dt * emit_rand;
    S32 emit_total = (S32)emitted;
    S32 motes_available = MAX_MOTES - motes_used;
    if (emit_total > motes_available) {
        emitted -= emit_total - motes_available;
        emit_total = motes_available;
    }

    if (emit_total > 0) {
        emitted -= emit_total;

        const xVec3& loc0 = this->loc;
        const xVec3& loc1 = loc;
        xVec3 offset = { loc1.x - loc0.x, loc1.y - loc0.y, loc1.z - loc0.z };
        launch_line(type, emit_total, loc0, loc1, offset, dt);
    }

    streak_delay -= dt;
    if (streak_delay < 0.0f) {
        streaks_emitted += cfg.streak.rate * dt;
        S32 streak_amount = (S32)streaks_emitted;
        if (streak_amount > 0) {
            emit_streaks(cfg, loc, streak_amount);
            streaks_emitted -= streak_amount;
        }
    }

    spark_delay -= dt;
    if (spark_delay < 0.0f) {
        sparks_emitted += cfg.spark.rate * dt;
        S32 spark_amount = (S32)sparks_emitted;
        if (spark_amount > 0) {
            emit_sparks(cfg, loc, spark_amount);
            sparks_emitted -= spark_amount;
        }
    }

    if (cfg.warp.type != xScreenWarp::TYPE_INVALID)
        xScreenWarp::emit(loc, cfg.warp.radius, cfg.warp.duration, (xScreenWarp::type_enum)cfg.warp.type,
                          cfg.warp.intensity, cfg.warp.freq, 0);

    if (glare_id >= 0) {
        xScrFXGlareChange(glare_id, &loc, HUGE, intensity);
    }

    this->loc = loc;
}
