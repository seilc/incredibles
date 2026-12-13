#ifndef XFX_H
#define XFX_H

#include "xMath3.h"
#include "xColor.h"
#include "containers.h"

#include <rwcore.h>
#include <rpworld.h>

struct xFXRing
{
    U32 texture;
    F32 lifetime;
    xVec3 pos;
    F32 time;
    F32 ring_radius;
    F32 ring_radius_delta;
    F32 ring_tilt;
    F32 ring_tilt_delta;
    F32 ring_height;
    F32 ring_height_delta;
    xColor ring_color;
    U16 ring_segs;
    U8 u_repeat;
    U8 v_repeat;
    xFXRing** parent;
#if !IN_JUL19
    RwRaster* rast_ring;
#endif
};

extern RpAtomicCallBackRender gAtomicRenderCallBack;

void xFXInit();
#if !IN_JUL19
void xFXRingInit();
RwRaster* xFXRingFindRWRaster(U32 aid_texture);
#endif
xFXRing* xFXRingCreate(const xVec3* pos, const xFXRing* params);
void xFX_SceneEnter(RpWorld* world);
void xFX_SceneExit(RpWorld*);
void xFXUpdate(F32 dt);
RpAtomic* AtomicDisableMatFX(RpAtomic* atomic);
RpMaterial* MaterialSetEnvMap2(RpMaterial* material, void* data); // UNUSED

extern F32 xFXanimUVRotMat0[2];
extern F32 xFXanimUVRotMat1[2];
extern F32 xFXanimUVTrans[2];
extern F32 xFXanimUVScale[2];

void xFXanimUVSetTranslation(const xVec3* trans);
void xFXanimUVSetScale(const xVec3* scale);
void xFXanimUVSetAngle(F32 angle);
void xFXanimUV2PSetTranslation(const xVec3* trans);
void xFXanimUV2PSetScale(const xVec3* scale);
void xFXanimUV2PSetAngle(F32 angle);
void xFXanimUV2PSetTexture(RwTexture* texture);
RpAtomic* xFXanimUVAtomicSetup(RpAtomic* atomic, bool dualPass);
S32 xFXanimUVCreate();

#define MAX_ACTIVITIES 32 // GUESSED NAME

struct xFXRibbon
{
    struct joint_data
    {
        S32 flags;
        U32 born;
        xVec3 loc;
        xVec3 norm;
        F32 orient;
        F32 scale;
        F32 alpha;
    };

    // GUESSED NAMES
    typedef tier_queue<joint_data> joint_queue;
    typedef joint_queue::iterator joint_iterator;

    struct curve_node
    {
        F32 time;
        xColor color;
        F32 scale;
    };

    struct config_type
    {
        F32 life_time;
        U32 blend_src;
        U32 blend_dst;
        F32 pivot;
        S32 flags;
        const curve_node* curve;
        S32 curve_size;
        RwRaster* raster;
    };

    F32 texture_offset;
    F32 texture_increment_scale;

    static void scene_enter();
    static void update_all(F32 dt);
    static void render_all();
    static void load_default_config(config_type& cfg);
    static RwRaster* get_raster(const char* name);
    static RwRaster* get_raster(U32 id);

    void create(S32 disableAutomaticDebugTweaks = FALSE);
    void clear();
    void set_config(const config_type* cfg);
    void insert(const xVec3& loc, const xVec3& norm, F32 scale, F32 alpha, S32 flags);
    void activate();
    void deactivate();
    void update(F32 dt);
    void render();

    bool visible() const { return act != NULL; }
#if IN_JUL19
    const config_type* get_config() const { return cfg; }
#endif

    size_t size() const { return (act == NULL) ? 0 : act->joints.size(); }
    bool empty() const { return (act == NULL) ? true : act->joints.empty(); }
    joint_iterator begin() const { return (act == NULL) ? joint_queue::dummy_iterator() : act->joints.begin(); }
    joint_iterator end() const { return (act == NULL) ? joint_queue::dummy_iterator() : act->joints.end(); }

    F32 get_age(const joint_data& joint) const
    {
        return 0.001f * (act->mtime - joint.born);
    }

    F32 time_remaining()
    {
        return cfg->life_time - get_age(*begin());
    }

    bool need_update() const;
    void eval_joint(const joint_data& joint, xColor& color, F32& width);

private:
    struct activity_data
    {
        xFXRibbon* owner;
        activity_data** position;
        joint_queue joints;
        S32 curve_index;
        F32 ilife;
        U32 mtime;
        U32 mlife;
    };

    void get_normal(xVec3& norm, const xVec3& dir, F32 orient);
    void refresh_joint(joint_data& joint, const joint_iterator& it);
    void render_strip(RwIm3DVertex* verts, joint_iterator first, size_t size);

    static S32 compare_ribbons(const void* e1, const void* e2);
    static void sort_active_ribbons();

    static void debug_scene_enter() {}
    void debug_update(F32) {}
    void debug_refresh_config() {}
    bool debug_need_update() const { return false; }

    static tier_queue_allocator joint_alloc;
    static activity_data* activities[MAX_ACTIVITIES];
    static S32 activities_used;
    static bool need_sort;

    activity_data* act;
    const config_type* cfg;
};

inline bool xFXRibbon::need_update() const { return visible() || debug_need_update(); }

#endif
