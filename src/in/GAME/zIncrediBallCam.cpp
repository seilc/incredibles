#include "xCommon.h"
#include "zIncrediBallCam.h"

#include "zGlobals.h"
#include "zIncrediBallPlayer.h"

namespace zIncrediBall
{
    void camera::create()
    {
        xCam::create();

        coord_type = XCAM_COORD_CART;
        orient_type = XCAM_ORIENT_QUAT;
        owner = NULL;
        cfg_common.priority = 1;
        cfg_common.blend_time = 1.0f;

        losbar.cfg.rail_ymin = 0.0f;
        losbar.cfg.rail_ymax = 1.0f;
#if IN_JUL19
        losbar.cfg.pivot_bar_radius = 0.5f;
#else
        losbar.cfg.pivot_bar_radius = 0.3f;
#endif
        losbar.cfg.compress_bar_radius = 0.2f;
#if IN_JUL19
        losbar.cfg.compress_ball_radius = 0.495f;
        losbar.cfg.compress_dist_min = 1.5f;
#else
        losbar.cfg.compress_ball_radius = 0.295f;
        losbar.cfg.compress_dist_min = 0.2f;
#endif

        path.create(128, 1024);
        path.cfg.min_segment_dist = 0.05f;
        path.cfg.smooth_factor = 0.9f;
        path.cfg.smooth_passes = 9;
        path.cfg.subdiv_thresh = 0.01f;
        path.refresh_config();

        CAMERA_POSITION_BLEND_K = 50.0f;
        MAX_ANGLE_DIFF = 15.0f;
        COLLIDE_SPHERE_RADIUS = 5.4f;
        COLLIDE_VELOCITY_BLEND_K = 250.0f;
        TILT_MOUNT_MULTIPLIER = 0.5f;
        TILT_VELOCITY_MULTIPLIER = 0.05f;
        TILT_BLEND_K = 4.0f;
        VELOCITY_BLEND_K = 8.0f;
        REST_HEIGHT = 2.4f;
        REST_DISTANCE = 4.6f;
        REST_TARGET_OFFSET = 1.4f;
        UP_HEIGHT = 3.5f;
        UP_DISTANCE = 5.0f;
        UP_TARGET_OFFSET = 1.2f;
        DOWN_HEIGHT = -0.2f;
        DOWN_DISTANCE = 3.7f;
        DOWN_TARGET_OFFSET = 1.0f;
        PLAYER_POSITION_BLEND_K = 5.0f;
        MOUNT_CEILING = 5.0f;
        MOUNT_FLOOR = 0.5f;
        MOUNT_GROUND_BLEND_K = 5.0f;
        MOUNT_AIR_MIN_BLEND_K = 0.0f;
        MOUNT_AIR_MAX_BLEND_K = 6.0f;
        INPUT_X_BLEND_K = 10.0f;
        INPUT_Y_BLEND_K = 10.0f;
        MAX_ROTATION_SPEED = 200.0f;
        PATH_COLLIDE_BLEND_K = 20.0f;
#if !IN_JUL19
        USER_CONTROL_BLEND_K = 10.0f;
#endif
    }

    void camera::start()
    {
        xCam::start();

#if !IN_JUL19
        frozen = false;
#endif
        player_position_v = 0.0f;
        camera_position_v = 0.0f;
        velocity_v = 0.0f;
        mount_y_v = 0.0f;
        tilt_v = 0.0f;
        input_x_v = 0.0f;
        input_y_v = 0.0f;
        path_v = 0.0f;
#if !IN_JUL19
        user_control_angle_v = 0.0f;
#endif
        height = REST_HEIGHT;
        distance = REST_DISTANCE;
        target_offset = REST_TARGET_OFFSET;
        leftover_control_angle = 0.0f;
        tilt = 0.0f;
        mount_y = owner->frame->mat.pos.y;
        velocity = g_O3;
        player_position = owner->frame->mat.pos;
        target_position = player_position;
        target_position.y += target_offset;
        camera_position = player_position - owner->frame->mat.at * distance;
        camera_position.y += height;
        coord.cart = camera_position;
        user_control_angle = 0.0f;
        set_camera(0.0f);
        losbar.reset(camera_position, player_position);
        path.reset(camera_position);
        refresh_mat();
    }

    void camera::update_mount(F32 dt)
    {
        F32 k;
        if (owner->IsFloorColliding() && owner->GetFloorNormal().y > 0.7f) {
            k = MOUNT_GROUND_BLEND_K;
        } else {
            F32 dy = owner->frame->mat.pos.y - mount_y;
            if (dy > 0.0f) {
                k = MOUNT_AIR_MIN_BLEND_K + (MOUNT_AIR_MAX_BLEND_K - MOUNT_AIR_MIN_BLEND_K) * (dy / MOUNT_CEILING);
            } else {
                k = MOUNT_AIR_MIN_BLEND_K + (MOUNT_AIR_MAX_BLEND_K - MOUNT_AIR_MIN_BLEND_K) * (-dy / MOUNT_FLOOR);
            }
        }

        xCam::spring_interp(mount_y, mount_y_v, mount_y, owner->frame->mat.pos.y, dt, k);
    }

    void camera::update_velocity(F32 dt)
    {
        F32 k = VELOCITY_BLEND_K;
        xVec3 dir = owner->frame->mat.pos - camera_position;
        F32 dist = dir.length();
        if (dist < COLLIDE_SPHERE_RADIUS) {
            k = VELOCITY_BLEND_K + COLLIDE_VELOCITY_BLEND_K * (1.0f - dist / COLLIDE_SPHERE_RADIUS);
        }

        dir /= dist;
        F32 angle = xacos(mat.at.dot(dir));
        if (angle > DEG2RAD(MAX_ANGLE_DIFF)) {
            k = MAX(k, VELOCITY_BLEND_K + COLLIDE_VELOCITY_BLEND_K * (1.0f - angle / DEG2RAD(MAX_ANGLE_DIFF)));
        }

        xCam::spring_interp(velocity, velocity_v, velocity, owner->get_velocity(), dt, k);
    }

    void camera::apply_velocity(F32 dt)
    {
        player_position += velocity * dt;
    }

    void camera::update_player_position(F32 dt)
    {
        xVec3 pos = owner->frame->mat.pos;
        xCam::spring_interp(player_position, player_position_v, player_position, pos, dt, PLAYER_POSITION_BLEND_K);
        player_position.y = mount_y;
    }

    void camera::update_tilt(F32 dt)
    {
        F32 target = TILT_MOUNT_MULTIPLIER * (owner->frame->mat.pos.y - mount_y) +
                     TILT_VELOCITY_MULTIPLIER * owner->get_velocity().y;
        xCam::spring_interp(tilt, tilt_v, tilt, target, dt, TILT_BLEND_K);
    }

    void camera::update_input(F32 dt)
    {
        F32 mag = 128.0f * analog.mag;
        F32 x = analog.dir.x * mag;
        F32 y = -analog.dir.y * mag;

        if (x > -globals.player.g.AnalogMin && x < globals.player.g.AnalogMin) {
            x = 0.0f;
        }

        if (y > -globals.player.g.AnalogMin && y < globals.player.g.AnalogMin) {
            y = 0.0f;
        }

        x /= globals.player.g.AnalogMax;
        y /= globals.player.g.AnalogMax;

        xCam::spring_interp(input_x, input_x_v, input_x, x, dt, INPUT_X_BLEND_K);
        xCam::spring_interp(input_y, input_y_v, input_y, y, dt, INPUT_Y_BLEND_K);
    }

    void camera::update_user_control(F32 dt)
    {
        if (input_y > 0.0f) {
            height = UP_HEIGHT * input_y + REST_HEIGHT * (1.0f - input_y);
            distance = UP_DISTANCE * input_y + REST_DISTANCE * (1.0f - input_y);
            target_offset = UP_TARGET_OFFSET * input_y + REST_TARGET_OFFSET * (1.0f - input_y);
        } else {
            height = DOWN_HEIGHT * -input_y + REST_HEIGHT * (1.0f + input_y);
            distance = DOWN_DISTANCE * -input_y + REST_DISTANCE * (1.0f + input_y);
            target_offset = DOWN_TARGET_OFFSET * -input_y + REST_TARGET_OFFSET * (1.0f + input_y);
        }

        if (xabs(input_x) > 0.05f) {
            user_control_angle = leftover_control_angle + DEG2RAD(MAX_ROTATION_SPEED) * dt * input_x;
            leftover_control_angle = 0.0f;
        } else {
            user_control_angle = 0.0f;
            leftover_control_angle = 0.0f;
        }

#if !IN_JUL19
        if (!globals.player.ControlOff && (globals.pad0->on & k_XPAD_L2)) {
            xVec3 player_xz = owner->frame->mat.at;
            player_xz.y = 0.0f;
            player_xz.normalize();

            xVec3 xz_direction = player_position - camera_position;
            xz_direction.y = 0.0f;
            xz_direction.normalize();

            F32 desired_control_angle = xacos(player_xz.dot(xz_direction));
            if (player_xz.dot(mat.right) < 0.0f) {
                desired_control_angle = -desired_control_angle;
            }

            xCam::spring_interp(user_control_angle, user_control_angle_v, user_control_angle, desired_control_angle,
                                dt, USER_CONTROL_BLEND_K);

            if ((user_control_angle > desired_control_angle && leftover_control_angle < 0.0f) ||
                (user_control_angle < desired_control_angle && leftover_control_angle > 0.0f)) {
                user_control_angle += leftover_control_angle;
            }

            leftover_control_angle = 0.0f;
        }
#endif
    }

    void camera::apply_user_control(xVec3& camera, const xVec3& target)
    {
        xVec3 offset = camera - target;
        xMat3x3 rot;
        xMat3x3Rot(&rot, &g_Y3, user_control_angle);
        xMat3x3RMulVec(&offset, &rot, &offset);
        camera = target + offset;
    }

    void camera::update_losbar(F32)
    {
        losbar.begin_update(target_position);
        losbar.precollide();

        losbar.stern_loc = camera_position;
        if (losbar.collide_pivot()) {
            camera_position = losbar.stern_loc;
            target_position = losbar.origin;
        }

        apply_user_control(camera_position, target_position);

        losbar.stern_loc = camera_position;
        if (losbar.collide_compress()) {
            camera_position = losbar.stern_loc;
            target_position = losbar.origin;
        }
    }

    void camera::update(xScene&, F32 dt)
    {
#if !IN_JUL19
        if (frozen) {
            return;
        }
#endif

        update_velocity(dt);
        apply_velocity(dt);
        update_input(dt);
        update_mount(dt);
        update_player_position(dt);
        update_tilt(dt);
        update_user_control(dt);
        calculate_camera(dt);
        xVec3 desired_user_direction = get_user_direction();
        update_losbar(dt);
        update_path(dt);
        set_camera(dt);
        reset_user_control(desired_user_direction);
        refresh_mat();
    }

    xVec3 camera::get_user_direction()
    {
        xVec3 dir = camera_position - target_position;
        xMat3x3 rot;
        xMat3x3Rot(&rot, &g_Y3, user_control_angle);
        xMat3x3RMulVec(&dir, &rot, &dir);
        dir.y = 0.0f;
        dir.normalize();
        return dir;
    }

    void camera::reset_user_control(const xVec3& desired_user_direction)
    {
        xVec3 dir = camera_position - target_position;
        dir.y = 0.0f;
        dir.normalize();

        if (user_control_angle < 0.0f) {
            leftover_control_angle -= xacos(dir.dot(desired_user_direction));
        } else {
            leftover_control_angle += xacos(dir.dot(desired_user_direction));
        }
    }

    void camera::calculate_camera(F32)
    {
        last_camera_position = camera_position;

        xVec3 dir = player_position - camera_position;
        dir.y = 0.0f;
        dir.normalize();

        camera_position = player_position - dir * distance;
        camera_position.y += height;
        target_position = player_position;
        target_position.y += tilt + target_offset;
    }

    void camera::set_camera(F32)
    {
        xVec3 dir = target_position - coord.cart;
        xMat3x3 look;
        xMat3x3LookAt(&look, &dir, &g_O3);
        xQuatFromMat(&orient.quat, &look);
    }

    void camera::update_path(F32 dt)
    {
        xCamCoordPolar start;
        start.origin = g_O3;
        convert(start, last_camera_position);

        xCamCoordPolar end;
        end.origin = g_O3;
        convert(end, camera_position);

        path.polar_subdivide(start, end);
        path.prune(1, path.size() - 1);
        if (path.size() > 3) {
            path.smooth(2, path.size() - 3);
        }

        if (path.size() <= 1) {
            path_v = 0.0f;
            return;
        }

        F32 end_dist;
        F32 velmag = path.total_distance();
        end_dist = velmag;
        xDampSpring(end_dist, path_v, dt, PATH_COLLIDE_BLEND_K);
        end_dist = range_limit(end_dist, 0.0f, velmag);
        velmag = -((end_dist - velmag) / dt);

        path_v = path.traverse(coord.cart, velmag, dt) * (velmag < 0.0001f ? 1.0f : path_v / velmag);
    }

    void camera::attach(player* p)
    {
        owner = p;
    }
} // namespace zIncrediBall
