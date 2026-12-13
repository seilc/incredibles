#ifndef ZGRASS_H
#define ZGRASS_H

#include "iMath.h"
#include "xBase.h"
#include "xColor.h"
#include "xDynAsset.h"
#include "xLightKit.h"
#include "xMath2.h"
#include "xMath3.h"
#include "xRand.h"

struct RpAtomic;
struct zGrassMeshAsset;
struct zGrassMeshVertex;
struct zGrassMeshFace;

#define GRASS_MAX_TRI_SCALE ((10.0f))
#if IN_JUL19
#define GRASS_MAX_VIEW_CELL_WIDTH ((int)(2.0f * (40.0f) / (0.5f*GRASS_MAX_TRI_SCALE) + 0.999f) + 4)
#else
#define GRASS_MAX_VIEW_CELL_WIDTH ((int)(2.0f * (50.0f) / (0.5f*GRASS_MAX_TRI_SCALE) + 0.999f) + 4)
#endif
#define GRASS_NUM_WAVES 4 // GUESSED NAME

class zGrass
{
public:
    struct asset_type : xDynAsset
    {
        static const char* type_name() { return "effect:grass"; }

        enum { VERSION = 2 };

        enum
        {
            ORIENT_UP,
            ORIENT_ROTATE,
            ORIENT_SKEW,
            MAX_ORIENT
        };

        // flags
        enum
        {
            FLAG_VISIBLE = 0x1 // GUESSED NAME
        };

        U8 orient;
        U8 pad1;
        U16 flags;
        U32 mesh;
        U32 model;
        F32 width_scale;
        F32 height_scale;
        F32 density_scale;
        F32 width_min;
        F32 height_min;
        F32 animate;
    };

    enum
    {
        MAX_VERTS_PER_KNOLL = 0xFFFF,
        MAX_CACHES = 8,
        MAX_GRID_SIZE = 0xFFFF,
        MAX_CLONES = 512
    };

    struct grass_cache
    {
        // flags
        enum
        {
            FLAG_OWN_ATOMIC = 0x2 // GUESSED NAME
        };

        S32 flags;
        RpAtomic* atomic;
        S32 first;
        S32 size;
    };

    struct knoll_type
    {
        const asset_type* asset;
        zGrassMeshAsset* mesh;
        RpAtomic* atomic;
        S32 cache_index;
        zGrassMeshVertex* vert;
        S32 vert_size;
        zGrassMeshFace* tri;
        S32 tri_size;
        bool visible;
        bool was_visible;
    };

    struct base_widget : xBase
    {
        knoll_type* knoll;
    };

    struct clone_node
    {
        clone_node* next;
        U8 culling;
        U8 cache_index;
        U8 animate;
        U8 pad1;
        xColor color;
        U32 pad3;
        xSphere sphere;
        xMat4x3 mat;
        xVec2 wave_offset[GRASS_NUM_WAVES];
    };

    struct grid_cell
    {
        U16 first_tri;
        U8 tri_size;
        U8 box_index;
    };

    union grass_mesh_tri
    {
        struct
        {
            U8 knoll_index;
            U8 cache_index;
            U16 vert_index[3];
            U16 emit;
            U16 base_emit;
        };
        struct
        {
            S32 sort_key;
            S32 source_index;
        };
    };

    struct view_cell
    {
        // flags
        enum
        {
            FLAG_INSTANCED = 0x1,
            // GUESSED NAMES
            FLAG_VISIBLE = 0x2,
            FLAG_FADED = 0x4
        };

        U16 flags;
        U8 culling;
        U8 pad;
        clone_node* clones;
        clone_node* last_clone;
    };

    struct wave_params
    {
        F32 amplitude;
        F32 frequency;
        F32 wavelength;
        F32 angle;
        F32 phase;
        F32 xdir;
        F32 zdir;
        F32 iwavelength;
        F32 phase_cos;
        F32 phase_sin;
    };

    static void scene_enter();
    static void scene_exit();
    static void setup();
    static void reset();
    static void update(F32 dt);
    static void pre_render();
    static void render();
    static void load(xBase& data, xDynAsset& asset, size_t asset_size);
    static void event_handler(xBase*, xBase* to, U32 event, const F32*, xBase*, U32);

private:
    static void create_knolls(knoll_type*& knolls, S32& knolls_size);
    void show_knoll(knoll_type& knoll);
    void hide_knoll(knoll_type& knoll);
    void apply_visibility(knoll_type& knoll);
    void refresh_visibility();
    RpAtomic* setup_atomic(RpAtomic* atomic);
    void destroy_atomic(RpAtomic* atomic);
    void create_caches();
    void destroy_caches();
    void reset_cache(grass_cache& cache);
    void reset_view_area();
    clone_node* alloc_clone();
    void refresh_density(grass_mesh_tri& tri);
    void allocate_grid_cell_boxes();
    void refresh_grid_cell_boxes();
    void partition_meshes();
    S32 get_grid_index(S32 ix, S32 iz);
    S32 get_grid_index(const xVec3& p0, const xVec3& p1, const xVec3& p2);
    const xBox& get_grid_box(S32 grid_index);
    void set_alpha(clone_node& clone, F32 alpha);
    void set_color(clone_node& clone, F32 r, F32 g, F32 b, F32 a);
    void random_tri_point(F32& s, F32& t, const grass_mesh_tri& tri);
    void setup_clone(clone_node& clone, RpAtomic* atomic);
    clone_node* prepare_render(clone_node& clone);
    void setup_clone_animation(clone_node& clone, F32 animate);
    xMat4x3* animate_clone(clone_node& clone, xMat4x3& mat);
    void emit_clones(clone_node*& clones, clone_node*& last_clone, const grass_mesh_tri& tri);
    void populate_cell(view_cell& vcell, S32 grid_index);
    void wipe_cell(view_cell& vcell);
    void displace_view_area(S32 new_xlower, S32 new_xupper, S32 new_zlower, S32 new_zupper);
    S32 frustum_test_box(const xBox& box);
    bool cull_clones(clone_node* clones);
    void fade_cell_alpha(view_cell& vcell);
    void unfade_cell_alpha(view_cell& vcell);
    void process_view_area();
    void refresh_view_area();
    void begin_render();
    void end_render();
    void render_clones(RpAtomic* atomic, clone_node** output, S32 size);
    void render_view_area();
    void create_white_light();
    void destroy_white_light();
    void refresh_animation_waves();
    void create_animation_waves();
    void update_animation_waves(F32 dt);
    static void add_knoll_tweaks(knoll_type&) {}
    void debug_render() {}
    void add_wave_tweaks() {}

    grass_cache* caches;
    S32 caches_size;
    knoll_type* knolls;
    S32 knolls_size;
    clone_node clone_buffer[MAX_CLONES];
    clone_node* head_free_clone;
#if !IN_JUL19
    F32 dist_fade;
    F32 dist_cull;
#endif
    struct
    {
        grid_cell* cells;
        xBox** boxes;
        S32 originx;
        S32 originz;
        S32 sizex;
        S32 sizez;
        F32 ylower;
        F32 yupper;
    } grid;
    struct
    {
        grass_mesh_tri* tri;
        S32 tri_size;
    } world_mesh;
    struct
    {
        xVec3 center;
        S32 originx;
        S32 originz;
        S32 sizex;
        S32 sizez;
        view_cell cells[2][GRASS_MAX_VIEW_CELL_WIDTH][GRASS_MAX_VIEW_CELL_WIDTH];
        S32 current_cells;
    } view_area;
    struct
    {
        xLightKit kit;
        xLightKitLight light[1];
    } white_light;
    wave_params anim_wave[GRASS_NUM_WAVES];
    xLightKit* old_light_kit;
};

inline void zGrass::show_knoll(knoll_type& knoll)
{
    knoll.visible = true;
}

inline void zGrass::hide_knoll(knoll_type& knoll)
{
    knoll.visible = false;
}

inline S32 zGrass::get_grid_index(S32 ix, S32 iz)
{
    return ix - grid.originx + grid.sizex * (iz - grid.originz);
}

inline S32 zGrass::get_grid_index(const xVec3& p0, const xVec3& p1, const xVec3& p2)
{
    F32 xsum = p0.x + p1.x + p2.x;
    F32 zsum = p0.z + p1.z + p2.z;
    S32 ix = std::floorf((1.0f / 15.0f) * xsum);
    S32 iz = std::floorf((1.0f / 15.0f) * zsum);

    return ix - grid.originx + grid.sizex * (iz - grid.originz);
}

inline const xBox& zGrass::get_grid_box(S32 grid_index)
{
    const grid_cell& gcell = grid.cells[grid_index];
    S32 boxes_index = grid_index >> 8;
    return grid.boxes[boxes_index][gcell.box_index];
}

inline void zGrass::set_alpha(clone_node& clone, F32 alpha)
{
    clone.color.a = alpha;
}

inline void zGrass::set_color(clone_node& clone, F32 r, F32 g, F32 b, F32 a)
{
    clone.color.r = r;
    clone.color.g = g;
    clone.color.b = b;
    clone.color.a = a;
}

inline void zGrass::random_tri_point(F32& s, F32& t, const grass_mesh_tri&)
{
    s = 1.0f - xsqrt(1.0f - xurand());
    t = (1.0f - s) * xurand();
}

inline void zGrass::setup_clone(clone_node&, RpAtomic*)
{
}

inline zGrass::clone_node* zGrass::prepare_render(clone_node& clone)
{
    return &clone;
}

inline void zGrass::setup_clone_animation(clone_node& clone, F32 animate)
{
    if (animate <= 0.0f) {
        clone.animate = 0;
        return;
    }

    clone.animate = 1;
    F32 x = clone.mat.pos.x;
    F32 z = clone.mat.pos.z;
    for (S32 i = 0; i < GRASS_NUM_WAVES; i++) {
        F32 d = x * anim_wave[i].xdir + z * anim_wave[i].zdir;
        F32 t = d * anim_wave[i].iwavelength;
        clone.wave_offset[i].assign(animate * icos(t), animate * isin(t));
    }
}

inline xMat4x3* zGrass::animate_clone(clone_node& clone, xMat4x3& mat)
{
    if (!clone.animate)
        return &clone.mat;

    F32 nx, nz, amp, imag;
    amp = clone.wave_offset[0].x * anim_wave[0].phase_cos - clone.wave_offset[0].y * anim_wave[0].phase_sin;
    nx = amp * anim_wave[0].xdir;
    nz = amp * anim_wave[0].zdir;
    amp = clone.wave_offset[1].x * anim_wave[1].phase_cos - clone.wave_offset[1].y * anim_wave[1].phase_sin;
    nx += amp * anim_wave[1].xdir;
    nz += amp * anim_wave[1].zdir;
    amp = clone.wave_offset[2].x * anim_wave[2].phase_cos - clone.wave_offset[2].y * anim_wave[2].phase_sin;
    nx += amp * anim_wave[2].xdir;
    nz += amp * anim_wave[2].zdir;
    amp = clone.wave_offset[3].x * anim_wave[3].phase_cos - clone.wave_offset[3].y * anim_wave[3].phase_sin;
    nx += amp * anim_wave[3].xdir;
    nz += amp * anim_wave[3].zdir;

    imag = xinvsqrt(1.0f + nx * nx + nz * nz);
    xMat4x3Copy(&mat, &clone.mat);
    mat.up.x = imag * (nx * clone.mat.up.y + clone.mat.up.x);
    mat.up.y = imag * (-nx * clone.mat.up.x + clone.mat.up.y + -nz * clone.mat.up.z);
    mat.up.z = imag * (nz * clone.mat.up.y + clone.mat.up.z);
    return &mat;
}

#endif
