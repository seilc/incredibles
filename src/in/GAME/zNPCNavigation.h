#ifndef ZNPCNAVIGATION_H
#define ZNPCNAVIGATION_H

#include "zNPCNavigationMesh.h"
#include "zNPCBehavior.h"

namespace zNPC
{
    struct common;

    struct jump
    {
        bool active;
        F32 height;
        F32 speed;
        F32 gravity;
        F32 velocity;
        F32 time;
        F32 total_time;
        F32 time_up;
        xVec3 target;
        xVec3 source;
        xVec3 position;

        jump();
        jump(const xVec3& source, const xVec3& target, F32 gravity, F32 height);

        bool past_apex() const;
        void update(common*, F32 dt);
        const xVec3& get_position() const;
#if IN_JUL19
        xVec3 get_direction() const;
#else
        void get_direction(xVec3& direction) const;
#endif
        bool is_active() const;

        void reset()
        {
            active = false;
        }
    };

    struct navigate
    {
        F32 stuck_timer;
        bool dpos_apply;
        bool reported_stuck;
        bool last_stuck;
        bool stuck;
        bool arrived;
        bool destination_off_mesh;
        navigation_mesh* full_mesh;
        S32 sub_mesh_index;
        S32 current_triangle;
        circle* circle_root;
        common* npc;
        circle my_circle;
        jump current_jump;
        F32 jump_gravity;
        F32 jump_height;
        const xVec3* last_destination;
        bool move_away;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        xMovePoint* spawn_point; // GUESSED NAME
#endif

        navigate(common* npc);

        void reset();
        xVec3 pick_random_pos(const xVec3& center_pos, F32 radius) const;
#if IN_JUL19
        bool static_depenetration(navigation_mesh* mesh, S32& submesh, S32& triangle, xVec3& position, F32,
                                  circle* circle_root);
#else
        bool static_depenetration(navigation_mesh* mesh, S32& submesh, S32& triangle, xVec3& position, F32,
                                  circle* circle_root, bool& off_mesh);
#endif
        void collide(F32 dt);
        void apply_dpos(F32 dt);
        bool swept_circle_collide(navigation_mesh* nmesh, S32& submesh, S32& triangle, circle* circle_root,
                                  const xVec3& position_3d, xVec2& dpos);
        jump* get_jump();
        navigation_mesh* find_mesh_for_position(const xVec3& position, S32& triangle, S32& sub_mesh_index);
        bool on_mesh();
        void remove();
        bool add();
        bool pos_on_mesh(const xVec3& pos);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        void jump_on_spawn(xMovePoint* point);
        bool wait_on_spawn_jump();
#endif
        void setup_jump(xVec3& target_position, xVec3& direction);
        void setup_jump(navigation_mesh* target_mesh, xVec3& target_position, xVec2& target_position_2d,
                        S32 target_triangle, xVec3& direction);
        void get_direction(xVec3 destination, F32 speed, xVec3& ret_direction);
        xVec2 avoid_circles(const xVec3& position, const xVec2& direction, F32 speed, const xVec3& destination,
                            circle* circle_root);
        xVec2 calc_mesh_direction(S32 current_triangle, S32 destination_triangle, xVec2 source,
                                  xVec2 destination) const;
        void update_stuck(F32 dt);
        void attach_to_mesh();

        circle* get_circle()
        {
            return &my_circle;
        }

        const circle* get_circle() const
        {
            return &my_circle;
        }

        bool has_navmesh() const
        {
            return full_mesh != NULL;
        }

        void dont_apply_dpos()
        {
            dpos_apply = false;
        }

        bool get_move_away()
        {
            return move_away;
        }

        const xVec3* get_destination()
        {
            return last_destination;
        }

        void set_move_away(bool away)
        {
            move_away = away;
        }

        void set_destination(const xVec3& destination)
        {
            last_destination = &destination;
        }

        bool is_stuck() const
        {
#if IN_JUL19
            return reported_stuck;
#else
            return reported_stuck || full_mesh == NULL;
#endif
        }

        S32 get_triangle()
        {
            return current_triangle;
        }

        navigation_mesh* get_mesh()
        {
            return full_mesh;
        }

        bool have_arrived() const
        {
            return arrived;
        }

        bool stopped_on_edge() const
        {
            return stuck && destination_off_mesh;
        }
    };

    struct npc_move : move
    {
        xVec3 last_destination;
        F32 cos_min_move_angle;

        virtual const char* getName() { return "npc_move"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual void setup();
        virtual void jump_to(xVec3& destination, F32 dt, bool face_dir);
        virtual void move_to(const xVec3& destination, F32 dt, bool move_away, bool face_dir,
                             bool change_anim_speed);
        virtual void move_away_from(const xVec3& point, F32 dt);
        virtual bool physics_move(F32 dt);
        virtual void jump_update(F32 dt, bool face_jump_dir);
        virtual void step_move(const xVec3& direction, F32 distance, F32 dt);
        virtual bool have_arrived() const;

        bool has_mesh();
        void check_movement(F32 dt);
        bool is_stuck(const xVec3& destination, bool move_away) const;
        bool is_stuck() const;
        jump* get_jump();
        bool stopped_on_edge() const;
        xVec3 pick_random_pos(const xVec3& center_pos, F32 radius) const;
    };

} // namespace zNPC

#endif
