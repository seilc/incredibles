#include "xCommon.h"
#include "zCamPlayer.h"

#include "xEnt.h"
#include "xEntDrive.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xRand.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"

#include <string.h>

namespace {
    namespace tweak {
        xTWEAKABLE F32 pivot_height = 1.0f;
        xTWEAKABLE F32 rest_dist_accel = 1.0f;
        xTWEAKABLE F32 rest_dist_max_vel = 2.0f;
        xTWEAKABLE F32 rest_phi_accel = DEG2RAD(100);
        xTWEAKABLE F32 rest_phi_max_vel = DEG2RAD(100);
        xTWEAKABLE F32 pitch_offset = DEG2RAD(10);
        xTWEAKABLE F32 look_offset_min = -2.0f;
        xTWEAKABLE F32 look_offset_max = 0.9f;
        xTWEAKABLE F32 pitch_clamp_min = DEG2RAD(-50);
        xTWEAKABLE F32 pitch_clamp_max = DEG2RAD(10);

        namespace target {
            xTWEAKABLE F32 max_vel_y = 24.0f;
            xTWEAKABLE F32 max_vel_xz = 8.0f;
        } // namespace target

        namespace mount {
            xTWEAKABLE F32 min_offset = -3.0f;
            xTWEAKABLE F32 max_offset = 0.5f;
        } // namespace mount

        namespace zone_above {
            xTWEAKABLE F32 phi = DEG2RAD(60);
            xTWEAKABLE F32 pitch_offset = DEG2RAD(-15);
        } // namespace zone_above

        namespace zone_below {
            xTWEAKABLE F32 phi = DEG2RAD(-30);
            xTWEAKABLE F32 pitch_offset = DEG2RAD(15);
        } // namespace zone_below

        namespace zone_rest {
            xTWEAKABLE F32 phi = DEG2RAD(15);
            xTWEAKABLE F32 pitch_offset = 0.0f;
            xTWEAKABLE F32 dist = 5.0f;
        } // namespace zone_rest

        namespace input {
            xTWEAKABLE F32 x_accel = 42.0f * M_PI;
            xTWEAKABLE F32 x_vel = 11.0f * M_PI;
        } // namespace input

        namespace aggression {
            xTWEAKABLE F32 dist_start = 1.5f;
            xTWEAKABLE F32 dist_stop = 2.5f;
            xTWEAKABLE F32 delay_start = 0.0f;
            xTWEAKABLE F32 theta_vel = M_PI;
        } // namespace aggression

        namespace blend_speed {
            xTWEAKABLE F32 rest_phi = 5.0f;
            xTWEAKABLE F32 rest_dist = 10.0f;
            xTWEAKABLE F32 look_xz = 10.0f;
            xTWEAKABLE F32 input_theta = 10.0f;
            xTWEAKABLE F32 input_phi = 10.0f;
            xTWEAKABLE F32 input_pitch_offset = 3.0f;
            xTWEAKABLE F32 collide_dist = 15.0f;
            xTWEAKABLE F32 target_y = 20.0f;
            xTWEAKABLE F32 target_xz = 40.0f;
            xTWEAKABLE F32 pitch_rest = 15.0f;
            xTWEAKABLE F32 pitch_clamp = 5.0f;
            xTWEAKABLE F32 mount = 10.0f;
            xTWEAKABLE F32 lazy_yaw_offset = 5.0f;
            xTWEAKABLE F32 lazy_pitch_offset = 5.0f;
        } // namespace blend_speed
    } // namespace tweak

    void bound_sphere_xz(F32& Ax, F32& Az, F32& Bx, F32& Bz, F32 Cx, F32 Cz, F32 r, F32 Vx, F32 Vz, F32 d)
    {
        F32 rd = r / d;
        F32 w1 = rd * xsqrt(xsqr(d) - xsqr(r)), w2 = r * rd;
        F32 w1x = w1 * Vx, w1z = w1 * Vz;
        F32 w2x = w2 * Vx, w2z = w2 * Vz;
        Ax = Cx + w1z + w2x;
        Az = Cz - w1x + w2z;
        Bx = Cx - w1z + w2x;
        Bz = Cz + w1x + w2z;
    }
} // namespace

void zCamPlayer::create()
{
    xCam::create();
    flags |= 0x2;
    coord_type = XCAM_COORD_CART;
    orient_type = XCAM_ORIENT_QUAT;

    cfg_common.priority = 0;
    cfg_common.blend_time = 1.0f;

    path.create(128, 1024);
    path.cfg.min_segment_dist = 0.05f;
    path.cfg.smooth_factor = 0.9f;
    path.cfg.smooth_passes = 9;
    path.cfg.subdiv_thresh = 0.01f;
    path.refresh_config();

    losbar.cfg.rail_ymin = 0.0f;
    losbar.cfg.rail_ymax = 1.6f;
    losbar.cfg.pivot_bar_radius = 0.5f;
    losbar.cfg.compress_bar_radius = 0.2f;
    losbar.cfg.compress_ball_radius = 0.495f;
    losbar.cfg.compress_dist_min = 1.0f;

    debug_init();
}

void zCamPlayer::start()
{
    xCam::start();
    was_colliding = true;
    if (flags & 0x40000)
        snap_reset(snap_mat);
    else
        reset();
}

void zCamPlayer::update(xScene&, F32 dt)
{
    last_basis = basis;
    last_mount_offset = mount_offset;
    last_result = result;
    update_target(dt);
    update_mount(dt);
    update_drift(dt);
    update_input(dt);
    update_zone(dt);
    update_restoration(dt);
    update_dist_restoration(dt);
    precollide();
    collide_pivot();
    update_input_theta(dt);
    update_aggression(dt);
    collide_compress();
#if !IN_JUL19
    if (first_frame) {
        last_basis = basis;
    }
#endif
    update_path(dt);
    update_result(dt);
    update_pitch(dt);
    apply_basis();
#if !IN_JUL19
    first_frame = false;
#endif
    debug_update(dt);
}

F32 zCamPlayer::get_rest_dist_default() const
{
    return tweak::zone_rest::dist;
}

void zCamPlayer::get_rest_default(rest_config& cfg) const
{
    cfg.dist = tweak::zone_rest::dist;
    cfg.input_center_phi = tweak::zone_rest::phi;
    cfg.yaw_offset = 0.0f;
    cfg.pitch_offset = 0.0f;
}

void zCamPlayer::set_rest(const rest_config& cfg, bool lazy, F32 blend_time)
{
    if (lazy) {
        zone.vel.dist = 0.0f;
        zone.start.dist = zone.cur.dist;
        zone.start.input_center_phi = zone.cur.input_center_phi;
        zone.start.yaw_offset = zone.cur.yaw_offset;
        zone.start.pitch_offset = zone.cur.pitch_offset;
    } else if (blend_time <= 0.0f) {
        zone.vel.dist = 0.0f;
        rest_dist += cfg.dist - zone.cur.dist;
        zone.start.dist = cfg.dist;
        zone.start.input_center_phi = cfg.input_center_phi;
        zone.start.yaw_offset = cfg.yaw_offset;
        zone.start.pitch_offset = cfg.pitch_offset;
    } else {
        zone.vel.dist = (cfg.dist - zone.cur.dist) / blend_time;
    }

    zone.end.dist = cfg.dist;
    zone.end.input_center_phi = cfg.input_center_phi;
    zone.end.yaw_offset = cfg.yaw_offset;
    zone.end.pitch_offset = cfg.pitch_offset;
}

void zCamPlayer::set_rest_dist(F32 dist, bool lazy, F32 blend_time)
{
    if (lazy) {
        zone.dist_vel = 0.0f;
        zone.dist_goal = dist;
    } else if (blend_time <= 0.0f) {
        zone.dist_vel = 0.0f;
        rest_dist += dist - zone.dist;
        zone.dist = zone.dist_goal = dist;
    } else {
        zone.dist_goal = dist;
        zone.dist_vel = (zone.dist_goal - zone.dist) / blend_time;
    }
}

void zCamPlayer::set_pitch_offset(F32 pitch_offset, F32 blend_speed)
{
    zone.pitch_offset_goal = pitch_offset;
    zone.pitch_offset_speed = blend_speed;
}

void zCamPlayer::snap_to(const xMat4x3& mat)
{
    if (started()) {
        snap_reset(mat);
    } else {
        snap_mat = mat;
        flags |= 0x40000;
    }
}

void zCamPlayer::set_secondary_target(const xEnt& ent, F32 radius, F32 margin_angle)
{
    flags |= 0x20000;
    secondary.ent = &ent;
    secondary.radius = radius;
    secondary.margin_angle = margin_angle;
}

void zCamPlayer::set_secondary_target(const xVec3& center, F32 radius, F32 margin_angle)
{
    flags |= 0x20000;
    secondary.ent = NULL;
    secondary.center = center;
    secondary.radius = radius;
    secondary.margin_angle = margin_angle;
}

void zCamPlayer::snap_reset(const xMat4x3& mat)
{
    reset_zone();
    rest_config restore_cfg = zone.end;

    reset_target();
    xVec3 mount_origin = { target_goal.loc.x, target_goal.loc.y + tweak::pivot_height, target_goal.loc.z };
    F32 start_theta, start_phi, start_dist;
    cart_to_polar(mat.pos, mount_origin, start_theta, start_phi, start_dist);
    xVec3 start_euler;
    xMat3x3GetEuler(&mat, &start_euler);
    F32 start_yaw_offset = xrmod(start_euler.x - start_theta) - M_PI;
    F32 start_pitch_offset = start_euler.y - (start_phi + tweak::zone_rest::pitch_offset);

    set_start_theta(start_theta);
    set_start_dist(start_dist);
    set_start_phi(start_phi);
    set_start_pitch_offset(start_pitch_offset);
    set_start_yaw_offset(start_yaw_offset);

    this->mat = mat;
    reset();

    set_rest(restore_cfg, true, 0.0f);

    flags &= ~0x40000;
}

void zCamPlayer::reset()
{
    memset(&blend_vel, 0, sizeof(blend_vel));
    reset_zone();
    reset_target();
    reset_mount();
    reset_input();
    reset_aggression();
    reset_basis();
    reset_drift();
    xVec3 origin = { basis.origin.x, basis.origin.y + tweak::pivot_height, basis.origin.z };
    losbar.reset(origin, basis.loc);
    path.reset(basis.loc);
    reset_pitch();

    start_zone.which = 0;
#if !IN_JUL19
    first_frame = true;
#endif
}

void zCamPlayer::reset_zone()
{
    zone.end.dist = (start_zone.which & 0x2) ? start_zone.dist : tweak::zone_rest::dist;

    zone.end.input_center_phi = (start_zone.which & 0x1) ? start_zone.phi : tweak::zone_rest::phi;

    zone.end.yaw_offset = (start_zone.which & 0x10) ? start_zone.yaw_offset : 0.0f;

    zone.end.pitch_offset = (start_zone.which & 0x8) ? start_zone.pitch_offset : 0.0f;

    zone.cur = zone.start = zone.end;
    memset(&zone.vel, 0, sizeof(zone.vel));
    zone.pitch_offset = zone.pitch_offset_goal = 0.0f;
    zone.pitch_offset_vel = zone.pitch_offset_speed = 0.0f;
    dist_extend = 0.0f;
    dist_extend_vel = 0.0f;
}

void zCamPlayer::reset_basis()
{
    basis.origin = target.loc;
    basis.phi = input.phi;

    basis.dist = zone.cur.dist;

    if (start_zone.which & 0x4)
        basis.theta = start_zone.theta;
    else
        basis.theta = M_PI + xatan2(mat.at.x, mat.at.z);

    xVec3 mount_origin = { basis.origin.x, basis.origin.y + mount_offset + tweak::pivot_height, basis.origin.z };
    polar_to_cart(basis.loc, mount_origin, basis.theta, basis.phi, basis.dist);

    last_basis = basis;
    last_losbar_loc = basis.loc;
    result = basis;

    rest_dist = basis.dist;
    rest_dist_vel = 0.0f;
    rest_phi = basis.phi;
    rest_phi_vel = 0.0f;
}

void zCamPlayer::reset_target()
{
    const xVec3& player_loc = xEntGetFrame(ZPLAYER)->pos;
    target_goal.loc = player_loc;
    target_goal.motion = target_goal.vel = target_goal.extra_motion = 0.0f;
    target = target_goal;
    look_loc = target.loc;
}

void zCamPlayer::reset_mount()
{
    if (!(flags & 0x10000) && ZPLAYER->IsFloorColliding()) {
        floor_height = ZPLAYER->GetFloorPosition()->y;
    } else {
        floor_height = target_goal.loc.y;
    }
    mount_height = floor_height;
    mount_offset = mount_height - target_goal.loc.y;
}

void zCamPlayer::reset_drift()
{
}

void zCamPlayer::reset_input()
{
    input.phi = zone.cur.input_center_phi;
    input.vel_theta = input.vel_phi = 0.0f;
    input.pitch_offset = tweak::zone_rest::pitch_offset;
}

void zCamPlayer::reset_aggression()
{
    aggression.theta_vel = 0.0f;
    aggression.delay_start = tweak::aggression::delay_start;
}

void zCamPlayer::reset_pitch()
{
    pitch_rest = input.pitch_offset + tweak::pitch_offset - basis.phi;
    pitch_clamp = 0.0f;
    result_pitch = pitch_rest;
}

void zCamPlayer::update_target(F32 dt)
{
    const xVec3& player_loc = xEntGetFrame(ZPLAYER)->pos;
    target_goal.motion = player_loc;
    target_goal.motion -= target_goal.loc;
    target_goal.loc = player_loc;
    target_goal.extra_motion = 0.0f;

    xEntDrive* driver = ZPLAYER->GetDrive();
    if (driver && driver->s > 0.0f) {
        target_goal.motion -= driver->dloc;
        target_goal.extra_motion += driver->dloc;
    }

    target_goal.vel = target_goal.motion;
    target_goal.vel /= dt;

#if !IN_JUL19
    if (!globals.player.bCheatMode) {
#endif
        if (xabs(target_goal.vel.y) > tweak::target::max_vel_y) {
            target_goal.vel.y = tweak::target::max_vel_y;
            xMATCH_SIGN(target_goal.vel.y, target_goal.motion.y);
            target_goal.extra_motion.y += target_goal.motion.y;
            target_goal.motion.y = target_goal.vel.y * dt;
            target_goal.extra_motion.y -= target_goal.motion.y;
        }

        F32 xzvel2 = xsqr(target_goal.vel.x) + xsqr(target_goal.vel.z);
        if (xzvel2 > xsqr(tweak::target::max_vel_xz)) {
            F32 xzscale = tweak::target::max_vel_xz / xsqrt(xzvel2);

            target_goal.vel.x *= xzscale;
            target_goal.extra_motion.x += target_goal.motion.x;
            target_goal.motion.x = target_goal.vel.x * dt;
            target_goal.extra_motion.x -= target_goal.motion.x;

            target_goal.vel.z *= xzscale;
            target_goal.extra_motion.z += target_goal.motion.z;
            target_goal.motion.z = target_goal.vel.z * dt;
            target_goal.extra_motion.z -= target_goal.motion.z;
        }
#if !IN_JUL19
    }
#endif

    target.loc += target_goal.extra_motion;
    target.extra_motion = target_goal.extra_motion;
    xVec3 old_target_loc = target.loc;
    spring_interp(target.loc.y, blend_vel.target_y, target.loc.y, target_goal.loc.y, dt, tweak::blend_speed::target_y);

    spring_interp_xz(target.loc, blend_vel.target_xz, target.loc, target_goal.loc, dt, tweak::blend_speed::target_xz);

    target.motion.assign(target.loc.x - old_target_loc.x, target.loc.y - old_target_loc.y, target.loc.z - old_target_loc.z);

    target.vel = target.motion;
    target.vel /= dt;

    look_loc.y = target.loc.y;
    spring_interp_xz(look_loc, blend_vel.look_xz, look_loc, target_goal.loc, dt, tweak::blend_speed::look_xz);
}

void zCamPlayer::update_mount(F32 dt)
{
    if (globals.player.bCheatMode) {
        mount_height = floor_height = target.loc.y;
        mount_offset = 0.0f;
        grounded = false;
        return;
    }

    if (flags & 0x10000) {
        floor_height = target.loc.y;
        mount_height += target.motion.y;
    }
    if (ZPLAYER->IsFloorColliding()) {
        floor_height = ZPLAYER->GetFloorPosition()->y;
    }
    F32 prev_mount_height = mount_height;
    spring_interp(mount_height, blend_vel.mount, mount_height, floor_height, dt, tweak::blend_speed::mount);

    mount_offset = mount_height - target.loc.y;
    if (mount_offset < tweak::mount::min_offset) {
        blend_vel.mount = (tweak::mount::min_offset - mount_offset) / dt;
        mount_offset = tweak::mount::min_offset;
        mount_height = target.loc.y + mount_offset;
    }
    else if (mount_offset > tweak::mount::max_offset) {
        blend_vel.mount = (tweak::mount::max_offset - mount_offset) / dt;
        mount_offset = tweak::mount::max_offset;
        mount_height = target.loc.y + mount_offset;
    }
    F32 dmount = mount_height - prev_mount_height;
    F32 dfloor = floor_height - mount_height;
    if (!xsamesign(dmount, dfloor)) {
        floor_height += dmount;
    }
}

void zCamPlayer::update_drift(F32)
{
    basis.origin = target.loc;

    xVec3 origin = { basis.origin.x, basis.origin.y + mount_offset + tweak::pivot_height, basis.origin.z };
    polar_to_cart(basis.loc, origin, basis.theta, basis.phi, basis.dist);

    if (target.motion.length2() < xsqr(0.001f)) {
        vel_drift.dtheta = 0.0f;
        vel_drift.dphi = 0.0f;
        vel_drift.ddist = 0.0f;

        return;
    }

    xVec3 drift_loc = { basis.loc.x - target.motion.x, basis.loc.y, basis.loc.z - target.motion.z };

    F32 theta, dist, phi;
    cart_to_polar(drift_loc, origin, theta, phi, dist);

    F32 ddist = dist - basis.dist;
    if (ddist < 0.0f) {
        F32 max_ddist = zone.end.dist - basis.dist;
        if (!xsamesign(max_ddist, ddist))
            dist = basis.dist;
        else if (xabs(max_ddist) < xabs(ddist))
            dist = zone.end.dist;
    }

    F32 max_dphi = input.phi - basis.phi;
    F32 dphi = phi - basis.phi;
    if (!xsamesign(max_dphi, dphi))
        phi = basis.phi;
    else if (xabs(max_dphi) < xabs(dphi))
        phi = input.phi;

    vel_drift.dphi = phi - basis.phi;
    vel_drift.ddist = dist - basis.dist;

    basis.phi = phi;
    basis.dist = dist;

    if (flags & 0x80000) {
        vel_drift.dtheta = 0.0f;
    } else {
        vel_drift.dtheta = xrmod(M_PI + (theta - basis.theta)) - M_PI;
        basis.theta = theta;
    }

    polar_to_cart(basis.loc, origin, basis.theta, basis.phi, basis.dist);
}

void zCamPlayer::update_input(F32 dt)
{
    F32 goal_phi, newphi;
    blend3(goal_phi, tweak::zone_above::phi, zone.cur.input_center_phi, tweak::zone_below::phi, analog.offset.y);
    spring_interp(newphi, input.vel_phi, input.phi, goal_phi, dt, tweak::blend_speed::input_phi);
    input.dphi = newphi - input.phi;
    input.phi = newphi;

    F32 goal_pitch_offset;
    blend3(goal_pitch_offset, tweak::zone_above::pitch_offset, tweak::zone_rest::pitch_offset, tweak::zone_below::pitch_offset, analog.offset.y);
    spring_interp(input.pitch_offset, blend_vel.input_pitch_offset, input.pitch_offset, goal_pitch_offset, dt, tweak::blend_speed::input_pitch_offset);

    xVec3 mount_origin = { basis.origin.x, basis.origin.y + mount_offset + tweak::pivot_height, basis.origin.z };
    polar_to_cart(basis.loc, mount_origin, basis.theta, basis.phi, basis.dist);
}

void zCamPlayer::update_zone(F32 dt)
{
    update_zone_dist(dt);
    update_zone_phi(dt);
    update_zone_pitch_offset(dt);

    F32 goal_yaw_offset, goal_pitch_offset;
    if (zone.cur.dist == zone.end.dist) {
        zone.cur.input_center_phi = zone.end.input_center_phi;
        goal_yaw_offset = zone.end.yaw_offset;
        goal_pitch_offset = zone.end.pitch_offset;
    } else {
        F32 t = (zone.cur.dist - zone.start.dist) / (zone.end.dist - zone.start.dist);
        zone.cur.input_center_phi = t * (zone.end.input_center_phi - zone.start.input_center_phi) + zone.start.input_center_phi;
        goal_yaw_offset = t * (zone.end.yaw_offset - zone.start.yaw_offset) + zone.start.yaw_offset;
        goal_pitch_offset = t * (zone.end.pitch_offset - zone.start.pitch_offset) + zone.start.pitch_offset;
    }

    spring_interp(zone.cur.yaw_offset, zone.vel.yaw_offset, zone.cur.yaw_offset, goal_yaw_offset, dt, tweak::blend_speed::lazy_yaw_offset);

    spring_interp(zone.cur.pitch_offset, zone.vel.pitch_offset, zone.cur.pitch_offset, goal_pitch_offset, dt, tweak::blend_speed::lazy_pitch_offset);
}

void zCamPlayer::update_zone_dist(F32 dt)
{
    zone.cur.dist -= dist_extend;
    rest_dist -= dist_extend;

    F32 dist_away = zone.end.dist - zone.cur.dist;
    F32 ddist = zone.vel.dist * dt;
    xMATCH_SIGN(ddist, dist_away);
    F32 dxz = xsqrt(xsqr(target.motion.x) + xsqr(target.motion.z));
    if (xabs(ddist) < dxz) {
        ddist = dxz;
        xMATCH_SIGN(ddist, dist_away);
    }

    if (xabs(ddist) >= xabs(dist_away)) {
        ddist = dist_away;
    }
    zone.cur.dist += ddist;

    if (xsamesign(ddist, vel_drift.ddist) && xabs(ddist) > xabs(vel_drift.ddist)) {
        rest_dist += ddist - vel_drift.ddist;
    }

    F32 rest_to_goal = zone.end.dist - rest_dist;
    dist_away = zone.end.dist - zone.cur.dist;
    if (xsamesign(rest_to_goal, dist_away) && xabs(rest_to_goal) < xabs(dist_away)) {
        zone.cur.dist = rest_dist;
    }

    dist_extend = 0.0f;
}

void zCamPlayer::update_zone_phi(F32)
{
}

void zCamPlayer::update_zone_pitch_offset(F32 dt)
{
    spring_interp(zone.pitch_offset, zone.pitch_offset_vel, zone.pitch_offset, zone.pitch_offset_goal, dt, zone.pitch_offset_speed);
}

void zCamPlayer::update_input_theta(F32 dt)
{
    bool snap_behind = !globals.player.ControlOff && (globals.pad0->on & 0x200);
    if (snap_behind) {
        const xVec3& dir = xEntGetFrame(ZPLAYER)->at;
        F32 end_theta = xatan2(dir.x, dir.z) + M_PI;
        F32 dtheta = xrmod(M_PI + (end_theta - basis.theta)) - M_PI;
        spring_interp(basis.theta, blend_vel.input_theta, basis.theta, basis.theta + dtheta, dt, 10.0f);
        input.vel_theta = 0.0f;
    } else {
        F32 stickx = analog.offset.x * xsqr(analog.offset.x);
        input.vel_theta += dt * (stickx * tweak::input::x_accel);
        F32 max_vel_theta = stickx * tweak::input::x_vel;
        if (!xsamesign(input.vel_theta, max_vel_theta))
            input.vel_theta = 0.0f;
        if (xabs(input.vel_theta) > xabs(max_vel_theta))
            input.vel_theta = max_vel_theta;
        F32 dtheta = input.vel_theta * dt;
        spring_interp(basis.theta, blend_vel.input_theta, basis.theta, basis.theta + dtheta, dt, tweak::blend_speed::input_theta);
        update_secondary_clamping(dt);
    }

    xVec3 mount_origin = { basis.origin.x, basis.origin.y + mount_offset + tweak::pivot_height, basis.origin.z };
    polar_to_cart(basis.loc, mount_origin, basis.theta, basis.phi, basis.dist);
}

void zCamPlayer::update_secondary_clamping(F32 dt)
{
#if !IN_JUL19
    if (globals.player.bCheatMode) {
        return;
    }
#endif

    bool have_secondary = (flags & 0x20000) != 0;
    const xEnt* ent = secondary.ent;
    xVec3* center = &secondary.center;
    F32 radius = secondary.radius;
    F32 margin_angle = secondary.margin_angle;

    if (have_secondary && ent) {
        *center = *xEntGetCenter(ent);
    }

    if (!have_secondary) {
        return;
    }

    F32 Ax = basis.loc.x, Az = basis.loc.z;
    F32 Bx = target.loc.x, Bz = target.loc.z;
    F32 Cx = center->x, Cz = center->z;

    F32 CAx = Ax - Cx, CAz = Az - Cz;
    F32 CAmag = xsqrt(xsqr(CAx) + xsqr(CAz));
    if (CAmag <= 0.01f) return;

    F32 Vscale = 1.0f / CAmag;
    F32 Vx = CAx * Vscale;
    F32 Vz = CAz * Vscale;
#if IN_JUL19
    F32 yaw_start = M_PI + basis.theta;
#else
    F32 yaw_start = M_PI + basis.theta + zone.cur.yaw_offset;
#endif
    F32 yaw_end;
    if (CAmag > radius) {
        F32 Px, Pz, Qx, Qz;
        bound_sphere_xz(Px, Pz, Qx, Qz, Cx, Cz, radius, Vx, Vz, CAmag);
        F32 yaw_P = xatan2(Px - Ax, Pz - Az);
        F32 yaw_Q = xatan2(Qx - Ax, Qz - Az);
        F32 dyaw1 = xrmod(M_PI + (yaw_P - yaw_start)) - M_PI;
        F32 dyaw2 = xrmod(M_PI + (yaw_Q - yaw_start)) - M_PI;
        F32 max_dyaw = range_limit(0.5f * fov + margin_angle, 0.0f, M_PI);
        if (0.5f * xabs(dyaw2 - dyaw1) > max_dyaw) {
#if IN_JUL19
            yaw_end = xatan2(Cx - Bx, Cz - Bz);
#else
            yaw_end = zone.cur.yaw_offset + xatan2(Cx - Bx, Cz - Bz);
#endif
        }
        else if (dyaw1 >= dyaw2) {
#if IN_JUL19
            yaw_end = xatan2(Cx - Bx, Cz - Bz);
#else
            yaw_end = zone.cur.yaw_offset + xatan2(Cx - Bx, Cz - Bz);
#endif
        }
        else if (dyaw1 >= -max_dyaw) {
            if (dyaw2 <= max_dyaw)
                yaw_end = yaw_start;
            else
                yaw_end = yaw_start + (dyaw2 - max_dyaw);
        } else {
            yaw_end = yaw_start + (dyaw1 + max_dyaw);
        }
    } else {
#if IN_JUL19
        yaw_end = xatan2(Cx - Bx, Cz - Bz);
#else
        yaw_end = zone.cur.yaw_offset + xatan2(Cx - Bx, Cz - Bz);
#endif
    }

    if (yaw_start == yaw_end) return;

    F32 dtheta = xrmod(M_PI + (yaw_end - yaw_start)) - M_PI;

    F32 CBx = Bx - Cx, CBz = Bz - Cz;
    F32 CBmag = xsqrt(xsqr(CBx) + xsqr(CBz));
    if (CBmag < radius && radius >= 0.0101f) {
        F32 scale = (CBmag - 0.01f) / (radius - 0.01f);
        dtheta *= scale;
    }

    spring_interp(basis.theta, blend_vel.input_theta, basis.theta, basis.theta + dtheta, dt, tweak::blend_speed::input_theta);
}

void zCamPlayer::update_aggression(F32 dt)
{
    if (flags & 0x40) {
        aggression.theta_vel = 0.0f;
        aggression.delay_start = tweak::aggression::delay_start;
        return;
    }

    if (aggression.theta_vel == 0.0f) {
        if (basis.dist <= tweak::aggression::dist_start) {
            aggression.delay_start -= dt;
            if (aggression.delay_start > 0.0f) {
                return;
            }

            aggression.theta_vel = tweak::aggression::theta_vel;
            F32 opt_dtheta = basis.theta - last_basis.theta;
            if (opt_dtheta != 0.0f)
                xMATCH_SIGN(aggression.theta_vel, opt_dtheta);
            else if (input.vel_theta != 0.0f)
                xMATCH_SIGN(aggression.theta_vel, input.vel_theta);
            else if (xrand_RandomInt32() & 0x100)
                aggression.theta_vel = -aggression.theta_vel;
        } else {
            aggression.delay_start = tweak::aggression::delay_start;
            return;
        }
    }

    if (basis.dist >= tweak::aggression::dist_stop) {
        aggression.theta_vel = 0.0f;
        aggression.delay_start = tweak::aggression::delay_start;
        return;
    }

    F32 min_dtheta = aggression.theta_vel * dt;
    F32 dtheta = xrmod(M_PI + (basis.theta - aggression.precollide_theta)) - M_PI;
    if (!xsamesign(dtheta, min_dtheta) || xabs(dtheta) < xabs(min_dtheta)) {
        basis.theta = aggression.precollide_theta + min_dtheta;
    }
    if (rest_dist < tweak::aggression::dist_stop) {
        rest_dist = tweak::aggression::dist_stop;
        rest_dist_vel = 0.0f;
    }
    if (basis.dist < tweak::aggression::dist_stop)
        basis.dist = tweak::aggression::dist_stop;
    rest_phi = input.phi;
    rest_phi_vel = 0.0f;

    xVec3 mount_origin = { basis.origin.x, basis.origin.y + mount_offset + tweak::pivot_height, basis.origin.z };
    polar_to_cart(basis.loc, mount_origin, basis.theta, basis.phi, basis.dist);
}

void zCamPlayer::update_restoration(F32 dt)
{
    F32 drest_phi = input.phi - rest_phi;
    if (xsamesign(input.dphi, drest_phi)) {
        if (xabs(input.dphi) >= xabs(drest_phi)) {
            rest_phi = input.phi;
            rest_phi_vel = 0.0f;
        } else {
            rest_phi += input.dphi;
        }
    }

    drest_phi = input.phi - rest_phi;
    if (xsamesign(vel_drift.dphi, drest_phi)) {
        if (xabs(vel_drift.dphi) >= xabs(drest_phi)) {
            rest_phi = input.phi;
            basis.phi += drest_phi;
            rest_phi_vel = 0.0f;
        } else {
            rest_phi += vel_drift.dphi;
            basis.phi += vel_drift.dphi;
        }
    }

    spring_interp(basis.phi, blend_vel.restore_phi, basis.phi, rest_phi, dt,
                  tweak::blend_speed::rest_phi);
    xAccelMove(rest_phi, rest_phi_vel, tweak::rest_phi_accel, dt, input.phi,
               tweak::rest_phi_max_vel);

    xVec3 mount_origin = { basis.origin.x, basis.origin.y + mount_offset + tweak::pivot_height, basis.origin.z };
    polar_to_cart(basis.loc, mount_origin, basis.theta, basis.phi, basis.dist);
}

void zCamPlayer::update_dist_restoration(F32 dt)
{
    F32 dist_away = zone.cur.dist - rest_dist;
    if (xsamesign(vel_drift.ddist, dist_away)) {
        if (xabs(vel_drift.ddist) < xabs(dist_away)) {
            rest_dist += vel_drift.ddist;
        } else {
            rest_dist = zone.cur.dist;
            rest_dist_vel = 0.0f;
        }
    }

    spring_interp(basis.dist, blend_vel.restore_dist, basis.dist, rest_dist, dt, tweak::blend_speed::rest_dist);

    xAccelMove(rest_dist, rest_dist_vel, tweak::rest_dist_accel, dt, zone.cur.dist, tweak::rest_dist_max_vel);

    xVec3 mount_origin = { basis.origin.x, basis.origin.y + mount_offset + tweak::pivot_height, basis.origin.z };
    polar_to_cart(basis.loc, mount_origin, basis.theta, basis.phi, basis.dist);
}

void zCamPlayer::update_path(F32)
{
    xCamCoordPolar start = last_basis, end = basis;
    start.origin.y += last_mount_offset + tweak::pivot_height;
    end.origin.y += mount_offset + tweak::pivot_height;
    path.polar_subdivide(start, end);

    path.prune(1, path.size() - 1);

    if (path.size() > 3)
        path.smooth(2, path.size() - 3);
}

void zCamPlayer::update_result(F32 dt)
{
    result.origin = basis.origin;

    if (path.size() <= 1) {
        blend_vel.collide_dist = 0.0f;
        return;
    }

    F32 start_dist = path.total_distance(), end_dist = start_dist;
    xDampSpring(end_dist, blend_vel.collide_dist, dt, tweak::blend_speed::collide_dist);
    end_dist = range_limit(end_dist, 0.0f, start_dist);

    F32 velmag = (end_dist - start_dist) / dt;
    velmag = -velmag;
    F32 velocifactor = (velmag < 0.0001f) ? 1.0f : blend_vel.collide_dist / velmag;

    velmag = path.traverse(result.loc, velmag, dt);

    blend_vel.collide_dist = velmag * velocifactor;
}

void zCamPlayer::update_pitch(F32 dt)
{
    F32 goal_pitch_rest = input.pitch_offset + tweak::pitch_offset - basis.phi;
    F32 goal_pitch_clamp0;
    F32 dx = target_goal.loc.x - result.loc.x, dz = target_goal.loc.z - result.loc.z;
    F32 xzdist = xsqrt(xsqr(dx) + xsqr(dz));
    F32 target_height = target_goal.loc.y;
    F32 look_height = result.loc.y + xzdist * itan(goal_pitch_rest);
    F32 look_diff = range_limit(target_height - look_height, tweak::look_offset_min, tweak::look_offset_max);

    look_height = target_height - look_diff;
    F32 clamped_pitch = xrmod(M_PI + xatan2(look_height - result.loc.y, xzdist)) - M_PI;
    goal_pitch_clamp0 = clamped_pitch - goal_pitch_rest;

    F32 goal_pitch_clamp1;
    F32 pitch_clamp_center = basis.phi;
    F32 pitch_min = pitch_clamp_center + tweak::pitch_clamp_min;
    F32 pitch_max = pitch_clamp_center + tweak::pitch_clamp_max;
    xVec3 mount_origin = { target_goal.loc.x, target_goal.loc.y + tweak::pivot_height, target_goal.loc.z };
    xVec3 offset = { mount_origin.x - result.loc.x, mount_origin.y - result.loc.y, mount_origin.z - result.loc.z };
    offset.safe_normalize(mat.at);
    F32 pitch = -xasin(offset.y);

    if (pitch < pitch_min)
        goal_pitch_clamp1 = pitch_min - pitch;
    else if (pitch > pitch_max)
        goal_pitch_clamp1 = pitch_max - pitch;
    else
        goal_pitch_clamp1 = 0.0f;

    F32 goal_pitch_clamp;
    if (xabs(goal_pitch_clamp0) < xabs(goal_pitch_clamp1))
        goal_pitch_clamp = goal_pitch_clamp0;
    else
        goal_pitch_clamp = goal_pitch_clamp1;

    spring_interp(pitch_rest, blend_vel.pitch_rest, pitch_rest, goal_pitch_rest + zone.pitch_offset, dt, tweak::blend_speed::pitch_rest);

    spring_interp(pitch_clamp, blend_vel.pitch_clamp, pitch_clamp, goal_pitch_clamp, dt, tweak::blend_speed::pitch_clamp);

    result_pitch = pitch_rest + pitch_clamp;
    result_pitch = CLAMP(result_pitch, -M_PI_2, M_PI_2);
}

void zCamPlayer::apply_basis()
{
    mat.pos = coord.cart = result.loc;

    xVec3 heading = { look_loc.x - mat.pos.x, 0.0f, look_loc.z - mat.pos.z };
    F32 xzdist2 = xsqr(heading.x) + xsqr(heading.z);
    if (xzdist2 >= 0.001f) {
        F32 yaw = xrmod(M_PI + (zone.cur.yaw_offset + xatan2(heading.x, heading.z))) - M_PI;
        F32 pitch = -result_pitch + zone.cur.pitch_offset;

        xMat3x3Euler(&mat, yaw, pitch, 0.0f);
        xQuatFromMat(&orient.quat, &mat);
    }
}

void zCamPlayer::precollide()
{
    if (flags & 0x40) {
        was_colliding = false;
        return;
    }

    xVec3 origin = { basis.origin.x, basis.origin.y + tweak::pivot_height, basis.origin.z };

    if (!was_colliding) {
        losbar.reset(origin, basis.loc);
        was_colliding = true;
    }

    losbar.begin_update(origin);
    losbar.precollide();

    aggression.precollide_theta = basis.theta;
}

void zCamPlayer::collide_pivot()
{
    if (flags & 0x40) {
        return;
    }
    losbar.stern_loc = basis.loc;
    if (!losbar.collide_pivot()) return;

    basis.loc = losbar.stern_loc;

    F32 old_phi = basis.phi;
    xVec3 mount_origin = { basis.origin.x, basis.origin.y + mount_offset + tweak::pivot_height, basis.origin.z };
    cart_to_polar(basis.loc, mount_origin, basis.theta, basis.phi, basis.dist);
    F32 dphi = basis.phi - old_phi;

    if (tweak::rest_phi_max_vel > 0.0f) {
        F32 rest_to_input_phi = input.phi - rest_phi;
        if (dphi != 0.0f && (xabs(rest_to_input_phi) <= 0.001f || !xsamesign(dphi, rest_to_input_phi))) {
            rest_phi_vel = 0.0f;
            rest_phi = basis.phi;
        }
        else if (xsamesign(dphi, rest_to_input_phi)) {
            if (xabs(dphi) > xabs(rest_to_input_phi)) {
                rest_phi_vel = 0.0f;
                rest_phi = input.phi;
            } else
                rest_phi += dphi;
        }
    }
}

void zCamPlayer::collide_compress()
{
    if (flags & 0x40) return;

    losbar.stern_loc = basis.loc;
    if (!losbar.collide_compress()) return;

    basis.loc = losbar.stern_loc;

    xVec3 mount_origin = { basis.origin.x, basis.origin.y + mount_offset + tweak::pivot_height, basis.origin.z };
    cart_to_polar(basis.loc, mount_origin, basis.theta, basis.phi, basis.dist);

    if (basis.dist < rest_dist) {
        F32 ddist = basis.dist - rest_dist;
        if (-ddist >= dist_extend) {
            zone.cur.dist -= dist_extend;
            dist_extend = 0.0f;
        } else {
            zone.cur.dist += ddist;
            dist_extend += ddist;
        }

        dist_extend_vel = 0.0f;
        rest_dist = basis.dist;
        rest_dist_vel = 0.0f;
    }
}
