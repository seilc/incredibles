#include "xCommon.h"
#include "zNPCNavigationMesh.h"

#include "zNPCCommon.h"
#include "zScene.h"
#include "xBound.h"

#include <string.h>

namespace zNPC
{
    void circle::initialize(common* npc)
    {
        entity = npc;
        npc->get_parameter("NavMeshRadius", &base_radius, 1.0f);
    }

    navigation_mesh::navigation_mesh(xAsset::navigation_mesh* mesh_asset)
    {
        asset = mesh_asset;
        circle_list = NULL;
        registered_objects = false;
    }

    bool navigation_mesh::swept_circle_collide_mesh(S32 sub_mesh_index, S32 tri_index, const xVec2& position,
                                                    const xVec2& dpos, F32 radius, xVec2& normal, F32& min_t,
                                                    U32 check_number) const
    {
        const xAsset::navigation_mesh::sub_mesh* sub_mesh = get_sub_mesh(sub_mesh_index);
        static U32 _check_number = 1;
        static U32 visited[MAX_TRIANGLES_PER_SUB_MESH];

        if (_check_number == 1) {
            memset(visited, 0, sizeof(visited));
            check_number = 0;
        }

        if (check_number == 0) {
            check_number = ++_check_number;
        }

        visited[tri_index] = check_number;

        bool collision = false;
        F32 check_radius = radius + dpos.length();

        for (S32 i = 0; i < 3; i++) {
            S32 next_triangle = sub_mesh->portal[tri_index * 3 + i];
            if (check_number == visited[next_triangle]) {
                continue;
            }

            S32 next_vertex = i < 2 ? i + 1 : 0;
            xVec3 vertex_a_3d = sub_mesh->vertices[sub_mesh->triangles[tri_index][i]];
            xVec3 vertex_b_3d = sub_mesh->vertices[sub_mesh->triangles[tri_index][next_vertex]];
            xVec2 vertex_a = { vertex_a_3d.x, vertex_a_3d.z };
            xVec2 vertex_b = { vertex_b_3d.x, vertex_b_3d.z };
            xVec2 contact;
#if IN_JUL19
            F32 d = distance(position, vertex_a, vertex_b, &contact);
#else
            F32 d = xMath2DistancePointToLine(contact, position, vertex_a, vertex_b);
#endif

            if (d < check_radius) {
                F32 r, s;
                if (!line_intersects(position, position + dpos, vertex_a, vertex_b, r, s)) {
                    continue;
                }

                S32 portal_triangle = sub_mesh->portal[tri_index * 3 + i];
                if (portal_triangle == NO_TRIANGLE || (sub_mesh->triangles[portal_triangle].flags & 0x3)) {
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
                        if (t < min_t) {
                            normal = edge_normal;
                            min_t = t;
                            collision = true;
                        }
                    }
                } else {
                    xVec2 edge_normal = { vertex_b.y - vertex_a.y, -(vertex_b.x - vertex_a.x) };
                    if (edge_normal.dot(dpos) < 0.0f || d < radius) {
                        collision |= swept_circle_collide_mesh(sub_mesh_index, next_triangle, position, dpos, radius,
                                                               normal, min_t, check_number);
                    }
                }
            }

            if (xfeq0(min_t)) {
                break;
            }
        }

        return collision;
    }

    bool navigation_mesh::point_circle_collision(const xVec3& point, const xVec3& center, F32 radius,
                                                 xVec2& depenetration)
    {
        xVec2 delta = { point.x - center.x, point.z - center.z };
        F32 distance_2 = delta.length2();

        if (distance_2 < xsqr(radius)) {
            F32 distance = xsqrt(distance_2);
            if (xfeq0(distance)) {
                depenetration.assign(0.0f, radius);
            } else {
                depenetration = delta * (radius - distance) / distance;
            }
            return true;
        }

        return false;
    }

    bool navigation_mesh::get_static_circle_collision(circle* circle_root, const xVec3& point,
                                                      static_collision_record* record, S32& collision_count)
    {
        for (circle* current_circle = circle_root; current_circle != NULL; current_circle = current_circle->next) {
            bool found_circle = false;
            for (S32 i = 0; i < collision_count; i++) {
                if (record[i].penetrated_circle == current_circle) {
                    found_circle = true;
                    break;
                }
            }

            if (found_circle) {
                continue;
            }

            if (point_circle_collision(point, current_circle->center, current_circle->radius,
                                       record[collision_count].depenetration)) {
                record[collision_count].penetrated_circle = current_circle;
                record[collision_count].penetrated_edge = 0;
                collision_count++;
                return true;
            }
        }

        return false;
    }

    bool navigation_mesh::get_static_mesh_collision(S32 sub_mesh_index, const xVec3& position, F32 radius,
                                                    static_collision_record* record, S32& collision_count,
                                                    S32 tri_index, U32 check_number)
    {
        xAsset::navigation_mesh::sub_mesh* sub_mesh = get_sub_mesh(sub_mesh_index);
        static U32 _check_number = 1;
        static U32 visited[MAX_TRIANGLES_PER_SUB_MESH];

        if (_check_number == 1) {
            memset(visited, 0, sizeof(visited));
            check_number = 0;
        }

        if (check_number == 0) {
            check_number = ++_check_number;
        }

        visited[tri_index] = check_number;

        for (S32 i = 0; i < 3; i++) {
            S32 next_vertex = i < 2 ? i + 1 : 0;
            U32 vertex_a_index = sub_mesh->triangles[tri_index][i];
            U32 vertex_b_index = sub_mesh->triangles[tri_index][next_vertex];
            xVec3 vertex_a_3d = sub_mesh->vertices[vertex_a_index];
            xVec3 vertex_b_3d = sub_mesh->vertices[vertex_b_index];
            xVec2 vertex_a = { vertex_a_3d.x, vertex_a_3d.z };
            xVec2 vertex_b = { vertex_b_3d.x, vertex_b_3d.z };
            xVec2 position_2d = { position.x, position.z };
            xVec2 contact;
#if IN_JUL19
            F32 d = distance(position_2d, vertex_a, vertex_b, &contact);
#else
            F32 d = xMath2DistancePointToLine(contact, position_2d, vertex_a, vertex_b);
#endif
            U8 portal_triangle = sub_mesh->portal[tri_index * 3 + i];

            if (d >= radius) {
                continue;
            }

            if (portal_triangle != NO_TRIANGLE && !(sub_mesh->triangles[portal_triangle].flags & 0x3)) {
                if (check_number != visited[portal_triangle] &&
                    get_static_mesh_collision(sub_mesh_index, position, radius, record, collision_count,
                                              portal_triangle, check_number)) {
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

            record[collision_count].penetrated_circle = NULL;
            record[collision_count].penetrated_edge =
                vertex_a_index < vertex_b_index ? vertex_a_index | vertex_b_index << 16
                                                : vertex_b_index | vertex_a_index << 16;
            collision_count++;
            return true;
        }

        return false;
    }

    bool navigation_mesh::swept_point_collide_circles(circle* circle_root, const xVec2& old_position,
                                                      const xVec2& old_dpos, xVec2& normal, F32& min_t) const
    {
        bool collision = false;

        for (circle* current_circle = circle_root; current_circle != NULL; current_circle = current_circle->next) {
            xVec2 dpos = old_dpos;
            xVec2 position = old_position;
            xVec2 center = { current_circle->center.x, current_circle->center.z };

            if (swept_point_to_circle(position, dpos, center, current_circle->radius, normal, min_t)) {
                collision = true;
                if (xfeq0(min_t)) {
                    break;
                }
            }
        }

        return collision;
    }

    bool navigation_mesh::swept_point_to_circle(const xVec2& position, const xVec2& dpos, const xVec2& center,
                                                F32 radius, xVec2& normal, F32& min_t) const
    {
        xVec2 P = position - center;
        F32 radius_2 = xsqr(radius);
        F32 a = dpos.dot(dpos);
        F32 b = P.dot(dpos);
        F32 c = P.dot(P);

        if (!c) {
            return false;
        }

        if (a < 0.0000001f) {
            return false;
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
        if (xsqr(b) - 4.0f * a * c < 0.0f) {
            return false;
        }

        F32 t1 = (-b + xsqrt(xsqr(b) - 4.0f * a * c)) / (2.0f * a);
        F32 t2 = (-b - xsqrt(xsqr(b) - 4.0f * a * c)) / (2.0f * a);
        F32 t = MIN(t1, t2);

        if (t < 0.0f || t > 1.0f) {
            return false;
        }

        if (t > min_t) {
            return false;
        }

        min_t = t;
        normal = P + dpos * t;
        normal.normalize();
        return true;
    }

    void navigation_mesh::get_closest_point_on_triangle(S32 sub_mesh_index, S32 triangle, const xVec2& point,
                                                        xVec2& closest_point) const
    {
        F32 closest_distance = HUGE;
        const xAsset::navigation_mesh::sub_mesh* sub_mesh = get_sub_mesh(sub_mesh_index);

        for (S32 i = 0; i < 3; i++) {
            S32 next_vertex = i < 2 ? i + 1 : 0;
            xVec3 vertex_a_3d = sub_mesh->vertices[sub_mesh->triangles[triangle][i]];
            xVec3 vertex_b_3d = sub_mesh->vertices[sub_mesh->triangles[triangle][next_vertex]];
            xVec2 vertex_a = { vertex_a_3d.x, vertex_a_3d.z };
            xVec2 vertex_b = { vertex_b_3d.x, vertex_b_3d.z };
            xVec2 test_point;
#if IN_JUL19
            F32 test_distance = distance(point, vertex_a, vertex_b, &test_point);
#else
            F32 test_distance = xMath2DistancePointToLine(test_point, point, vertex_a, vertex_b);
#endif

            if (test_distance < closest_distance) {
                closest_distance = test_distance;
                closest_point = test_point;
            }
        }
    }

    bool navigation_mesh::get_height(xVec3& point, S32 triangle) const
    {
        S32 sub_mesh_index;
        S32 tri_index = triangle;

        get_triangle(point, sub_mesh_index, tri_index);
        if (tri_index == NO_TRIANGLE) {
            return false;
        }

        point.y = get_height(sub_mesh_index, tri_index, point);
        return true;
    }

    xVec2 navigation_mesh::get_closest_point(const xVec3& point, S32& closest_sub_mesh, S32& closest_triangle) const
    {
#if IN_JUL19
        xVec2 closest_point;
        F32 smallest_distance = HUGE;
        if (!asset) {
            closest_point.x = point.x;
            closest_point.y = point.z;
            return closest_point;
        }

        for (S32 m = 0; m < asset->num_sub_meshes; m++) {
            const xAsset::navigation_mesh::sub_mesh* sub_mesh = &asset->sub_meshes[m];

            for (S32 i = 0; i < sub_mesh->num_triangles; i++) {
                for (S32 j = 0; j < 3; j++) {
                    U8 flags = sub_mesh->portal[i * 3 + j];
                    if (flags == NO_TRIANGLE) {
                        S32 next_vertex = j < 2 ? j + 1 : 0; // GUESSED NAME
                        xVec3 vertex_a = sub_mesh->vertices[sub_mesh->triangles[i][j]];
                        xVec3 vertex_b = sub_mesh->vertices[sub_mesh->triangles[i][next_vertex]];
                        xVec2 portal_point;
                        xVec2 pointXZ;
                        pointXZ.assign(point.x, point.z);
                        xVec2 vertex_aXZ;
                        vertex_aXZ.assign(vertex_a.x, vertex_a.z);
                        xVec2 vertex_bXZ;
                        vertex_bXZ.assign(vertex_b.x, vertex_b.z);
                        F32 portal_distance = distance(pointXZ, vertex_aXZ, vertex_bXZ, &portal_point);
                        F32 y_diff = point.y - sub_mesh->get_height(i, portal_point);
                        portal_distance = xsqrt(xsqr(portal_distance) + xsqr(y_diff));

                        if (smallest_distance > portal_distance) {
                            smallest_distance = portal_distance;
                            closest_point = portal_point;
                            closest_triangle = i;
                            closest_sub_mesh = m;
                        }
                    }
                }
            }
        }

        return closest_point;
#else
        if (!asset) {
            xVec2 pointXZ = { point.x, point.z };
            return pointXZ;
        }

        F32 closest_point_x, closest_point_y, smallest_distance = HUGE;
        F32 Px = point.x;
        F32 Py = point.y;
        F32 Pz = point.z;

        for (S32 m = 0; m < asset->num_sub_meshes; m++) {
            const xAsset::navigation_mesh::sub_mesh* sub_mesh = &asset->sub_meshes[m];

            for (S32 i = 0; i < sub_mesh->num_triangles; i++) {
                const U8* portal = &sub_mesh->portal[i * 3];
                const U8* b = &sub_mesh->triangles[i].a;
                const U8* a = b + 2;
                const U8* end = b + 3;

                for (; b != end; a = b, b++, portal++) {
                    S32 triangle_index = *portal;
                    if (triangle_index == NO_TRIANGLE ||
                        (triangle_index != 0 && (sub_mesh->triangles[triangle_index].flags & 0x3))) {
                        const xVec3& vertex_a = sub_mesh->vertices[*a];
                        const xVec3& vertex_b = sub_mesh->vertices[*b];
                        F32 portal_point_x, portal_point_y;

                        xMath2NearestPointOnLine(portal_point_x, portal_point_y, Px, Pz, vertex_a.x,
                                                 vertex_a.z, vertex_b.x, vertex_b.z);

                        F32 CPx = portal_point_x - Px;
                        F32 CPy = portal_point_y - Pz;
                        F32 line_dist2 = xsqr(CPx) + xsqr(CPy);
                        F32 y_diff = Py - sub_mesh->get_height(i, portal_point_x, portal_point_y);
                        F32 portal_distance = xsqr(y_diff) + line_dist2;

                        if (smallest_distance > portal_distance) {
                            smallest_distance = portal_distance;
                            closest_point_x = portal_point_x;
                            closest_point_y = portal_point_y;
                            closest_triangle = i;
                            closest_sub_mesh = m;
                        }
                    }
                }
            }
        }

        xVec2 closest_point = { closest_point_x, closest_point_y };
        return closest_point;
#endif
    }

    xVec3 navigation_mesh::get_closest_point(const xVec3& point) const
    {
        S32 closest_sub_mesh, closest_triangle;
        xVec2 pos_2d = get_closest_point(point, closest_sub_mesh, closest_triangle);
        F32 height = get_height(closest_sub_mesh, closest_triangle, point);
        xVec3 pos_3d = { pos_2d.x, height, pos_2d.y };
        return pos_3d;
    }

    void circle::set(const xVec3& pos, const xVec3& vel, navigation_mesh* mesh, S32 triangle)
    {
        if (!mesh) {
            return;
        }

        center = pos;
        velocity = vel;
        tri_index = mesh->get_triangle(sub_mesh_index, pos, triangle);
        if (tri_index >= mesh->get_num_triangles(sub_mesh_index)) {
            return;
        }
    }

    void navigation_mesh::register_entity(const U32& id)
    {
        for (circle* current_circle = circle_list; current_circle != NULL;
             current_circle = current_circle->base_next) {
            if (current_circle->entity->id == id) {
                return;
            }
        }

        xEnt* entity = (xEnt*)zSceneFindObject(id);
        if (!entity->frame) {
            return;
        }

        xCylinder cylinder;
        xBoundGetCylinder(cylinder, entity->bound);

        circle* new_circle = (circle*)xMEMALLOC(sizeof(circle), 0);
        new_circle->entity = entity;
        new_circle->set(new_circle->entity->frame->mat.pos, g_O3, this, NO_TRIANGLE);
        new_circle->base_radius = cylinder.r;
        new_circle->base_next = circle_list;
        circle_list = new_circle;
    }

    U8 navigation_mesh::get_portal(S32 sub_mesh_index, S32 source, S32 destination, F32 radius,
                                   xVec2* portal) const
    {
        const xAsset::navigation_mesh::sub_mesh* sub_mesh = &asset->sub_meshes[sub_mesh_index];

        if (source == destination) {
            return destination;
        }

        S32 a = sub_mesh->lookup_next(source, destination);
        if (a > 2) {
            a = 2;
        }

        S32 next_vertex = a < 2 ? a + 1 : 0;
        S32 next = sub_mesh->portal[source * 3 + a];
        xVec3 v1 = sub_mesh->vertices[sub_mesh->triangles[source][a]];
        xVec3 v2 = sub_mesh->vertices[sub_mesh->triangles[source][next_vertex]];
        portal[0].assign(v1.x, v1.z);
        portal[1].assign(v2.x, v2.z);

        xVec2 direction = portal[1] - portal[0];
        direction.safe_normalize(g_O2);
        portal[0] += direction * radius * sub_mesh->edge_shift[source * 3 + a] * 1.1f;

        for (S32 i = 0; i < 3; i++) {
            if (source == sub_mesh->portal[next * 3 + i]) {
                portal[1] -= direction * radius * sub_mesh->edge_shift[next * 3 + i] * 1.1f;
            }
        }

        if ((portal[1] - portal[0]).dot(direction) < 0.0f) {
            return NO_TRIANGLE;
        }

        return sub_mesh->portal[source * 3 + a];
    }

    void navigation_mesh::add_circle(circle* my_circle)
    {
        register_objects();

        for (circle* current_circle = circle_list; current_circle != NULL;
             current_circle = current_circle->base_next) {
            if (current_circle == my_circle) {
                return;
            }
        }

        my_circle->base_next = circle_list;
        circle_list = my_circle;
        my_circle->set(*my_circle->get_center(), *my_circle->get_velocity(), this, NO_TRIANGLE);
    }

    void navigation_mesh::remove_circle(circle* my_circle)
    {
        register_objects();

        circle* current_circle;
        circle* prev_circle = NULL;
        for (current_circle = circle_list; current_circle != NULL; current_circle = current_circle->base_next) {
            if (current_circle == my_circle) {
                if (prev_circle) {
                    prev_circle->base_next = my_circle->base_next;
                } else {
                    circle_list = my_circle->base_next;
                }
                my_circle->base_next = NULL;
                return;
            }
            prev_circle = current_circle;
        }
    }

    inline void navigation_mesh::register_objects()
    {
        if (registered_objects) {
            return;
        }

        registered_objects = true;
        for (S32 i = 0; i < asset->num_sub_meshes; i++) {
            for (S32 j = 0; j < asset->sub_meshes[i].num_objects; j++) {
                register_entity(asset->sub_meshes[i].objects[j]);
            }
        }
    }

    circle* navigation_mesh::get_nearby_circles(const xEnt* entity, const xVec3& position, F32 radius, F32 speed)
    {
        register_objects();

        circle* nearby_circles = NULL;
        for (circle* current_circle = circle_list; current_circle != NULL;
             current_circle = current_circle->base_next) {
            if (entity == current_circle->entity) {
                continue;
            }

            if (!xEntIsEnabled(current_circle->entity)) {
                continue;
            }

            F32 check_radius = radius + current_circle->base_radius + speed + 5.0f;
            F32 dx = xabs(current_circle->get_center()->x - position.x);
            F32 dz = xabs(current_circle->get_center()->z - position.z);

            if (dx < check_radius && dz < check_radius) {
                if (xabs(current_circle->center.y - position.y) > 5.0f) {
                    continue;
                }

                F32 circle_radius = radius + current_circle->base_radius;
                current_circle->radius = circle_radius;
                current_circle->radius_2 = xsqr(circle_radius);
                current_circle->next = nearby_circles;
                nearby_circles = current_circle;
            }
        }

        return nearby_circles;
    }

    F32 get_tangents(const xVec2& P, const circle& C, xVec2& left, xVec2& right)
    {
        xVec2 CCenterXZ = { C.get_center()->x, C.get_center()->z };
        xVec2 P_to_center = P - CCenterXZ;
        F32 length_2 = P_to_center.length2();
        F32 r_val, c_radius, c_radius_2;

        if (length_2 <= C.radius_2) {
            r_val = xsqrt(C.radius_2) - xsqrt(length_2);
            c_radius_2 = 0.9f * length_2;
            c_radius = xsqrt(c_radius_2);
        } else {
            c_radius_2 = C.radius_2;
            c_radius = C.radius;
            r_val = 0.0f;
        }

        if (length_2) {
            F32 inv_length_2 = 1.0f / length_2;
            F32 tangent_length = xsqrt(xabs(length_2 - c_radius_2));
            left.x = C.get_center()->x +
                     inv_length_2 * (c_radius * (c_radius * P_to_center.x - P_to_center.y * tangent_length));
            left.y = C.get_center()->z +
                     inv_length_2 * (c_radius * (c_radius * P_to_center.y + P_to_center.x * tangent_length));
            right.x = C.get_center()->x +
                      inv_length_2 * (c_radius * (c_radius * P_to_center.x + P_to_center.y * tangent_length));
            right.y = C.get_center()->z +
                      inv_length_2 * (c_radius * (c_radius * P_to_center.y - P_to_center.x * tangent_length));
        } else {
            left.x = 1.0f;
            left.y = 0.0f;
            right.x = -1.0f;
            right.y = 0.0f;
        }

        return r_val;
    }

    F32 ray_circle_intersects(const xVec2& A, const xVec2& V, const circle& C)
    {
        xVec2 CCenterXZ = { C.get_center()->x, C.get_center()->z };
        xVec2 CEntityFrameVelXZ = { C.get_velocity()->x, C.get_velocity()->z };
        xVec2 E = A - CCenterXZ;
        xVec2 D = V - CEntityFrameVelXZ;
        F32 b = E.dot(D);
        F32 a = D.length2();
        F32 c = E.length2() - C.radius_2;
        F32 disc = xsqr(b) - a * c;

        if (disc < 0.0f) {
            return -HUGE;
        }

        F32 root = xsqrt(disc);
        F32 first_solution = (-b - root) / a;
        if (first_solution < 0.0f) {
            F32 second_solution = (-b + root) / a;
            if (second_solution < 0.0f) {
                return -HUGE;
            }
            return second_solution;
        }

        return first_solution;
    }

    bool line_intersects(const xVec3& A, const xVec3& B, const xVec3& C, const xVec3& D, F32& r, F32& s)
    {
        F32 d = (B.x - A.x) * (D.z - C.z) - (B.z - A.z) * (D.x - C.x);
        if (xabs(d) < 0.05f) {
            return false;
        }

        r = ((A.z - C.z) * (D.x - C.x) - (A.x - C.x) * (D.z - C.z)) / d;
        s = ((A.z - C.z) * (B.x - A.x) - (A.x - C.x) * (B.z - A.z)) / d;
        return true;
    }

    bool line_intersects(const xVec2& A, const xVec2& B, const xVec2& C, const xVec2& D, F32& r, F32& s)
    {
        F32 d = (B.x - A.x) * (D.y - C.y) - (B.y - A.y) * (D.x - C.x);
        if (xabs(d) < 0.05f) {
            return false;
        }

        r = ((A.y - C.y) * (D.x - C.x) - (A.x - C.x) * (D.y - C.y)) / d;
        s = ((A.y - C.y) * (B.x - A.x) - (A.x - C.x) * (B.y - A.y)) / d;
        return true;
    }

    F32 distance(const xVec2& P, const xVec2& A, const xVec2& B, xVec2* point)
    {
        xVec2 D = B - A;

        if (D.x || D.y) {
            D.normalize();
        } else {
            if (point) {
                *point = A;
            }
            return (P - A).length();
        }

#if IN_JUL19
        F32 projected_distance = P.dot(D) - A.dot(D);
#else
        F32 projected_distance = (P - A).dot(D);
#endif
        if (projected_distance < 0.0f) {
            if (point) {
                *point = A;
            }
            return (P - A).length();
        }

        if (P.dot(D) > B.dot(D)) {
            if (point) {
                *point = B;
            }
            return (P - B).length();
        }

#if IN_JUL19
        if (point) {
            *point = A + D * projected_distance;
        }

        F32 _math = (P - A).length2() - xsqr(projected_distance);
        if (_math < 0.0f) {
            _math = 0.0f;
        }
        return xsqrt(_math);
#else
        if (!point) {
            static xVec2 our_point;
            point = &our_point;
        }

        *point = A + D * projected_distance;
        return (P - *point).length();
#endif
    }
} // namespace zNPC
