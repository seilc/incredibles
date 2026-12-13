#include "xCommon.h"
#include "zDashTrack.h"

#include "xCollideSweptSphere.h"
#include "zNPCNavigationMesh.h"

#define MAX_TRIANGLES 5000 // GUESSED NAME

namespace zDash
{
#if !IN_JUL19
    static U32* visited;
#endif

    namespace track_system
    {
        track* head;
        track* current_track;
        S32 current_triangle = 0xFFFF;
        xVec3 last_impulse;

#if !IN_JUL19
        void setup()
        {
            visited = (U32*)xMEMALLOC(MAX_TRIANGLES * sizeof(U32), 0);
        }
#endif

        void add_track(track* new_track)
        {
            static bool no_tracks = true;

            if (no_tracks) {
                head = NULL;
                no_tracks = false;
                current_triangle = 0xFFFF;
                current_track = NULL;
                last_impulse.assign(1.0f, 0.0f, 0.0f);
            }

            new_track->next = head;
            head = new_track;
        }

        void reset()
        {
            current_track = NULL;
            last_impulse.assign(1.0f, 0.0f, 0.0f);
            current_triangle = 0xFFFF;
        }

        bool get_impulse(const xVec3& point, xVec3& impulse)
        {
            if (!current_track) {
                return false;
            }

            current_track->interpolate_impulse(current_triangle, point, impulse);
            impulse.y = 0.0f;
            impulse.normalize();
            last_impulse = impulse;
            return true;
        }
    } // namespace track_system

#if !IN_JUL19
    static S32 castStackDepth;
#endif

    namespace track_system
    {
#if IN_JUL19
        xVec3 get_cast_direction(xVec3& point, const xVec3& direction, F32 distance)
        {
            if (!current_track) {
                return direction;
            }

            return current_track->cast_through_track(current_triangle, point, direction, distance, false);
        }
#else
        void get_cast_direction(xVec3& direction, xVec3& point, F32 distance)
        {
            if (current_track) {
                castStackDepth = 0;
                current_track->cast_through_track(direction, current_triangle, point, distance, false);
            }
        }
#endif

        void exit()
        {
            current_track = NULL;
            head = NULL;
            current_triangle = 0xFFFF;
        }

        S32 find_and_set_track(const xVec3& point, const track* skip)
        {
            xVec2 position = { point.x, point.z };

            for (track* t = head; t; t = t->next) {
                if (t != skip) {
                    S32 triangle = t->get_entry_triangle(position);
                    if (triangle != 0xFFFF) {
                        current_track = t;
                        return triangle;
                    }
                }
            }

            return 0xFFFF;
        }

        bool verify_track(const xVec3& point)
        {
            track* last_track = current_track;
            S32 last_triangle = current_triangle;

            if (!current_track) {
                current_triangle = find_and_set_track(point, current_track);
            } else {
                current_triangle = current_track->get_triangle(point);
                if (current_triangle == 0xFFFF) {
                    current_triangle = find_and_set_track(point, current_track);
                    if (current_triangle == 0xFFFF) {
                        current_track = NULL;
                        if (last_track->has_collision(last_triangle)) {
                            return false;
                        }
                    }
                }
            }

            return true;
        }

        bool swept_sphere_to_track(xSweptSphere& sws)
        {
            if (!current_track || !current_track->has_collision(current_triangle)) {
                return false;
            }

            xVec2 triangle_position = { sws.start.x, sws.start.z };
            S32 triangle = current_track->get_triangle(triangle_position, current_triangle, 0);
            if (triangle == 0xFFFF) {
                return false;
            }

            xVec3 dir = sws.end - sws.start;
            xVec2 dpos = { dir.x, dir.z };
            dir.safe_normalize(g_O3);

            xVec2 normal;
            F32 t = sws.curdist;
            xVec2 position = { sws.start.x, sws.start.z };
            xVec2 contact;

            if (current_track->swept_circle_collide_mesh(triangle, position, dpos, sws.radius, normal, t, contact, 0)) {
                sws.curdist = t;
#if IN_JUL19
                sws.worldSpaceContact.x = contact.x;
                sws.worldSpaceContact.y = dir.y * sws.curdist + sws.start.y;
                sws.worldSpaceContact.z = contact.y;
                sws.SetContactWorldSpace();
#else
                sws.worldContact.x = contact.x;
                sws.worldContact.y = dir.y * sws.curdist + sws.start.y;
                sws.worldContact.z = contact.y;
#endif
                return true;
            }

            return false;
        }

        void static_sphere_track(const xSphere& sphere, xEnt* ent)
        {
            if (!current_track || current_triangle == 0xFFFF || !current_track->has_collision(current_triangle)) {
                return;
            }

            xVec2 triangle_position = { sphere.center.x, sphere.center.z };
            S32 triangle = current_track->get_triangle(triangle_position, current_triangle, 0);
            if (triangle == 0xFFFF) {
                return;
            }

            static static_collision_record record[10];
            static S32 collision_count;

            collision_count = 0;
            current_track->get_static_mesh_collision(sphere.center, sphere.r, record, collision_count, triangle, 0);
            ent->collis->idx += (U8)collision_count;

            for (S32 i = 0; i < collision_count; i++) {
                ent->collis->colls[ent->collis->idx - i - 1].flags = k_HIT_IT;
                // BUG: z takes depenetration.x
                ent->collis->colls[ent->collis->idx - i - 1].depen.assign(record[i].depenetration.x, 0.0f,
                                                                          record[i].depenetration.x);
                ent->collis->colls[ent->collis->idx - i - 1].dist = sphere.r - record[i].depenetration.length();
                ent->collis->colls[ent->collis->idx - i - 1].oid = record[i].penetrated_edge;
                ent->collis->colls[ent->collis->idx - i - 1].optr = NULL;
                ent->collis->colls[ent->collis->idx - i - 1].mptr = NULL;
                ent->collis->colls[ent->collis->idx - i - 1].norm = ent->collis->colls[ent->collis->idx - i - 1].depen;
                ent->collis->colls[ent->collis->idx - i - 1].norm.safe_normalize(g_O3);
            }
        }
    } // namespace track_system

    track::track(track_asset* asset)
    {
        this->asset = asset;
    }

    bool track::has_collision(S32 triangle)
    {
        return triangle < asset->leavable_start;
    }

#if IN_JUL19
    xVec3 track::cast_through_track(S32 triangle, const xVec3& point, const xVec3& direction, F32& distance,
                                    bool debug_draw)
#else
    void track::cast_through_track(xVec3& direction, S32 triangle, const xVec3& point, F32& distance, bool debug_draw)
#endif
    {
#if !IN_JUL19
        castStackDepth++;
        if (castStackDepth == 10) {
            return;
        }
#endif

        if (!has_collision(triangle)) {
#if IN_JUL19
            return direction;
#else
            castStackDepth--;
            return;
#endif
        }

        xVec3 v[3];
        v[0] = asset->vertex[asset->triangle_list[triangle][0]];
        v[1] = asset->vertex[asset->triangle_list[triangle][1]];
        v[2] = asset->vertex[asset->triangle_list[triangle][2]];

        F32 r, s;

        for (S32 i = 0; i < 3; i++) {
            S32 next_vertex = i < 2 ? i + 1 : 0;
            xVec3 edge_direction = v[next_vertex] - v[i];
            xVec3 normal = { edge_direction.z, 0.0f, -edge_direction.x };
            normal.normalize();

            if (direction.dot(normal) > 0.0f) {
                continue;
            }

            xVec3 end = point + direction * distance;
            zNPC::line_intersects(point, end, v[i], v[next_vertex], r, s);

            if (r > 0.001f && r < 1.0f && s >= -0.05f && s <= 1.05f) {
                S32 next_triangle = asset->portal[triangle * 3 + i];
                if (next_triangle == 0xFFFF) {
                    xVec3 intersection = point * (1.0f - r) + end * r;
                    xVec3 new_direction = direction - normal * direction.dot(normal);
                    new_direction.y = 0.0f;

                    F32 length = new_direction.length();
                    if (0.0f == length) {
#if IN_JUL19
                        return direction;
#else
                        castStackDepth--;
                        return;
#endif
                    }

                    new_direction /= length;
                    distance = (intersection - end).length();

#if !IN_JUL19
                    if (xfeq0(new_direction.dot(direction))) {
                        castStackDepth--;
                        return;
                    }
#endif

                    distance /= new_direction.dot(direction);
#if IN_JUL19
                    new_direction = cast_through_track(triangle, intersection, new_direction, distance, debug_draw);
#else
                    F32 cast_distance = distance;
                    cast_through_track(new_direction, triangle, intersection, distance, debug_draw);
#endif

                    new_direction = intersection + new_direction * distance - point;
                    new_direction.y = 0.0f;
                    distance = new_direction.length();

#if !IN_JUL19
                    if (xfeq0(distance)) {
                        distance = cast_distance;
                        castStackDepth--;
                        return;
                    }
#endif

                    new_direction /= distance;
#if IN_JUL19
                    return new_direction;
#else
                    direction = new_direction;
                    castStackDepth--;
                    return;
#endif
                }

#if IN_JUL19
                return cast_through_track(next_triangle, point, direction, distance, debug_draw);
#else
                cast_through_track(direction, next_triangle, point, distance, debug_draw);
#endif
            }
        }

#if IN_JUL19
        return direction;
#else
        castStackDepth--;
#endif
    }

    void track::interpolate_impulse(S32 triangle, const xVec3& point, xVec3& return_impulse) const
    {
        xVec3 p;
        xVec3 vp1 = asset->vertex[asset->triangle_list[triangle][0]];
        xVec3 vp2 = asset->vertex[asset->triangle_list[triangle][1]];
        xVec3 vp3 = asset->vertex[asset->triangle_list[triangle][2]];
        xVec2 tp1 = { asset->triangle_list[triangle].u[0], asset->triangle_list[triangle].v[0] };
        xVec2 tp2 = { asset->triangle_list[triangle].u[1], asset->triangle_list[triangle].v[1] };
        xVec2 tp3 = { asset->triangle_list[triangle].u[2], asset->triangle_list[triangle].v[2] };
        xVec3 v1 = vp2 - vp1;
        xVec3 v2 = vp3 - vp1;
        xVec3 normal = v1.cross(v2);

        if (normal.length2() < 0.1f) {
            return;
        }

        normal.normalize();
        p = point - vp1;
        p -= normal * normal.dot(p);

        xVec2 t1 = tp2 - tp1;
        xVec2 t2 = tp3 - tp1;

        F32 d11 = v1.dot(v1);
        F32 d12 = v3dot(v1., v2.);
        F32 d22 = v2.dot(v2);
        F32 det = d11 * d22 - xsqr(d12);
        if (xfeq0(det)) {
            return;
        }

        xVec2 inverse[2];
        inverse[0].x = d22 / det;
        inverse[0].y = -d12 / det;
        inverse[1].x = -d12 / det;
        inverse[1].y = d11 / det;

        xVec2 pre_mult = { p.dot(v1), p.dot(v2) };
        xVec2 impulse = { inverse[0].dot(pre_mult), inverse[1].dot(pre_mult) };
        impulse.assign(impulse.x * t1.x + impulse.y * t2.x, impulse.x * t1.y + impulse.y * t2.y);
        impulse.y += 0.01f;

        det = t1.x * t2.y - t2.x * t1.y;
        if (xfeq0(det)) {
            return;
        }

        impulse.assign((t2.y * impulse.x - t2.x * impulse.y) / det, (-t1.y * impulse.x + t1.x * impulse.y) / det);
        return_impulse.assign(impulse.x * v1.x + impulse.y * v2.x, impulse.x * v1.y + impulse.y * v2.y,
                              impulse.x * v1.z + impulse.y * v2.z);
        return_impulse -= p;
        return_impulse.normalize();
    }

    S32 track::get_entry_triangle(const xVec2& position)
    {
        for (S32 i = asset->landable_start; i < asset->num_triangles; i++) {
            if (in_triangle(i, position)) {
                last_triangle = i;
                last_position = position;
                return i;
            }
        }

        return 0xFFFF;
    }

    S32 track::get_triangle(const xVec3& position)
    {
        xVec2 position_2d = { position.x, position.z };
        S32 triangle = get_triangle(position_2d, last_triangle, 0);
        if (triangle != 0xFFFF) {
            last_triangle = triangle;
        }
        return triangle;
    }

    S32 track::get_triangle(const xVec2& position, S32 current_triangle, S32 depth)
    {
        if (depth > 10) {
            return 0xFFFF;
        }

        if (in_triangle(current_triangle, position)) {
            return current_triangle;
        }

        xVec2 v[3];
        for (S32 i = 0; i < 3; i++) {
            xVec3 temp;
            temp = asset->vertex[asset->triangle_list[current_triangle][i]];
            v[i].assign(temp.x, temp.z);
        }

        F32 distance[3];
        for (S32 i = 0; i < 3; i++) {
            distance[i] = zNPC::distance(position, v[i], v[i < 2 ? i + 1 : 0], NULL);
        }

        S32 order[3] = { 0, 1, 2 };
        for (S32 i = 0; i < 3; i++) {
            for (S32 j = i + 1; j < 3; j++) {
                if (distance[i] > distance[j]) {
                    F32 temp_float = distance[i];
                    S32 temp_int = order[i];
                    distance[i] = distance[j];
                    order[i] = order[j];
                    distance[j] = temp_float;
                    order[j] = temp_int;
                }
            }
        }

        for (S32 i = 0; i < 3; i++) {
            S32 test_triangle = asset->portal[current_triangle * 3 + order[i]];
            if (test_triangle != 0xFFFF) {
                test_triangle = get_triangle(position, test_triangle, depth + 1);
            }
            if (test_triangle != 0xFFFF) {
                return test_triangle;
            }
        }

        return 0xFFFF;
    }

    bool track::in_triangle(S32 triangle_index, const xVec2& point)
    {
        xVec3 v[3];
        v[0] = asset->vertex[asset->triangle_list[triangle_index][0]];
        v[1] = asset->vertex[asset->triangle_list[triangle_index][1]];
        v[2] = asset->vertex[asset->triangle_list[triangle_index][2]];

        bool c = false;
        for (S32 i = 0, j = 2; i < 3; j = i++) {
            if (((v[i].z <= point.y && point.y < v[j].z) || (v[j].z <= point.y && point.y < v[i].z)) &&
                point.x < (v[j].x - v[i].x) * (point.y - v[i].z) / (v[j].z - v[i].z) + v[i].x) {
                c = !c;
            }
        }

        return c;
    }

    bool track::swept_circle_collide_mesh(S32 triangle, const xVec2& position, const xVec2& dpos, F32 radius,
                                          xVec2& normal, F32& min_t, xVec2& contact, U32 check_number)
    {
        static U32 _check_number = 1;
#if IN_JUL19
        static U32 visited[MAX_TRIANGLES];
#endif

        if (_check_number == 1) {
            memset(visited, 0, MAX_TRIANGLES * sizeof(U32));
            check_number = 0;
        }

        if (check_number == 0) {
            check_number = ++_check_number;
        }

        visited[triangle] = check_number;

        bool collision = false;

#if IN_JUL19
        F32 check_radius = dpos.length() + radius;
#else
        F32 dpos_length = dpos.length();
        if (dpos_length < 0.0001f) {
            return false;
        }

        F32 check_radius = dpos_length + radius;
        xVec2 direction = dpos / dpos_length;
#endif

        for (S32 i = 0; i < 3; i++) {
            S32 next_triangle = asset->portal[triangle * 3 + i];
            if (check_number == visited[next_triangle]) {
                continue;
            }

            S32 next_vertex = i < 2 ? i + 1 : 0;
            xVec3 vertex_a_3d = asset->vertex[asset->triangle_list[triangle][i]];
            xVec3 vertex_b_3d = asset->vertex[asset->triangle_list[triangle][next_vertex]];
            xVec2 vertex_a = { vertex_a_3d.x, vertex_a_3d.z };
            xVec2 vertex_b = { vertex_b_3d.x, vertex_b_3d.z };
            xVec2 c;
            F32 d = zNPC::distance(position, vertex_a, vertex_b, &c);

            if (d < check_radius) {
                F32 r, s;
                if (!zNPC::line_intersects(position, position + dpos, vertex_a, vertex_b, r, s)) {
                    continue;
                }

                if ((S32)asset->portal[triangle * 3 + i] == 0xFFFF) {
                    xVec2 edge_direction = { vertex_b.x - vertex_a.x, vertex_b.y - vertex_a.y };
                    edge_direction.normalize();
                    xVec2 edge_normal = { edge_direction.y, -edge_direction.x };

                    F32 speed = edge_normal.dot(dpos);
                    if (speed > 0.0f) {
                        continue;
                    }

                    if (xfeq0(speed)) {
                        continue;
                    }

                    xVec2 position_to_vertex_a = vertex_a - position;
                    xVec2 position_to_vertex_b = vertex_b - position;

                    if (position_to_vertex_a.dot(edge_direction) > 0.0f) {
                        collision |= swept_point_to_circle(position, dpos, vertex_a, radius, normal, min_t);
                    } else if (position_to_vertex_b.dot(edge_direction) < 0.0f) {
                        collision |= swept_point_to_circle(position, dpos, vertex_b, radius, normal, min_t);
                    } else {
                        F32 t = MAX(0.0f, d - radius) / -speed;
#if IN_JUL19
                        t *= dpos.length();
#else
                        t *= dpos_length;
#endif
                        if (t < min_t) {
#if !IN_JUL19
                            xVec2 hit = position + direction * t;
#endif
                            normal = edge_normal;
#if !IN_JUL19
                            contact = hit - normal;
#endif
                            min_t = t;
#if IN_JUL19
                            contact = c;
#endif
                            collision = true;
                        }
                    }
                } else {
                    xVec2 edge_normal = { vertex_b.y - vertex_a.y, -(vertex_b.x - vertex_a.x) };
                    if (edge_normal.dot(dpos) < 0.0f || d < radius) {
                        collision |= swept_circle_collide_mesh(next_triangle, position, dpos, radius, normal, min_t,
                                                               contact, check_number);
                    }
                }
            }

            if (xfeq0(min_t)) {
                break;
            }
        }

        return collision;
    }

    bool track::get_static_mesh_collision(const xVec3& position, F32 radius, static_collision_record* record,
                                          S32& collision_count, S32 triangle, U32 check_number)
    {
        static U32 _check_number = 1;
#if IN_JUL19
        static U32 visited[MAX_TRIANGLES];
#endif

        if (_check_number == 1) {
            memset(visited, 0, MAX_TRIANGLES * sizeof(U32));
            check_number = 0;
        }

        if (check_number == 0) {
            check_number = ++_check_number;
        }

        visited[triangle] = check_number;

        for (S32 i = 0; i < 3; i++) {
            S32 next_vertex = i < 2 ? i + 1 : 0;
            U32 vertex_a_index = asset->triangle_list[triangle][i];
            U32 vertex_b_index = asset->triangle_list[triangle][next_vertex];
            xVec3 vertex_a_3d = asset->vertex[vertex_a_index];
            xVec3 vertex_b_3d = asset->vertex[vertex_b_index];
            xVec2 vertex_a = { vertex_a_3d.x, vertex_a_3d.z };
            xVec2 vertex_b = { vertex_b_3d.x, vertex_b_3d.z };
            xVec2 position_2d = { position.x, position.z };
            xVec2 contact;
            F32 d = zNPC::distance(position_2d, vertex_a, vertex_b, &contact);
            U16 portal_triangle = asset->portal[triangle * 3 + i];

            if (d >= radius - 0.01f) {
                continue;
            }

            if (portal_triangle != 0xFFFF) {
                if (check_number != visited[portal_triangle] &&
                    get_static_mesh_collision(position, radius, record, collision_count, portal_triangle,
                                              check_number)) {
                    return true;
                }
                continue;
            }

            bool found_edge = false;
            for (S32 j = 0; j < collision_count; j++) {
                U32 edge = vertex_a_index < vertex_b_index ? vertex_a_index | vertex_b_index << 16
                                                           : vertex_b_index | vertex_a_index << 16;
                if (record[j].penetrated_edge == edge) {
                    found_edge = true;
                    break;
                }
            }

            if (found_edge) {
                continue;
            }

            xVec2 edge_to_position = { position.x - contact.x, position.z - contact.y };
            xVec2 edge_direction = { vertex_b.x - vertex_a.x, vertex_b.y - vertex_a.y };
            edge_direction.normalize();
            xVec2 edge_normal = { edge_direction.y, -edge_direction.x };

            if (xfeq0(d)) {
                record[collision_count].depenetration = edge_normal * (radius - d);
            } else {
                record[collision_count].depenetration = edge_to_position / d * (radius - d);
            }

            record[collision_count].penetrated_edge =
                vertex_a_index < vertex_b_index ? vertex_a_index | vertex_b_index << 16
                                                : vertex_b_index | vertex_a_index << 16;
            collision_count++;
            return true;
        }

        return false;
    }

    bool track::swept_point_to_circle(const xVec2& position, const xVec2& dpos, const xVec2& center, F32 radius,
                                      xVec2& normal, F32& min_t)
    {
        xVec2 P = position - center;
        F32 radius_2 = xsqr(radius);
        F32 a = dpos.dot(dpos);
        F32 b = P.dot(dpos);
        F32 c = P.dot(P);

        if (!c) {
            return false;
        }

        if (a < xsqr(0.01f)) {
            min_t = 0.0f;
            normal = P;
            xVec2 safety = { 1.0f, 0.0f };
            normal.safe_normalize(safety);
            return true;
        }

        if (xabs(xsqr(b) / (c * dpos.length2())) < 0.001f) {
            return false;
        }

        if (c < radius_2) {
            if (b < 0.0f) {
                min_t = 0.0f;
                normal = P;
                normal.normalize();
                return true;
            }
            return false;
        }

        b *= 2.0f;
        c -= radius_2;
        F32 disc = xsqr(b) - 4.0f * a * c;
        if (disc < 0.0f) {
            return false;
        }

        F32 t = (-b + xsqrt(disc)) / (2.0f * a);
        if (t < 0.0f || t > 1.0f) {
            return false;
        }

        t *= dpos.length();
        if (t > min_t) {
            return false;
        }

        min_t = t;
        normal = P + dpos * t;
        normal.normalize();
        return true;
    }
} // namespace zDash
