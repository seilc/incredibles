#include "xCommon.h"
#include "zSmashRing.h"

#include "xIM.h"
#include "xMath.h"
#include "xRand.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zGlobals.h"
#include "zRenderState.h"
#include "zScene.h"

#include <string.h>

// GUESSED NAMES
#define MAX_RASTERS 32
#define DEFAULT_MAX_RINGS 128
#define DEFAULT_RING_EMITTERS_MAX 16

namespace
{
    namespace tweak
    {
        void add_tweaks() {}
    } // namespace tweak

    struct ring_type
    {
        S32 sort_key;
        S32 segments;
        F32 age;
        F32 age_end;
        F32 age_fall;
        xVec3 center;
        F32 y;
        F32 ypeak;
        F32 yvel;
        F32 yaccel_rise;
        F32 yaccel_fall;
        F32 radius0;
        F32 radius1;
        F32 u;
        F32 du;
        F32 dcos;
        F32 dsin;
        xColor color0;
        xColor color1;

        void set_sort_key(S32 raster_id, S32 emitter_id, S32 ring_id)
        {
            sort_key = (raster_id << 24) | (emitter_id << 16) | ring_id;
        }
    };

    struct emitter_id_node
    {
        emitter_id_node* next;
    };

    class module_type
    {
    public:
        module_type(S32 rings_max, S32 ring_emitters_max, bool tweak_alloc);
        void reset();
        void update(F32 dt);
        void render();
        S32 get_raster_id(U32 texture);
        S32 get_raster_id(RwTexture* texture);
        S32 get_raster_id(RwRaster* raster);
        S32 alloc_emitter_id();
        void free_emitter_id(S32 id);
        S32 find_unused_raster() const;
        ring_type* alloc_ring();
        void free_ring(ring_type* ring);
        void update_rings(F32 dt);
        void render_rings();
        void render_ring_batch(xIMLockContext& lock);

        bool rings_full() const
        {
            return rings_used >= rings_max;
        }

    private:
        struct
        {
            bool sort_rings;
        } flag;
        ring_type* rings;
        S32 rings_max;
        S32 rings_used;
        RwRaster* rasters[MAX_RASTERS];
        S32 rasters_used;
        zSmashRingEmitter::activity_data* ring_emitters;
        S32 ring_emitters_max;
        S32 ring_emitters_used;
        emitter_id_node* emitter_id_buffer;
        emitter_id_node* emitter_id_head;
        S32 emitter_ids_max;
        void debug_init() {}
        void debug_update(F32) {}

        friend class ::zSmashRingEmitter;
    };

    module_type* module;

    void get_scene_parameters(S32& max_rings, S32& ring_emitters_max)
    {
        switch (globals.sceneCur->sceneID) {
        case IDTAG('N','I','0','3'):
        case IDTAG('N','J','0','3'):
            max_rings = DEFAULT_MAX_RINGS;
            ring_emitters_max = DEFAULT_RING_EMITTERS_MAX;
            break;
        default:
            max_rings = 0;
            ring_emitters_max = 0;
            break;
        }
    }
} // namespace

struct zSmashRingEmitter::activity_data
{
    zSmashRingEmitter* owner;
    const config_type* cfg;
    S32 raster_id;
    S32 emitter_id;
    S32 ring_index;
    F32 age;
    xVec3 center;
    F32 sscale;
    F32 ds;
    F32 force_scale;
    F32 force_damp;
    F32 yaccel_rise;
    F32 yaccel_fall;
    F32 du;
    F32 dcos;
    F32 dsin;
    F32 age_end_scale;
    F32 age_fall_scale;
    F32 alpha0_start;
    F32 dalpha0;
    F32 alpha1_start;
    F32 dalpha1;
};

module_type::module_type(S32 rings_max, S32 ring_emitters_max, bool tweak_alloc)
    : rings_max(rings_max), ring_emitters_max(ring_emitters_max), emitter_ids_max(ring_emitters_max)
{
    rings = new (eMemStaticType_0, 0) ring_type[this->rings_max];
    ring_emitters = new (eMemStaticType_0, 0) zSmashRingEmitter::activity_data[this->ring_emitters_max];
    emitter_id_buffer = new (eMemStaticType_0, 0) emitter_id_node[emitter_ids_max];

    rings_used = 0;
    ring_emitters_used = 0;
    rasters_used = 0;
    reset();

    debug_init();
}

void module_type::reset()
{
    for (S32 i = 0; i < ring_emitters_used; i++) {
        if (ring_emitters[i].owner)
            ring_emitters[i].owner->act = NULL;
    }

    rings_used = 0;
    ring_emitters_used = 0;
    rasters_used = 0;
    emitter_id_node* it = emitter_id_buffer;
    emitter_id_node* end = it + emitter_ids_max - 1;
    for (; it != end; it++)
        it->next = it + 1;
    it->next = NULL;
    emitter_id_head = emitter_id_buffer;
}

void module_type::update(F32 dt)
{
    zSmashRingEmitter::activity_data* ring_emitter = ring_emitters, *end_ring_emitter = ring_emitter + ring_emitters_used;

    for (; ring_emitter != end_ring_emitter; ring_emitter++)
        ring_emitter->owner->update(dt);

    if (rings_used > 0) {
        update_rings(dt);
    }

    debug_update(dt);
}

void module_type::render()
{
    if (rings_used > 0)
        render_rings();
}

S32 module_type::get_raster_id(U32 texture)
{
    return get_raster_id(texture == 0 ? NULL : (RwTexture*)xSTFindAsset(texture));
}

S32 module_type::get_raster_id(RwTexture* texture)
{
    return get_raster_id(texture == NULL ? NULL : RwTextureGetRaster(texture));
}

S32 module_type::get_raster_id(RwRaster* raster)
{
    for (S32 i = 0; i < rasters_used; i++) {
        if (rasters[i] == raster)
            return i;
    }
    if (rasters_used >= MAX_RASTERS) {
        S32 unused = find_unused_raster();
        rasters[unused] = raster;
        return unused;
    } else {
        rasters[rasters_used] = raster;
        rasters_used++;
        return rasters_used - 1;
    }
}

S32 module_type::alloc_emitter_id()
{
    S32 id = emitter_id_head - emitter_id_buffer;
    emitter_id_head = emitter_id_head->next;
    return id;
}

void module_type::free_emitter_id(S32 id)
{
    emitter_id_node* node = emitter_id_buffer + id;
    node->next = emitter_id_head;
    emitter_id_head = node;
}

S32 module_type::find_unused_raster() const
{
    bool used[MAX_RASTERS];
    memset(used, 0, rasters_used);

    ring_type* ring = rings;
    ring_type* end_ring = ring + rings_used;
    for (; ring != end_ring; ring++) {
        S32 raster_id = ring->sort_key >> 24;
        used[raster_id] = true;
    }
    for (S32 i = 0; i < rasters_used; i++) {
        if (!used[i])
            return i;
    }

    return -1;
}

ring_type* module_type::alloc_ring()
{
    rings_used++;
    flag.sort_rings = true;
    return rings + rings_used - 1;
}

void module_type::free_ring(ring_type* ring)
{
    rings_used--;
    ring_type* tail = rings + rings_used;
    if (tail != ring) {
        *ring = *tail;
    }

    flag.sort_rings = false;
}

void module_type::update_rings(F32 dt)
{
    ring_type* ring = rings;
    ring_type* end_ring = ring + rings_used;
    while (ring != end_ring) {
        ring->age += dt;
        if (ring->age >= ring->age_end) {
            free_ring(ring);
            end_ring--;
            continue;
        }

        F32 t;
        if (ring->age < ring->age_fall) {
            t = ring->age;
            ring->y = ring->center.y + ring->yvel * t + ring->yaccel_rise * t * t;
        } else {
            t = ring->age - ring->age_fall;
            ring->y = ring->ypeak + ring->yaccel_fall * t * t;
        }

        ring++;
    }
}

void module_type::render_rings()
{
    zRenderState(SDRS_SmashRing);

    if (flag.sort_rings) {
        quicksort_int(rings, rings_used, sizeof(ring_type), 0);
    }

    xIMLockContext lock;
    xVec3* pos = NULL;
    xVec2* uv;
    U32* color;
    S32 verts_size, last_raster_id = -1;
    ring_type* ring = rings;
    ring_type* end_ring = ring + rings_used;
    for (; ring != end_ring; ring++) {
        S32 raster_id = ring->sort_key >> 24;
        if (raster_id != last_raster_id) {
            if (pos) {
                render_ring_batch(lock);
            }
            verts_size = (ring->segments + 1) * 2;
            ring_type* batch_ring = ring + 1;
            for (; batch_ring < end_ring; batch_ring++) {
                if ((batch_ring->sort_key >> 24) != raster_id)
                    break;
                verts_size += (batch_ring->segments + 1) * 2 + 2;
            }

            last_raster_id = raster_id;
            RwRaster* raster = rasters[raster_id];
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
            xIMLock(lock, XIM_TRISTRIP, verts_size);
            pos = lock.pos;
            uv = lock.uv;
            color = (U32*)lock.color;
        }

        F32 Cx = ring->center.x;
        F32 Cz = ring->center.z;
        F32 Ay = ring->center.y;
        F32 By = ring->y;
        F32 r0 = ring->radius0;
        F32 r1 = ring->radius1;
        U32 color0 = *(U32*)&ring->color0;
        U32 color1 = *(U32*)&ring->color1;
        F32 du = ring->du, dsin = ring->dsin, dcos = ring->dcos, u = ring->u, s = 0.0f, c = 1.0f;
        if (pos != lock.pos) {
            pos->assign(Cx, Ay, Cz + r0); pos++;
            uv++; color++;
        }
        xVec3* const end_pos = pos + ring->segments * 2;
        while (pos != end_pos) {
            pos->assign(Cx + r0 * s, Ay, Cz + r0 * c); pos++;
            uv->assign(0.0f, u); uv++;
            *color = color0; color++;
            pos->assign(Cx + r1 * s, By, Cz + r1 * c); pos++;
            uv->assign(1.0f, u);
            uv++;
            *color = color1;
            color++;
            u += du;
            F32 tempc = c;
            c = dcos * c - dsin * s;
            s = dcos * s + dsin * tempc;
        }
        pos->assign(Cx, Ay, Cz + r0); pos++;
        uv->assign(0.0f, u); uv++;
        *color = color0; color++;
        pos->assign(Cx, By, Cz + r1); pos++;
        uv->assign(1.0f, u); uv++;
        *color = color1;
        color++;
        if ((pos - lock.pos) != verts_size) {
            pos->assign(Cx, By, Cz + r1); pos++;
            uv++; color++;
        }
    }
    render_ring_batch(lock);
}

void module_type::render_ring_batch(xIMLockContext& lock)
{
    xIMRender(lock, NULL);
    xIMUnlock(lock);
}

void zSmashRingSceneEnter()
{
    S32 max_rings, ring_emitters_max;
    get_scene_parameters(max_rings, ring_emitters_max);

    if (max_rings <= 0) {
        module = NULL;
    } else {
        module = new (eMemStaticType_0, 0) module_type(max_rings, ring_emitters_max, false);
    }

    if (module)
        tweak::add_tweaks();
}

void zSmashRingSceneExit()
{
    if (!module)
        return;
}

void zSmashRingReset()
{
    if (module)
        module->reset();
}

void zSmashRingUpdate(F32 dt)
{
    if (module)
        module->update(dt);
}

void zSmashRingRender()
{
    if (module)
        module->render();
}

void zSmashRingEmitter::create()
{
    act = NULL;
}

void zSmashRingEmitter::start(const config_type& cfg, const xVec3& center)
{
    activate();
    act->cfg = &cfg;
    act->age = 0.0f;
    act->raster_id = module->get_raster_id(cfg.texture);
    act->center = center;
    act->ring_index = 0;
    act->sscale = 1.0f / cfg.radial_vel;
    act->ds = cfg.emit_dist * act->sscale;
    act->force_scale = xsqrt(2.0f * cfg.gravity_rise * cfg.max_height);
    act->force_damp = -cfg.height_damp;
    act->yaccel_rise = -0.5f * cfg.gravity_rise;
    act->yaccel_fall = -0.5f * cfg.gravity_fall;
    act->du = (F32)cfg.texture_repeats / (F32)cfg.ring_segments;
    F32 dang = 2.0f * M_PI / cfg.ring_segments;
    act->dcos = icos(dang);
    act->dsin = isin(dang);
    act->age_fall_scale = 1.0f / cfg.gravity_rise;
    act->age_end_scale = xsqrt(2.0f / act->cfg->gravity_fall);
    F32 life = act->sscale * (cfg.radius_outer - cfg.radius_inner);
    F32 ilife = 1.0f / life;
    act->alpha0_start = cfg.color_lower.a;
    act->dalpha0 = -act->alpha0_start * ilife;
    act->alpha1_start = cfg.color_upper.a;
    act->dalpha1 = -act->alpha1_start * ilife;
}

void zSmashRingEmitter::update(F32 dt)
{
    F32 s0 = act->age;
    F32 s1 = s0 + dt;
    act->age = s1;

    F32 rmin = act->cfg->radius_inner, rmax = act->cfg->radius_outer;
    F32 rvel = act->cfg->radial_vel;
    F32 r0 = rmin + rvel * s0;
    F32 r1 = rmin + rvel * s1;
    if (r1 > rmax) {
        r1 = rmax;
        s1 = act->sscale * (r1 - rmin);
    }

    F32 dr = act->cfg->emit_dist;
    F32 ds = act->ds;
    F32 force_scale = act->force_scale;
    F32 force_damp = act->force_damp;
    F32 r = r0 + dr - xfmod(r0, dr);
    F32 s = act->sscale * (r - rmin);
    for (; r <= r1; r += dr, s += ds) {
        F32 force = force_scale * xexp(force_damp * s);
        F32 yvel = force;
        if (module->rings_full())
            break;
        ring_type* ring = module->alloc_ring();
        ring->set_sort_key(act->raster_id, act->emitter_id, act->ring_index);
        ring->segments = act->cfg->ring_segments;
        ring->age = s0 - s;
        F32 tpeak = yvel * act->age_fall_scale;
        F32 ypeak = yvel * tpeak + act->yaccel_rise * tpeak * tpeak;
        F32 tfall = act->age_end_scale * xsqrt(ypeak);
        ring->age_fall = tpeak;
        ring->ypeak = act->center.y + ypeak;
        ring->age_end = tpeak + tfall;
        ring->center = act->center;
        ring->yvel = yvel;
        ring->yaccel_rise = act->yaccel_rise;
        ring->yaccel_fall = act->yaccel_fall;
        ring->radius0 = r;
        ring->radius1 = r;
        ring->u = xurand();
        ring->du = act->du;
        ring->dcos = act->dcos;
        ring->dsin = act->dsin;
        F32 alpha0 = act->alpha0_start + act->dalpha0 * s;
        F32 alpha1 = act->alpha1_start + act->dalpha1 * s;
        *(U32*)&ring->color0 = (*(U32*)&act->cfg->color_lower & 0xFFFFFF00) | (U32)alpha0;
        *(U32*)&ring->color1 = (*(U32*)&act->cfg->color_upper & 0xFFFFFF00) | (U32)alpha1;

        act->ring_index++;
    }

    if (r1 >= rmax)
        deactivate();
}

zSmashRingEmitter::activity_data* zSmashRingEmitter::alloc_activity()
{
    module->ring_emitters_used++;
    return &module->ring_emitters[module->ring_emitters_used - 1];
}

void zSmashRingEmitter::free_activity(activity_data* v)
{
    module->ring_emitters_used--;
    activity_data* tail = module->ring_emitters + module->ring_emitters_used;
    if (v != tail) {
        *v = *tail;
        v->owner->act = v;
    }
}

void zSmashRingEmitter::activate()
{
    if (active())
        return;
    if (module->ring_emitters_used >= module->ring_emitters_max)
        return;

    act = alloc_activity();
    act->owner = this;
    act->emitter_id = module->alloc_emitter_id();
}

void zSmashRingEmitter::deactivate()
{
    module->free_emitter_id(act->emitter_id);
    free_activity(act);
    act = NULL;
}
