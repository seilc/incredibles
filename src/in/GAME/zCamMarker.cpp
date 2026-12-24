#include "xCommon.h"
#include "zCamMarker.h"

#include "xCam.h"
#include "xCamAsset.h"
#include "xEnt.h"
#include "zCam.h"
#include "zEvent.h"

namespace {
bool activated;
struct zCamWidget;
zCamWidget* widget_cam;

void debug_update();

struct zCamWidget : xCam
{
    bool transitioning;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool restore_original;
#endif
    const xCamAsset* asset;
    F32 time;
    F32 end_time;
    F32 start_fov;
    F32 end_fov;
    xVec3 start_loc;
    xQuat start_dir;
    xQuat end_dir;
    F32 last_s;
    xEnt* target_ent;
    xMat4x3 end_mat;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    xMat4x3 original_mat;
#endif

    virtual void create()
    {
        xCam::create();
        coord_type = XCAM_COORD_CART;
        orient_type = XCAM_ORIENT_QUAT;
        transitioning = false;
        asset = NULL;
        target_ent = NULL;

        cfg_common.priority = 192;
        cfg_common.blend_time = 0.0f;
    }

    virtual void start()
    {
        xCam::start();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        original_mat = mat;
#endif
        activated = true;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        restore_original = false;
#endif

        coord_to_local(coord.cart, mat.pos);
        orient_to_local(orient.quat, mat);

        if (transitioning) start_transition();
    }

    virtual void stop()
    {
        activated = false;
        transitioning = false;
        target_ent = NULL;
        xCam::stop();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (restore_original)
            mat = original_mat;
#endif
    }

    virtual void update(xScene&, F32 dt)
    {
        if (end_time <= 0.0f) return;
        time += dt;

        refresh_end_mat();

        if (time >= end_time) {
            finish_transition();
            return;
        }

        F32 t = time / end_time;
        F32 s = xSCurve(t);
        blend(fov, start_fov, end_fov, s);
        blend(coord.cart, start_loc, end_mat.pos, s);

        F32 qs = (s - last_s) / (1.0f - last_s);
        blend(orient.quat, start_dir, end_dir, qs);
        start_dir = orient.quat;

        last_s = s;

        refresh_mat();
    }

    void transition(const xCamAsset* asset, F32 time, xEnt* target_ent)
    {
        this->asset = asset;
        this->target_ent = target_ent;
        end_time = time > 0.0f ? time : asset->trans_time;
        this->time = 0.0f;
        last_s = 0.0f;
        refresh_end_mat();
        if (started())
            start_transition();
        transitioning = true;
    }

    void refresh_end_mat()
    {
        if (!target_ent) {
            end_mat.right = asset->right;
            end_mat.up = asset->up;
            end_mat.at = asset->at;
        } else {
            const xVec3& target = xEntGetFrame(target_ent)->pos;
            xVec3 at = {
                coord.cart.x - target.x,
                coord.cart.y - target.y,
                coord.cart.z - target.z
            };

            xMat3x3LookVec(&end_mat, &at);
        }
        end_mat.pos = asset->pos;
        xQuatFromMat(&end_dir, &end_mat);
    }

    void start_transition()
    {
        if (end_time <= 0.0f) {
            finish_transition();
            return;
        }
        start_fov = fov;
        start_loc = coord.cart;
        start_dir = orient.quat;
        end_fov = DEG2RAD(asset->fov);
    }

    void finish_transition()
    {
        mat = end_mat;
        fov = DEG2RAD(asset->fov);
        coord_to_local(coord.cart, mat.pos);
        orient_to_local(orient.quat, mat);
    }
};

xCamAsset static_cam_asset;

void activate_camera(const xCamAsset& a, xEnt* ent)
{
    if (!activated) {
        widget_cam->cfg_common.blend_time = 0.0f;
        zCamAdd(*widget_cam, true);
        activated = true;
    }
    widget_cam->transition(&a, 0.0f, ent);
    debug_update();
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
void deactivate_camera(bool force_cut)
#else
void deactivate_camera(bool force_cut, bool restore_original)
#endif
{
    if (activated) {
        widget_cam->cfg_common.blend_time = force_cut ? 0.0f : widget_cam->asset->trans_time;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        widget_cam->restore_original = restore_original;
#endif
        zCamRemove(*widget_cam, force_cut);
    }

    debug_update();
}

void add_tweak_stub(xCamAsset&) {}
void add_global_tweaks() {}
void debug_update() {}

} // namespace

void zCamMarkerSceneEnter()
{
    widget_cam = new (eMemStaticType_0, 0) zCamWidget;
    widget_cam->create();
    activated = false;

    add_global_tweaks();
}

void zCamMarkerReset()
{
    if (activated)
        zCamRemove(*widget_cam, true);
    activated = false;
}

void zCamMarkerInit(xBase* b, xCamAsset* asset)
{
    xBaseInit(b, asset);

    if (b->linkCount)
        b->link = (xLinkAsset*)(asset + 1);

    b->eventFunc = zCamMarkerEventCB;
    ((zCamMarker*)b)->asset = asset;

    add_tweak_stub(*asset);
}

void zCamMarkerSave(zCamMarker* m, xSerial* s)
{
    xBaseSave(m, s);
}

void zCamMarkerLoad(zCamMarker* m, xSerial* s)
{
    xBaseLoad(m, s);
}

void zCamMarkerEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    switch (toEvent) {
    case eEventOn:
    case eEventSwitch:
        activate_camera(*((zCamMarker*)to)->asset, NULL);
        break;

    case eEventEndConversation:
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        deactivate_camera(true);
#else
        deactivate_camera(true, toParam[0] == 0.0f);
#endif
        break;
    }
}

void zStaticCameraAsset_Init(xBase& data, xDynAsset& asset, size_t)
{
    zStaticCameraAsset_Init((zStaticCameraObject*)&data, (zStaticCameraAsset*)&asset);
}

void zStaticCameraAsset_Init(zStaticCameraObject* object, zStaticCameraAsset* asset)
{
    xBaseInit(object, asset);
    object->eventFunc = zStaticCameraAsset_EventCB;
    object->asset = asset;
}

void zStaticCameraAsset_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase* toParamWidget, U32)
{
    const zStaticCameraObject& cam = *(zStaticCameraObject*)to;
    const zStaticCameraAsset& asset = *cam.asset;
    switch (toEvent) {
    case eEventStaticCameraStart:
        static_cam_asset.pos.assign(asset.x, asset.y, asset.z);
        static_cam_asset.trans_time = asset.blend_time;
        static_cam_asset.fov = 75.0f * asset.end_fov;
        activate_camera(static_cam_asset, (xEnt*)toParamWidget);
        break;

    case eEventStaticCameraEnd:
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        deactivate_camera(false);
#else
        deactivate_camera(false, false);
#endif
        break;
    }
}
