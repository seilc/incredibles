#include "xCommon.h"
#include "zTransientModel.h"

#include "containers.h"
#include "xCam.h"
#include "xFont.h"
#include "xMath.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xTransient.h"
#include "xutil.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zTransient.h"

// GUESSED NAMES
#define DEFAULT_EMITTERS_MAX 8
#define DEFAULT_INSTANCES_MAX 128

enum { MAX_MODELS = 8 };

namespace
{
    namespace tweak
    {
        void add_tweaks() {}
    } // namespace tweak

    struct transient_instance
    {
        F32 age;
        F32 alpha_scale;
        xModelInstance* model;
        zTransientModelEmitter* owner;
        xSpacePartitionTree2D::entry_data* space_entry;
    };

    typedef pool_list<transient_instance> instance_list; // GUESSED NAME
} // namespace

struct zTransientModelEmitter::activity_data
{
    xMat4x3 mat;
    struct
    {
        bool modulate_color;
    } flag;
    zTransientModelEmitter* owner;
    const config_type* cfg;
    U32 model_ids[MAX_MODELS];
    RpAtomic* models[MAX_MODELS];
    S32 models_size;
    instance_list::node_type* head;
    instance_list::node_type* tail;
    S32 active;
    F32 intensity_range;
    F32 scale_range;
    F32 fade_in_alpha_scale;
    F32 fade_out_alpha_scale;
};

namespace
{
    class module_type
    {
    public:
        module_type(S32 emitters_max, S32 instances_max, bool tweak_alloc);
        void reset();
        void update(F32 dt);
        void render();
        instance_list::node_type* destroy_instance(instance_list::node_type* it);
        void fade_away(instance_list::node_type* it, F32 time, F32 alpha_scale);
        instance_list::node_type* fade_away(zTransientModelEmitter::activity_data& act, instance_list::node_type* it);

    private:
        struct
        {
            bool foo;
        } flag;
        linear_pool<zTransientModelEmitter::activity_data> activities;
        instance_list instances;
        instance_list::node_type* fade_head;
        S32 fade_active;
        void debug_init() {}
        void debug_update(F32) {}

        friend class ::zTransientModelEmitter;
    };

    module_type* module;

    void get_scene_parameters(S32& emitters_max, S32& instances_max)
    {
        switch (globals.sceneCur->sceneID) {
        case IDTAG('N','I','0','3'):
        case IDTAG('N','J','0','3'):
            emitters_max = DEFAULT_EMITTERS_MAX;
            instances_max = DEFAULT_INSTANCES_MAX;
            break;
        default:
            emitters_max = 0;
            instances_max = 0;
            break;
        }
    }
} // namespace

module_type::module_type(S32 emitters_max, S32 instances_max, bool tweak_alloc)
{
    activities.create(emitters_max);
    instances.create(instances_max, NULL);

    reset();

    debug_init();
}

void module_type::reset()
{
    zTransientModelEmitter::activity_data* act = activities.begin(), *end_act = activities.end();
    for (; act != end_act; act++)
        act->owner->act = NULL;
    activities.clear();

    while (!instances.empty())
        destroy_instance(instances.begin());
    instances.reset();

    fade_active = 0;
}

void module_type::update(F32 dt)
{
    zTransientModelEmitter::activity_data* act = activities.begin(), *end_act = activities.end();
    for (; act != end_act; act++)
        act->owner->update(dt);

    instance_list::node_type* it = fade_head;
    for (S32 i = 0, end = fade_active; i < end; i++) {
        transient_instance& inst = it->value;
        inst.age -= dt;
        F32 alpha = inst.alpha_scale * dt;
        if (inst.age <= 0.0f) {
            if (fade_head == it)
                fade_head = it->next;
            it = destroy_instance(it);
            fade_active--;
        } else {
            it = it->next;
        }
    }

    debug_update(dt);
}

void module_type::render()
{
    zTransientModelEmitter::activity_data* act = activities.begin(), *end_act = activities.end();
    for (; act != end_act; act++)
        act->owner->render();

    instance_list::node_type* it = fade_head;
    for (S32 i = 0, end = fade_active; i < end; i++) {
        transient_instance& inst = it->value;
        xModelBucket_AddAlphaFade(inst.model, inst.age * inst.alpha_scale);
        it = it->next;
    }
}

instance_list::node_type* module_type::destroy_instance(instance_list::node_type* it)
{
    transient_instance& inst = it->value;
    if (inst.space_entry)
        xTransient::space_tree.erase(inst.space_entry);
    xModelInstanceFree(inst.model);
    return instances.erase(it);
}

void module_type::fade_away(instance_list::node_type* it, F32 time, F32 alpha_scale)
{
    if (fade_active == 0)
        instances.move(it, instances.end());
    else
        instances.move(it, fade_head);
    fade_head = it;
    fade_active++;

    transient_instance& inst = it->value;
    inst.age = time;
    inst.alpha_scale = alpha_scale;
    if (inst.space_entry) {
        xTransient::space_tree.erase(inst.space_entry);
        inst.space_entry = NULL;
    }
}

instance_list::node_type* module_type::fade_away(zTransientModelEmitter::activity_data& act, instance_list::node_type* it)
{
    if (act.head == it)
        act.head = it->next;
    if (act.tail == it)
        act.tail = it->prev;

    instance_list::node_type* dead = it;
    it = it->next;
    act.active--;
    module->fade_away(dead, act.cfg->fade_out_time, act.fade_out_alpha_scale);
    return it;
}

namespace
{
    struct cb_check_overlap
    {
        zTransientModelEmitter* owner;
        xVec3 center;
        F32 radius2;
        S32 hits;

        cb_check_overlap(zTransientModelEmitter* owner, const xVec3& center, F32 radius, S32 hits) : owner(owner), center(center), radius2(radius * radius), hits(hits) {}

        bool operator()(xSpacePartitionTree2D::entry_data* e)
        {
            if (e->type != k_ZTRANSIENT_TYPE_MODEL)
                return true;
            instance_list::node_type* it = (instance_list::node_type*)e->value;
            if (it->value.owner != owner)
                return true;
            const xVec3& loc = ((xMat4x3*)it->value.model->Mat)->pos;
            F32 dx = loc.x - center.x, dy = loc.y - center.y, dz = loc.z - center.z;
            F32 dist2 = dx * dx + dy * dy + dz * dz;
            if (dist2 > radius2)
                return true;
            hits--;
            return hits > 0;
        }
    };
} // namespace

void zTransientModelSceneEnter()
{
    S32 emitters_max, instances_max;
    get_scene_parameters(emitters_max, instances_max);

    if (emitters_max <= 0) {
        module = NULL;
    } else {
        module = new (eMemStaticType_0, 0) module_type(emitters_max, instances_max, false);
    }

    if (module)
        tweak::add_tweaks();
}

void zTransientModelSceneExit()
{
    if (!module)
        return;
}

void zTransientModelReset()
{
    if (module)
        module->reset();
}

void zTransientModelUpdate(F32 dt)
{
    if (module)
        module->update(dt);
}

void zTransientModelRender()
{
    if (module)
        module->render();
}

void zTransientModelEmitter::create()
{
    act = NULL;
}

void zTransientModelEmitter::reset()
{
    act = NULL;
}

void zTransientModelEmitter::activate(const config_type& cfg)
{
    if (module->activities.full())
        return;

    act = alloc_activity();
    act->owner = this;
    act->cfg = &cfg;
    act->active = 0;

    set_config(cfg);
}

void zTransientModelEmitter::set_config(const config_type& cfg)
{
    act->cfg = &cfg;

    act->intensity_range = (1.0f / 4294967296.0f) * (cfg.intensity_max - cfg.intensity_min);
    act->scale_range = (1.0f / 4294967296.0f) * (cfg.scale_max - cfg.scale_min);

    act->fade_in_alpha_scale = act->cfg->fade_in_time <= 0.0f ? HUGE : 1.0f / act->cfg->fade_in_time;
    act->fade_out_alpha_scale = act->cfg->fade_out_time <= 0.0f ? HUGE : 1.0f / act->cfg->fade_out_time;
    act->flag.modulate_color = cfg.intensity_min < 1.0f || cfg.intensity_max < 1.0f || cfg.color.r < 1.0f || cfg.color.g < 1.0f || cfg.color.b < 1.0f;

    act->models_size = 0;
    for (S32 i = 0; i < cfg.models_size; i++) {
        act->models[act->models_size] = xModelFindAtomic(cfg.models[i], &act->model_ids[act->models_size]);
        if (act->models[act->models_size])
            act->models_size++;
    }
}

const zTransientModelEmitter::config_type& zTransientModelEmitter::get_config() const
{
    return *act->cfg;
}

void zTransientModelEmitter::spawn(const xMat4x3& mat, F32 fade_in_time)
{
    if (module->instances.full())
        return;

    if (act->cfg->overlap_max > 0) {
        cb_check_overlap cb(this, mat.pos, act->cfg->overlap_radius, act->cfg->overlap_max);
        xTransient::space_tree.intersect_circle(mat.pos.x, mat.pos.z, act->cfg->overlap_radius, cb);
        if (cb.hits <= 0)
            return;
    }

    S32 model_index = act->models_size <= 1 ? 0 : xrand_RandomInt32() % act->models_size;
    xModelInstance* model = xModelInstanceAlloc(act->models[model_index], NULL, 0);
    if (!model)
        return;

    model->LightKit = ZPLAYER->model->LightKit;

    if (act->cfg->max_active > 0 && act->active >= act->cfg->max_active)
        module->fade_away(*act, act->head);

    if (act->active == 0)
        act->head = act->tail = module->instances.insert(module->instances.end());
    else
        act->tail = module->instances.insert(act->tail->next);
    act->active++;

    transient_instance& inst = act->tail->value;
    inst.owner = this;
    inst.age = 0.0f;
    inst.model = model;
    if (fade_in_time == 0.0f)
        inst.alpha_scale = HUGE;
    else if (fade_in_time > 0.0f)
        inst.alpha_scale = 1.0f / fade_in_time;
    else
        inst.alpha_scale = act->fade_in_alpha_scale;

    F32 scale = act->scale_range * xrand_RandomInt32() + act->cfg->scale_min;
    xMat4x3& model_mat = *(xMat4x3*)inst.model->Mat;
    xMat3x3MulScaleC(&model_mat, &mat, scale, scale, scale);
    model_mat.pos = mat.pos;

    F32& radius = model->Data->worldBoundingSphere.radius;
    xVec3& center = (xVec3&)model->Data->worldBoundingSphere.center;
    radius = model->Data->boundingSphere.radius * scale;
    xMat4x3Toworld(&center, &model_mat, (xVec3*)&model->Data->boundingSphere.center);

    if (act->flag.modulate_color) {
        F32 intensity = act->intensity_range * xrand_RandomInt32() + act->cfg->intensity_min;
        model->RedMultiplier = act->cfg->color.r * intensity;
        model->GreenMultiplier = act->cfg->color.g * intensity;
        model->BlueMultiplier = act->cfg->color.b * intensity;
        model->Flags |= ModelInstance_ExternalColor;
    }

    if (act->cfg->overlap_max > 0 && !xTransient::space_tree.full())
        inst.space_entry = xTransient::space_tree.insert(act->tail, k_ZTRANSIENT_TYPE_MODEL, center.x, center.z, radius);
    else
        inst.space_entry = NULL;
}

void zTransientModelEmitter::update(F32 dt)
{
    F32 max_life = act->cfg->max_life;
    instance_list::node_type* it = act->head;
    S32 i = 0, end = act->active;
    if (max_life > 0.0f) {
        for (; i < end; i++) {
            transient_instance& inst = it->value;
            inst.age += dt;
            if (inst.age >= max_life)
                it = module->fade_away(*act, it);
            else
                it = it->next;
        }
    } else {
        for (; i < end; i++) {
            it->value.age += dt;
            it = it->next;
        }
    }
}

void zTransientModelEmitter::render()
{
    const xMat4x3& cam_mat = globals.cam->mat;
    F32 cx = cam_mat.pos.x, cy = cam_mat.pos.y, cz = cam_mat.pos.z;
    F32 max_dist = act->cfg->kill_dist;
    F32 max_dist2 = max_dist * max_dist;
    instance_list::node_type* it = act->head;
    for (S32 i = 0, end = act->active; i < end; i++) {
        transient_instance& inst = it->value;
        const xVec3& loc = ((xMat4x3*)inst.model->Mat)->pos;
        F32 dx = loc.x - cx, dy = loc.y - cy, dz = loc.z - cz;
        F32 dist2 = dx * dx + dy * dy + dz * dz;
        if (dist2 > max_dist2) {
            it = module->fade_away(*act, it);
            continue;
        }
        F32 alpha = inst.alpha_scale * inst.age;
        if (alpha >= 1.0f / 255) {
            if (alpha > 1.0f)
                alpha = 1.0f;
            xModelBucket_AddAlphaFade(inst.model, alpha);
        }
        it = it->next;
    }
}

zTransientModelEmitter::activity_data* zTransientModelEmitter::alloc_activity()
{
    module->activities.push_back();
    return &module->activities.back();
}
