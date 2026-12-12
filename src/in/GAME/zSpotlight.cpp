#include "xCommon.h"
#include "zSpotlight.h"

#include "xCollide.h"
#include "xEnt.h"
#include "xEvent.h"
#include "xFXHighDynamicRange.h"
#include "xIM.h"
#include "xLightKit.h"
#include "xLightVolume.h"
#include "xMemory.h"
#include "xModel.h"
#include "xRenderBuffer.h"
#include "xRenderState.h"
#include "xstransvc.h"
#include "xutil.h"
#if !IN_JUL19
#include "iAsync.h"
#endif
#include "iDraw.h"
#include "zBase.h"
#include "zCam.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zScene.h"

#include <stdlib.h>

namespace
{
    namespace tweak
    {
        xTWEAKABLE F32 camera_clip_radius = 0.055f;
        xTWEAKABLE F32 camera_clip_expand = 0.11f;
        xTWEAKABLE F32 player_detect_radius = 0.2f;

        namespace debug
        {
            xTWEAKABLE bool render_flares = true;
            xTWEAKABLE bool render_auras = true;
            xTWEAKABLE bool disable_glow = false;
        } // namespace debug

        void add_tweaks() {}
    } // namespace tweak

    struct flare_element
    {
        union
        {
            RwRaster* raster;
            S32 sort_key;
        };
        const xMat4x3* mat;
        xColor color;
        F32 size;
    };

    flare_element* flares;
    S32 flares_used;

    struct cone_element
    {
        zSpotlight* spotlight;
    };

    cone_element* cones;
    S32 cones_used;
    RpAtomic** light_cone_atomics;
    RpAtomic** aura_cone_atomics;
    S32 light_cone_atomics_size;
    S32 aura_cone_atomics_size;

    struct cone_attrib
    {
        F32 radius;
        F32 max_dist;
        F32 slope;
        zSpotlight* spot;
    };

    S32 compare_cones(const void* e1, const void* e2)
    {
        const cone_attrib& a1 = *(const cone_attrib*)e1;
        const cone_attrib& a2 = *(const cone_attrib*)e2;
        if (!xeq(a1.radius, a2.radius, 0.1f))
            return a1.radius < a2.radius ? -1 : 1;
        if (!xeq(a1.max_dist, a2.max_dist, 0.5f))
            return a1.max_dist < a2.max_dist ? -1 : 1;
        if (!xeq(a1.slope, a2.slope, 0.5f))
            return a1.slope < a2.slope ? -1 : 1;
        return 0;
    }

    inline void set_vert(RwIm3DVertex& vert, F32 x, F32 y, F32 z, F32 u, F32 v, xColor color)
    {
        RwIm3DVertexSetPos(&vert, x, y, z);
        RwIm3DVertexSetU(&vert, u);
        RwIm3DVertexSetV(&vert, v);
        RwIm3DVertexSetRGBA(&vert, color.r, color.g, color.b, color.a);
    }

    inline void flush_textured_strip(RwIm3DVertex* verts, S32 size)
    {
#if IN_JUL19
        RwIm3DTransform(verts, size, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
        RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
        RwIm3DEnd();
#else
        xIMRenderLegacy(verts, size, NULL, rwPRIMTYPETRISTRIP);
#endif
    }

    void set_cone_tris(RpAtomic* atomic)
    {
        RpGeometry* geom = RpAtomicGetGeometry(atomic);
        RpTriangle* tri = RpGeometryGetTriangles(geom), * end_tri = tri + 448;
        S32 index0 = 248;
        S32 index1 = 0, end_index1 = 7;

        while (tri != end_tri) {
            tri[0].vertIndex[0] = index0;
            tri[0].vertIndex[1] = index1;
            tri[0].vertIndex[2] = index0 + 1;

            tri[1].vertIndex[0] = index0 + 1;
            tri[1].vertIndex[1] = index1;
            tri[1].vertIndex[2] = index1 + 1;

            tri += 2;
            index0++;
            if (++index1 == end_index1) {
                end_index1 = index1 + 8;
                index0 = index1 - 7; index1++;
            }
        }
    }

    void set_cone_verts(RpAtomic* atomic, F32 radius, F32 slope, F32 max_dist)
    {
        RpGeometry* geom = RpAtomicGetGeometry(atomic);
        RpMorphTarget* mt = RpGeometryGetMorphTarget(geom, 0);
        xVec3* vert = (xVec3*)RpMorphTargetGetVertices(mt);
        xVec3* end_vert = vert + 256;

        F32 dz = max_dist / 7.0f;
        F32 dradius = slope * dz;
        F32 dcos = icos(2.0f * M_PI / 32.0f), dsin = isin(2.0f * M_PI / 32.0f);

        F32 xdir = 1.0f, ydir = 0.0f;

        while (vert != end_vert) {
            F32 x = dcos * xdir - dsin * ydir, y = dsin * xdir + dcos * ydir;
            xdir = x;
            ydir = y;
            F32 z = 0.0f;
            x *= radius;
            y *= radius;
            F32 dx = xdir * dradius, dy = ydir * dradius;
            xVec3* end_column_vert = vert + 8;
            for (; vert != end_column_vert; vert++) {
                vert->assign(x, y, z);
                x += dx; y += dy; z += dz;
            }
        }

        F32 end_radius = radius + max_dist * slope, hdist = 0.5f * max_dist, hdist2 = xsqr(hdist);
        xSphere o;
        o.center.assign(0.0f, 0.0f, hdist);
        o.r = radius >= end_radius ? xsqrt(xsqr(radius) + hdist2) : xsqrt(xsqr(end_radius) + hdist2);

        RpMorphTargetSetBoundingSphere(mt, (RwSphere*)&o);
    }

    RpAtomic* create_cone_atomic(F32 radius, F32 slope, F32 max_dist)
    {
#if !IN_JUL19
        iAsyncLockRWSentry rw_sentry;
#endif

        S32 vert_size = 256;
        S32 tri_size = 448;
        U32 geom_flags = rpGEOMETRYTRISTRIP | rpGEOMETRYPOSITIONS | rpGEOMETRYPRELIT | rpGEOMETRYMODULATEMATERIALCOLOR;

        RpMaterial* material = RpMaterialCreate();
        RpGeometry* geom = RpGeometryCreate(vert_size, tri_size, geom_flags);
        RpAtomic* atomic = RpAtomicCreate();
        RwFrame* frame = RwFrameCreate();
        if (!geom || !atomic || !frame) {
            if (geom) {
                RpGeometryDestroy(geom);
            }
            if (atomic) {
                RpAtomicDestroy(atomic);
            }
            if (frame) {
                RwFrameDestroy(frame);
            }
            return NULL;
        }

        RpAtomicSetFrame(atomic, frame);
        RpAtomicSetGeometry(atomic, geom, 0);

        RpMaterialSetColor(material, &g_WHITE.rgba);

        RpTriangle* tri = RpGeometryGetTriangles(geom), * end_tri = tri + tri_size;
        for (; tri != end_tri; tri++)
            RpGeometryTriangleSetMaterial(geom, tri, material);

        frame->ltm = *(RwMatrix*)&g_I3;
        RwMatrixUpdate(&frame->ltm);

        RpGeometryDestroy(geom);
        RpMaterialDestroy(material);

        set_cone_tris(atomic);

        return atomic;
    }

    void set_cone_atomic_color_solid(RpAtomic* atomic, xColor color)
    {
        RpGeometry* geom = RpAtomicGetGeometry(atomic);
        xMemorySetV32A32(geom->preLitLum, *(U32*)&color, 256 * sizeof(RwRGBA));
    }

    void set_cone_atomic_color_faded(RpAtomic* atomic, F32, F32, F32, xColor color)
    {
        RpGeometry* geom = RpAtomicGetGeometry(atomic);
        xColor* lum = (xColor*)geom->preLitLum;
        xColor* end_lum = lum + 256;
        F32 rstart = color.r, gstart = color.g, bstart = color.b, astart = color.a;
        F32 dr = (1.0f / 7.0f) * -rstart, dg = (1.0f / 7.0f) * -gstart, db = (1.0f / 7.0f) * -bstart, da = (1.0f / 7.0f) * -astart;
        while (lum != end_lum) {
            F32 r = rstart, g = gstart, b = bstart, a = astart;
            xColor* end_column_lum = lum + 8;
            for (; lum != end_column_lum; lum++) {
                lum->r = (U8)(0.5f + r);
                lum->g = (U8)(0.5f + g);
                lum->b = (U8)(0.5f + b);
                lum->a = (U8)(0.5f + a);
                r += dr; g += dg; b += db; a += da;
            }
        }
    }

    RpMeshHeader* cone_stripper(RpBuildMesh* build_mesh, void*)
    {
        S32 total_indices = 574;
        S32 mesh_size = sizeof(RpMeshHeader) + sizeof(RpMesh) + total_indices * sizeof(RwImVertexIndex);
        RpMeshHeader* mesh_header = _rpMeshHeaderCreate(mesh_size);
        mesh_header->flags = rpMESHHEADERTRISTRIP;
        mesh_header->numMeshes = 1;
        mesh_header->serialNum = 0;
        mesh_header->totalIndicesInMesh = total_indices;
        mesh_header->firstMeshOffset = 0;

        RpMesh* mesh = (RpMesh*)(mesh_header + 1);
        RwImVertexIndex* indices = (RwImVertexIndex*)(mesh + 1);
        mesh->indices = indices;
        mesh->numIndices = total_indices;
        mesh->material = build_mesh->meshTriangles->material;

        S32 left_index_value = 248, right_index_value = 0;

        while (right_index_value != 256) {
            RwImVertexIndex* end_column = indices + 16;
            S32 il = left_index_value, ir = right_index_value;
            for (; indices != end_column; ++il, ++ir) {
                *indices++ = il;
                *indices++ = ir;
            }

            left_index_value = right_index_value;
            right_index_value += 8;
            if (right_index_value == 256) {
                break;
            }

            *indices++ = ir - 1;
            *indices++ = left_index_value;
        }

        return mesh_header;
    }

    void finalize_cone_atomic(RpAtomic* atomic)
    {
        RpTriStripMeshCallBack old_callback;
        void* old_data;
        RpMeshGetTriStripMethod(&old_callback, &old_data);
        RpMeshSetTriStripMethod(cone_stripper, NULL);

        RpGeometry* geom = RpAtomicGetGeometry(atomic);
        RpGeometryUnlock(geom);

        RpMeshSetTriStripMethod(old_callback, old_data);
    }

    void destroy_atomic(RpAtomic* atomic)
    {
        RwFrame* frame = RpAtomicGetFrame(atomic);
        RpAtomicSetFrame(atomic, NULL);

        if (frame)
            RwFrameDestroy(frame);
        RpAtomicDestroy(atomic);
    }

    void set_atomic_color(RpAtomic* atomic, xColor color)
    {
        RpGeometry* geom = RpAtomicGetGeometry(atomic);
        RwInt32 materials = RpGeometryGetNumMaterials(geom);
        for (S32 i = 0; i < materials; i++) {
            RpMaterial* material = RpGeometryGetMaterial(geom, i);
            RpMaterialSetColor(material, &color.rgba);
        }
    }

    void move_atomic(RpAtomic* atomic, const xMat4x3& mat, F32 scale)
    {
        RwFrame* frame = RpAtomicGetFrame(atomic);
        RwFrameTransform(frame, (RwMatrix*)&mat, rwCOMBINEREPLACE);
        RwV3dTransformPoints(&atomic->worldBoundingSphere.center, &atomic->boundingSphere.center, 1, (RwMatrix*)&mat);
        atomic->worldBoundingSphere.radius = atomic->boundingSphere.radius * scale;
    }

    inline void debug_render() {}

    inline void debug_init() {}
} // namespace

class zSpotlight::light_volume_type : public xLightVolume
{
public:
    RpAtomic* atomic;
    xColor color;
    bool inside;
    const xMat4x3* mat;

    light_volume_type(RpAtomic* atomic, const xMat4x3& mat) : atomic(atomic), mat(&mat)
    {
        create();
    }

    virtual void render()
    {
        move_atomic(atomic, *mat, 1.0f);
        render_atomic(atomic, color, inside, 0);
    }
};

void zSpotlight::scene_enter()
{
    ::debug_init();
    tweak::add_tweaks();
}

void zSpotlight::scene_exit()
{
    RpAtomic** light = light_cone_atomics, ** end_light = light + light_cone_atomics_size;
    for (; light != end_light; light++)
        destroy_atomic(*light);
    RpAtomic** aura = aura_cone_atomics, ** end_aura = aura + aura_cone_atomics_size;
    for (; aura != end_aura; aura++)
        destroy_atomic(*aura);
}

void zSpotlight::setup_all()
{
    light_cone_atomics_size = 0;
    aura_cone_atomics_size = 0;
    flares = NULL;
    cones = NULL;

    zScene& s = *globals.sceneCur;
    zSpotlight* spots = (zSpotlight*)s.baseList[eBaseTypeSpotlight];
    S32 spots_size = s.baseCount[eBaseTypeSpotlight];
    zSpotlight* spot, * const end_spot = spots + spots_size;
    if (spots_size <= 0) {
        return;
    }

    flares = new (eMemStaticType_0, 0) flare_element[spots_size];
    cones = new (eMemStaticType_0, 0) cone_element[spots_size];

    for (spot = spots; spot != end_spot; spot++)
        spot->setup();

    cone_attrib* cone_buffer = (cone_attrib*)RwMallocL(spots_size * sizeof(cone_attrib), rwMEMHINTDUR_NADURATION, 914);
    cone_attrib* cone, * end_cone = cone_buffer + spots_size;
    for (spot = spots, cone = cone_buffer; spot != end_spot; ++spot, ++cone) {
        cone->radius = spot->asset->radius;
        cone->max_dist = spot->asset->max_dist;
        cone->slope = spot->slope;
        cone->spot = spot;
    }

    qsort(cone_buffer, spots_size, sizeof(cone_attrib), compare_cones);

    RpAtomic** lights = new (eMemStaticType_0, 0) RpAtomic*[spots_size];
    RpAtomic** auras = new (eMemStaticType_0, 0) RpAtomic*[spots_size];
    S32 lights_size = 0, auras_size = 0;
    cone_attrib* last_light_cone = NULL, * last_aura_cone = NULL;

    for (cone = cone_buffer; cone != end_cone; cone++) {
        if (!last_light_cone || !xeq(cone->radius, last_light_cone->radius, 0.1f) ||
            !xeq(cone->max_dist, last_light_cone->max_dist, 0.5f) || !xeq(cone->slope, last_light_cone->slope, 0.1f)) {
            last_light_cone = cone;
            lights[lights_size] = create_cone_atomic(cone->radius, cone->slope, cone->max_dist);
            set_cone_verts(lights[lights_size], cone->radius, cone->slope, cone->max_dist);
            set_cone_atomic_color_solid(lights[lights_size], g_WHITE);
            finalize_cone_atomic(lights[lights_size]);
            lights_size++;

            last_aura_cone = cone;
            auras[auras_size] = create_cone_atomic(cone->radius, cone->slope, cone->max_dist);
            set_cone_verts(auras[auras_size], cone->radius, cone->slope, cone->max_dist);
            set_cone_atomic_color_faded(auras[auras_size], cone->radius, cone->slope, cone->max_dist, g_WHITE);
            finalize_cone_atomic(auras[auras_size]);
            auras_size++;
        }

        cone->spot->aura_atomic = auras[auras_size - 1];

        cone->spot->light_volume = new (eMemStaticType_0, 0) light_volume_type(lights[lights_size - 1], cone->spot->volumeMat);
    }

    light_cone_atomics = lights;
    aura_cone_atomics = auras;
    light_cone_atomics_size = lights_size;
    aura_cone_atomics_size = auras_size;

    RwFree(cone_buffer);
}

void zSpotlight::update_all(F32 dt)
{
    zScene& s = *globals.sceneCur;
    zSpotlight* it = (zSpotlight*)s.baseList[eBaseTypeSpotlight];
    zSpotlight* end = it + s.baseCount[eBaseTypeSpotlight];
    for (; it != end; it++)
        if (it->flags & asset_type::FLAG_ON) {
            it->update(dt);
        }
}

void zSpotlight::reset_all()
{
    zScene& s = *globals.sceneCur;
    zSpotlight* it = (zSpotlight*)s.baseList[eBaseTypeSpotlight];
    zSpotlight* end = it + s.baseCount[eBaseTypeSpotlight];
    for (; it != end; it++)
        it->reset();
}

void zSpotlight::early_render()
{
    zScene& s = *globals.sceneCur;
    zSpotlight* it = (zSpotlight*)s.baseList[eBaseTypeSpotlight];
    zSpotlight* end = it + s.baseCount[eBaseTypeSpotlight];
    for (; it != end; it++) {
        it->refresh_light_volume();
    }
}

void zSpotlight::refresh_light_volume()
{
    if (flags & asset_type::FLAG_ON) {
        volumeMat = mat;
        volumeScale = 1.0f;
        move_atomic(light_volume->atomic, volumeMat, volumeScale);
        if (!xModelSphereCull((xSphere*)&light_volume->atomic->worldBoundingSphere)) {
            flags &= ~k_ZSPOTLIGHT_CULLED;

            if (!light_volume->active()) {
                if (!light_volume->activate()) {
                    return;
                }
            }

            light_volume->color = asset->light.color;

            F32 radius = asset->radius;
            F32 max_dist = asset->max_dist;
            F32 view_angle = asset->view_angle;
            const xVec3& cam_loc = zCamGetMatrix().pos;
            if (xSphereHitsCone(cam_loc, tweak::camera_clip_radius, mat.pos, radius, end_loc, end_radius)) {
                xMat4x3 scale_mat, expand_mat;
                F32 scale;
                if (xabs(view_angle) <= 0.01f) {
                    scale = (radius + tweak::camera_clip_expand) / radius;
                    xMat4x3ScaleC(&scale_mat, scale, scale, scale);
                    xMat4x3Mul(&expand_mat, &scale_mat, &mat);
                } else {
                    F32 cam_dist = (cam_loc - mat.pos).dot(mat.at);
                    F32 radius_at_camera = radius + cam_dist * slope;
                    if (radius_at_camera > 0.01f) {
                        xMat4x3 trans_mat, itrans_mat, temp_mat1, temp_mat2;
                        scale = 1.0f + tweak::camera_clip_expand / radius_at_camera / icos(view_angle);
                        xMat4x3TranslC(&trans_mat, 0.0f, 0.0f, -cam_dist);
                        xMat4x3TranslC(&itrans_mat, 0.0f, 0.0f, cam_dist);
                        xMat4x3ScaleC(&scale_mat, scale, scale, scale);
                        xMat4x3Mul(&temp_mat1, &trans_mat, &scale_mat);
                        xMat4x3Mul(&temp_mat2, &temp_mat1, &itrans_mat);
                        xMat4x3Mul(&expand_mat, &temp_mat2, &mat);
                    } else {
                        scale = 1.0f;
                        expand_mat = mat;
                    }
                }

                volumeMat = expand_mat;
                volumeScale = scale;
                move_atomic(light_volume->atomic, volumeMat, volumeScale);
                light_volume->inside = true;
            } else {
                volumeMat = mat;
                volumeScale = 1.0f;
                move_atomic(light_volume->atomic, volumeMat, volumeScale);
                light_volume->inside = false;
            }

            return;
        }
    }

    flags |= k_ZSPOTLIGHT_CULLED;
    if (light_volume->active())
        light_volume->deactivate();
}

void zSpotlight::render_all()
{
    zScene& s = *globals.sceneCur;
    if (s.baseCount[eBaseTypeSpotlight] <= 0) {
        return;
    }

    zRenderState(SDRS_Spotlight);

    flares_used = cones_used = 0;

    zSpotlight* it = (zSpotlight*)s.baseList[eBaseTypeSpotlight];
    zSpotlight* end = it + s.baseCount[eBaseTypeSpotlight];
    for (; it != end; it++)
        if ((it->flags & asset_type::FLAG_ON) && !(it->flags & k_ZSPOTLIGHT_CULLED)) {
            it->render_setup();
        }
    if (flares_used > 0 || cones_used > 0) {
        quicksort_int(flares, flares_used, sizeof(flare_element), 0);

        if (!tweak::debug::disable_glow) {
            xFXHighDynamicRangeBrighten(true);
            xFXHighDynamicRangeSetGlowClamp(xFXHighDynamicRangeGetBackgroundGlow());
        }

        if (tweak::debug::render_auras) {
            render_auras();
        }
        if (tweak::debug::render_flares) {
            render_flares();
        }

        if (!tweak::debug::disable_glow) {
            xFXHighDynamicRangeResetGlowClamp();
            xFXHighDynamicRangeBrighten(false);
        }
    }

    debug_render();
}

void zSpotlight::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((zSpotlight&)data).load((asset_type&)asset, false);
}

void zSpotlight::load(const asset_type& a, bool)
{
    asset = (asset_type*)&a;
    xBaseInit(this, asset);
    baseType = eBaseTypeSpotlight;
    eventFunc = cb_dispatch;
    if (linkCount) link = (xLinkAsset*)(asset + 1);
    debug_init();
}

void zSpotlight::setup()
{
    F32 radius = asset->radius;
    slope = itan(asset->view_angle);
    F32 max_dist = asset->max_dist;

    reload_asset();
    reset();
}

void zSpotlight::reset()
{
    load_target(asset->target);

    if (asset->flags & asset_type::FLAG_ON) {
        flags |= asset_type::FLAG_ON;
    }

    flags &= ~k_ZSPOTLIGHT_INSIDE_PLAYER;
    if ((asset->flags & asset_type::FLAG_ROTATE_ATTACH_TO) && attach_ent && attach_ent->model && target_ent)
        flags |= asset_type::FLAG_ROTATE_ATTACH_TO;
    if (flags & asset_type::FLAG_ON) {
        update_position(0.0f);
    }
}

void zSpotlight::update(F32 dt)
{
    update_position(dt);

    if (asset->flags & asset_type::FLAG_DETECT_PLAYER) {
        bool hit = xSphereHitsCone(ZPLAYER->bound.sph.center, tweak::player_detect_radius, mat.pos, asset->radius, end_loc, end_radius);
        if (hit && !(flags & k_ZSPOTLIGHT_INSIDE_PLAYER)) {
            flags |= k_ZSPOTLIGHT_INSIDE_PLAYER;
            zEntEvent(this, this, eEventEnterPlayer);
        } else if (!hit && (flags & k_ZSPOTLIGHT_INSIDE_PLAYER)) {
            flags &= ~k_ZSPOTLIGHT_INSIDE_PLAYER;
            zEntEvent(this, this, eEventExitPlayer);
        }
    }

    if (flags & asset_type::FLAG_ROTATE_ATTACH_TO) {
        xMat4x3& model_mat = *(xMat4x3*)attach_ent->model->Mat;
        (xMat3x3&)model_mat = mat;
    }
}

void zSpotlight::activate()
{
    if (flags & asset_type::FLAG_ON)
        return;

    reset();
    if (!(flags & asset_type::FLAG_ON))
        update_position(0.0f);
    flags |= asset_type::FLAG_ON;
}

void zSpotlight::deactivate()
{
    if (!(flags & asset_type::FLAG_ON))
        return;

    flags &= ~asset_type::FLAG_ON;
    if (light_volume->active())
        light_volume->deactivate();
}

void zSpotlight::reload_asset()
{
    load_attach_to(asset->attach_to);
    load_target(asset->target);
    load_textures();

    if (asset->flags & asset_type::FLAG_ON)
        flags |= asset_type::FLAG_ON;
    else
        flags &= ~asset_type::FLAG_ON;

    slope = itan(asset->view_angle);
    end_radius = asset->radius + asset->max_dist * slope;
    end_loc.x = mat.pos.x + mat.at.x * asset->max_dist;
    end_loc.y = mat.pos.y + mat.at.y * asset->max_dist;
    end_loc.z = mat.pos.z + mat.at.z * asset->max_dist;
}

void zSpotlight::load_attach_to(U32 id)
{
    xBase* ent = zSceneFindObject(id);

    if (ent && (ent->baseFlags & k_XBASE_IS_ENTITY) && ((xEnt*)ent)->model) {
        attach_ent = (xEnt*)ent;
    } else {
        attach_ent = NULL;
        mat = g_I3;
    }
}

void zSpotlight::load_target(U32 id)
{
    xBase* obj = zSceneFindObject(id);
    if (obj && (obj->baseFlags & k_XBASE_IS_ENTITY) && ((xEnt*)obj)->model)
        target_ent = (xEnt*)obj;
    else
        target_ent = NULL;
}

void zSpotlight::load_textures()
{
    RwTexture* texture_flare = asset->flare.texture == 0 ? NULL : (RwTexture*)xSTFindAsset(asset->flare.texture);
    raster_flare = texture_flare == NULL ? NULL : RwTextureGetRaster(texture_flare);
    if (raster_flare)
        xFXHighDynamicRangeTunePalette(raster_flare, 1.0f);
}

void zSpotlight::update_position(F32)
{
    if (!attach_ent) {
        return;
    }

    S32 attach_bone = asset->attach_bone;
    if (attach_bone < 0 || attach_bone > attach_ent->model->BoneCount)
        attach_bone = 0;
    xModelGetBoneMat(mat, *attach_ent->model, attach_bone);

    if (!target_ent) {
        target_dist = asset->max_dist;
        target_loc.x = mat.pos.x + mat.at.x * target_dist;
        target_loc.y = mat.pos.y + mat.at.y * target_dist;
        target_loc.z = mat.pos.z + mat.at.z * target_dist;
    } else {
        S32 target_bone = asset->target_bone;
        if (target_bone < 0 || target_bone > target_ent->model->BoneCount)
            target_bone = 0;
        xModelGetBoneLocation(target_loc, *target_ent->model, target_bone);
        target_dist = xMat3x3LookAt4(mat, mat.pos, target_loc, mat.right);
    }

    end_loc.x = mat.pos.x + mat.at.x * asset->max_dist;
    end_loc.y = mat.pos.y + mat.at.y * asset->max_dist;
    end_loc.z = mat.pos.z + mat.at.z * asset->max_dist;
}

void zSpotlight::add_flare()
{
    flare_element* flare = &flares[flares_used];
    flares_used++;
    flare->raster = raster_flare;
    flare->mat = &mat;
    flare->color = asset->flare.color;

    F32 mag = mat.at.dot(zCamGetMatrix().at);
    if (mag < 0.0f) {
        mag *= mag;
        mag *= mag;

        F32 size0 = asset->flare.size_min;
        F32 dsize = asset->flare.size_max - size0;
        flare->size = size0 + dsize * mag;
        F32 glow0 = asset->flare.glow_min;
        F32 dglow = asset->flare.glow_max - glow0;
        flare->color.a = (U8)(0.5f + (glow0 + dglow * mag));
    } else {
        flare->color.a = asset->flare.glow_min;
        flare->size = asset->flare.size_min;
    }
}

void zSpotlight::add_aura()
{
    cone_element* cone = &cones[cones_used];
    cones_used++;
    cone->spotlight = this;
}

void zSpotlight::render_setup()
{
    add_flare();
    add_aura();
}

void zSpotlight::render_aura()
{
    xLightKit_Enable(NULL, globals.currWorld);
    move_atomic(aura_atomic, volumeMat, volumeScale);

#if !IN_JUL19
    iDrawSetFBMSK(0xFF000000);

    RwBlendFunction old_src_blend, old_dst_blend;
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &old_src_blend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &old_dst_blend);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDDESTCOLOR);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
#endif

    xColor color = asset->aura.color;
#if !IN_JUL19
    color.r = CLAMP(color.r + color.a * 4, 0, 255);
    color.g = CLAMP(color.g + color.a * 4, 0, 255);
    color.b = CLAMP(color.b + color.a * 4, 0, 255);
#endif

    set_atomic_color(aura_atomic, color);

    xRenderFixUntexturedBegin(aura_atomic);

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)(light_volume->inside ? rwCULLMODECULLFRONT : rwCULLMODECULLBACK));

    RpAtomicRender(aura_atomic);

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

    xRenderFixUntexturedEnd(aura_atomic);

#if !IN_JUL19
    iDrawSetFBMSK(0);

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)old_src_blend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)old_dst_blend);
#endif
}

void zSpotlight::dispatch(xBase*, U32 event, const F32*, xBase*, U32)
{
    switch (event) {
    case eEventReset:
        reset();
        break;
    case eEventOn:
        activate();
        break;
    case eEventOff:
        deactivate();
        break;
    }
}

void zSpotlight::cb_dispatch(xBase* from, xBase* to, U32 event, const F32* argf, xBase* argw, U32 argwi)
{
    zSpotlight& e = *(zSpotlight*)to;
    e.dispatch(from, event, argf, argw, argwi);
}

void zSpotlight::render_flares()
{
    if (flares_used <= 0) {
        return;
    }

    RwIm3DVertex* vert_buffer = gRenderArr.m_vertex;
    RwIm3DVertex* vert = vert_buffer;
    RwIm3DVertex* end_vert = vert + IRENDER_NUM_VERTEX - 6;
    RwRaster* raster = (RwRaster*)-1;
    flare_element* flare = flares, * end_flare = flare + flares_used;
    for (; flare != end_flare; flare++) {
        if (raster != flare->raster) {
            if (vert > vert_buffer) {
                flush_textured_strip(vert_buffer, vert - vert_buffer);
                vert = vert_buffer;
            }
            raster = flare->raster;
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        }
        const xMat4x3& mat = *flare->mat;
        xColor color = flare->color;
        F32 size = flare->size;
        F32 rx = mat.right.x * size, ry = mat.right.y * size, rz = mat.right.z * size;
        F32 ux = mat.up.x * size, uy = mat.up.y * size, uz = mat.up.z * size;
        F32 x = mat.pos.x - 0.5f * (rx + ux);
        F32 y = mat.pos.y - 0.5f * (ry + uy);
        F32 z = mat.pos.z - 0.5f * (rz + uz);
        if (vert != vert_buffer) {
            *vert = vert[-1]; vert++;
            set_vert(*vert++, x, y, z, 0.0f, 0.0f, color);
            *vert = vert[-1]; vert++;
        } else {
            set_vert(*vert++, x, y, z, 0.0f, 0.0f, color);
        }

        set_vert(*vert++, x + ux, y + uy, z + uz, 0.0f, 1.0f, color);
        set_vert(*vert++, x + rx, y + ry, z + rz, 1.0f, 0.0f, color);
        set_vert(*vert++, x + rx + ux, y + ry + uy, z + rz + uz, 1.0f, 1.0f, color);

        if (vert >= end_vert) {
            flush_textured_strip(vert_buffer, vert - vert_buffer);
            vert = vert_buffer;
        }
    }

    if (vert > vert_buffer) {
        flush_textured_strip(vert_buffer, vert - vert_buffer);
    }
}

void zSpotlight::render_auras()
{
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    cone_element* cone = cones;
    cone_element* end_cone = cone + cones_used;
    for (; cone != end_cone; cone++)
        cone->spotlight->render_aura();
}
