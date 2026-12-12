#ifndef ZDASHTRACK_H
#define ZDASHTRACK_H

#include "xBase.h"
#include "xMath2.h"
#include "xMath3.h"

struct xSweptSphere;
struct xEnt;

namespace zDash
{
    struct track_asset : xBaseAsset
    {
        struct triangle
        {
            U16 a;
            U16 b;
            U16 c;
            U16 flags;
            F32 u[3];
            F32 v[3];

            U16& operator[](S32 i)
            {
                switch (i) {
                case 0:
                    return a;
                case 1:
                    return b;
                case 2:
                    return c;
                }
                return a;
            }
        };

        S32 num_vertices;
        S32 num_triangles;
        S32 landable_start;
        S32 leavable_start;
        xVec3* vertex;
        triangle* triangle_list;
        U16* portal;
    };

    struct static_collision_record
    {
        xVec2 depenetration;
        U32 penetrated_edge;
    };

    class track : public xBase
    {
    public:
        track* next;
        track_asset* asset;
        S32 last_triangle;
        xVec2 last_position;

        track(track_asset* asset);
        bool has_collision(S32 triangle);
#if IN_JUL19
        xVec3 cast_through_track(S32 triangle, const xVec3& point, const xVec3& direction, F32& distance,
                                 bool debug_draw);
#else
        void cast_through_track(xVec3& direction, S32 triangle, const xVec3& point, F32& distance, bool debug_draw);
#endif
        void interpolate_impulse(S32 triangle, const xVec3& point, xVec3& return_impulse) const;
        S32 get_entry_triangle(const xVec2& position);
        S32 get_triangle(const xVec3& position);
        S32 get_triangle(const xVec2& position, S32 current_triangle, S32 depth);
        bool in_triangle(S32 triangle_index, const xVec2& point);
        bool swept_circle_collide_mesh(S32 triangle, const xVec2& position, const xVec2& dpos, F32 radius,
                                       xVec2& normal, F32& min_t, xVec2& contact, U32 check_number);
        bool get_static_mesh_collision(const xVec3& position, F32 radius, static_collision_record* record,
                                       S32& collision_count, S32 triangle, U32 check_number);
        bool swept_point_to_circle(const xVec2& position, const xVec2& dpos, const xVec2& center, F32 radius,
                                   xVec2& normal, F32& min_t);
    };

    namespace track_system
    {
        extern track* current_track;
        extern S32 current_triangle;

        void setup();
        void add_track(track* new_track);
        void reset();
        bool get_impulse(const xVec3& point, xVec3& impulse);
#if IN_JUL19
        xVec3 get_cast_direction(xVec3& point, const xVec3& direction, F32 distance);
#else
        void get_cast_direction(xVec3& direction, xVec3& point, F32 distance);
#endif
        void exit();
        S32 find_and_set_track(const xVec3& point, const track* skip);
        bool verify_track(const xVec3& point);
        bool swept_sphere_to_track(xSweptSphere& sws);
        void static_sphere_track(const xSphere& sphere, xEnt* ent);

        inline bool unidirectional()
        {
            return current_track && current_track->asset && current_triangle < current_track->asset->leavable_start;
        }
    } // namespace track_system
} // namespace zDash

#endif
