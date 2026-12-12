#ifndef ZNPCNAVIGATIONMESH_H
#define ZNPCNAVIGATIONMESH_H

#include "xMath2.h"
#include "xNavigationMeshAsset.h"
#include "xEnt.h"

#if !IN_JUL19
namespace xAsset
{
    inline F32 navigation_mesh::sub_mesh::get_height(S32 triangle, const xVec2& A) const
    {
        return get_height(triangle, A.x, A.y);
    }
} // namespace xAsset
#endif

namespace zNPC
{
    struct common;
    struct navigation_mesh;

    struct circle
    {
        circle* base_next;
        F32 base_radius;
        xVec3 center;
        xVec3 velocity;
        circle* next;
        xEnt* entity;
        F32 radius;
        F32 radius_2;
        S32 sub_mesh_index;
        U8 tri_index;

        void initialize(common* npc);
        void set(const xVec3& pos, const xVec3& vel, navigation_mesh* mesh, S32 triangle);

        const xVec3* get_center() const
        {
            return &center;
        }

        const xVec3* get_velocity() const
        {
            return &velocity;
        }

        void set_center_same_tri(const xVec3& c)
        {
            center = c;
        }
    };

    struct static_collision_record
    {
        xVec2 depenetration;
        U32 penetrated_edge;
        circle* penetrated_circle;
    };

    struct navigation_mesh
    {
        xAsset::navigation_mesh* asset;
        bool registered_objects;
        circle* circle_list;

        navigation_mesh(xAsset::navigation_mesh* mesh_asset);

        xAsset::navigation_mesh* GetAsset()
        {
            return asset;
        }

        const xAsset::navigation_mesh* GetAsset() const
        {
            return asset;
        }

        xAsset::navigation_mesh::sub_mesh* get_sub_mesh(S32 sub_mesh_index)
        {
            return &GetAsset()->sub_meshes[sub_mesh_index];
        }

        const xAsset::navigation_mesh::sub_mesh* get_sub_mesh(S32 sub_mesh_index) const
        {
            return &GetAsset()->sub_meshes[sub_mesh_index];
        }

        S32 get_num_triangles(S32 sub_mesh_index)
        {
            return asset->sub_meshes[sub_mesh_index].num_triangles;
        }

        circle* get_first_circle()
        {
            return circle_list;
        }

        circle* get_next_circle(circle* c)
        {
            return c->base_next;
        }

        void get_triangle_verts(S32 sub_mesh_index, S32 tri_index, const xVec3*& v0, const xVec3*& v1,
                                const xVec3*& v2)
        {
            xAsset::navigation_mesh::sub_mesh* sub_mesh = &asset->sub_meshes[sub_mesh_index];
            v0 = &sub_mesh->vertices[sub_mesh->triangles[tri_index].a];
            v1 = &sub_mesh->vertices[sub_mesh->triangles[tri_index].b];
            v2 = &sub_mesh->vertices[sub_mesh->triangles[tri_index].c];
        }

        S32 get_triangle(S32 sub_mesh_index, const xVec3& point, S32 triangle) const
        {
            return asset->sub_meshes[sub_mesh_index].get_triangle(point, triangle);
        }

        void get_triangle(const xVec3& point, S32& sub_mesh_index, S32& tri_index) const
        {
            asset->get_triangle(point, sub_mesh_index, tri_index);
        }

        F32 get_height(S32 sub_mesh_index, S32 tri_index, const xVec3& point) const
        {
            xVec2 point_2d = { point.x, point.z };
            return asset->get_height(sub_mesh_index, tri_index, point_2d);
        }

        F32 get_height(S32 sub_mesh_index, S32 tri_index, const xVec2& point) const
        {
            return asset->get_height(sub_mesh_index, tri_index, point);
        }

        U8 get_flags(S32 sub_mesh_index, S32 tri_index) const
        {
            return asset->sub_meshes[sub_mesh_index].triangles[tri_index].flags;
        }

        bool swept_circle_collide_mesh(S32 sub_mesh_index, S32 tri_index, const xVec2& position, const xVec2& dpos,
                                       F32 radius, xVec2& normal, F32& min_t, U32 check_number) const;
        bool point_circle_collision(const xVec3& point, const xVec3& center, F32 radius, xVec2& depenetration);
        bool get_static_circle_collision(circle* circle_root, const xVec3& point, static_collision_record* record,
                                         S32& collision_count);
        bool get_static_mesh_collision(S32 sub_mesh_index, const xVec3& position, F32 radius,
                                       static_collision_record* record, S32& collision_count, S32 tri_index,
                                       U32 check_number);
        bool swept_point_collide_circles(circle* circle_root, const xVec2& old_position, const xVec2& old_dpos,
                                         xVec2& normal, F32& min_t) const;
        bool swept_point_to_circle(const xVec2& position, const xVec2& dpos, const xVec2& center, F32 radius,
                                   xVec2& normal, F32& min_t) const;
        void get_closest_point_on_triangle(S32 sub_mesh_index, S32 triangle, const xVec2& point,
                                           xVec2& closest_point) const;
        bool get_height(xVec3& point, S32 triangle) const;
        xVec2 get_closest_point(const xVec3& point, S32& closest_sub_mesh, S32& closest_triangle) const;
        xVec3 get_closest_point(const xVec3& point) const;
        void register_entity(const U32& id);
        void register_objects();
        U8 get_portal(S32 sub_mesh_index, S32 source, S32 destination, F32 radius, xVec2* portal) const;
        void add_circle(circle* my_circle);
        void remove_circle(circle* my_circle);
        circle* get_nearby_circles(const xEnt* entity, const xVec3& position, F32 radius, F32 speed);
    };

    F32 get_tangents(const xVec2& P, const circle& C, xVec2& left, xVec2& right);
    F32 ray_circle_intersects(const xVec2& A, const xVec2& V, const circle& C);
    bool line_intersects(const xVec3& A, const xVec3& B, const xVec3& C, const xVec3& D, F32& r, F32& s);
    bool line_intersects(const xVec2& A, const xVec2& B, const xVec2& C, const xVec2& D, F32& r, F32& s);
    F32 distance(const xVec2& P, const xVec2& A, const xVec2& B, xVec2* point);
} // namespace zNPC

#endif
