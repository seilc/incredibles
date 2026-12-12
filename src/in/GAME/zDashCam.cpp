#include "xCommon.h"
#include "zDashCam.h"

#include "xSplineAsset.h"
#include "zDashCameraSplineAsset.h"
#include "zDashPlayer.h"
#include "zGlobals.h"

namespace zDash
{
    void camera_spline::init(xBase& data, xDynAsset& asset, size_t)
    {
        camera_spline_asset* spline_asset = (camera_spline_asset*)&asset;
        xBaseInit(&data, &asset);
        ((camera_spline&)data).nurbs = (x::NURBS*)xSTFindAsset(spline_asset->spline_id);
    }

    void camera::create()
    {
        xCam::create();

        coord_type = XCAM_COORD_CART;
        orient_type = XCAM_ORIENT_QUAT;
        cfg_common.priority = 1;
        cfg_common.blend_time = 1.0f;

#if !IN_JUL19
        losbar.cfg.rail_ymin = 0.0f;
        losbar.cfg.rail_ymax = 1.0f;
        losbar.cfg.pivot_bar_radius = 0.3f;
        losbar.cfg.compress_bar_radius = 0.2f;
        losbar.cfg.compress_ball_radius = 0.2f;
        losbar.cfg.compress_dist_min = 0.5f;

        path.create(128, 1024);
        path.cfg.min_segment_dist = 0.01f;
        path.cfg.smooth_factor = 0.9f;
        path.cfg.smooth_passes = 9;
        path.cfg.subdiv_thresh = 0.01f;
        path.refresh_config();
#endif
    }

    void camera::start()
    {
        xCam::start();
#if !IN_JUL19
        aquire();
    }

    void camera::aquire()
    {
        if (!owner || !owner->frame) {
            return;
        }
#endif

        last_u = 0.0f;
        spline_enable = true;
        cheating = false;
        last_spline = NULL;
        spline_direction = owner->frame->mat.at;
        direction = spline_direction;
        update_offset(0.0f);
        orientation = get_target_orientation();
        mount_height = get_target_mount();
        update_mount(0.0f);
        player_position = owner->frame->mat.pos;
        player_velocity = g_O3;
        velocity = g_O3;
        position = get_target_position();
        last_owner_position = owner->frame->mat.pos;
        height = REST_HEIGHT;
        distance = REST_DISTANCE;
        boost_time = 1000.0f;
        boosting = false;
        in_tunnel = false;
        theta = 0.0f;
        input_x = 0.0f;
        input_y = 0.0f;
        theta_v = 0.0f;
        orientation_blend_v = 0.0f;
        position_blend_v = 0.0f;
        velocity_blend_v = 0.0f;
        distance_blend_v = 0.0f;
        height_blend_v = 0.0f;
        mount_height_v = 0.0f;
        player_position_v = 0.0f;
        player_velocity_v = 0.0f;
        input_x_v = 0.0f;
        input_y_v = 0.0f;
#if !IN_JUL19
        target_to_camera_v = 0.0f;
        frozen = false;
        update_camera_target(0.0f);
        losbar.reset(camera_position, target_position);
        path.reset(camera_position);
#endif
        set_camera();
    }

#if IN_JUL19
    void camera::set_camera()
#else
    void camera::update_camera_target(F32 dt)
#endif
    {
        xVec3 up = { 0.0f, 1.0f, 0.0f };
        xQuat q;
        xQuatFromAxisAngle(&q, &up, -input_x * DEG2RAD(MAX_INPUT_ANGLE));
        xQuatMul(&q, &orientation, &q);

        xMat4x3 mat;
        xQuatToMat(&q, &mat);

#if IN_JUL19
        coord.cart = position - mat.at * distance +
                     mat.up * (height - TUNNEL_CAMERA_OFFSET * (1.0f - owner->frame->mat.up.y));
        xVec3 target = position + mat.right * offset; // GUESSED NAME

        xVec3 dir = target - coord.cart;
        dir.safe_normalize(mat.at);
        xMat3x3LookAt(&mat, &dir, &g_O3);
        xQuatFromMat(&orient.quat, &mat);
        refresh_mat();
#else
        camera_position = position - mat.at * distance +
                          mat.up * (height - TUNNEL_CAMERA_OFFSET * (1.0f - owner->frame->mat.up.y));
        target_position = position + mat.right * offset;

        if (dt != 0.0f) {
            xVec3 goal = camera_position - target_position;
            xCam::spring_interp(target_to_camera, target_to_camera_v, target_to_camera, goal, dt,
                                TARGET_TO_CAMERA_BLEND_K);
            camera_position = target_position + target_to_camera;
        } else {
            target_to_camera = camera_position - target_position;
        }
#endif
    }

#if !IN_JUL19
    void camera::set_camera()
    {
        xVec3 dir = target_position - camera_position;
        dir.safe_normalize(mat.at);

        xMat3x3 look;
        xMat3x3LookAt(&look, &dir, &g_O3);
        xQuatFromMat(&orient.quat, &look);
        refresh_mat();
    }
#endif

#if IN_JUL19
    void camera::attach(zPlayer* new_owner)
#else
    void camera::attach(player* new_owner)
#endif
    {
        owner = new_owner;
#if !IN_JUL19
        owner->GetParameter("PathCollideBlendK", &PATH_COLLIDE_BLEND_K, 100.0f);
        owner->GetParameter("TargetToCameraBlendK", &TARGET_TO_CAMERA_BLEND_K, 30.0f);
#endif
        owner->GetParameter("TunnelCameraOffset", &TUNNEL_CAMERA_OFFSET, 0.0f);
        // BUG: reads the camera offset's key, not the target's
        owner->GetParameter("TunnelCameraOffset", &TUNNEL_TARGET_OFFSET, 0.0f);
        owner->GetParameter("MountAngleAdjust", &MOUNT_ANGLE_ADJUST, 0.5f);
        owner->GetParameter("MountAngleAdjust", &MOUNT_ANGLE_ADJUST, 0.5f);
        owner->GetParameter("TunnelBlendSpeed", &TUNNEL_BLEND_SPEED, 2.0f);
        owner->GetParameter("BoostCatchupBeginTime", &BOOST_BLEND_CATCHUP_BEGIN_TIME, 1.5f);
        owner->GetParameter("BoostCatchupRate", &BOOST_BLEND_CATCHUP_RATE, 40.0f);
        owner->GetParameter("MaxTunnelBlendDiff", &MAX_TUNNEL_BLEND_DIFF, 1.0f);
        owner->GetParameter("SplineLookAhead", &SPLINE_LOOK_AHEAD, 50.0f);
        owner->GetParameter("MountBlendK", &MOUNT_HEIGHT_BLEND_K, 50.0f);
        owner->GetParameter("TargetOffset", &TARGET_OFFSET, 1.3f);
        owner->GetParameter("PositionBlendK", &POSITION_BLEND_K, 100.0f);
        owner->GetParameter("VelocityBlendK", &VELOCITY_BLEND_K, 100.0f);
        owner->GetParameter("OrientationBlendK", &ORIENTATION_BLEND_K, 4.0f);
        owner->GetParameter("CheatOrientationBlendK", &CHEAT_ORIENTATION_BLEND_K, 3.0f);
        owner->GetParameter("FloorHeight", &FLOOR_HEIGHT, 2.0f);
        owner->GetParameter("OffsetMultiplier", &OFFSET_MULTIPLIER, 1.0f);
        owner->GetParameter("OffsetBlendK", &OFFSET_BLEND_K, 4.0f);
        owner->GetParameter("FOV", &FOV, 82.5f);
        owner->GetParameter("PlayerPositionBlendK", &PLAYER_POSITION_BLEND_K, 5.0f);
        owner->GetParameter("PlayerVelocityBlendK", &PLAYER_VELOCITY_BLEND_K, 10.0f);
        owner->GetParameter("InputYBlendK", &INPUT_Y_BLEND_K, 5.0f);
        owner->GetParameter("InputXBlendK", &INPUT_X_BLEND_K, 6.0f);
        owner->GetParameter("MinInputAffect", &MIN_INPUT_AFFECT, 0.2f);
        owner->GetParameter("MaxInputAngle", &MAX_INPUT_ANGLE, 30.0f);
        owner->GetParameter("RestHeight", &REST_HEIGHT, 0.3f);
        owner->GetParameter("RestDistance", &REST_DISTANCE, 2.4f);
        owner->GetParameter("UpHeight", &UP_HEIGHT, -0.25f);
        owner->GetParameter("UpDistance", &UP_DISTANCE, 1.75f);
        owner->GetParameter("DownHeight", &DOWN_HEIGHT, 0.5f);
        owner->GetParameter("DownDistance", &DOWN_DISTANCE, 2.0f);
    }

    void camera::start_tunnel()
    {
        in_tunnel = true;
        tunnel_time = 0.0f;
    }

    void camera::end_tunnel()
    {
        in_tunnel = false;
        tunnel_time = 0.0f;
    }

    void camera::update_tunnel(F32 dt)
    {
        tunnel_time += dt;
    }

#if !IN_JUL19
    void camera::update_losbar(F32)
    {
        losbar.begin_update(target_position);
        losbar.precollide();

        losbar.stern_loc = camera_position;
        if (losbar.collide_pivot()) {
            camera_position = losbar.stern_loc;
            target_position = losbar.origin;
        }

        losbar.stern_loc = camera_position;
        if (losbar.collide_compress()) {
            camera_position = losbar.stern_loc;
            target_position = losbar.origin;
        }

        target_to_camera = camera_position - target_position;
    }
#endif

    void camera::update_direction(F32 dt)
    {
        direction = owner->frame->mat.at;

        F32 angle = xacos(spline_direction.dot(direction));
        if (in_tunnel) {
            xCam::spring_interp(theta, theta_v, theta, MAX(0.0f, theta - MAX_TUNNEL_BLEND_DIFF), dt,
                                tunnel_time * TUNNEL_BLEND_SPEED);
        } else {
            xCam::spring_interp(theta, theta_v, theta, MIN(angle, theta + MAX_TUNNEL_BLEND_DIFF), dt,
                                tunnel_time * TUNNEL_BLEND_SPEED);
        }

        F32 u;
        if (angle == 0.0f) {
            u = 0.0f;
        } else {
            u = theta / angle;
        }
        if (u < 0.02f) {
            direction = spline_direction;
        } else if (u < 1.0f) {
            F32 sin_theta = isin(theta);
            F32 sin_u = isin(u * theta);
            F32 sin_v = isin((1.0f - u) * theta);
            if (sin_theta < 0.001f) {
                direction = spline_direction;
            } else {
                direction = spline_direction * (sin_v / sin_theta) + direction * (sin_u / sin_theta);
            }
        }
    }

    void camera::update_spline_direction(F32)
    {
        if (!spline_enable) {
            spline_direction = owner->frame->mat.at;
            return;
        }

        F32 closest_distance = HUGE, closest_u = 0.0f;
        if (last_spline) {
            last_spline->project_point(owner->frame->mat.pos, &closest_u, &closest_distance, HUGE);
        }

        x::NURBS* closest_spline = last_spline;
        if (closest_distance > 20.0f || last_u > last_spline->end() - 1.0f || last_u < 1.0f) {
            for (S32 i = 0; i < globals.sceneCur->baseCount[eBaseTypeDashCameraSpline]; i++) {
                camera_spline* current_spline =
                    &((camera_spline*)globals.sceneCur->baseList[eBaseTypeDashCameraSpline])[i];
                if (current_spline->nurbs != last_spline) {
                    F32 distance, u;
                    current_spline->nurbs->project_point(owner->frame->mat.pos, &u, &distance, HUGE);
                    if (distance < closest_distance) {
                        closest_distance = distance;
                        closest_spline = current_spline->nurbs;
                        closest_u = u;
                    }
                }
            }
        }

        if (closest_spline) {
            spline_direction = closest_spline->evaluate(closest_u, 1);

            bool reverse = false;
#if IN_JUL19
            if (spline_direction.dot(owner->frame->mat.at) < 0.0f) {
#else
            if (spline_direction.dot(owner->get_impulse()) < 0.0f) {
#endif
                reverse = true;
                closest_u -= SPLINE_LOOK_AHEAD;
            } else {
                closest_u += SPLINE_LOOK_AHEAD;
            }

            closest_u = CLAMP(closest_u, closest_spline->start(), closest_spline->end());
            spline_direction = closest_spline->evaluate(closest_u, 1);
            spline_direction.safe_normalize(owner->frame->mat.at);
            last_spline = closest_spline;

            if (reverse) {
                spline_direction = -spline_direction;
            }
        } else {
            spline_direction = owner->frame->mat.at;
        }

        last_u = closest_u;
    }

    F32 camera::get_target_offset()
    {
        xVec3 flat = spline_direction - mat.up * spline_direction.dot(mat.up);
        flat.safe_normalize(mat.at);

        F32 target = OFFSET_MULTIPLIER * (distance * isin(xacos(mat.at.dot(flat))));
        if (flat.dot(mat.right) < 0.0f) {
            target = -target;
        }
        return target;
    }

    void camera::update_offset(F32 dt)
    {
        xCam::spring_interp(offset, offset_blend_v, offset, get_target_offset(), dt, OFFSET_BLEND_K);
    }

    void camera::update_distance(F32)
    {
        if (input_y > 0.0f) {
            distance = REST_DISTANCE * (1.0f - input_y) + UP_DISTANCE * input_y;
        } else {
            distance = REST_DISTANCE * (1.0f + input_y) + DOWN_DISTANCE * -input_y;
        }
    }

    void camera::update_height(F32)
    {
        if (input_y > 0.0f) {
            height = REST_HEIGHT * (1.0f - input_y) + UP_HEIGHT * input_y;
        } else {
            height = REST_HEIGHT * (1.0f + input_y) + DOWN_HEIGHT * -input_y;
        }
    }

    xQuat camera::get_target_orientation()
    {
        xMat3x3 mat;
        mat.at = direction;
        mat.up.assign(0.0f, 1.0f, 0.0f);
        mat.at = direction;
        mat.at.y = 0.0f;
        mat.at.safe_normalize(owner->frame->mat.at);
        mat.right = mat.up.cross(mat.at);

        xQuat q;
        xQuatFromMat(&q, &mat);
        return q;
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

    void camera::update_orientation(F32 dt)
    {
        if (cheating) {
            xCam::spring_interp(orientation, orientation_blend_v, orientation, get_target_orientation(), dt,
                                CHEAT_ORIENTATION_BLEND_K);
        } else {
            xCam::spring_interp(orientation, orientation_blend_v, orientation, get_target_orientation(), dt,
                                ORIENTATION_BLEND_K);
        }
    }

    void camera::start_boost()
    {
        boost_time = 0.0f;
        boosting = true;
    }

    void camera::end_boost()
    {
        boosting = false;
    }

    void camera::update_player_position(F32 dt)
    {
        player_position += player_velocity * dt;

        F32 blend = PLAYER_POSITION_BLEND_K +
                    BOOST_BLEND_CATCHUP_RATE * MAX(0.0f, boost_time - BOOST_BLEND_CATCHUP_BEGIN_TIME);

        xVec3 diff = player_position - owner->frame->mat.pos;
        F32 ahead = owner->frame->mat.at.dot(diff);
        player_position = owner->frame->mat.pos + owner->frame->mat.at * MIN(0.0f, ahead);

        xCam::spring_interp(player_position, player_position_v, player_position, owner->frame->mat.pos, dt,
                            MIN(1000.0f, blend));
    }

    void camera::update_player_velocity(F32 dt)
    {
        xVec3 move = owner->frame->mat.pos - last_owner_position;
        move -= mount_plane_normal * move.dot(mount_plane_normal);

        xVec3 vel = move / dt;
        last_owner_position = owner->frame->mat.pos;

        if (boosting) {
            F32 blend = PLAYER_VELOCITY_BLEND_K +
                        BOOST_BLEND_CATCHUP_RATE * MAX(0.0f, boost_time - BOOST_BLEND_CATCHUP_BEGIN_TIME);

            xVec3 diff = player_position - vel;
            player_position = vel + owner->frame->mat.at * owner->frame->mat.at.dot(diff);

            xCam::spring_interp(player_velocity, player_velocity_v, player_velocity, vel, dt, blend);
        } else {
            player_velocity = vel;
        }
    }

    xVec3 camera::get_target_position()
    {
        xVec3 target = player_position;
        target += mount_plane_normal * (mount_height - target.dot(mount_plane_normal)) * MOUNT_ANGLE_ADJUST;
        target += owner->frame->mat.up *
                  (TARGET_OFFSET - TUNNEL_TARGET_OFFSET * (1.0f - (1.0f + owner->frame->mat.up.y) / 2.0f));
        return target;
    }

    xVec3 camera::get_target_velocity(F32)
    {
        return player_velocity;
    }

    void camera::update_velocity(F32 dt)
    {
        xCam::spring_interp(velocity, velocity_blend_v, velocity, get_target_velocity(dt), dt, VELOCITY_BLEND_K);
    }

    void camera::apply_velocity(F32 dt)
    {
        position += velocity * dt;
    }

    F32 camera::get_target_mount()
    {
        mount_plane_normal.assign(0.0f, 1.0f, 0.0f);

        F32 floor = owner->GetFloorPosition()->dot(mount_plane_normal);
        return MAX(owner->frame->mat.pos.dot(mount_plane_normal) - FLOOR_HEIGHT,
                   MIN(floor, owner->frame->mat.pos.dot(mount_plane_normal)));
    }

    void camera::update_mount(F32 dt)
    {
        xCam::spring_interp(mount_height, mount_height_v, mount_height, get_target_mount(), dt, MOUNT_HEIGHT_BLEND_K);
    }

    void camera::update_position(F32 dt)
    {
        xCam::spring_interp(position, position_blend_v, position, get_target_position(), dt, POSITION_BLEND_K);
    }

    void camera::update_boost(F32 dt)
    {
        boost_time += dt;
    }

    void camera::update(xScene&, F32 dt)
    {
#if !IN_JUL19
        if (frozen) {
            return;
        }

        last_camera_position = camera_position;
#endif
        update_boost(dt);
        update_tunnel(dt);
        update_player_velocity(dt);
        update_player_position(dt);
        update_direction(dt);
        update_spline_direction(dt);
        update_input(dt);
        update_offset(dt);
        update_orientation(dt);
        update_mount(dt);
        update_velocity(dt);
        apply_velocity(dt);
        update_position(dt);
        update_height(dt);
        update_distance(dt);
#if !IN_JUL19
        update_camera_target(dt);
        update_losbar(dt);
        update_path(dt);
#endif
        set_camera();
    }

#if !IN_JUL19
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
#endif
} // namespace zDash
