#include "xCommon.h"
#include "zShrapnelEmitter.h"

#include "xModel.h"
#include "xModelPipe.h"
#include "xRand.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zGlobals.h"
#include "zScene.h"
#include "zShrapnel.h"

#include <string.h>

// GUESSED NAMES
#define DEFAULT_SPHERE_EMITTERS_MAX 16
#define DEFAULT_FRAG_ASSET_MAX 32

enum
{
    MAX_FRAG_MODELS = 12
};

namespace
{
    struct shared_frag_asset;
}

struct zShrapnelEmitterSphere::activity_data
{
    xMat4x3 mat;
    struct
    {
        bool modulate_color;
    } flag;
    zShrapnelEmitterSphere* owner;
    const config_type* cfg;
    shared_frag_asset* asset;
    xModelInstance parent_model;
    U32 model_ids[MAX_FRAG_MODELS];
    RpAtomic* models[MAX_FRAG_MODELS];
    S32 models_size;
    xVec3* dir;
    F32 zmin;
    F32 zmax;
    F32 radius_range;
    F32 vel_range;
    F32 intensity_range;
    F32 rot_vel_range;
    F32 scale_range;
};

namespace
{
    namespace tweak
    {
        void add_tweaks() {}
    } // namespace tweak

    struct shared_frag_asset
    {
        union
        {
            S32 refcount;
            shared_frag_asset* next;
        };
        zShrapnelEmitterSphere* owner;
        zShrapnelAsset shrap;
        zFragProjectileAsset proj;
    };

    class module_type
    {
    public:
        module_type(S32 sphere_emitters_max, S32 frag_asset_max, bool tweak_alloc);
        void reset();
        void update(F32 dt);
        void render();
        shared_frag_asset* alloc_frag_asset();
        void free_frag_asset(shared_frag_asset* frag);
        void ref_frag_asset(shared_frag_asset* frag);
        void unref_frag_asset(shared_frag_asset* frag);
        shared_frag_asset* get_frag_asset(const zFragProjectileAsset* from);

    private:
        friend class zShrapnelEmitterSphere;

        struct
        {
            U8 foo;
        } flag;
        zShrapnelEmitterSphere::activity_data* sphere_emitters;
        S32 sphere_emitters_max;
        S32 sphere_emitters_used;
        shared_frag_asset* frag_asset_buffer;
        shared_frag_asset* frag_asset_head;
        S32 frag_asset_max;
        void debug_init() {}
        void debug_update(F32) {}
    };

    module_type* module;

    void get_scene_parameters(S32& sphere_emitters_max, S32& frag_asset_max)
    {
        switch (globals.sceneCur->sceneID) {
        case IDTAG('N','I','0','3'):
        case IDTAG('N','J','0','3'):
            sphere_emitters_max = DEFAULT_SPHERE_EMITTERS_MAX;
            frag_asset_max = DEFAULT_FRAG_ASSET_MAX;
            break;
        case IDTAG('H','S','0','1'):
            sphere_emitters_max = DEFAULT_SPHERE_EMITTERS_MAX;
            frag_asset_max = DEFAULT_FRAG_ASSET_MAX;
            break;
        default:
            sphere_emitters_max = 0;
            frag_asset_max = 0;
            break;
        }
    }

    module_type::module_type(S32 sphere_emitters_max, S32 frag_asset_max, bool tweak_alloc)
        : sphere_emitters_max(sphere_emitters_max), frag_asset_max(frag_asset_max)
    {
        sphere_emitters = new (eMemStaticType_0, 0) zShrapnelEmitterSphere::activity_data[sphere_emitters_max];
        frag_asset_buffer = new (eMemStaticType_0, 0) shared_frag_asset[frag_asset_max];

        reset();

        debug_init();
    }

    void module_type::reset()
    {
        sphere_emitters_used = 0;
        memset(frag_asset_buffer, 0, frag_asset_max * sizeof(shared_frag_asset));

        shared_frag_asset* proj = frag_asset_buffer, *end_proj = proj + frag_asset_max - 1;
        for (; proj != end_proj; proj++)
            proj->next = proj + 1;

        proj->next = NULL;
        frag_asset_head = frag_asset_buffer;
    }

    void module_type::update(F32 dt)
    {
        zShrapnelEmitterSphere::activity_data* sphere_emitter = sphere_emitters, *end_sphere_emitter = sphere_emitter + sphere_emitters_used;

        for (; sphere_emitter != end_sphere_emitter; sphere_emitter++)
            sphere_emitter->owner->update(dt);

        debug_update(dt);
    }

    void module_type::render()
    {
    }

    shared_frag_asset* module_type::alloc_frag_asset()
    {
        shared_frag_asset* proj = frag_asset_head;
        frag_asset_head = proj->next;
        proj->refcount = 0;
        return proj;
    }

    void module_type::free_frag_asset(shared_frag_asset* frag)
    {
        frag->next = frag_asset_head;
        frag_asset_head = frag;
    }

    void module_type::ref_frag_asset(shared_frag_asset* frag)
    {
        frag->refcount++;
    }

    void module_type::unref_frag_asset(shared_frag_asset* frag)
    {
        frag->refcount--;
        if (frag->refcount <= 0)
            free_frag_asset(frag);
    }

    shared_frag_asset* module_type::get_frag_asset(const zFragProjectileAsset* from)
    {
        shared_frag_asset* proj = (shared_frag_asset*)((U8*)from - offsetof(shared_frag_asset, proj));
        return proj;
    }
} // namespace

void zShrapnelEmitterSceneEnter()
{
    S32 sphere_emitters_max, frag_asset_max;
    get_scene_parameters(sphere_emitters_max, frag_asset_max);

    if (sphere_emitters_max <= 0) {
        module = NULL;
    } else {
        module = new (eMemStaticType_0, 0) module_type(sphere_emitters_max, frag_asset_max, false);
    }

    if (module)
        tweak::add_tweaks();
}

void zShrapnelEmitterSceneExit()
{
    if (!module)
        return;
}

void zShrapnelEmitterReset()
{
    if (module)
        module->reset();
}

void zShrapnelEmitterUpdate(F32 dt)
{
    if (module)
        module->update(dt);
}

void zShrapnelEmitterRender()
{
    if (module)
        module->render();
}

void zShrapnelEmitterSphere::create()
{
    act = NULL;
}

void zShrapnelEmitterSphere::reset()
{
    act = NULL;
}

void zShrapnelEmitterSphere::activate(const config_type& cfg)
{
    if (module->sphere_emitters_used >= module->sphere_emitters_max)
        return;
    if (!module->frag_asset_head)
        return;

    act = alloc_activity();
    act->owner = this;
    act->cfg = &cfg;
    act->asset = module->alloc_frag_asset();
    module->ref_frag_asset(act->asset);
    act->asset->owner = this;

    zShrapnelAsset& shrap = act->asset->shrap;
    shrap.fassetCount = 1;
    shrap.shrapnelID = 0;
    shrap.initCB = zShrapnel_DefaultInit;

    zFragProjectileAsset& proj = act->asset->proj;
    proj.type = eFragProjectile;
    proj.id = 0;
    memset(proj.parentID, 0, sizeof(proj.parentID));
    proj.delay = 0.0f;
    proj.minScale = 1.0f;
    proj.maxScale = 1.0f;
    proj.scaleCurveID = 0;
    proj.scaleCurve = NULL;

    memset(&act->parent_model, 0, sizeof(act->parent_model));
    act->parent_model.Mat = (RwMatrix*)&act->mat;

    set_config(cfg);
}

void zShrapnelEmitterSphere::set_config(const config_type& cfg)
{
    act->cfg = &cfg;

    act->radius_range = (1.0f / 4294967296.0f) * (cfg.radius_max - cfg.radius_min);
    act->vel_range = (1.0f / 4294967296.0f) * (cfg.vel_max - cfg.vel_min);
    act->intensity_range = (1.0f / 4294967296.0f) * (cfg.intensity_max - cfg.intensity_min);
    act->rot_vel_range = (1.0f / 4294967296.0f) * (cfg.rot_vel_max - cfg.rot_vel_min);
    act->scale_range = (1.0f / 4294967296.0f) * (cfg.scale_max - cfg.scale_min);
    act->zmin = isin(cfg.pitch_min);
    act->zmax = isin(cfg.pitch_max);

    act->flag.modulate_color = cfg.intensity_min < 1.0f || cfg.intensity_max < 1.0f || cfg.color.r < 1.0f ||
                               cfg.color.g < 1.0f || cfg.color.b < 1.0f;

    zFragProjectileAsset& proj = act->asset->proj;
    proj.lifetime = cfg.lifetime;
    proj.bounce = cfg.bounce;
    proj.maxBounces = cfg.max_bounces;
    proj.flags = cfg.proj_flags | 0x1000;
    proj.childID = cfg.child;
    proj.child = proj.childID == 0 ? NULL : (zShrapnelAsset*)xSTFindAsset(proj.childID);
    proj.gravity = cfg.gravity;

    act->models_size = 0;
    for (S32 i = 0; i < cfg.models_size; i++) {
        U32 model_id = cfg.models[i];
        act->models[act->models_size] = xModelFindAtomic(model_id, &act->model_ids[act->models_size]);
        if (act->models[act->models_size])
            act->models_size++;
    }

    xModelPipe pipe = xModelGetPipe(act->models[0]);
    if ((pipe.Flags & eSRCBLEND_MASK) == (ePIPEBLEND_ONE << eSRCBLEND_SHIFT))
        proj.flags |= 0x2000;
}

void zShrapnelEmitterSphere::spawn(const xMat4x3& mat, S32 amount)
{
    if (amount < 0) {
        amount = act->cfg->spawn_min;
        S32 spawn_range = act->cfg->spawn_max - act->cfg->spawn_min;
        if (spawn_range > 0)
            amount += xrand_RandomInt32() % spawn_range;
    }
    if (amount <= 0) {
        return;
    }

    act->mat = mat;

    xVec3* dir_buffer = (xVec3*)xMEMPUSHTEMP(amount * sizeof(xVec3));
    xRandUniformSpherePoints(dir_buffer, amount, act->zmin, act->zmax);
    act->dir = dir_buffer;

    zShrapnelAsset& shrap = act->asset->shrap;
    zFragProjectileAsset& proj = act->asset->proj;
    for (S32 i = 0; i < amount; i++) {
        S32 model_index = xrand_RandomInt32() % act->models_size;
        proj.modelInfoID = act->model_ids[model_index];
        proj.modelFile = act->models[model_index];
        zShrapnel_DefaultInit(&shrap, &act->parent_model, NULL, cb_init_projectile);
    }

    xMEMPOPTEMP(dir_buffer);
}

void zShrapnelEmitterSphere::update(F32)
{
}

zShrapnelEmitterSphere::activity_data* zShrapnelEmitterSphere::alloc_activity()
{
    module->sphere_emitters_used++;
    return &module->sphere_emitters[module->sphere_emitters_used - 1];
}

void zShrapnelEmitterSphere::init_projectile(zFrag* frag)
{
    zFragProjectile& proj = frag->info.projectile;

    xVec3 dir;
    xMat3x3RMulVec(&dir, &act->mat, act->dir);
    act->dir++;

    F32 radius = act->cfg->radius_min + act->radius_range * xrand_RandomInt32();
    proj.path.initPos.x = dir.x * radius + act->mat.pos.x;
    proj.path.initPos.y = dir.y * radius + act->mat.pos.y;
    proj.path.initPos.z = dir.z * radius + act->mat.pos.z;

    F32 velmag = act->cfg->vel_min + act->vel_range * xrand_RandomInt32();
    proj.path.initVel.assign(dir.x * velmag, dir.y * velmag, dir.z * velmag);

    proj.alpha = act->cfg->color.a;
    if (act->flag.modulate_color) {
        F32 intensity = act->cfg->intensity_min + act->intensity_range * xrand_RandomInt32();
        proj.model->RedMultiplier = intensity * act->cfg->color.r;
        proj.model->GreenMultiplier = intensity * act->cfg->color.g;
        proj.model->BlueMultiplier = intensity * act->cfg->color.b;
        proj.model->Flags |= ModelInstance_ExternalColor;
    }

    proj.angVel = act->cfg->rot_vel_min + act->rot_vel_range * xrand_RandomInt32();
    zShrapnel_CalcBounceCoefficients(proj.bounceC1, proj.bounceC2, act->cfg->bounce, act->cfg->friction);

    F32 scale = act->cfg->scale_min + act->scale_range * xrand_RandomInt32();
    xMat4x3& proj_mat = *(xMat4x3*)proj.model->Mat;
    xMat3x3MulScaleC(&proj_mat, &proj_mat, scale, scale, scale);
    proj.scale = scale;

    module->ref_frag_asset(act->asset);

    frag->destroy = cb_destroy_projectile;
}

void zShrapnelEmitterSphere::cb_init_projectile(zFrag* frag, zFragAsset* asset)
{
    shared_frag_asset* sfrag = module->get_frag_asset((zFragProjectileAsset*)asset);
    sfrag->owner->init_projectile(frag);
}

void zShrapnelEmitterSphere::cb_destroy_projectile(zFrag* frag)
{
    zFragProjectile& proj = frag->info.projectile;
    shared_frag_asset* sfrag = module->get_frag_asset(proj.fasset);
    module->unref_frag_asset(sfrag);
}
