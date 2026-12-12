#ifndef ZDASHCAM_H
#define ZDASHCAM_H

#include "xBase.h"
#include "xCam.h"
#include "xCamSupport.h"

struct xDynAsset;
#if IN_JUL19
struct zPlayer;
#endif

namespace x
{
    struct NURBS;
}

namespace zDash
{
    class player;

    struct camera_spline : xBase
    {
        x::NURBS* nurbs;

        static void init(xBase& data, xDynAsset& asset, size_t);
    };

    class camera : public xCam
    {
    public:
        F32 SPLINE_LOOK_AHEAD;
        F32 TARGET_OFFSET;
        F32 REST_HEIGHT;
        F32 DOWN_HEIGHT;
        F32 UP_HEIGHT;
        F32 REST_DISTANCE;
        F32 DOWN_DISTANCE;
        F32 UP_DISTANCE;
        F32 POSITION_BLEND_K;
        F32 VELOCITY_BLEND_K;
        F32 ORIENTATION_BLEND_K;
        F32 CHEAT_ORIENTATION_BLEND_K;
        F32 FLOOR_HEIGHT;
        F32 MOUNT_HEIGHT_BLEND_K;
        F32 OFFSET_MULTIPLIER;
        F32 OFFSET_BLEND_K;
        F32 PLAYER_POSITION_BLEND_K;
        F32 PLAYER_VELOCITY_BLEND_K;
        F32 BOOST_BLEND_CATCHUP_BEGIN_TIME;
        F32 BOOST_BLEND_CATCHUP_RATE;
        F32 FOV;
        F32 MOUNT_ANGLE_ADJUST;
        F32 TUNNEL_CAMERA_OFFSET;
        F32 TUNNEL_TARGET_OFFSET;
        F32 MAX_TUNNEL_BLEND_DIFF;
        F32 TUNNEL_BLEND_SPEED;
        F32 INPUT_X_BLEND_K;
        F32 INPUT_Y_BLEND_K;
        F32 MIN_INPUT_AFFECT;
        F32 MAX_INPUT_ANGLE;
#if !IN_JUL19
        F32 TARGET_TO_CAMERA_BLEND_K;
        F32 PATH_COLLIDE_BLEND_K;
        bool frozen;
#endif
        bool spline_enable;
        bool boosting;
        bool cheating;
        bool in_tunnel;
        F32 boost_time;
#if IN_JUL19
        zPlayer* owner;
#else
        player* owner;
#endif
        F32 fov_degrees;
        F32 tunnel_time;
        F32 theta;
        F32 theta_v;
        xVec3 spline_direction;
#if !IN_JUL19
        xVec3 target_position;
        F32 target_to_camera_v;
        xVec3 target_to_camera;
        xVec3 camera_position;
        xVec3 last_camera_position;
#endif
        x::NURBS* last_spline;
        F32 last_u;
        xVec3 position;
        F32 position_blend_v;
        F32 mount_height_v;
        F32 input_x;
        F32 input_y;
        F32 input_x_v;
        F32 input_y_v;
        xQuat orientation;
        F32 orientation_blend_v;
        xVec3 velocity;
        F32 velocity_blend_v;
        F32 distance;
        F32 distance_blend_v;
        F32 height;
        F32 height_blend_v;
        F32 target_height;
        F32 target_distance;
        xVec3 direction;
        xVec3 last_owner_position;
        xVec3 player_position;
        F32 player_position_v;
        xVec3 player_velocity;
        F32 player_velocity_v;
        F32 offset;
        F32 offset_blend_v;
        xVec3 mount_plane_normal;
        F32 mount_height;
#if !IN_JUL19
        F32 path_v;
        xCamSupportLOSBar losbar;
        xCamSupportPath path;
#endif

        virtual void create();
        virtual void start();
#if !IN_JUL19
        void aquire();
        void update_camera_target(F32 dt);
#endif
        void set_camera();
#if IN_JUL19
        void attach(zPlayer* new_owner);
#else
        void attach(player* new_owner);
#endif
        void start_tunnel();
        void end_tunnel();
        void update_tunnel(F32 dt);
#if !IN_JUL19
        void update_losbar(F32);
#endif
        void update_direction(F32 dt);
        void update_spline_direction(F32);
        F32 get_target_offset();
        void update_offset(F32 dt);
        void update_distance(F32);
        void update_height(F32);
        xQuat get_target_orientation();
        void update_input(F32 dt);
        void update_orientation(F32 dt);
        void start_boost();
        void end_boost();
        void update_player_position(F32 dt);
        void update_player_velocity(F32 dt);
        xVec3 get_target_position();
        xVec3 get_target_velocity(F32);
        void update_velocity(F32 dt);
        void apply_velocity(F32 dt);
        F32 get_target_mount();
        void update_mount(F32 dt);
        void update_position(F32 dt);
        void update_boost(F32 dt);
        virtual void update(xScene&, F32 dt);
#if !IN_JUL19
        void update_path(F32 dt);
#endif

        void enable_cheat() { cheating = true; }
        void disable_cheat() { cheating = false; }
        void enable_splines() { spline_enable = true; }
        void disable_splines() { spline_enable = false; }
#if !IN_JUL19
        void freeze() { frozen = true; }
#endif
    };
} // namespace zDash

#endif
