#include "xCommon.h"
#include "zCamPreset.h"

#include "zCam.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zOtherAsset.h"

void zCamPreset::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((zCamPreset&)data).load((asset_type&)asset);
}

void zCamPreset::update_all(F32)
{
}

void zCamPreset::apply_on_scene_prepare()
{
    zCamPreset* preset = find_preset(true);
    if (preset)
        preset->apply();
}

void zCamPreset::apply_on_reset()
{
    zCamPreset* preset = find_preset(false);
    if (preset)
        preset->apply();
}

zCamPreset* zCamPreset::find_preset(bool scene_prepare)
{
    zCamPreset* best_preset = NULL;
    F32 best_dist2 = HUGE;
    bool best_has_checkpoint = false;

    xVec3& to = globals.player.checkpoint.pos;

    zScene& s = *globals.sceneCur;
    zCamPreset* preset = (zCamPreset*)s.baseList[eBaseTypeCamPreset], * const end_preset = preset + s.baseCount[eBaseTypeCamPreset];

    for (; preset != end_preset; preset++) {
        if (scene_prepare && !(preset->flags & asset_type::FLAG_APPLY_ON_SCENE_PREPARE))
            continue;
        if (!scene_prepare && !(preset->flags & asset_type::FLAG_APPLY_ON_RESET))
            continue;
        bool has_checkpoint = preset->asset->checkpoint != 0;
        if (best_has_checkpoint && !has_checkpoint)
            continue;
        if (has_checkpoint && !preset->at_checkpoint())
            continue;
        F32 dist2 = preset->distance2(to);
        if (dist2 < best_dist2) {
            best_preset = preset;
            best_dist2 = dist2;
            best_has_checkpoint = has_checkpoint;
        }
    }

    return best_preset;
}

void zCamPreset::load(const asset_type& a)
{
    asset = (asset_type*)&a;
    xBaseInit(this, asset);
    baseType = eBaseTypeCamPreset;
    eventFunc = event_handler_callback;
    if (linkCount > 0) link = (xLinkAsset*)(asset + 1);
    flags = asset->flags;
    debug_init();
}

bool zCamPreset::get_checkpoint(xVec3& loc, F32& yaw) const
{
    PKRAssetTOCInfo ainfo;
    xSTGetAssetInfo(asset->checkpoint, &ainfo);
    xBaseAsset* checkpoint = (xBaseAsset*)ainfo.mempos;
    U32 type = ainfo.typeref->typetag;
    if (type == 'PLYR') {
        xEntAsset* player = (xEntAsset*)checkpoint;
        yaw = player->ang.x;
        loc = player->pos;
        return true;
    }
    else if (type == 'DYNA' && ((xDynAsset*)checkpoint)->type == xStrHash("pointer")) {
        pointer_asset* pointer = (pointer_asset*)checkpoint;
        yaw = DEG2RAD(pointer->yaw);
        loc = pointer->loc;
        return true;
    }
    return false;
}

bool zCamPreset::at_checkpoint() const
{
    xVec3 check_loc;
    F32 check_yaw;
    if (!get_checkpoint(check_loc, check_yaw))
        return false;
    return xVec3Eq(globals.player.checkpoint.pos, check_loc, 0.1f);
}

F32 zCamPreset::distance2(const xVec3& to) const
{
    xMat4x3 mat;
    get_matrix(mat);
    F32 dx = to.x - mat.pos.x, dy = to.y - mat.pos.y, dz = to.z - mat.pos.z;
    return dx * dx + dy * dy + dz * dz;
}

void zCamPreset::apply()
{
    xMat4x3 mat;
    get_matrix(mat);
    zCamGetDefault()->snap_to(mat);
}

bool zCamPreset::get_relative(xVec3& offset, F32& yaw) const
{
    if (!(asset->flags & asset_type::FLAG_RELATIVE) || !asset->checkpoint)
        return false;
    return get_checkpoint(offset, yaw);
}

void zCamPreset::get_matrix(xMat4x3& mat) const
{
    xMat3x3Euler(&mat, asset->dir.yaw, asset->dir.pitch, asset->dir.roll);
    mat.pos = asset->loc;

    xVec3 rel_offset;
    F32 rel_yaw;
    if (get_relative(rel_offset, rel_yaw)) {
        xMat4x3 check_mat;
        xMat3x3Euler(&check_mat, rel_yaw, 0.0f, 0.0f);
        check_mat.pos = rel_offset;
        xMat4x3Mul(&mat, &mat, &check_mat);
    }
}

void zCamPreset::event_handler(xBase*, U32 event, const F32*, xBase*, U32)
{
    switch (event) {
    case eEventApplyOnResetOn:
        flags |= asset_type::FLAG_APPLY_ON_RESET;
        break;
    case eEventApplyOnResetOff:
        flags &= ~asset_type::FLAG_APPLY_ON_RESET;
        break;
    case eEventSnapTo:
        apply();
        break;
    }
}

void zCamPreset::event_handler_callback(xBase* from, xBase* to, U32 event, const F32* argf, xBase* argw, U32 argwi)
{
    zCamPreset* w = (zCamPreset*)to;
    w->event_handler(from, event, argf, argw, argwi);
}
