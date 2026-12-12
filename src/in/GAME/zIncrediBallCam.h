#ifndef ZINCREDIBALLCAM_H
#define ZINCREDIBALLCAM_H

#include "xCam.h"
#include "xCamSupport.h"

namespace zIncrediBall
{
    class player;

    class camera : public xCam
    {
    public:
        F32 VELOCITY_BLEND_K;
        F32 CAMERA_POSITION_BLEND_K;
        F32 PLAYER_POSITION_BLEND_K;
        F32 MOUNT_CEILING;
        F32 MOUNT_FLOOR;
        F32 MAX_ANGLE_DIFF;
        F32 MOUNT_GROUND_BLEND_K;
        F32 MOUNT_AIR_MIN_BLEND_K;
        F32 MOUNT_AIR_MAX_BLEND_K;
        F32 COLLIDE_SPHERE_RADIUS;
        F32 COLLIDE_VELOCITY_BLEND_K;
        F32 REST_HEIGHT;
        F32 REST_DISTANCE;
        F32 REST_TARGET_OFFSET;
        F32 UP_HEIGHT;
        F32 UP_DISTANCE;
        F32 UP_TARGET_OFFSET;
        F32 DOWN_HEIGHT;
        F32 DOWN_DISTANCE;
        F32 DOWN_TARGET_OFFSET;
        F32 TILT_MOUNT_MULTIPLIER;
        F32 TILT_BLEND_K;
        F32 TILT_VELOCITY_MULTIPLIER;
        F32 INPUT_X_BLEND_K;
        F32 INPUT_Y_BLEND_K;
#if !IN_JUL19
        F32 USER_CONTROL_BLEND_K;
#endif
        F32 MAX_ROTATION_SPEED;
        F32 PATH_COLLIDE_BLEND_K;
#if !IN_JUL19
        bool frozen;
#endif
        player* owner;
        xVec3 last_camera_position;
        xVec3 camera_position;
        F32 camera_position_v;
        xVec3 player_position;
        xVec3 target_position;
        F32 player_position_v;
        xVec3 velocity;
        F32 velocity_v;
        F32 mount_y;
        F32 mount_y_v;
        F32 input_x;
        F32 input_x_v;
        F32 input_y;
        F32 input_y_v;
        F32 user_control_angle;
#if !IN_JUL19
        F32 user_control_angle_v;
#endif
        F32 leftover_control_angle;
        F32 height;
        F32 distance;
        F32 target_offset;
        F32 tilt;
        F32 tilt_v;
        F32 path_v;
        xCamSupportLOSBar losbar;
        xCamSupportPath path;

        virtual void create();
        virtual void start();
        void update_mount(F32 dt);
        void update_velocity(F32 dt);
        void apply_velocity(F32 dt);
        void update_player_position(F32 dt);
        void update_tilt(F32 dt);
        void update_input(F32 dt);
        void update_user_control(F32 dt);
        void apply_user_control(xVec3& camera, const xVec3& target);
        void update_losbar(F32);
        virtual void update(xScene& scene, F32 dt);
        xVec3 get_user_direction();
        void reset_user_control(const xVec3& desired_user_direction);
        void calculate_camera(F32);
        void set_camera(F32);
        void update_path(F32 dt);
        void attach(player* p);
#if !IN_JUL19
        void freeze() { frozen = true; }
#endif
    };
} // namespace zIncrediBall

#endif
