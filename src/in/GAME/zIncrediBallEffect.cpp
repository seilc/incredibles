#include "xCommon.h"
#include "zIncrediBallEffect.h"

#include "xFXHighDynamicRange.h"
#include "xIM.h"
#include "xModelWarp.h"
#include "xRenderState.h"
#include "xstransvc.h"
#include "zHashes.h"
#include "zRenderState.h"

#include <string.h>

namespace {
    namespace tweak {
        xTWEAKABLE S32 mesh_rows = 15;
        xTWEAKABLE S32 mesh_columns = 30;
        xTWEAKABLE F32 wave_decay = 5.0f;
        xTWEAKABLE F32 wave_speed = 15.0f;
        xTWEAKABLE F32 framerate_blend = 10.0f;

        namespace energy {
            xTWEAKABLE S32 wrap_u = 4;
            xTWEAKABLE S32 wrap_v = 3;
            xTWEAKABLE F32 height_glow = -50.0f;
            xTWEAKABLE F32 spin_speed = 0.5f;
        } // namespace energy

        void add_tweaks()
        {
        }
    } // namespace tweak

    using namespace tweak;

    struct
    {
        xVec3* verts;
        S32 verts_size;
        U16* strip_indices;
        S32 strip_indices_size;
        F32* full_heightmap[2];
        F32* heightmap[2];
        S32 active_heightmap;
        xVec2* energy_uv;
        xColor* refract_color;
        F32* cell_width_scale;
    } mesh;

    xMat4x3 ball_mat;
    RwRaster* energy_raster;
    F32 energy_spin;
    F32 damp_multiplier;
    F32 Aold;
    F32 Avel;

    void unit_sphere_size(S32& verts_size, S32& indices_size, S32 rows, S32 cols)
    {
        verts_size = (rows - 1) * cols + 2;
        indices_size = (cols + 1) * (rows * 2) - 1;
    }

    void unit_sphere_calc_vertices(xVec3* verts, S32 rows, S32 cols)
    {
        F32 drow = M_PI / rows;
        F32 dcol = 2 * M_PI / cols;
        xMat3x3 drow_mat, dcol_mat;
        xMat3x3RotX(&drow_mat, drow);
        xMat3x3RotZ(&dcol_mat, dcol);

        xVec3* v = verts;
        xVec3 row_dir = { 0.0f, 0.0f, 1.0f };
        *v++ = row_dir;
        for (S32 i = 1; i < rows; i++) {
            xMat3x3RMulVec(&row_dir, &drow_mat, &row_dir);

            xVec3 col_dir = row_dir;
            *v++ = col_dir;
            for (S32 j = 1; j < cols; j++) {
                xMat3x3RMulVec(&col_dir, &dcol_mat, &col_dir);
                *v++ = col_dir;
            }
        }

        v->assign(0.0f, 0.0f, -1.0f);
    }

    void apply_uv_matrix(xVec2* ouv, const xVec2* iuv, S32 size, const xMat4x3& uvmat)
    {
        F32 rx = uvmat.right.x, ry = uvmat.right.y, ux = uvmat.up.x, uy = uvmat.up.y, px = uvmat.pos.x,
            py = uvmat.pos.y;
        xVec2* end_ouv = ouv + size;
        for (; ouv != end_ouv; ouv++, iuv++) {
            F32 x = iuv->x, y = iuv->y;
            ouv->x = px + (rx * x + ux * y);
            ouv->y = py + (ry * x + uy * y);
        }
    }

    void scroll_u(xVec2* ouv, const xVec2* iuv, S32 size, F32 uoffset)
    {
        xVec2* end_ouv = ouv + size;
        for (; ouv != end_ouv; ouv++, iuv++) {
            ouv->x = iuv->x + uoffset;
            ouv->y = iuv->y;
        }
    }

    void unit_sphere_calc_indices(U16* indices, S32 rows, S32 cols)
    {
        S32 i, j;
        U16* index = indices;

        for (j = 0; j < cols; j++) {
            *index++ = 0;
            *index++ = j + 1;
        }

        *index++ = 0;
        *index++ = 1;

        S32 start = 1;
        for (i = 1; i < rows - 1; i++) {
            for (j = 0; j < cols; j++) {
                *index++ = start + j;
                *index++ = start + j + cols;
            }

            *index++ = start;
            *index++ = start + cols;
            start += cols;
        }

        S32 bottom = start + cols;
        for (j = 0; j < cols; j++) {
            *index++ = start + j;
            *index++ = bottom;
        }

        *index++ = bottom - cols;
    }

    void refresh_energy_uv()
    {
        xVec2* uv_buffer = (xVec2*)xMEMPUSHTEMP(mesh.verts_size * sizeof(xVec2));
        xModelWarpSphereMapUVsByNormals(uv_buffer, mesh.verts_size, mesh.verts);

        xMat4x3 uvmat = g_I3;
        uvmat.right.x = energy::wrap_u;
        uvmat.up.y = energy::wrap_v;
        apply_uv_matrix(uv_buffer, uv_buffer, mesh.verts_size, uvmat);

        const U16* index = mesh.strip_indices;
        const U16* end_index = index + mesh.strip_indices_size;
        xVec2* strip_uv = mesh.energy_uv;
        for (; index != end_index; ++index, ++strip_uv) {
            *strip_uv = uv_buffer[*index];
        }
        xMEMPOPTEMP(uv_buffer);
    }

    void refresh_refract_color()
    {
        xColor* refract_color = mesh.refract_color, *end_refract_color = refract_color + mesh.strip_indices_size;
        for (; refract_color != end_refract_color; refract_color++) {
            *refract_color = g_WHITE;
        }
    }

    void refresh_cell_width_scale()
    {
        F32 dang = M_PI / mesh_rows, ang = dang;
        F32* scale = mesh.cell_width_scale;
        F32* end_scale = scale + (mesh_rows - 1);
        for (; scale != end_scale; scale++) {
            F32 radius = isin(ang);
            F32 circum = 2 * M_PI * radius;
            F32 cell_width = circum * (1.0f / mesh_columns);
            *scale = 1.0f / cell_width;
            ang += dang;
        }
    }

    void create_sphere_mesh()
    {
        S32 heightmap_size = (mesh_rows - 1) * mesh_columns;
        unit_sphere_size(mesh.verts_size, mesh.strip_indices_size, mesh_rows, mesh_columns);

        mesh.verts = (xVec3*)xMEMALLOC(mesh.verts_size * sizeof(xVec3), 0);
        mesh.strip_indices = (U16*)xMEMALLOC(mesh.strip_indices_size * sizeof(U16), 0);
        mesh.full_heightmap[0] = (F32*)xMEMALLOC((heightmap_size + 2) * sizeof(F32), 0);
        mesh.full_heightmap[1] = (F32*)xMEMALLOC((heightmap_size + 2) * sizeof(F32), 0);
        mesh.energy_uv = (xVec2*)xMEMALLOC(mesh.strip_indices_size * sizeof(xVec2), 0);
        mesh.refract_color = (xColor*)xMEMALLOC(mesh.strip_indices_size * sizeof(xColor), 0);
        mesh.cell_width_scale = (F32*)xMEMALLOC((mesh_rows - 1) * sizeof(F32), 0);

        unit_sphere_calc_vertices(mesh.verts, mesh_rows, mesh_columns);
        unit_sphere_calc_indices(mesh.strip_indices, mesh_rows, mesh_columns);

        memset(mesh.full_heightmap[0], 0, (heightmap_size + 2) * sizeof(F32));
        memset(mesh.full_heightmap[1], 0, (heightmap_size + 2) * sizeof(F32));
        mesh.heightmap[0] = mesh.full_heightmap[0] + 1;
        mesh.heightmap[1] = mesh.full_heightmap[1] + 1;
        mesh.active_heightmap = 0;

        refresh_energy_uv();
        refresh_refract_color();
        refresh_cell_width_scale();
    }

    void load_energy_raster()
    {
        RwTexture* texture = (RwTexture*)xSTFindAsset(HASH_energyCloud);
        energy_raster = !texture ? NULL : RwTextureGetRaster(texture);
    }

// GUESSED NAME
#define WAVE_STEP(sum)                          \
    val = d * (A * (sum) + B * *M0 - *M1);      \
    *M1 = val

    void animate_heightmap(F32 dt)
    {
        S32 rows = mesh_rows - 1;
        S32 cols = mesh_columns;
        F32 d = xexp(-wave_decay * dt);

        F32 c = wave_speed;
        F32 Anew = c * dt * (c * dt);
        F32 Adelta = Aold - Anew;
        xDampSpring(Adelta, Avel, dt, framerate_blend);
        F32 A = Adelta + Anew;

        if (A > 0.5f) {
            A = 0.5f;
        }
        Aold = A;

        F32 B = 2.0f - 4.0f * A;
        const F32* M0 = mesh.heightmap[mesh.active_heightmap];
        F32* M1 = mesh.heightmap[mesh.active_heightmap ^ 1];
        F32* rowend_M1;
        const F32* L0, *R0, *U0, *D0;
        F32 val;
        D0 = M0 + cols;
        L0 = M0 + (cols - 1);
        R0 = M0 + 1;
        WAVE_STEP(*D0 + *L0 + *R0);
        M1++;
        L0 = M0;
        M0++;
        R0++;
        D0++;
        rowend_M1 = M1 + (cols - 2);
        while (M1 < rowend_M1) {
            WAVE_STEP(*D0 + *L0 + *R0);
            M1++;
            M0++;
            D0++;
            L0++;
            R0++;
        }
        R0 = M0 - (cols - 1);
        WAVE_STEP(*D0 + *L0 + *R0);
        M1++;
        M0++;
        U0 = M0 - cols;
        const F32* end_M1 = M1 + (rows - 2) * cols;
        D0++;
        while (M1 < end_M1) {
            L0 = M0 + (cols - 1);
            R0 = M0 + 1;
            WAVE_STEP(*U0 + *D0 + *L0 + *R0);
            M1++;
            L0 = M0;
            M0++;
            R0++;
            U0++;
            D0++;
            rowend_M1 = M1 + (cols - 2);
            while (M1 < rowend_M1) {
                WAVE_STEP(*U0 + *D0 + *L0 + *R0);
                M1++;
                M0++;
                U0++;
                L0++;
                R0++;
                D0++;
            }

            R0 = M0 - (cols - 1);
            WAVE_STEP(*U0 + *D0 + *L0 + *R0);
            M1++;
            M0++;
            U0++;
            D0++;
        }

        L0 = M0 + (cols - 1);
        R0 = M0 + 1;
        WAVE_STEP(*U0 + *L0 + *R0);
        M1++;
        L0 = M0;
        M0++;
        R0++;
        U0++;
        rowend_M1 = M1 + (cols - 2);
        while (M1 < rowend_M1) {
            WAVE_STEP(*U0 + *L0 + *R0);
            M1++;
            M0++;
            U0++;
            L0++;
            R0++;
        }

        R0 = M0 - (cols - 1);
        WAVE_STEP(*U0 + *L0 + *R0);

        mesh.active_heightmap ^= 1;
    }

    void copy_buffers(xIMLockContext& energy_lock, const xVec3* verts, const xColor* colors)
    {
        const U16* indices = mesh.strip_indices;
        S32 indices_size = mesh.strip_indices_size;
        xVec3* lock_pos = energy_lock.pos;
        xColor* lock_color = energy_lock.color;
        for (S32 i = 0; i < indices_size; i++) {
            S32 index = indices[i];
            *lock_pos++ = verts[index];
            *(U32*)lock_color++ = *(const U32*)&colors[index];
        }
    }

    void nearest_surface_point(xVec2& loc2, const xVec3& dir)
    {
        F32 Nx = dir.x, Ny = dir.y, Nz = dir.z;
        F32 pitch = -xasin(Nz);

        F32 yaw = xatan2(Nx, -Ny);
        loc2.x = mesh_columns / (2 * M_PI) * yaw;
        if (loc2.x < 0.0f) {
            loc2.x += mesh_columns;
        }

        loc2.y = mesh_rows / M_PI * (M_PI_2 + pitch) - 1.0f;
    }

    void impact_surface(const xVec2& grid_center, const xVec3& dir, F32 radius, F32 mag, bool depress)
    {
        S32 rows = mesh_rows - 1, cols = mesh_columns;
        F32 ry = radius;
        S32 lower_iy = (S32)std::floorf(grid_center.y - ry);
        S32 upper_iy = (S32)std::ceilf(grid_center.y + ry);
        S32 lower_ix, upper_ix;

        if (lower_iy < 0 || upper_iy >= rows) {
            lower_iy = CLAMP(lower_iy, 0, rows - 1);
            upper_iy = CLAMP(upper_iy, 0, rows - 1);
            lower_ix = 0;
            upper_ix = cols - 1;
        } else {
            F32 cell_width_scale = MAX(mesh.cell_width_scale[lower_iy], mesh.cell_width_scale[upper_iy]);
            F32 rx = radius * cell_width_scale;
            lower_ix = (S32)std::floorf(grid_center.x - rx);
            upper_ix = (S32)std::ceilf(grid_center.x + rx);

            if (lower_ix < 0) {
                S32 xshift = -(lower_ix - (cols - 1)) / cols * cols;
                lower_ix += xshift;
                upper_ix += xshift;
            }
        }

        F32 Cx = dir.x, Cy = dir.y, Cz = dir.z;
        const xVec3* verts = mesh.verts + 1;
        F32* hmap = mesh.heightmap[mesh.active_heightmap];
        F32 r2 = radius * radius;
        F32 ir2 = 1.0f / r2;

        for (S32 iy = lower_iy; iy <= upper_iy; iy++) {
            S32 gy = iy * cols;
            const xVec3* row_verts = verts + gy;
            F32* row_hmap = hmap + gy;

            for (S32 ix = lower_ix; ix <= upper_ix; ix++) {
                S32 gx = (U32)ix % cols;
                const xVec3& v = row_verts[gx];
                F32 dx = v.x - Cx, dy = v.y - Cy, dz = v.z - Cz;
                F32 dist2 = dx * dx + dy * dy + dz * dz;

                if (dist2 >= r2) {
                    continue;
                }

                F32 s = 1.0f - dist2 * ir2;
                F32 offset = s * mag;

                if (depress) {
                    if (row_hmap[gx] > offset) {
                        row_hmap[gx] = offset;
                    }
                } else {
                    row_hmap[gx] += offset;
                }
            }
        }
    }

    void shade_sphere(xVec3* verts, xColor* colors, const xMat4x3&)
    {
        const xMat4x3& cam_mat = *(xMat4x3*)RwFrameGetMatrix(RwCameraGetFrame(RwCameraGetCurrentCamera()));

        xVec3 cam_loc;
        xMat4x3Tolocal(&cam_loc, &ball_mat, &cam_mat.pos);
        F32 Cx = cam_loc.x, Cy = cam_loc.y, Cz = cam_loc.z;

        F32 iEmag = xinvsqrt(Cx * Cx + Cy * Cy + Cz * Cz);

        const F32* hmap = mesh.full_heightmap[mesh.active_heightmap];
        const xVec3* iv = mesh.verts;
        xVec3* ov = verts, *endov = ov + mesh.verts_size;
        xColor* color = colors;
        for (; ov != endov; iv++, ov++, color++) {
            S32 hmap_index = ov - verts;
            F32 height_offset = hmap[hmap_index];
            F32 Nx = iv->x, Ny = iv->y, Nz = iv->z;
            F32 height = 1.0f + height_offset;
            F32 Wx = height * Nx, Wy = height * Ny, Wz = height * Nz;
            ov->x = Wx;
            ov->y = Wy;
            ov->z = Wz;

            F32 Ex = Cx - Wx, Ey = Cy - Wy, Ez = Cz - Wz;
            Ex *= iEmag; Ey *= iEmag; Ez *= iEmag;
            F32 EdotN = Ex * Nx + Ey * Ny + Ez * Nz;
            F32 nr = xabs(EdotN);
            F32 s = height_offset * energy::height_glow + (1.0f - nr);
            s = CLAMP(s, 0.0f, 1.0f);

            F32 s2 = s * s;
            S32 alpha = (S32)(255.9f * s2);
            S32 c = (S32)(255.9f * (s2 * s));
            *(U32*)color = alpha + (c << 8) + (c << 16) + (c << 24);
        }
    }
} // namespace

void zIncrediBallSetup()
{
    damp_multiplier = 1.0f;
    Aold = 0.0f;
    Avel = 0.0f;

    create_sphere_mesh();
    load_energy_raster();
    ball_mat = g_I3;

    tweak::add_tweaks();
}

void zIncrediBallMove(const xMat4x3& mat)
{
    ball_mat = mat;
}

void zIncrediBallUpdate(F32 dt)
{
    animate_heightmap(dt);

    energy_spin += energy::spin_speed * dt;
    energy_spin = xfmod(energy_spin, 1.0f);
}

void zIncrediBallRender(void (*cb)(void*), void* context)
{
    static S32 rows = mesh_rows, cols = mesh_columns;

    S32 verts_size = mesh.verts_size, indices_size = mesh.strip_indices_size;
    xMat4x3 view_mat;
    xIMLockContext energy_lock;

    xIMLock(energy_lock, XIM_TRISTRIP, mesh.strip_indices_size);

    xVec3* verts = (xVec3*)xMEMPUSHTEMP(verts_size * sizeof(xVec3));
    xVec2* uvs = (xVec2*)xMEMPUSHTEMP(verts_size * sizeof(xVec2));
    xColor* colors = (xColor*)xMEMPUSHTEMP(verts_size * sizeof(xColor));

    shade_sphere(verts, colors, view_mat);
    copy_buffers(energy_lock, verts, colors);

    xMEMPOPTEMP(colors);
    xMEMPOPTEMP(uvs);
    xMEMPOPTEMP(verts);

    scroll_u(energy_lock.uv, mesh.energy_uv, indices_size, energy_spin);

    if (cb) {
        cb(context);
    }

    zRenderState(SDRS_IncrediBall);
    xFXHighDynamicRangeBrighten(true);
    xRenderStateSetAlphaDiscard(0);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSWRAP);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, energy_raster);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);

    xIMRender(energy_lock, &ball_mat);

    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
    xRenderStateResetAlphaDiscard();
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
    xFXHighDynamicRangeBrighten(false);

    xIMUnlock(energy_lock);
}

void zIncrediBallImpact(const xVec3& loc, F32 radius, F32 amount, bool depress)
{
    xVec3 dir;
    xMat4x3Tolocal(&dir, &ball_mat, &loc);

    F32 dist2 = dir.length2();
    if (dist2 < EPSILON) {
        return;
    }

    dir *= xinvsqrt(dist2);

    xVec2 center;
    nearest_surface_point(center, dir);
    impact_surface(center, dir, radius, amount, depress);
}
