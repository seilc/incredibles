#include "xCommon.h"
#include "zNPCNavigation.h"

#include "xEvent.h"
#include "xMath.h"
#include "xMovePoint.h"
#include "xRand.h"
#include "xstransvc.h"
#include "zNPCCommon.h"

#include "decomp.h"

static xVec2 left_normal = { 0.0f, 0.0f };
static xVec2 right_normal = { 0.0f, 0.0f };

namespace zNPC
{
    jump::jump()
    {
        time = 0.0f;
        total_time = 0.0f;
    }

    jump::jump(const xVec3& source, const xVec3& target, F32 gravity, F32 height)
        : active(true), height(height), gravity(gravity), target(target), source(source)
    {
        xVec3 source_to_target = target - source;
        F32 distance = xsqrt(xsqr(source_to_target.x) + xsqr(source_to_target.z));

        F32 up_y, down_y;
        if (source.y > target.y) {
            up_y = height;
            down_y = height + (source.y - target.y);
        } else {
            up_y = height + (target.y - source.y);
            down_y = height;
        }

        time_up = xsqrt(2.0f * up_y / gravity);
        velocity = time_up * gravity;
        down_y = xsqrt(2.0f * down_y / gravity);
        speed = distance / (time_up + down_y);
        total_time = time_up + down_y;
        time = 0.0f;
    }

    bool jump::past_apex() const
    {
        return is_active() && time > time_up;
    }

    void jump::update(common*, F32 dt)
    {
        if (is_active()) {
            time += dt;
            F32 t = time / total_time;
            if (time > total_time) {
                active = false;
                time = total_time;
            }

            position = (target - source) * t + source;
            position.y = -0.5f * gravity * time * time + velocity * time + source.y;
        }
    }

    const xVec3& jump::get_position() const
    {
        return position;
    }

#if IN_JUL19
    xVec3 jump::get_direction() const
    {
        static xVec3 direction;
        direction = target - source;
        direction.y = 0.0f;
        direction.safe_normalize(xVec3::m_Null);
        return direction;
    }
#else
    void jump::get_direction(xVec3& direction) const
    {
        xVec3Sub(direction, target, source);
        direction.y = 0.0f;
        direction.safe_normalize(xVec3::m_Null);
    }
#endif

    bool jump::is_active() const
    {
        return active;
    }

    navigate::navigate(common* npc) : npc(npc)
    {
        npc->get_parameter("JumpGravity", &jump_gravity, 50.0f);
        npc->get_parameter("JumpHeight", &jump_height, 2.0f);
        reset();
    }

    void navigate::reset()
    {
        dpos_apply = true;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        spawn_point = NULL;
#endif

        if (full_mesh != NULL) {
            full_mesh->remove_circle(&my_circle);
            full_mesh = NULL;
        }

        if (npc->npc_asset->navigation_mesh_id == 0) {
            full_mesh = NULL;
            sub_mesh_index = 0;
        } else {
            U32 size;
            full_mesh = (navigation_mesh*)xSTFindAsset(npc->npc_asset->navigation_mesh_id, &size);
            sub_mesh_index = 0;
        }

        stuck = false;
        reported_stuck = false;
        last_stuck = false;
        stuck_timer = 0.4f;

        my_circle.initialize(npc);
        my_circle.center = npc->frame->mat.pos;
        my_circle.velocity = g_O3;

        if (full_mesh != NULL) {
            full_mesh->add_circle(&my_circle);
        }

        move_away = false;
        last_destination = &g_O3;
        current_jump.reset();
    }

    xVec3 navigate::pick_random_pos(const xVec3& center_pos, F32 radius) const
    {
        if (full_mesh != NULL) {
            xVec3 current_point;
            for (S32 i = 0; i < 10; i++) {
                F32 angle = 2.0f * M_PI * xurand();
                F32 rad = radius * xurand();
                current_point.x = center_pos.x + rad * icos(angle);
                current_point.y = center_pos.y;
                current_point.z = center_pos.z + rad * isin(angle);
                if (full_mesh->get_height(current_point, current_triangle)) {
                    return current_point;
                }
            }

            return full_mesh->get_closest_point(current_point);
        }

        return center_pos;
    }

#if IN_JUL19
    bool navigate::static_depenetration(navigation_mesh* mesh, S32& submesh, S32& triangle, xVec3& position, F32,
                                        circle* circle_root)
#else
    bool navigate::static_depenetration(navigation_mesh* mesh, S32& submesh, S32& triangle, xVec3& position, F32,
                                        circle* circle_root, bool& off_mesh)
#endif
    {
        static static_collision_record record[5];
        static S32 collision_count;

        xVec3 initial_position = position;
        xAsset::navigation_mesh::sub_mesh* sub_mesh = mesh->get_sub_mesh(submesh);

        if (triangle == NO_TRIANGLE) {
            triangle = sub_mesh->get_triangle(position, triangle);
            if (triangle == NO_TRIANGLE) {
                return false;
            }
        }

        collision_count = 0;
        while (collision_count < 4) {
            if (!mesh->get_static_circle_collision(circle_root, position, record, collision_count) &&
                !mesh->get_static_mesh_collision(submesh, position, my_circle.base_radius, record, collision_count,
                                                 triangle, 0)) {
                break;
            }

            swept_circle_collide(mesh, submesh, triangle, circle_root, position,
                                 record[collision_count - 1].depenetration);
            position.x += record[collision_count - 1].depenetration.x;
            position.z += record[collision_count - 1].depenetration.y;

            triangle = sub_mesh->get_triangle(position, triangle);
#if !IN_JUL19
            if (triangle == NO_TRIANGLE) {
                off_mesh = true;
                return true;
            }
#endif
        }

        bool moved = false;
        if (collision_count > 0 && (position - initial_position).length2() > xsqr(0.01f)) {
            moved = true;
        }
        return moved;
    }

    void navigate::collide(F32 dt)
    {
        if (full_mesh == NULL || current_triangle == NO_TRIANGLE || get_jump() != NULL) {
            return;
        }

        circle_root = full_mesh->get_nearby_circles(npc, npc->frame->mat.pos, my_circle.base_radius, 3.0f);

        xVec3 position = npc->frame->mat.pos;
        full_mesh->get_triangle(position, sub_mesh_index, current_triangle);

#if IN_JUL19
        static_depenetration(full_mesh, sub_mesh_index, current_triangle, position, my_circle.base_radius,
                             circle_root);
#else
        bool off_mesh = false;
        static_depenetration(full_mesh, sub_mesh_index, current_triangle, position, my_circle.base_radius,
                             circle_root, off_mesh);
#endif

        xVec2 dpos = { npc->frame->getDpos().x, npc->frame->getDpos().z };
#if IN_JUL19
        if (!xfeq0(dpos.length())) {
#else
        F32 len = dpos.length();
        if (!xfeq0(len)) {
#endif
            swept_circle_collide(full_mesh, sub_mesh_index, current_triangle, circle_root, position, dpos);
#if IN_JUL19
            if (dpos.length() / dt < 0.75f) {
#else
            if (dpos.length() / dt < 1.0f) {
#endif
                stuck = true;
            }
        }

        position.x += dpos.x;
        position.z += dpos.y;
        xVec2 position_2d = { position.x, position.z };

        xAsset::navigation_mesh::sub_mesh* sub_mesh = full_mesh->get_sub_mesh(sub_mesh_index);
        current_triangle = sub_mesh->get_triangle(position, current_triangle);
        if (current_triangle != NO_TRIANGLE) {
            position.y = sub_mesh->get_height(current_triangle, position_2d);
        }

        xVec3AddScaled(npc->frame->dpos, position, npc->frame->mat.pos, -1.0f);
        if (full_mesh->get_triangle(sub_mesh_index, npc->frame->dpos + npc->frame->mat.pos, current_triangle) ==
            NO_TRIANGLE) {
            npc->frame->setDpos() = g_O3;
        }
    }

    void navigate::apply_dpos(F32 dt)
    {
        if (full_mesh == NULL) {
            return;
        }

        xVec3 velocity = g_O3;
        if (dpos_apply) {
            if (dt > 0.0f) {
                velocity.assign(npc->frame->getDpos().x / dt, 0.0f, npc->frame->getDpos().z / dt);
            } else {
                velocity = get_circle()->velocity;
            }

            npc->frame->mat.pos += npc->frame->getDpos();
        }

        npc->frame->setDpos(g_O3);

        if (get_jump() == NULL) {
            get_circle()->set(npc->frame->mat.pos, velocity, full_mesh, current_triangle);
        }

        dpos_apply = true;
    }

    bool navigate::swept_circle_collide(navigation_mesh* nmesh, S32& submesh, S32& triangle, circle* circle_root,
                                        const xVec3& position_3d, xVec2& dpos)
    {
        xVec2 position = { position_3d.x, position_3d.z };
#if !IN_JUL19
        if (dpos.length2() < EPSILON) {
            return false;
        }
#endif

        S32 depth = 0;
        bool collision = true;
#if !IN_JUL19
        xVec2 direction = dpos;
        direction.safe_normalize(g_X2);
#endif

        while (collision && depth < 5.0f) {
            xVec2 normal;
            F32 t = 1.0f;
            depth++;

            triangle = nmesh->get_triangle(submesh, position_3d, triangle);
            if (current_triangle == NO_TRIANGLE) {
                return depth > 1;
            }

            collision = nmesh->swept_point_collide_circles(circle_root, position, dpos, normal, t);
            collision |= nmesh->swept_circle_collide_mesh(submesh, triangle, position, dpos, my_circle.base_radius,
                                                          normal, t, 0);
            if (collision) {
                position += dpos * t;
                dpos *= 1.0f - t;
#if IN_JUL19
                dpos.length();
                dpos -= normal * dpos.dot(normal);
#else
                xVec2 slide = direction * dpos.length();
                dpos = slide - normal * slide.dot(normal);
#endif
            }
        }

        if (!collision) {
            xVec3 test_position = { position.x, position_3d.y, position.y };
            if (nmesh->get_triangle(submesh, test_position, triangle) == NO_TRIANGLE) {
                position.x = position_3d.x;
                position.y = position_3d.z;
            } else {
                position += dpos;
            }
        }

        dpos.assign(position.x - position_3d.x, position.y - position_3d.z);
        return depth > 1;
    }

    jump* navigate::get_jump()
    {
        if (current_jump.is_active()) {
            return &current_jump;
        }
        return NULL;
    }

    navigation_mesh* navigate::find_mesh_for_position(const xVec3& position, S32& triangle, S32& sub_mesh_index)
    {
        navigation_mesh* current;
        S32 count = xSTAssetCountByType('NGMS');
        for (S32 i = 0; i < count; i++) {
            current = (navigation_mesh*)xSTFindAssetByType('NGMS', i, NULL);
            current->get_triangle(position, sub_mesh_index, triangle);
            if (triangle != NO_TRIANGLE) {
                return current;
            }
        }

        return NULL;
    }

    bool navigate::on_mesh()
    {
        return full_mesh != NULL;
    }

    void navigate::remove()
    {
        if (full_mesh != NULL) {
            full_mesh->remove_circle(&my_circle);
            full_mesh = NULL;
        }
    }

    bool navigate::add()
    {
        current_triangle = NO_TRIANGLE;
        full_mesh = find_mesh_for_position(npc->frame->mat.pos, current_triangle, sub_mesh_index);
        if (full_mesh == NULL) {
            return false;
        }

        circle* circle_root = full_mesh->get_nearby_circles(npc, npc->frame->mat.pos, my_circle.base_radius, 2.0f);
#if IN_JUL19
        if (static_depenetration(full_mesh, sub_mesh_index, current_triangle, npc->frame->mat.pos,
                                 my_circle.base_radius, circle_root)) {
#else
        bool off_mesh = false;
        if (static_depenetration(full_mesh, sub_mesh_index, current_triangle, npc->frame->mat.pos,
                                 my_circle.base_radius, circle_root, off_mesh)) {
#endif
            full_mesh = NULL;
            return false;
        }

        my_circle.set(npc->frame->mat.pos, g_O3, full_mesh, current_triangle);
        full_mesh->add_circle(&my_circle);
        return true;
    }

    bool navigate::pos_on_mesh(const xVec3& pos)
    {
        S32 triangle = NO_TRIANGLE;
        if (full_mesh != NULL) {
            triangle = full_mesh->get_triangle(sub_mesh_index, pos, current_triangle);
        }
        return triangle != NO_TRIANGLE;
    }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    void navigate::jump_on_spawn(xMovePoint* point)
    {
        spawn_point = NULL;

        xVec3 direction, target_position;
        xVec3Copy(&target_position, point->pos);
        setup_jump(target_position, direction);

        if (full_mesh == NULL) {
            spawn_point = point;
        }
    }

    bool navigate::wait_on_spawn_jump()
    {
        if (spawn_point == NULL) {
            return false;
        }

        jump_on_spawn(spawn_point);
        return spawn_point != NULL;
    }
#endif

    void navigate::setup_jump(xVec3& target_position, xVec3& direction)
    {
        current_triangle = NO_TRIANGLE;
        if (full_mesh != NULL) {
            current_triangle = full_mesh->get_triangle(sub_mesh_index, target_position, current_triangle);
        }

        navigation_mesh* target_mesh = full_mesh;
        if (current_triangle == NO_TRIANGLE) {
            target_mesh = find_mesh_for_position(target_position, current_triangle, sub_mesh_index);
        }

        if (target_mesh == NULL) {
            current_jump = jump(npc->frame->mat.pos, target_position, jump_gravity, jump_height);
#if IN_JUL19
            direction = current_jump.get_direction();
#else
            current_jump.get_direction(direction);
#endif
        } else {
            xVec2 target_position_2d = { target_position.x, target_position.z };
            target_position.y = target_mesh->get_height(sub_mesh_index, current_triangle, target_position_2d);
            setup_jump(target_mesh, target_position, target_position_2d, current_triangle, direction);
        }
    }

    void navigate::setup_jump(navigation_mesh* target_mesh, xVec3& target_position, xVec2& target_position_2d,
                              S32 target_triangle, xVec3& direction)
    {
        S32 target_sub_mesh_index = 0;
        target_triangle = target_mesh->get_triangle(target_sub_mesh_index, target_position, target_triangle);
        if (target_triangle == NO_TRIANGLE) {
            target_position_2d = target_mesh->get_closest_point(target_position, target_sub_mesh_index,
                                                                target_triangle);
            target_position.x = target_position_2d.x;
            target_position.y = target_mesh->get_height(target_sub_mesh_index, target_triangle, target_position_2d);
            target_position.z = target_position_2d.y;
        }

        circle* circle_root = target_mesh->get_nearby_circles(npc, target_position, my_circle.base_radius, 3.0f);
        S32 depth = 0;
#if IN_JUL19
        bool depenetrated = true;
        while (depenetrated && depth < 6) {
            depth++;
            depenetrated = static_depenetration(target_mesh, target_sub_mesh_index, target_triangle, target_position,
                                                my_circle.base_radius, circle_root);
#else
        bool depenetrated = true, off_mesh = false;
        while (depenetrated && !off_mesh && depth < 6) {
            depth++;
            depenetrated = static_depenetration(target_mesh, target_sub_mesh_index, target_triangle, target_position,
                                                my_circle.base_radius, circle_root, off_mesh);
#endif
            target_triangle = target_mesh->get_triangle(target_sub_mesh_index, target_position, target_triangle);
        }

#if IN_JUL19
        if (depth >= 6) {
#else
        if (depth >= 6 || off_mesh) {
#endif
            stuck = true;
            direction = npc->frame->mat.at;
        } else {
            target_position_2d.assign(target_position.x, target_position.z);
            target_position.assign(target_position.x,
                                   target_mesh->get_height(target_sub_mesh_index, target_triangle, target_position_2d),
                                   target_position.z);
            my_circle.center = target_position;
            full_mesh = target_mesh;
            sub_mesh_index = target_sub_mesh_index;
            current_triangle = target_triangle;
            current_jump = jump(npc->frame->mat.pos, target_position, jump_gravity, jump_height);
#if IN_JUL19
            direction = current_jump.get_direction();
#else
            current_jump.get_direction(direction);
#endif
        }
    }

    void navigate::get_direction(xVec3 destination, F32 speed, xVec3& ret_direction)
    {
        if (current_jump.is_active()) {
#if IN_JUL19
            ret_direction = current_jump.get_direction();
#else
            current_jump.get_direction(ret_direction);
#endif
            return;
        }

        if (full_mesh == NULL) {
            stuck = true;
            ret_direction = npc->frame->mat.at;
            return;
        }

        destination_off_mesh = false;
        stuck = false;

        xVec3 position = npc->frame->mat.pos;
        xVec2 position_2d = { position.x, position.z };

        current_triangle = full_mesh->get_triangle(sub_mesh_index, position, current_triangle);
        if (current_triangle == NO_TRIANGLE) {
            if (full_mesh != NULL) {
                full_mesh->remove_circle(&my_circle);
            }

            full_mesh = find_mesh_for_position(position, current_triangle, sub_mesh_index);
            if (current_triangle == NO_TRIANGLE) {
                npc->kill();
                ret_direction = xVec3::m_Null;
                return;
            }

            full_mesh->add_circle(&my_circle);
        }

        S32 destination_triangle = full_mesh->get_triangle(sub_mesh_index, destination, current_triangle);
#if IN_JUL19
        if (destination_triangle == NO_TRIANGLE) {
#else
        xAsset::navigation_mesh::sub_mesh* sub_mesh = full_mesh->get_sub_mesh(sub_mesh_index);
        if (destination_triangle == NO_TRIANGLE || (full_mesh->get_flags(sub_mesh_index, destination_triangle) & 0x3)) {
#endif
            destination_off_mesh = true;
            xVec2 new_destination = full_mesh->get_closest_point(destination, sub_mesh_index, destination_triangle);
            if (destination_triangle == NO_TRIANGLE) {
                stuck = true;
                ret_direction = npc->frame->mat.at;
                return;
            }

            destination.assign(new_destination.x,
                               full_mesh->get_height(sub_mesh_index, destination_triangle, new_destination),
                               new_destination.y);
        }

        xVec3 to_destination = position - destination;
        if (xabs(to_destination.y) < 3.0f) {
            to_destination.y = 0.0f;
        }

        if (to_destination.length2() <= xsqr(0.4f)) {
            arrived = true;
            ret_direction = npc->frame->mat.at;
            return;
        }

        arrived = false;

        F32 radius = my_circle.base_radius;
        xVec2 portal[2];
        S32 next_triangle =
            full_mesh->get_portal(sub_mesh_index, current_triangle, destination_triangle, radius, portal);
        S32 near_triangle = current_triangle;
        while (next_triangle != destination_triangle && next_triangle != NO_TRIANGLE &&
               distance(position_2d, portal[0], portal[1], NULL) < radius + 0.01f) {
            near_triangle = next_triangle;
            next_triangle = full_mesh->get_portal(sub_mesh_index, next_triangle, destination_triangle,
                                                  my_circle.base_radius, portal);
        }

        if (next_triangle == NO_TRIANGLE) {
            stuck = true;
            ret_direction = npc->frame->mat.at;
            return;
        }

        if (!current_jump.is_active() && (full_mesh->get_flags(sub_mesh_index, near_triangle) & 0x3)) {
            while (next_triangle != destination_triangle && next_triangle != NO_TRIANGLE &&
                   (full_mesh->get_flags(sub_mesh_index, next_triangle) & 0x3)) {
                next_triangle = full_mesh->get_portal(sub_mesh_index, next_triangle, destination_triangle,
                                                      my_circle.base_radius, portal);
            }

            xVec2 target_position_2d;
            full_mesh->get_closest_point_on_triangle(sub_mesh_index, next_triangle, position_2d, target_position_2d);
            xVec3 target_position = { target_position_2d.x,
                                      full_mesh->get_height(sub_mesh_index, next_triangle, target_position_2d),
                                      target_position_2d.y };
            if ((target_position.y >= position.y && (full_mesh->get_flags(sub_mesh_index, near_triangle) & 0x1)) ||
                (target_position.y <= position.y && (full_mesh->get_flags(sub_mesh_index, near_triangle) & 0x2))) {
                setup_jump(full_mesh, target_position, target_position_2d, next_triangle, ret_direction);
                return;
            }

            stuck = true;
        }

        xVec2 destination_2d = { destination.x, destination.z };
        left_normal.x = left_normal.y = right_normal.x = right_normal.y = 0.0f;
        xVec2 direction = calc_mesh_direction(current_triangle, destination_triangle, position_2d, destination_2d);
        direction = avoid_circles(position, direction, speed, destination, circle_root);
        xVec3 direction_3d = { direction.x, 0.0f, direction.y };
        ret_direction = direction_3d;
    }

    xVec2 navigate::avoid_circles(const xVec3& position, const xVec2& direction, F32 speed, const xVec3& destination,
                                  circle* circle_root)
    {
        xVec2 position_2d = { position.x, position.z };
        xVec2 left, right;
        left = direction;
        right = direction;

        bool use_right = true, use_left = true;
        for (circle* current_circle = circle_root; current_circle != NULL; current_circle = current_circle->next) {
            xVec3 circle_to_destination = destination - *current_circle->get_center();
            circle_to_destination.y = 0.0f;
            if (circle_to_destination.length() < current_circle->base_radius) {
                return direction;
            }

            if (use_left) {
                xVec2 velocity = left * speed;
                F32 time = ray_circle_intersects(position_2d, velocity, *current_circle);
                if (time > 0.0f && time < 1.0f) {
                    xVec2 right_point, left_point;
                    get_tangents(position_2d, *current_circle, left_point, right_point);
                    xVec2 new_left = left_point - position_2d;
                    new_left.safe_normalize(left);
                    xVec2 normal = { left.y, -left.x };
                    if (new_left.dot(normal) > 0.0f) {
                        left = new_left;
                    }
                }

                if (left.dot(direction) < -0.1f) {
                    use_left = false;
                }
            }

            if (use_right) {
                xVec2 velocity = right * speed;
                F32 time = ray_circle_intersects(position_2d, velocity, *current_circle);
                if (time > 0.0f && time < 1.0f) {
                    xVec2 right_point, left_point;
                    get_tangents(position_2d, *current_circle, left_point, right_point);
                    xVec2 new_right = right_point - position_2d;
                    new_right.safe_normalize(right);
                    xVec2 normal = { -right.y, right.x };
                    if (new_right.dot(normal) > 0.0f) {
                        right = new_right;
                    }
                }

                if (right.dot(direction) < -0.1f) {
                    use_right = false;
                }
            }
        }

        if (direction.dot(right) < 0.0f) {
            use_right = false;
        }

        if (direction.dot(left) < 0.0f) {
            use_left = false;
        }

        xVec2 facing = { npc->frame->mat.at.x, npc->frame->mat.at.z };
        if (!use_right && !use_left) {
            return facing;
        }

        if (use_right && right.dot(facing) > left.dot(facing)) {
            return right;
        }

        return left;
    }

    xVec2 navigate::calc_mesh_direction(S32 current_triangle, S32 destination_triangle, xVec2 source,
                                        xVec2 destination) const
    {
        xVec2 portal[2];
        S32 next_triangle;
        if (current_triangle != destination_triangle) {
            next_triangle = full_mesh->get_portal(sub_mesh_index, current_triangle, destination_triangle,
                                                  get_circle()->base_radius, portal);
        }

        if (current_triangle == destination_triangle || next_triangle == NO_TRIANGLE) {
            if (left_normal.x || left_normal.y) {
                if (destination.dot(right_normal) < source.dot(right_normal)) {
                    xVec2 direction = { right_normal.y, -right_normal.x };
                    direction.normalize();
                    return direction;
                }

                if (destination.dot(left_normal) < source.dot(left_normal)) {
                    xVec2 direction = { -left_normal.y, left_normal.x };
                    direction.normalize();
                    return direction;
                }
            }

            xVec2 direction = destination - source;
            direction.normalize();
            return direction;
        }

        if (left_normal.x || left_normal.y) {
            if (portal[0].dot(right_normal) < source.dot(right_normal)) {
                xVec2 direction = { right_normal.y, -right_normal.x };
                direction.normalize();
                return direction;
            }

            if (portal[1].dot(left_normal) < source.dot(left_normal)) {
                xVec2 direction = { -left_normal.y, left_normal.x };
                direction.normalize();
                return direction;
            }

            if (portal[1].dot(right_normal) > source.dot(right_normal)) {
                right_normal.assign(-(portal[1].y - source.y), portal[1].x - source.x);
            }

            if (portal[0].dot(left_normal) > source.dot(left_normal)) {
                left_normal.assign(portal[0].y - source.y, -(portal[0].x - source.x));
            }
        } else {
            xVec2 left_normal_instance = { portal[0].y - source.y, -(portal[0].x - source.x) };
            xVec2 right_normal_instance = { -(portal[1].y - source.y), portal[1].x - source.x };
            left_normal = left_normal_instance;
            right_normal = right_normal_instance;
        }

        return calc_mesh_direction(next_triangle, destination_triangle, source, destination);
    }

    void navigate::update_stuck(F32 dt)
    {
        stuck_timer -= dt;
        if (stuck != last_stuck) {
            stuck_timer = 0.2f;
        }

        last_stuck = stuck;
        if (stuck_timer < 0.0f) {
            reported_stuck = stuck;
            stuck_timer = 0.2f;
        }
    }

    void navigate::attach_to_mesh()
    {
        if (full_mesh != NULL) {
            current_triangle = full_mesh->get_triangle(sub_mesh_index, npc->frame->mat.pos, current_triangle);
            if (current_triangle != NO_TRIANGLE) {
                full_mesh->remove_circle(&my_circle);
                full_mesh->add_circle(&my_circle);
            }
        }

        if (current_triangle == NO_TRIANGLE) {
            if (full_mesh != NULL) {
                full_mesh->remove_circle(&my_circle);
            }

            full_mesh = find_mesh_for_position(npc->frame->mat.pos, current_triangle, sub_mesh_index);
            if (full_mesh != NULL) {
                full_mesh->add_circle(&my_circle);
            }
        }
    }

    void npc_move::setup()
    {
        if (owner->navigation_behavior == NULL) {
            owner->navigation_behavior = new (xMEMALLOC(sizeof(navigate), 0)) navigate(owner);
        }

        F32 moveAngle;
        owner->get_parameter("MinMoveAngle", &moveAngle, 60.0f);
        cos_min_move_angle = icos(DEG2RAD(moveAngle));
        move::setup();
    }

    bool npc_move::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventJumpTo:
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        {
            xVec3 jump_dir;
            xVec3 jump_pos = *((xMovePoint*)toParamWidget)->pos;
            owner->navigation_behavior->setup_jump(jump_pos, jump_dir);
        }
#else
            owner->navigation_behavior->jump_on_spawn((xMovePoint*)toParamWidget);
#endif
            return true;
        }

        return behavior::system_event(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
    }

    bool npc_move::has_mesh()
    {
        return owner->navigation_behavior != NULL && owner->navigation_behavior->has_navmesh();
    }

    void npc_move::check_movement(F32 dt)
    {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (owner->navigation_behavior->wait_on_spawn_jump()) {
            return;
        }

#endif
        if (has_mesh()) {
            const xVec3& dpos = owner->frame->getDpos();
            move_to(*owner->navigation_behavior->get_destination(), dt, owner->navigation_behavior->get_move_away(),
                    false, false);
            owner->navigation_behavior->dont_apply_dpos();
        }
    }

    void npc_move::jump_to(xVec3& destination, F32 dt, bool face_dir)
    {
        if (owner->navigation_behavior->get_jump() != NULL) {
            jump_update(dt, face_dir);
        }

        if (owner->navigation_behavior->get_jump() == NULL) {
            xVec3 diff = destination - owner->frame->mat.pos;
            diff.y = 0.0f;
            if (diff.length2() > xsqr(0.4f)) {
                xVec3 dir;
                owner->navigation_behavior->setup_jump(destination, dir);
            }
        }
    }

    void npc_move::move_to(const xVec3& destination, F32 dt, bool move_away, bool face_dir, bool change_anim_speed)
    {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (owner->navigation_behavior->wait_on_spawn_jump()) {
            return;
        }

#endif
        xVec3 desired_facing;
        owner->navigation_behavior->get_direction(destination, speed, desired_facing);
        if (face_dir) {
            turn_to_face(&desired_facing, dt);
        }

        if (owner->navigation_behavior->get_jump() != NULL) {
            jump_update(dt, true);
            return;
        }

        if (!has_mesh()) {
            return;
        }

        owner->navigation_behavior->set_destination(destination);
        owner->navigation_behavior->set_move_away(move_away);

        if (face_dir) {
            if (owner->frame->mat.at.dot(desired_facing) < cos_min_move_angle || (!move_away && have_arrived())) {
                stop();
            } else if (move_away) {
                accelerate(dt, -owner->frame->mat.at, change_anim_speed, -1.0f);
            } else {
                accelerate(dt, owner->frame->mat.at, change_anim_speed, -1.0f);
            }
        } else if (have_arrived()) {
            stop();
        } else {
            accelerate(dt, desired_facing, change_anim_speed, -1.0f);
        }
    }

    bool npc_move::physics_move(F32 dt)
    {
        xVec3 target_dpos = owner->frame->dpos;
        F32 target_length = target_dpos.length();
        owner->navigation_behavior->collide(dt);

        bool succeeded = true;
        const xVec3& actual_dpos = owner->frame->dpos;
        F32 actual_length = actual_dpos.length();
        if (actual_length < 0.95f * target_length) {
            succeeded = false;
        } else if (!xfeq0(actual_length) && !xfeq0(target_length)) {
            xVec2 target = { target_dpos.x, target_dpos.z };
            xVec2 actual = { actual_dpos.x, actual_dpos.z };
            target.normalize();
            actual.normalize();
            succeeded = target.dot(actual) > 0.95f;
        }

        owner->navigation_behavior->apply_dpos(dt);
        owner->navigation_behavior->update_stuck(dt);
        return succeeded;
    }

    void npc_move::jump_update(F32 dt, bool face_jump_dir)
    {
        if (owner == NULL) {
            return;
        }

        if (owner->navigation_behavior == NULL) {
            return;
        }

        jump* current_jump = owner->navigation_behavior->get_jump();
        if (current_jump == NULL) {
            return;
        }

#if IN_JUL19
        xVec3 dir = current_jump->get_direction();
#else
        xVec3 dir;
        current_jump->get_direction(dir);
#endif
        dir.y = 0.0f;
        if (face_jump_dir && !xfeq0(dir.x) && !xfeq0(dir.z)) {
            turn_to_face(&dir, dt);
            F32 dot = xVec3Dot(&owner->frame->mat.at, &dir);
            if (dot < icos(DEG2RAD(5.0f))) {
                return;
            }
        }

        current_jump->update(owner, dt);
        owner->frame->mat.pos = current_jump->get_position();
        if (owner->navigation_behavior->get_jump() == NULL) {
            owner->navigation_behavior->attach_to_mesh();
        }
    }

    void npc_move::move_away_from(const xVec3& point, F32 dt)
    {
        move_to(point, dt, true, true, true);
    }

    bool npc_move::is_stuck(const xVec3& destination, bool move_away) const
    {
#if IN_JUL19
        if (owner->navigation_behavior == NULL) {
            return false;
        }
#else
        if (owner->navigation_behavior == NULL || owner->navigation_behavior->get_mesh() == NULL) {
            return true;
        }
#endif

        if (move_away != owner->navigation_behavior->get_move_away()) {
            return false;
        }

        if (&destination != owner->navigation_behavior->get_destination()) {
            return false;
        }

        return owner->navigation_behavior->is_stuck();
    }

    bool npc_move::is_stuck() const
    {
        if (owner->navigation_behavior == NULL) {
            return false;
        }

        return owner->navigation_behavior->is_stuck();
    }

    bool npc_move::have_arrived() const
    {
        if (owner->navigation_behavior == NULL) {
            return false;
        }

        return owner->navigation_behavior->have_arrived();
    }

    jump* npc_move::get_jump()
    {
        if (owner->navigation_behavior == NULL) {
            return NULL;
        }

        return owner->navigation_behavior->get_jump();
    }

    bool npc_move::stopped_on_edge() const
    {
        if (owner->navigation_behavior == NULL) {
            return false;
        }

        return owner->navigation_behavior->stopped_on_edge();
    }

    xVec3 npc_move::pick_random_pos(const xVec3& center_pos, F32 radius) const
    {
        return owner->navigation_behavior->pick_random_pos(center_pos, radius);
    }

    void npc_move::step_move(const xVec3& direction, F32 distance, F32 dt)
    {
        xVec3 pos = owner->frame->mat.pos +
                    direction * (MIN(dt * MIN(move_speed, acceleration * dt + speed), distance) + 0.404f);
        move_to(pos, dt, false, false, true);
    }

    DECOMP_FORCEACTIVE("JumpMoveMinDist", "JumpMoveMaxDist")
} // namespace zNPC
