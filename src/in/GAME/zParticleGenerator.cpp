#include "xCommon.h"
#include "zParticleGenerator.h"

#include "xCam.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xString.h"
#include "xstransvc.h"
#include "zBase.h"
#include "xEvent.h"
#include "zParticleLocator.h"
#include "zParticleSystems.h"
#include "zScene.h"

#include <stdlib.h>

// GUESSED NAMES
#define EXTRA_GENERATORS 128
#define NUM_HANDLER_SETS 7

namespace
{
S32 max_system_asset_size;
zParticleSystem** systems;
zParticleSystem** system_handler_set[NUM_HANDLER_SETS];
S32 system_handler_set_size[NUM_HANDLER_SETS];
zParticleGenerator** generators;
S32 max_generators;
S32 generators_used;

inline void validate_asset(const zParticleAsset&, S32) {}

void create_handler_sets()
{
    S32 total_size = 0;
    for (S32 handler = 0; handler < NUM_HANDLER_SETS; handler++) {
        S32 size = 0;
        zParticleSystem** sys = systems, **end_sys = sys + zParticleAsset::MAX_SYSTEM;

        for (; sys != end_sys; sys++) {
            S32 need_mask = 1 << handler;
            if ((*sys)->need & need_mask)
                size++;
        }
        system_handler_set_size[handler] = size;
        total_size += size;
    }

    if (total_size <= 0) {
        return;
    }

    zParticleSystem** handler_buffer = new (eMemStaticType_0, 0) zParticleSystem*[total_size];

    zParticleSystem** set = handler_buffer;
    for (S32 handler = 0; handler < NUM_HANDLER_SETS; handler++) {
        system_handler_set[handler] = set;
        zParticleSystem** sys = systems, **end_sys = sys + zParticleAsset::MAX_SYSTEM;

        for (; sys != end_sys; sys++) {
            S32 need_mask = 1 << handler;
            if ((*sys)->need & need_mask) {
                *set = *sys;
                set++;
            }
        }
    }
}

void sort_handler_sets()
{
}

S32 compare_generator_systems_function(const void* e1, const void* e2)
{
    const zParticleGenerator* g1 = *(const zParticleGenerator**)e1;
    const zParticleGenerator* g2 = *(const zParticleGenerator**)e2;
    if (g1->asset->system_type != g2->asset->system_type)
        return g1->asset->system_type - g2->asset->system_type;
    return (S32)g1 - (S32)g2;
}

void sort_generators()
{
    qsort(generators, generators_used, sizeof(zParticleGenerator*), compare_generator_systems_function);

    zParticleSystem** sys = systems;
    zParticleSystem** end_sys = sys + zParticleAsset::MAX_SYSTEM;
    zParticleGenerator** first_gen = generators;
    zParticleGenerator** last_gen = first_gen + generators_used;
    for (; sys != end_sys; sys++) {
        if (first_gen == last_gen)
            break;
        S32 system_type = sys - systems, next_system_type = system_type + 1;
        zParticleGenerator** found_gen = first_gen;
        for (; found_gen < last_gen; found_gen++) {
            if (system_type != (*found_gen)->asset->system_type)
                break;
        }
        (*sys)->generators = first_gen;
        (*sys)->generators_size = found_gen - first_gen;
        first_gen = found_gen;
        if (first_gen == last_gen)
            break;
    }
}

void create_generators()
{
    U32 type = xStrHash(zParticleAsset::type_name());
    S32 asses = xSTAssetCountByType('DYNA');

    S32 total = 0;
    for (S32 i = 0; i < asses; i++) {
        U32 asset_size;
        const zParticleAsset* asset = (const zParticleAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (asset->type != type)
            continue;
        validate_asset(*asset, asset_size);
        total++;
    }

    max_generators = total + EXTRA_GENERATORS;
    generators = new (eMemStaticType_0, 0) zParticleGenerator*[max_generators];

    zParticleGenerator** gen = generators;
    for (S32 i = 0; i < asses; i++) {
        zParticleAsset* asset = (zParticleAsset*)xSTFindAssetByType('DYNA', i, NULL);
        if (asset->type != type)
            continue;
        *gen = systems[asset->system_type]->create_generator(*asset);
        if (*gen)
            gen++;
    }

    generators_used = gen - generators;
    sort_generators();
}
} // namespace

void zParticleSceneEnter()
{
    zParticleLocator::scene_enter();

    systems = zParticleSystemCreateAll();

    max_system_asset_size = 0;
    zParticleSystem** sys = systems, **end_sys = sys + zParticleAsset::MAX_SYSTEM;
    for (; sys != end_sys; sys++) {
        (*sys)->generators = NULL;
        (*sys)->generators_size = 0;

        S32 size = (*sys)->get_asset_size();
        if (max_system_asset_size < size)
            max_system_asset_size = size;
    }

    create_handler_sets();
    sort_handler_sets();

    zParticleSystem** set = system_handler_set[0];
    zParticleSystem** end_set = set + system_handler_set_size[0];
    for (; set != end_set; set++)
        (*set)->scene_enter();
    create_generators();
}

void zParticleSceneExit()
{
    zParticleGenerator** gen = generators;
    zParticleGenerator** end_gen = gen + generators_used;
    for (; gen != end_gen; gen++)
        systems[(*gen)->asset->system_type]->destroy_generator(*gen);
    zParticleSystem** set = system_handler_set[1];
    zParticleSystem** end_set = set + system_handler_set_size[1];
    for (; set != end_set; set++)
        (*set)->scene_exit();
}

void zParticleSetup()
{
    zParticleSystem** set = system_handler_set[2], **end_set = set + system_handler_set_size[2];
    for (; set != end_set; set++)
        (*set)->setup();
}

void zParticleReset()
{
    zParticleSystem** set = system_handler_set[3], **end_set = set + system_handler_set_size[3];
    for (; set != end_set; set++) {
        (*set)->reset();
    }
}

void zParticleUpdate(F32 dt)
{
    zParticleSystem** set = system_handler_set[4], **end_set = set + system_handler_set_size[4];
    for (; set != end_set; set++)
        (*set)->update(dt);
}

void zParticlePreRender()
{
    zParticleSystem** set = system_handler_set[5], **end_set = set + system_handler_set_size[5];
    for (; set != end_set; set++)
        (*set)->pre_render();
}

void zParticleRender()
{
    zParticleSystem** set = system_handler_set[6], **end_set = set + system_handler_set_size[6];
    for (; set != end_set; set++)
        (*set)->render();
}

void zParticleGenerator::create(zParticleSystem& system, zParticleAsset& asset)
{
    xBaseInit(this, &asset);
    this->asset = &asset;
    baseType = eBaseTypeParticleGenerator;
    flags = 0;
    eventFunc = event_handler;
    if (linkCount) link = (xLinkAsset*)((U8*)&asset + system.get_asset_size());
    zSceneObjHashtableAdd(id, this);
}

void zParticleGenerator::reset()
{
    if (asset->flags & 0x1)
        flags |= FLAG_ON;
    else
        flags &= ~FLAG_ON;
}

void zParticleGenerator::activate()
{
    flags |= FLAG_ON;
}

void zParticleGenerator::deactivate()
{
    flags &= ~FLAG_ON;
}

void zParticleGenerator::event_handler(xBase*, xBase* to, U32 event, const F32*, xBase*, U32)
{
    zParticleGenerator& gen = *(zParticleGenerator*)to;
    switch (event) {
    case eEventReset:
        gen.reset();
        break;
    case eEventOn:
        gen.activate();
        break;
    case eEventOff:
        gen.deactivate();
        break;
    }
}

xEnt* zParticleGenerator::get_attach_entity(const zParticleAsset& asset)
{
    U32 id;
    switch (asset.attach_type) {
    case zParticleAsset::ATTACH_ENTITY:
        id = asset.attach.entity.entity;
        break;
    case zParticleAsset::ATTACH_ENTITY_TAG:
        id = asset.attach.entity_tag.entity;
        break;
    case zParticleAsset::ATTACH_FIXED:
    default:
        return NULL;
    }

    xEnt* ent = (xEnt*)xSTFindAsset(id);

    if (!ent) {
        return NULL;
    }
    if (!(ent->baseFlags & k_XBASE_IS_ENTITY)) {
        return NULL;
    }

    if (ent->model == NULL) {
        return NULL;
    }

    return ent;
}

void zParticleGenerator::perturb_dir(xVec3& dir, F32 angle)
{
    F32 rand_scale = angle * (1.0f / 4294967296.0f);
    F32 ang_min = 0.5f * angle;
    xVec3 ang = { rand_scale * xrand_RandomInt32() - ang_min, rand_scale * xrand_RandomInt32() - ang_min,
                  rand_scale * xrand_RandomInt32() - ang_min };
    xMat3x3 mat;
    xMat3x3Euler(&mat, &ang);
    xMat3x3LMulVec(&dir, &mat, &dir);
}
