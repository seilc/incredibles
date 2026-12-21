#include "xCommon.h"
#include "zGrass.h"

#include "xCam.h"
#include "xEvent.h"
#include "xModel.h"
#include "xModelPipe.h"
#include "xRenderState.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zBase.h"
#include "zCam.h"
#include "zGlobals.h"
#include "zGrassMeshAsset.h"
#include "zRenderState.h"
#include "zScene.h"

#include <string.h>

namespace {

    namespace tweak {

        xTWEAKABLE F32 default_dist_fade = 30.0f;
        xTWEAKABLE F32 default_dist_cull = 35.0f;
        xTWEAKABLE F32 density_scale = 1.0f;
        xTWEAKABLE F32 rand_width = 0.2f;
        xTWEAKABLE F32 rand_height = 0.2f;
        xTWEAKABLE F32 rand_intensity = 0.4f;
        xTWEAKABLE S32 alpha_compare = 100;

        void add_tweaks() {}

    } // namespace tweak

    using namespace tweak;

} // namespace

zGrass* grass;

void zGrass::scene_enter()
{
    knoll_type* knolls;
    S32 knolls_size;
    create_knolls(knolls, knolls_size);

    if (knolls_size > 0) {
        grass = new (eMemStaticType_0, 0) zGrass;
    } else {
        grass = NULL;
        return;
    }

#if !IN_JUL19
    grass->dist_fade = globals.sceneCur->parameters->grassDistFade;
    if (grass->dist_fade <= 1.0f)
        grass->dist_fade = default_dist_fade;
    else if (grass->dist_fade > 50.0f)
        grass->dist_fade = 50.0f;
    grass->dist_cull = globals.sceneCur->parameters->grassDistCull;
    if (grass->dist_cull <= 1.0f)
        grass->dist_cull = default_dist_cull;
    else if (grass->dist_cull > 50.0f)
        grass->dist_cull = 50.0f;
#endif

    grass->knolls = knolls;
    grass->knolls_size = knolls_size;

    grass->create_animation_waves();

    grass->create_white_light();
    grass->create_caches();

    grass->partition_meshes();

    reset();

    tweak::add_tweaks();
}

void zGrass::scene_exit()
{
    if (!grass) return;
    grass->destroy_caches();
    grass->destroy_white_light();
}

void zGrass::setup()
{
    if (!grass) return;
}

void zGrass::reset()
{
    if (!grass) return;
    knoll_type* knoll = grass->knolls;
    knoll_type* const end_knoll = knoll + grass->knolls_size;
    for (; knoll != end_knoll; knoll++)
        knoll->visible = knoll->asset->flags & asset_type::FLAG_VISIBLE;
    grass->reset_view_area();

    clone_node* clone = grass->clone_buffer, * end_clone = clone + MAX_CLONES - 1;
    for (; clone != end_clone; clone++)
        clone->next = clone + 1;
    clone->next = NULL;
    grass->head_free_clone = grass->clone_buffer;

    grass_cache* cache = grass->caches, * end_cache = cache + grass->caches_size;
    for (; cache != end_cache; cache++)
        grass->reset_cache(*cache);
}

void zGrass::update(F32 dt)
{
    if (grass)
        grass->update_animation_waves(dt);
}

void zGrass::pre_render()
{
    if (!grass) return;
}

void zGrass::render()
{
    if (!grass) return;

    grass->refresh_visibility();
    grass->refresh_view_area();
    grass->begin_render();
    grass->render_view_area();
    grass->end_render();
    grass->debug_render();
}

void zGrass::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    asset_type& a = (asset_type&)asset;

    base_widget* w = (base_widget*)&data;

    xBaseInit(w, &a);
    w->baseType = eBaseTypeGrass;
    w->eventFunc = event_handler;
    if (w->linkCount) w->link = (xLinkAsset*)(&a + 1);
    w->knoll = NULL;

    if (!grass) {
        return;
    }
    knoll_type* knoll = grass->knolls;
    knoll_type* end_knoll = knoll + grass->knolls_size;
    for (; knoll != end_knoll; knoll++) {
        if (knoll->asset == &a) {
            w->knoll = knoll;
            break;
        }
    }
}

void zGrass::event_handler(xBase*, xBase* to, U32 event, const F32*, xBase*, U32)
{
    base_widget* w = (base_widget*)to;
    if (!w->knoll) {
        return;
    }
    switch (event) {
    case eEventVisible:
    case eEventFastVisible:
        grass->show_knoll(*w->knoll);
        break;
    case eEventInvisible:
    case eEventFastInvisible:
        grass->hide_knoll(*w->knoll);
        break;
    }
}

void zGrass::create_knolls(knoll_type*& knolls, S32& knolls_size)
{
    knolls_size = 0;
    U32 type = xStrHash(asset_type::type_name());
    S32 asses = xSTAssetCountByType('DYNA');

    for (S32 i = 0; i < asses; i++) {
        U32 asset_size;
        asset_type* asset = (asset_type*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (asset->type != type) {
            continue;
        }

        zGrassMeshAsset* mesh = (zGrassMeshAsset*)xSTFindAsset(asset->mesh);
        if (!mesh) {
            continue;
        }
        U32 model_id;
        RpAtomic* atomic = xModelFindAtomic(asset->model, &model_id);
        if (!atomic) {
            continue;
        }
        xModelPipe pipe = xModelGetPipe(atomic);
        bool prelight_only = (pipe.Flags & eLIGHT_MASK) == ePIPELIGHT_PRELIGHTONLY;
        if (!prelight_only) {
            continue;
        }
        knolls_size++;
    }

    if (knolls_size <= 0) {
        return;
    }

    knolls = new (eMemStaticType_0, 0) knoll_type[knolls_size];
    knoll_type* knoll = knolls;
    for (S32 i = 0; i < asses; i++) {
        U32 asset_size;
        asset_type* asset = (asset_type*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (asset->type != type) continue;

        zGrassMeshAsset* mesh = (zGrassMeshAsset*)xSTFindAsset(asset->mesh);
        if (!mesh) continue;

        U32 model_id;
        RpAtomic* atomic = xModelFindAtomic(asset->model, &model_id);
        if (!atomic) continue;

        xModelPipe pipe = xModelGetPipe(atomic);
        bool prelight_only = (pipe.Flags & eLIGHT_MASK) == ePIPELIGHT_PRELIGHTONLY;
        if (!prelight_only) {
            continue;
        }
        if (asset->width_min < 0.1f)
            asset->width_min = 0.1f;
        if (asset->height_min < 0.25f)
            asset->height_min = 0.25f;
        knoll->asset = asset;
        knoll->mesh = mesh;
        knoll->atomic = atomic;
        knoll->vert = (zGrassMeshVertex*)(mesh + 1);
        knoll->vert_size = mesh->numVertices;
        knoll->tri = (zGrassMeshFace*)(knoll->vert + knoll->vert_size);
        knoll->tri_size = mesh->numFaces;
        knoll->visible = asset->flags & asset_type::FLAG_VISIBLE;
        knoll->was_visible = knoll->visible;
        add_knoll_tweaks(*knoll);

        knoll++;
    }
}

void zGrass::apply_visibility(knoll_type& knoll)
{
    U8 knoll_index = &knoll - knolls;
    grass_mesh_tri* tri = world_mesh.tri, * const end_tri = world_mesh.tri + world_mesh.tri_size;

    if (knoll.visible) {
        for (; tri != end_tri; tri++) {
            if (tri->knoll_index == knoll_index)
                tri->emit = tri->base_emit;
        }
    } else {
        for (; tri != end_tri; tri++) {
            if (tri->knoll_index == knoll_index)
                tri->emit = 0;
        }
    }
}

void zGrass::refresh_visibility()
{
    knoll_type* knoll = knolls, * const end_knoll = knoll + knolls_size;
    for (; knoll != end_knoll; knoll++) {
        if (knoll->was_visible != knoll->visible) {
            knoll->was_visible = knoll->visible;
            apply_visibility(*knoll);
        }
    }
}

RpAtomic* zGrass::setup_atomic(RpAtomic* atomic)
{
    return atomic;
}

void zGrass::destroy_atomic(RpAtomic* atomic)
{
    RwFrame* frame = RpAtomicGetFrame(atomic);
    RpAtomicSetFrame(atomic, NULL);

    if (frame)
        RwFrameDestroy(frame);
    RpAtomicDestroy(atomic);
}

void zGrass::create_caches()
{
    caches_size = 0;
    RpAtomic* atomics_found[MAX_CACHES];
    knoll_type* knoll = knolls, * end_knoll = knoll + knolls_size;
    for (; knoll != end_knoll; knoll++) {
        RpAtomic** t = atomics_found;
        RpAtomic** endt = t + caches_size;
        for (; t != endt; t++) {
            if (*t == knoll->atomic)
                break;
        }
        if (t == endt) {
            if (caches_size < MAX_CACHES) {
                atomics_found[caches_size] = knoll->atomic;
                caches_size++;
            } else {
                knolls_size = knoll - knolls;
                break;
            }
        }
        knoll->cache_index = caches_size - 1;
    }

    if (caches_size == 0) {
        return;
    }

    caches = new (eMemStaticType_0, 0) grass_cache[caches_size];
    grass_cache* cache = caches, * end_cache = cache + caches_size;
    RpAtomic** atomic = atomics_found;
    for (; cache != end_cache; cache++, ++atomic) {
        cache->flags = 0;
        cache->atomic = setup_atomic(*atomic);
        if (cache->atomic != *atomic)
            cache->flags |= grass_cache::FLAG_OWN_ATOMIC;
    }
}

void zGrass::destroy_caches()
{
    grass_cache* cache = caches, * end_cache = cache + caches_size;
    for (; cache != end_cache; cache++) {
        if (cache->flags & grass_cache::FLAG_OWN_ATOMIC)
            destroy_atomic(cache->atomic);
    }
}

void zGrass::reset_cache(grass_cache& cache)
{
    cache.first = 0;
    cache.size = 0;
}

void zGrass::reset_view_area()
{
    view_area.originx = grid.originx;
    view_area.originz = grid.originz;
    view_area.sizex = view_area.sizez = 0;
    memset(view_area.cells, 0, sizeof(view_area.cells));
    view_area.current_cells = 0;
}

zGrass::clone_node* zGrass::alloc_clone()
{
    clone_node* clone = head_free_clone;
    head_free_clone = clone->next;
    return clone;
}

void zGrass::refresh_density(grass_mesh_tri& tri)
{
    knoll_type& knoll = knolls[tri.knoll_index];
    const zGrassMeshVertex& A = knoll.vert[tri.vert_index[0]];
    const zGrassMeshVertex& B = knoll.vert[tri.vert_index[1]];
    const zGrassMeshVertex& C = knoll.vert[tri.vert_index[2]];

    F32 ABx = B.position.x - A.position.x;
    F32 ABy = B.position.y - A.position.y;
    F32 ABz = B.position.z - A.position.z;
    F32 ACx = C.position.x - A.position.x;
    F32 ACy = C.position.y - A.position.y;
    F32 ACz = C.position.z - A.position.z;
    F32 ABXACx = ABy * ACz - ACy * ABz;
    F32 ABXACy = ABz * ACx - ACz * ABx;
    F32 ABXACz = ABx * ACy - ACx * ABy;
    F32 area = 0.5f * xsqrt(xsqr(ABXACx) + xsqr(ABXACy) + xsqr(ABXACz));

    F32 average_density = 0.5f * density_scale / 255.0f * (A.a + B.a + C.a);

    F32 density = knoll.asset->density_scale * (area * average_density);
    if (density > 128.0f) density = 128.0f;

    S32 emit = density;
    if (xurand() <= density - emit)
        emit++;
    if (emit > MAX_CLONES)
        emit = MAX_CLONES;
    tri.base_emit = emit;
    tri.emit = knoll.visible ? tri.base_emit : 0;
}

void zGrass::allocate_grid_cell_boxes()
{
    S32 grid_size = grid.sizex * grid.sizez;
    S32 nonempty_cells = 0;
    for (S32 i = 0; i < grid_size; i++) {
        grid_cell& gcell = grid.cells[i];
        if (gcell.tri_size) {
            nonempty_cells++;
        }

        if ((i & 0xFF) == 0xFF || i == grid_size - 1) {
            grid.boxes[i >> 8] = nonempty_cells <= 0 ? NULL : new (eMemStaticType_0, 0) xBox[nonempty_cells];
            nonempty_cells = 0;
        }
    }
}

void zGrass::refresh_grid_cell_boxes()
{
    S32 grid_size = grid.sizex * grid.sizez;
    S32 box_index;
    for (S32 i = 0; i < grid_size; i++) {
        grid_cell& gcell = grid.cells[i];
        if (!(i & 0xFF))
            box_index = 0;
        if (!gcell.tri_size) {
            continue;
        }
        F32 xlower = HUGE, xupper = -HUGE, ylower = HUGE, yupper = -HUGE, zlower = HUGE, zupper = -HUGE;

        const grass_mesh_tri* tri = world_mesh.tri + gcell.first_tri, * const end_tri = tri + gcell.tri_size;
        for (; tri != end_tri; tri++) {
            if (!tri->emit) {
                continue;
            }
            const knoll_type& knoll = knolls[tri->knoll_index];
            const grass_cache& cache = caches[tri->cache_index];
            F32 atomic_radius = cache.atomic->boundingSphere.radius;

            const zGrassMeshVertex& v0 = knoll.vert[tri->vert_index[0]];
            F32 xtrilower = v0.position.x, xtriupper = v0.position.x;
            F32 ytrilower = v0.position.y, ytriupper = v0.position.y;
            F32 ztrilower = v0.position.z, ztriupper = v0.position.z;
            F32 maxheight = v0.height;
            for (S32 vi = 1; vi < 3; vi++) {
                const zGrassMeshVertex& v = knoll.vert[tri->vert_index[vi]];
                if (xtrilower > v.position.x) xtrilower = v.position.x;
                if (xtriupper < v.position.x) xtriupper = v.position.x;
                if (ytrilower > v.position.y) ytrilower = v.position.y;
                if (ytriupper < v.position.y) ytriupper = v.position.y;
                if (ztrilower > v.position.z) ztrilower = v.position.z;
                if (ztriupper < v.position.z) ztriupper = v.position.z;
                if (maxheight < v.height) maxheight = v.height;
            }

            F32 height = (1.0f + rand_height) * (knoll.asset->height_scale * maxheight);
            F32 width = knoll.asset->width_scale * (1.0f + rand_width);
            F32 radius_scale = MAX(height, width);
            F32 radius = atomic_radius * radius_scale;
            xtrilower -= radius; xtriupper += radius;
            ytrilower -= radius; ytriupper += radius;
            ztrilower -= radius; ztriupper += radius;

            if (xlower > xtrilower) xlower = xtrilower;
            if (xupper < xtriupper) xupper = xtriupper;
            if (ylower > ytrilower) ylower = ytrilower;
            if (yupper < ytriupper) yupper = ytriupper;
            if (zlower > ztrilower) zlower = ztrilower;
            if (zupper < ztriupper) zupper = ztriupper;
        }

        gcell.box_index = box_index;
        xBox& box = grid.boxes[i >> 8][box_index];
        box.lower.assign(xlower, ylower, zlower);
        box.upper.assign(xupper, yupper, zupper);
        box_index++;
    }
}

void zGrass::partition_meshes()
{
    knoll_type* knoll;
    knoll_type* const end_knoll = knolls + knolls_size;
    F32 xlower = HUGE, xupper = -HUGE, ylower = HUGE, yupper = -HUGE, zlower = HUGE, zupper = -HUGE;
    world_mesh.tri_size = 0;
    for (knoll = knolls; knoll != end_knoll; knoll++) {
        if (xlower > knoll->mesh->min.x) xlower = knoll->mesh->min.x;
        if (xupper < knoll->mesh->max.x) xupper = knoll->mesh->max.x;
        if (ylower > knoll->mesh->min.y) ylower = knoll->mesh->min.y;
        if (yupper < knoll->mesh->max.y) yupper = knoll->mesh->max.y;
        if (zlower > knoll->mesh->min.z) zlower = knoll->mesh->min.z;
        if (zupper < knoll->mesh->max.z) zupper = knoll->mesh->max.z;
        world_mesh.tri_size += knoll->mesh->numFaces;
    }
    grid.ylower = ylower;
    grid.yupper = yupper;

    if (!world_mesh.tri_size) {
        return;
    }

    grid.originx = std::floorf(0.2f * xlower);
    grid.originz = std::floorf(0.2f * zlower);
    grid.sizex = (S32)std::ceilf(0.2f * xupper) - grid.originx + 1;
    grid.sizez = (S32)std::ceilf(0.2f * zupper) - grid.originz + 1;
    S32 grid_size = grid.sizex * grid.sizez;
    grid.cells = new (eMemStaticType_0, 0) grid_cell[grid_size];
    grid.boxes = new (eMemStaticType_0, 0) xBox*[(grid_size + 0xFF) / 256];

    world_mesh.tri = new (eMemStaticType_0, 0) grass_mesh_tri[world_mesh.tri_size];
    grass_mesh_tri* otri, * const end_otri = world_mesh.tri + world_mesh.tri_size;

    otri = world_mesh.tri;
    for (S32 i = 0; i < knolls_size; i++) {
        knoll_type& knoll = knolls[i];
        zGrassMeshFace* itri = knoll.tri, * end_itri = itri + knoll.tri_size;
        for (; itri != end_itri; itri++, ++otri) {
            const xVec3& p0 = knoll.vert[itri->a].position;
            const xVec3& p1 = knoll.vert[itri->b].position;
            const xVec3& p2 = knoll.vert[itri->c].position;
            S32 grid_index = get_grid_index(p0, p1, p2);
            otri->sort_key = (grid_index << 16) | (knoll.cache_index << 8) | i;
            otri->source_index = itri - knoll.tri;
        }
    }
    quicksort_int(world_mesh.tri, world_mesh.tri_size, sizeof(grass_mesh_tri),
                  (U8*)&world_mesh.tri->sort_key - (U8*)world_mesh.tri);

    S32 tri_index = 0, tri_total = 0;
    for (S32 i = 0; i < grid_size; i++) {
        grid.cells[i].first_tri = tri_index;
        for (; tri_index < world_mesh.tri_size; tri_index++) {
            otri = &world_mesh.tri[tri_index];
            S32 grid_index = (U32)otri->sort_key >> 16;
            if (grid_index != i) break;
        }
        S32 tri_size = tri_index - grid.cells[i].first_tri;
        grid.cells[i].tri_size = tri_size;
    }
    for (otri = world_mesh.tri; otri != end_otri; otri++) {
        S32 cache_index = (otri->sort_key >> 8) & 0xFF;
        S32 knoll_index = otri->sort_key & 0xFF;
        S32 source_index = otri->source_index;
        const knoll_type& knoll = knolls[knoll_index];
        const zGrassMeshFace& itri = knoll.tri[source_index];
        otri->knoll_index = knoll_index;
        otri->cache_index = cache_index;
        otri->vert_index[0] = itri.a;
        otri->vert_index[1] = itri.b;
        otri->vert_index[2] = itri.c;
        refresh_density(*otri);
    }
    allocate_grid_cell_boxes();
    refresh_grid_cell_boxes();
}

void zGrass::emit_clones(clone_node*& clones, clone_node*& last_clone, const grass_mesh_tri& tri)
{
    clones = NULL;

    knoll_type& knoll = knolls[tri.knoll_index];

    S32 emit = tri.emit;

    U8 cache_index = knoll.cache_index;

    RpAtomic* atomic = caches[cache_index].atomic;
    const xSphere& atomic_sphere = *(const xSphere*)&atomic->boundingSphere;
    xVec3 atomic_center = atomic_sphere.center;
    F32 atomic_radius = atomic_sphere.r;
    const zGrassMeshVertex& v0 = knoll.vert[tri.vert_index[0]];
    const zGrassMeshVertex& v1 = knoll.vert[tri.vert_index[1]];
    const zGrassMeshVertex& v2 = knoll.vert[tri.vert_index[2]];

    F32 rand_width_min = knoll.asset->width_scale * (1.0f - 0.5f * rand_width);
    F32 rand_width_scale = knoll.asset->width_scale * rand_width;
    F32 rand_height_min = knoll.asset->height_scale * (1.0f - 0.5f * rand_height);
    F32 rand_height_scale = knoll.asset->height_scale * rand_height;
    F32 rand_intensity_min = (255.99f / 255.0f) * (1.0f - rand_intensity);
    F32 rand_intensity_scale = (255.99f / 255.0f) * ((1.0f / 4294967296.0f) * rand_intensity);
    F32 width_min = knoll.asset->width_min;
    F32 height_min = knoll.asset->height_min;
    S32 orient = knoll.asset->orient;
    F32 animate = knoll.asset->animate;

    for (; emit > 0; emit--) {
        F32 s, t;
        random_tri_point(s, t, tri);
        F32 v = 1.0f - s - t;

        F32 rand_height = rand_height_min + rand_height_scale * xurand();
        F32 height = rand_height * (s * v0.height + t * v1.height + v * v2.height);
        if (height < height_min) {
            continue;
        }
        F32 rand_width = rand_width_min + rand_width_scale * xurand();
        F32 width = rand_width;
        if (width < width_min) {
            continue;
        }
        // BUG: shadows the int orient
        F32 orient = 2.0f * M_PI * xurand();

        if (!head_free_clone) break;

        clone_node* clone = alloc_clone();
        clone->next = NULL;
        if (!clones)
            clones = clone;
        else
            last_clone->next = clone;
        last_clone = clone;
        setup_clone(*clone, atomic);

        clone->cache_index = cache_index;

        F32 intensity = rand_intensity_min + rand_intensity_scale * xrand_RandomInt32();
        F32 r = intensity * (s * v0.r + t * v1.r + v * v2.r);
        F32 g = intensity * (s * v0.g + t * v1.g + v * v2.g);
        F32 b = intensity * (s * v0.b + t * v1.b + v * v2.b);
        set_color(*clone, r, g, b, 255.99f);

        xMat4x3& mat = clone->mat;
        if (0.0f == orient) {
            mat.right.assign(width * isin(orient), 0.0f, width * icos(orient));
            mat.up.assign(0.0f, height, 0.0f);
            mat.at.assign(-mat.right.z, 0.0f, mat.right.x);
        }
        else if (1.0f == orient) {
            xMat3x3 rot_mat, norm_mat;
            norm_mat.up.x = s * v0.normal.x + t * v1.normal.x + v * v2.normal.x;
            norm_mat.up.y = s * v0.normal.y + t * v1.normal.y + v * v2.normal.y;
            norm_mat.up.z = s * v0.normal.z + t * v1.normal.z + v * v2.normal.z;
            norm_mat.up /= norm_mat.up.length();
            norm_mat.right.assign(norm_mat.up.y, -norm_mat.up.x, 0.0f);
            norm_mat.right.right_normalize();
            norm_mat.at.cross(norm_mat.right, norm_mat.up);
            norm_mat.right *= width;
            norm_mat.up *= height;
            norm_mat.at *= width;
            xMat3x3RotY(&rot_mat, orient);
            xMat3x3Mul(&mat, &rot_mat, &norm_mat);
        } else {
            xMat3x3 rot_mat, norm_mat;
            norm_mat.up.x = s * v0.normal.x + t * v1.normal.x + v * v2.normal.x;
            norm_mat.up.y = s * v0.normal.y + t * v1.normal.y + v * v2.normal.y;
            norm_mat.up.z = s * v0.normal.z + t * v1.normal.z + v * v2.normal.z;
            norm_mat.right.assign(norm_mat.up.y, -norm_mat.up.x, 0.0f);
            norm_mat.right.right_normalize();
            norm_mat.at.cross(norm_mat.right, norm_mat.up);
            norm_mat.at /= norm_mat.at.length();
            norm_mat.right *= width;
            norm_mat.up.assign(0.0f, height, 0.0f);
            norm_mat.at *= width;
            xMat3x3RotY(&rot_mat, orient);
            xMat3x3Mul(&mat, &rot_mat, &norm_mat);
        }

        mat.pos.x = s * v0.position.x + t * v1.position.x + v * v2.position.x;
        mat.pos.y = s * v0.position.y + t * v1.position.y + v * v2.position.y;
        mat.pos.z = s * v0.position.z + t * v1.position.z + v * v2.position.z;
        xMat4x3Toworld(&clone->sphere.center, &mat, &atomic_center);
        clone->sphere.r = atomic_radius * MAX(width, height);

        setup_clone_animation(*clone, animate);
    }
}

void zGrass::populate_cell(view_cell& vcell, S32 grid_index)
{
    grid_cell& gcell = grid.cells[grid_index];

    const grass_mesh_tri* tri = world_mesh.tri + gcell.first_tri, * const end_tri = tri + gcell.tri_size;

    for (; tri != end_tri; tri++) {
        if (!tri->emit) {
            continue;
        }
        clone_node* clones;
        clone_node* last_clone;
        emit_clones(clones, last_clone, *tri);

        if (!clones) continue;

        if (!vcell.clones)
            vcell.clones = clones;
        else
            vcell.last_clone->next = clones;
        vcell.last_clone = last_clone;
    }

    vcell.flags |= vcell.FLAG_INSTANCED;
}

void zGrass::wipe_cell(view_cell& vcell)
{
    vcell.flags = 0;

    if (vcell.clones) {
        vcell.last_clone->next = head_free_clone;
        head_free_clone = vcell.clones;
        vcell.clones = NULL;
    }
}

void zGrass::displace_view_area(S32 new_xlower, S32 new_xupper, S32 new_zlower, S32 new_zupper)
{
    S32 old_xlower = view_area.originx;
    S32 old_xupper = old_xlower + view_area.sizex - 1;
    S32 old_zlower = view_area.originz;
    S32 old_zupper = old_zlower + view_area.sizez - 1;

    if (new_xlower == old_xlower && new_xupper == old_xupper && new_zlower == old_zlower && new_zupper == old_zupper) {
        return;
    }

    S32 begin_ix, end_ix, begin_iz, end_iz;
    if (new_xlower > new_xupper || new_zlower > new_zupper) {
        begin_ix = old_xlower; end_ix = old_xupper;
        begin_iz = old_zlower; end_iz = old_zupper;
    }
    else if (old_xlower > old_xupper || old_zlower > old_zupper) {
        begin_ix = new_xlower; end_ix = new_xupper;
        begin_iz = new_zlower; end_iz = new_zupper;
    } else {
        begin_ix = MIN(new_xlower, old_xlower);
        end_ix = MAX(new_xupper, old_xupper);
        begin_iz = MIN(new_zlower, old_zlower);
        end_iz = MAX(new_zupper, old_zupper);
    }

    S32 next_cells = view_area.current_cells ^ 1;

    for (S32 iz = begin_iz; iz <= end_iz; iz++) {
        for (S32 ix = begin_ix; ix <= end_ix; ix++) {
            bool out_new = ix < new_xlower || ix > new_xupper || iz < new_zlower || iz > new_zupper;
            bool out_old = ix < old_xlower || ix > old_xupper || iz < old_zlower || iz > old_zupper;
            if (out_new && out_old) {
                continue;
            }

            if (out_old) {
                view_cell& vcell = view_area.cells[next_cells][iz - new_zlower][ix - new_xlower];
                vcell.flags = 0;
                vcell.clones = NULL;
            }
            else if (out_new) {
                view_cell& vcell = view_area.cells[view_area.current_cells][iz - old_zlower][ix - old_xlower];
                if (vcell.flags & vcell.FLAG_INSTANCED)
                    wipe_cell(vcell);
            } else {
                view_cell& icell = view_area.cells[view_area.current_cells][iz - old_zlower][ix - old_xlower];
                view_cell& ocell = view_area.cells[next_cells][iz - new_zlower][ix - new_xlower];
                ocell = icell;
                icell.flags = 0;
            }
        }
    }

    view_area.current_cells = next_cells;
    view_area.originx = new_xlower;
    view_area.sizex = new_xupper - new_xlower + 1;
    view_area.originz = new_zlower;
    view_area.sizez = new_zupper - new_zlower + 1;
    if (view_area.sizex < 0)
        view_area.sizex = 0;
    if (view_area.sizez < 0)
        view_area.sizez = 0;
}

S32 zGrass::frustum_test_box(const xBox& box)
{
    xSphere o;
    o.center.x = 0.5f * (box.lower.x + box.upper.x);
    o.center.y = 0.5f * (box.lower.y + box.upper.y);
    o.center.z = 0.5f * (box.lower.z + box.upper.z);
    F32 dx = o.center.x - box.lower.x;
    F32 dy = o.center.y - box.lower.y;
    F32 dz = o.center.z - box.lower.z;
    o.r = xsqrt(xsqr(dx) + xsqr(dy) + xsqr(dz));
    return RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), (RwSphere*)&o);
}

bool zGrass::cull_clones(clone_node* clones)
{
    S32 total = 0;
    RwCamera* cam = RwCameraGetCurrentCamera();
    for (clone_node* clone = clones; clone; clone = clone->next) {
        S32 culling = RwCameraFrustumTestSphere(cam, (RwSphere*)&clone->sphere);
        clone->culling = culling;
        total += culling;
    }
    return total <= 0;
}

void zGrass::fade_cell_alpha(view_cell& vcell)
{
    vcell.flags |= vcell.FLAG_FADED;

#if IN_JUL19
    F32 dist_fade = default_dist_fade, dist_fade2 = xsqr(dist_fade);
    F32 dist_cull = default_dist_cull, dist_cull2 = xsqr(dist_cull);
#else
    F32 dist_fade = this->dist_fade, dist_fade2 = xsqr(dist_fade);
    F32 dist_cull = this->dist_cull, dist_cull2 = xsqr(dist_cull);
#endif
    F32 tscale = 255.99f / (dist_cull2 - dist_fade2);
    F32 xcenter = view_area.center.x, zcenter = view_area.center.z;
    for (clone_node* clone = vcell.clones; clone; clone = clone->next) {
        F32 dx = clone->mat.pos.x - xcenter, dz = clone->mat.pos.z - zcenter;
        F32 dist2 = xsqr(dx) + xsqr(dz);
        if (dist2 <= dist_fade2)
            set_alpha(*clone, 255.99f);
        else if (dist2 >= dist_cull2)
            clone->culling = 0;
        else
            set_alpha(*clone, 255.99f - tscale * (dist2 - dist_fade2));
    }
}

void zGrass::unfade_cell_alpha(view_cell& vcell)
{
    if (vcell.flags & vcell.FLAG_FADED) {
        vcell.flags &= (U16)~vcell.FLAG_FADED;
        for (clone_node* clone = vcell.clones; clone; clone = clone->next)
            set_alpha(*clone, 255.99f);
    }
}

void zGrass::process_view_area()
{
    view_cell (&vcells)[GRASS_MAX_VIEW_CELL_WIDTH][GRASS_MAX_VIEW_CELL_WIDTH] = view_area.cells[view_area.current_cells];
    S32 originx = view_area.originx;
    S32 sizex = view_area.sizex;
    S32 originz = view_area.originz;
    S32 sizez = view_area.sizez;
    F32 xlower = 5.0f * originx;
    F32 zlower = 5.0f * originz;
    F32 xstart = xlower - view_area.center.x;
    F32 zstart = zlower - view_area.center.z;
#if IN_JUL19
    F32 min_dist = default_dist_fade - 5.0f;
#else
    F32 min_dist = dist_fade - 5.0f;
#endif
    F32 min_dist2 = xsqr(min_dist);
#if IN_JUL19
    F32 max_dist = 5.0f + default_dist_cull;
#else
    F32 max_dist = 5.0f + dist_cull;
#endif
    F32 max_dist2 = xsqr(max_dist);
    F32 z = zstart;
    for (S32 viz = 0; viz != sizez; viz++, z += 5.0f) {
        F32 znear = 5.0f + z;
        if (xabs(znear) > xabs(z)) {
            znear = z;
        }
        F32 znear2 = xsqr(znear);
        F32 x = xstart;
        S32 iz = viz + originz;
        for (S32 vix = 0; vix != sizex; vix++, x += 5.0f) {
            S32 ix = vix + originx;
            S32 grid_index = get_grid_index(ix, iz);
            grid_cell& gcell = grid.cells[grid_index];
            if (!gcell.tri_size) continue;
            const xBox& box = get_grid_box(grid_index);
            if (HUGE == box.lower.x) {
                continue;
            }
            view_cell& vcell = vcells[viz][vix];
            vcell.flags &= (U16)~vcell.FLAG_VISIBLE;
            F32 xnear = 5.0f + x;
            if (xabs(xnear) > xabs(x))
                xnear = x;
            F32 xzdist2 = xsqr(xnear) + znear2;

            if (xzdist2 >= max_dist2) {
                if (vcell.flags & vcell.FLAG_INSTANCED)
                    wipe_cell(vcell);
                continue;
            }

            vcell.culling = frustum_test_box(box);
            if (!vcell.culling) {
                if (vcell.flags & vcell.FLAG_INSTANCED)
                    wipe_cell(vcell);
                continue;
            }

            if (!(vcell.flags & vcell.FLAG_INSTANCED)) {
                populate_cell(vcell, grid_index);
            }
            if (vcell.culling == rwSPHEREINSIDE) {
                for (clone_node* clone = vcell.clones; clone; clone = clone->next)
                    clone->culling = rwSPHEREINSIDE;
            }
            else if (cull_clones(vcell.clones)) {
                continue;
            }
            vcell.flags |= vcell.FLAG_VISIBLE;

            if (xzdist2 <= min_dist2)
                unfade_cell_alpha(vcell);
            else
                fade_cell_alpha(vcell);
        }
    }
}

void zGrass::refresh_view_area()
{
    view_area.center = zCamGetMatrix().pos;

#if IN_JUL19
    const F32 radius = 5.0f + default_dist_cull;
#else
    F32 radius = 5.0f + dist_cull;
#endif
    F32 xmin = view_area.center.x - radius;
    F32 xmax = view_area.center.x + radius;
    F32 zmin = view_area.center.z - radius;
    F32 zmax = view_area.center.z + radius;

    S32 new_xlower = std::floorf(0.2f * xmin);
    S32 new_xupper = std::ceilf(0.2f * xmax);
    S32 new_zlower = std::floorf(0.2f * zmin);
    S32 new_zupper = std::ceilf(0.2f * zmax);
    if (new_xlower < grid.originx)
        new_xlower = grid.originx;
    if (new_xupper >= grid.originx + grid.sizex)
        new_xupper = grid.originx + grid.sizex - 1;
    if (new_zlower < grid.originz)
        new_zlower = grid.originz;
    if (new_zupper >= grid.originz + grid.sizez)
        new_zupper = grid.originz + grid.sizez - 1;
    displace_view_area(new_xlower, new_xupper, new_zlower, new_zupper);

    process_view_area();
}

void zGrass::begin_render()
{
    zRenderState(SDRS_Grass);

    old_light_kit = xLightKit_GetCurrent(globals.currWorld);
    xLightKit_Enable(&white_light.kit, globals.currWorld);

#if !IN_JUL19
    xRenderStateSetAlphaDiscard(alpha_compare);
#endif
}

void zGrass::end_render()
{
    xLightKit_Enable(old_light_kit, globals.currWorld);

#if !IN_JUL19
    xRenderStateResetAlphaDiscard();
#endif
}

void zGrass::render_clones(RpAtomic* atomic, clone_node** output, S32 size)
{
    RwFrame* frame = RpAtomicGetFrame(atomic);
    RpGeometry* geom = RpAtomicGetGeometry(atomic);
    RpMaterial* material = RpGeometryGetMaterial(geom, 0);
    RpGeometrySetFlags(geom, RpGeometryGetFlags(geom) | rpGEOMETRYMODULATEMATERIALCOLOR);
    for (S32 i = 0; i < size; i++) {
        xMat4x3 temp_mat;
        frame->ltm = *(RwMatrix*)animate_clone(*output[i], temp_mat);

        RwMatrixUpdate(&frame->ltm);
        atomic->worldBoundingSphere = *(RwSphere*)&output[i]->sphere;
        RpMaterialSetColor(material, (RwRGBA*)&output[i]->color);

#if !IN_JUL19
        RwGameCubeSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_GEQUAL, alpha_compare);
#endif

        RpAtomicRender(atomic);
    }
}

void zGrass::render_view_area()
{
    view_cell (&vcells)[GRASS_MAX_VIEW_CELL_WIDTH][GRASS_MAX_VIEW_CELL_WIDTH] = view_area.cells[view_area.current_cells];
    S32 sizex = view_area.sizex, sizez = view_area.sizez;

    clone_node** output_buffer = (clone_node**)xMEMPUSHTEMP(
        sizeof(clone_node*) * MAX_CLONES * caches_size);
    S32 output_size[MAX_CACHES];
    for (S32 i = 0; i < caches_size; i++)
        output_size[i] = 0;
    for (S32 viz = 0; viz != sizez; viz++) {
        for (S32 vix = 0; vix != sizex; vix++) {
            view_cell& vcell = vcells[viz][vix];
            if ((vcell.flags & (vcell.FLAG_INSTANCED | vcell.FLAG_VISIBLE)) != (vcell.FLAG_INSTANCED | vcell.FLAG_VISIBLE)) {
                continue;
            }

            clone_node* clone = vcell.clones;
            for (; clone; clone = clone->next) {
                if (!clone->culling) continue;

                S32 cache_index = clone->cache_index;
                S32& size = output_size[cache_index];
                clone_node*& output = output_buffer[cache_index * MAX_CLONES + size];
                output = prepare_render(*clone);
                size++;
            }
        }
    }

    for (S32 i = 0; i < caches_size; i++) {
        if (output_size[i] > 0)
            render_clones(caches[i].atomic, output_buffer + i * MAX_CLONES, output_size[i]);
    }

    xMEMPOPTEMP(output_buffer);
}

void zGrass::create_white_light()
{
    memset(&white_light, 0, sizeof(white_light));

    U32& total = white_light.kit.lightCount;
    total = 1;
    white_light.kit.tagID = IDTAG('T','I','K','L');
    white_light.kit.lightList = white_light.light;
    white_light.light[0].type = 1;
    white_light.light[0].color.red = 1.0f;
    white_light.light[0].color.green = 1.0f;
    white_light.light[0].color.blue = 1.0f;
    white_light.light[0].color.alpha = 1.0f;
    xLightKit_Prepare(&white_light.kit);
}

void zGrass::destroy_white_light()
{
    xLightKit_Destroy(&white_light.kit);
}

void zGrass::refresh_animation_waves()
{
    for (S32 i = 0; i < GRASS_NUM_WAVES; i++) {
        F32 angle = DEG2RAD(anim_wave[i].angle);
        anim_wave[i].xdir = isin(angle);
        anim_wave[i].zdir = icos(angle);
        anim_wave[i].iwavelength = 1.0f / anim_wave[i].wavelength;
        anim_wave[i].phase_cos = anim_wave[i].amplitude * icos(anim_wave[i].phase);
        anim_wave[i].phase_sin = anim_wave[i].amplitude * isin(anim_wave[i].phase);
    }
}

void zGrass::create_animation_waves()
{
    anim_wave[0].amplitude = 0.11f;
    anim_wave[0].angle = 40.0f;
    anim_wave[0].frequency = 0.5f;
    anim_wave[0].wavelength = 5.0f;
    anim_wave[1].amplitude = 0.15f;
    anim_wave[1].angle = -20.0f;
    anim_wave[1].frequency = 0.9f;
    anim_wave[1].wavelength = 7.0f;
    anim_wave[2].amplitude = 0.09f;
    anim_wave[2].angle = 0.0f;
    anim_wave[2].frequency = 1.0f;
    anim_wave[2].wavelength = 2.0f;
    anim_wave[3].amplitude = 0.1f;
    anim_wave[3].angle = 100.0f;
    anim_wave[3].frequency = 0.3f;
    anim_wave[3].wavelength = 10.0f;

    for (S32 i = 0; i < GRASS_NUM_WAVES; i++)
        anim_wave[i].phase = M_PI * xurand();

    refresh_animation_waves();

    add_wave_tweaks();
}

void zGrass::update_animation_waves(F32 dt)
{
    for (S32 i = 0; i < GRASS_NUM_WAVES; i++) {
        anim_wave[i].phase = xrmod(anim_wave[i].frequency * dt + anim_wave[i].phase);
        anim_wave[i].phase_cos = anim_wave[i].amplitude * icos(anim_wave[i].phase);
        anim_wave[i].phase_sin = anim_wave[i].amplitude * isin(anim_wave[i].phase);
    }
}
