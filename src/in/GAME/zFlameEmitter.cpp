#include "xCommon.h"
#include "zFlameEmitter.h"

#include "containers.h"
#include "xDebugTweak.h"
#include "xDynAsset.h"
#include "xFont.h"
#include "xMath.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "zBase.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zScene.h"

#include <string.h>

struct zFlameEmitter::asset_type : xDynAsset
{
    // flags
    enum
    {
        FLAG_GROUND = 0x1,
        FLAG_VISIBLE = 0x2
    };

    U32 flags;
    xVec3 loc;
    xVec3 dir;
    xVec3 scale;
    F32 heat_random;
    F32 damage;
    F32 knockback;
#if !IN_JUL19
    U32 soundID;
#endif
};

namespace {
    namespace tweak {
        xTWEAKABLE F32 rand_offset = 0.0f;
        xTWEAKABLE F32 oscil_rate = 0.5f;
    }
}

void zFlameEmitter::load(const asset_type& a)
{
    memset(this, 0, sizeof(*this));
    xBaseInit(this, &a);
    baseType = eBaseTypeFlameEmitter;
    asset = &a;
    eventFunc = cb_dispatch;
    if (linkCount > 0) link = (xLinkAsset*)(&a + 1);

    refresh_mat();
    refresh_properties();

    flames_size = 0;
    flags = 0;

    debug_init();
}

void zFlameEmitter::reset()
{
    if (asset->flags & asset_type::FLAG_VISIBLE)
        show();
    else
        hide();
}

void zFlameEmitter::hide()
{
    if (flags & FLAG_ON) {
        destroy_flames();
        flags &= ~FLAG_ON;
    }
}

void zFlameEmitter::show()
{
    if (!(flags & FLAG_ON)) {
        create_flames(0);
        flags |= FLAG_ON;
    }
}

void zFlameEmitter::spawn()
{
    if (!(flags & FLAG_ON)) {
        create_flames(k_ZFIRE_SPAWN_BLAST);
        flags |= FLAG_ON;
    }
}

void zFlameEmitter::kill(F32)
{
    if (flags & FLAG_ON) {
        destroy_flames();
        flags &= ~FLAG_ON;
    }
}

void zFlameEmitter::update(F32 dt)
{
    oscil += xrmod(dt * (2.0f * M_PI * tweak::oscil_rate));
}

void zFlameEmitter::render()
{
    debug_render();
}

void zFlameEmitter::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((zFlameEmitter&)data).load((asset_type&)asset);
}

void zFlameEmitter::get_bounding_box(xBox& box) const
{
    xBox obb;
    obb.lower = obb.upper = asset->scale;
    obb.lower *= -0.5f;
    obb.upper *= 0.5f;
    xBoxInitBoundOBB(&box, &obb, &mat);
}

void zFlameEmitter::scene_enter()
{
}

void zFlameEmitter::scene_exit()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->destroy();

    xTWEAK_REMOVE("Widgets|Flame Emitter");
}

void zFlameEmitter::setup_all()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->setup();
}

void zFlameEmitter::update_all(F32 dt)
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->update(dt);
}

void zFlameEmitter::render_all()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->render();
}

void zFlameEmitter::fire_reset()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->dump_flames();
}

void zFlameEmitter::refresh_mat()
{
    xMat3x3Euler(&mat, &asset->dir);
    mat.pos = asset->loc;
    mat.pos += mat.up * (0.5f * asset->scale.y);
}

void zFlameEmitter::refresh_properties()
{
    props.damage = asset->damage;
    props.knockback = asset->knockback;
#if !IN_JUL19
    props.sound_group = xSndMgrGetSoundGroup(asset->soundID);
#endif
}

void zFlameEmitter::setup()
{
#if !IN_JUL19
    flames = NULL;
#endif
    flames_size = 0;
#if !IN_JUL19
    flames_allocated = -1;
#endif
    reset();
}

void zFlameEmitter::destroy()
{
    hide();
}

void zFlameEmitter::create_flames(S32 flags)
{
    if (!zFire::enabled()) return;

    F32 radius, width;
#if IN_JUL19
    U32 ux, uz;
#else
    S32 ux, uz;
#endif

    if (asset->scale.x < asset->scale.z) {
        width = range_limit(asset->scale.x, 1.0f, 5.0f);
        radius = 0.5f * width;
        ux = 1;
#if IN_JUL19
        uz = (U32)(asset->scale.z / width);
#else
        uz = (S32)(asset->scale.z / width);
#endif
        if (uz < 1) uz = 1;
    } else {
        width = range_limit(asset->scale.z, 1.0f, 5.0f);
        radius = 0.5f * width;
#if IN_JUL19
        ux = (U32)(asset->scale.x / width);
#else
        ux = (S32)(asset->scale.x / width);
#endif
        uz = 1;
        if (ux < 1) ux = 1;
    }

    flames_size = ux * uz;

#if !IN_JUL19
    if (flames_allocated >= 0) {
        if (flames_size > flames_allocated)
            flames_size = flames_allocated;
    } else {
        flames_allocated = flames_size;
        flames = new (eMemStaticType_0, 0) zFire::handle[flames_allocated];
    }

    if (flames_size <= 0)
        return;
#endif

#if IN_JUL19
    zFire::spawn_data sd = { k_ZFIRE_PERSISTENT | k_ZFIRE_INFINITE_FUEL | flags, { 0.0f, 0.0f, 0.0f }, mat.up, radius, 0.0f, 0.0f, 0.0f, NULL, &props };
#else
    zFire::spawn_data sd = { k_ZFIRE_PERSISTENT | k_ZFIRE_INFINITE_FUEL | k_ZFIRE_CHECK_DESTRUCTIBLES | flags, { 0.0f, 0.0f, 0.0f }, mat.up, radius, 0.0f, 0.0f, 0.0f, NULL, &props };
#endif
    sd.flags |= k_ZFIRE_NO_WARP;

    if (asset->flags & asset_type::FLAG_GROUND)
        sd.flags |= k_ZFIRE_GROUND;

    const xVec3& center = asset->loc;
    xVec3 dx = { mat.right.x * width, mat.right.y * width, mat.right.z * width };
    xVec3 dz = { mat.at.x * width, mat.at.y * width, mat.at.z * width };
    F32 hx = 0.5f * (ux - 1), hz = 0.5f * (uz - 1);
    const F32 rr = width * tweak::rand_offset;
    xVec3 corner = { center.x - dx.x * hx - dz.x * hz, center.y - dx.y * hx - dz.y * hz, center.z - dx.z * hx - dz.z * hz };
#if IN_JUL19
    zFire::handle* temp_flames = (zFire::handle*)RwMalloc(flames_size * sizeof(zFire::handle), rwMEMHINTDUR_NADURATION);
    zFire::handle* flame = temp_flames;
#else
    zFire::handle* flame = flames;
    zFire::handle* const end_flame = flames + flames_allocated;
#endif

    for (U32 ix = 0; ix < ux; ix++) {
        xVec3 v = corner;
        for (U32 iz = 0; iz < uz; iz++) {
            sd.loc = v;
            sd.loc += mat.right * (rr * (xurand() - 0.5f));
            sd.loc += mat.at * (rr * (xurand() - 0.5f));
            *flame = zFire::emit(sd);
            if (flame->valid()) {
                flame++;
#if !IN_JUL19
                if (flame == end_flame)
                    goto done;
#endif
            }
            v += dz;
        }
        corner += dx;
    }

#if IN_JUL19
    flames_size = flame - temp_flames;
    if (flames_size) {
        flames = (zFire::handle*)xMEMALLOC(flames_size * sizeof(zFire::handle), 0);
        memcpy(flames, temp_flames, flames_size * sizeof(zFire::handle));
    }
    RwFree(temp_flames);
#else
done:
    flames_size = flame - flames;
#endif
}

void zFlameEmitter::destroy_flames()
{
    if (!zFire::enabled()) return;

    zFire::handle* flame = flames;
    zFire::handle* end_flame = flame + flames_size;
    for (; flame != end_flame; flame++)
        zFire::destroy(*flame);
    flames_size = 0;
}

void zFlameEmitter::dump_flames()
{
    if (flags & FLAG_ON) {
        flags &= ~FLAG_ON;
        flames_size = 0;
    }
}

void zFlameEmitter::cb_dispatch(xBase*, xBase* to, U32 event, const F32* argf, xBase*, U32)
{
    zFlameEmitter& e = *(zFlameEmitter*)to;

    switch (event) {
    case eEventEnable:
        xBaseEnable(to);
        break;
    case eEventDisable:
        xBaseDisable(to);
        break;
    case eEventReset:
        e.reset();
        break;
    case eEventInvisible:
    case eEventFastInvisible:
        e.hide();
        break;
    case eEventVisible:
    case eEventFastVisible:
        e.show();
        break;
    case eEventOn:
        e.spawn();
        break;
    case eEventOff:
        e.kill(argf[0]);
        break;
    }
}
