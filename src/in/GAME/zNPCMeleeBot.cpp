#include "xCommon.h"
#include "zNPCMeleeBot.h"

#include "xCam.h"
#include "xFXHighDynamicRange.h"
#include "xLightVolume.h"
#include "xMemory.h"
#include "xRand.h"
#include "xString.h"
#include "zDust.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zLight.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zReactiveAnimation.h"
#include "zRenderState.h"
#include "zThrowableSystem.h"

#include "decomp.h"

#include <rpmatfx.h>

namespace
{
#if IN_JUL19
    namespace tweak
#else
    namespace melee_bot_tweak
#endif
    {
        namespace scan
        {
            xTWEAKABLE xColor light_color = { 0x32, 0x32, 0xFF, 0xFF };
            xTWEAKABLE xColor laser_color = { 0x14, 0x37, 0x37, 0x9B };
        } // namespace scan

        void add_tweaks() {}
#if IN_JUL19
    } // namespace tweak
#else
    } // namespace melee_bot_tweak
#endif

    DECOMP_FORCEFLOAT(0.0f)
    DECOMP_FORCEFLOAT(1.0f)

    S32 count_model_atomics(xModelInstance* model)
    {
        S32 count = 0;
        while (model != NULL) {
            model = model->Next;
            count++;
        }
        return count;
    }

    void destroy_atomic(RpAtomic* atomic)
    {
        RwFrame* frame = RpAtomicGetFrame(atomic);
        RpAtomicSetFrame(atomic, NULL);
        if (frame != NULL) {
            RwFrameDestroy(frame);
        }
        RpAtomicDestroy(atomic);
    }

    void uvanim_enable(RpAtomic* atomic, RwMatrix* mat)
    {
        RpMaterial* material = RpGeometryGetMaterial(RpAtomicGetGeometry(atomic), 0);
        RpMatFXAtomicEnableEffects(atomic);
        RpMatFXMaterialSetEffects(material, rpMATFXEFFECTUVTRANSFORM);
        RpMatFXMaterialSetUVTransformMatrices(material, mat, NULL);
    }

    void uvanim_set_matrix(RpAtomic* atomic, RwMatrix* mat)
    {
        RpMatFXMaterialSetUVTransformMatrices(RpGeometryGetMaterial(RpAtomicGetGeometry(atomic), 0), mat, NULL);
    }

    enum scan_state_enum
    {
        SCAN_NOT,
        SCAN_SHOW,
        SCAN_HOLD,
        SCAN_HIDE,
        MAX_SCAN
    };

    struct scan_curve_node
    {
        F32 t;
        F32 scalex;
        F32 scaley;
        F32 scalez;
        F32 intensity;
        F32 glow;
        F32 uvvel;
    };

    const scan_curve_node scan_show_nodes[3] = {
        { 0.0f, 1000.0f, 0.01f, 0.0f, 10.0f, 10.0f, 0.0f },
        { 0.5f, 1.0f, 0.01f, 1.0f, 1.0f, 1.0f, 0.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    };

    const scan_curve_node scan_hide_nodes[3] = {
        { 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
        { 0.5f, 1.0f, 0.01f, 1.0f, 0.5f, 0.5f, 0.0f },
        { 1.0f, 1000.0f, 0.01f, 0.1f, 0.0f, 0.0f, 0.0f },
    };

#if IN_JUL19
    zDustRingEmitter::config_type dust_config = { 1.0f, 1.2f, 0.0f, 0.0f, 0.4f };
#else
    zDustRingEmitter::config_type melee_bot_dust_config = { 1.0f, 1.2f, 0.4f, 0.4f, 1.0f };
#endif

    S32 model_atomics;
    RpAtomic* flat_laser_atomic;
    xResponseCurve scan_show_curve;
    xResponseCurve scan_hide_curve;
} // namespace

namespace zNPC
{
    xSndGroupHandle melee_charge::scan_noise_group;

    void melee_charge::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "CA_T_Close01", AnimState_EndTransition, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "CA_T_Scan01", AnimState_EndTransition, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "CA_L_Pivot01", AnimState_EndLoop, 3, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "CA_T_OpenAttack01", AnimState_EndTransition, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
        xAnimTableNewState(table, "CA_L_Attack01", AnimState_EndLoop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void melee_charge::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "CA_T_OpenAttack01", "CA_L_Attack01", NULL, anattack_start, AnimTransition_Default,
                                0, 0.0f, 0.0f, 7, 0, 0.1f);
        xAnimTableNewTransition(table, "CA_L_Attack01", "CA_T_Close01", anattack_finished, NULL, 0, 0, 0.0f, 0.0f, 7, 0,
                                0.0f);
        xAnimTableNewTransition(table, "CA_T_Close01", "CA_T_Scan01", NULL, anstart_scan_cb, AnimTransition_Default, 0,
                                0.0f, 0.0f, 7, 0, 0.0f);
        xAnimTableNewTransition(table, "CA_T_Scan01", "CA_T_OpenAttack01", anfacing_player, anend_scan_cb,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 7, 0, 0.0f);
        xAnimTableNewTransition(table, "CA_T_Scan01", "CA_L_Pivot01", NULL, anend_scan_cb, AnimTransition_Default, 0,
                                0.0f, 0.0f, 6, 0, 0.0f);
        xAnimTableNewTransition(table, "CA_L_Pivot01", "CA_T_OpenAttack01", anfacing_player, NULL, 0, 0, 0.0f, 0.0f, 6,
                                0, 0.0f);
    }

    void melee_charge::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        if (xEntGetAnimFlags(owner) & 0x1) {
            set_state("CA_T_Scan01", 0.15f, NULL);
            start_scan_cb(NULL, NULL);
        } else {
            set_state("CA_T_Close01", 0.15f, NULL);
        }
        attacking = false;
        charge_attack::enter_state(prev_behavior);
    }

    void melee_charge::exit_state()
    {
        if (scan_noise != ISNDHANDLE_INVALID) {
            xSndMgrStop(scan_noise);
        }
        charge_attack::exit_state();
    }

    U32 melee_charge::start_scan_cb(xAnimTransition* tran, xAnimSingle* anim)
    {
        if (scan_noise != ISNDHANDLE_INVALID) {
            xSndMgrStop(scan_noise);
        }
        scan_noise = xSndMgrPlay(scan_noise_group, xSnd_FOLLOW, NULL, NULL, owner);
        return 0;
    }

    U32 melee_charge::end_scan_cb(xAnimTransition* tran, xAnimSingle* anim)
    {
        xSndMgrStop(scan_noise);
        return 0;
    }

    void melee_charge::update(F32 dt)
    {
        if (attack_timer <= 0.0f) {
            attack_timer = HUGE;
            set_state("CA_T_OpenAttack01", 0.15f, NULL);
        }
        charge_attack::update(dt);
    }

    void melee_charge::setup()
    {
        scan_noise = ISNDHANDLE_INVALID;
        scan_noise_group = ISND_INVALID_SND_GROUP_HANDLE;

        const char* noise_name;
        owner->get_parameter("ScanNoiseGroup", &noise_name, "ScanNoise");
        scan_noise_group = xSndMgrGetSoundGroup(xStrHash(noise_name));

        attack_timer = HUGE;
        charge_attack::setup();
    }

    void pickup_react::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "PR_T_OpenAttack01", AnimState_EndTransition, 0x4000001, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
        xAnimTableNewState(table, "PR_L_SpinAttack01", AnimState_EndLoop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void pickup_react::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "PR_T_OpenAttack01", "PR_L_SpinAttack01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
    }

    void pickup_react::pickup_attempt()
    {
        xVec3 knock;
        knock.x = knockback * owner->get_target_dir_2d().x;
        knock.y = 0.0f;
        knock.z = knockback * owner->get_target_dir_2d().y;
        spin_timer = max_timer;
        ZPLAYER->Damage(
            zCombatDamageInfo(owner, 5, zHS_MELEE_LOW, zHT_GENERAL, knock, xVec3::m_Null, xVec3::m_Null));
    }

    void pickup_react::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state("PR_T_OpenAttack01", 0.15f, NULL);

        const xVec3& owner_pos = owner->frame->mat.pos;
        target_pos = owner_pos - owner->get_target_dir() * backup_distance;

        navigation_mesh* mesh = owner->navigation_behavior->get_mesh();
        if (mesh != NULL) {
            target_pos = mesh->get_closest_point(target_pos);
        }

        F32 time = owner->model->Anim->Single->State->Data->Duration / owner->model->Anim->Single->CurrentSpeed;
        old_speed = move_speed;
        move_speed = (target_pos - owner_pos).length() / time;
    }

    void pickup_react::exit_state()
    {
        spin_timer = 0.0f;
        move_speed = old_speed;
    }

    bool pickup_react::runnable(F32 dt)
    {
        return spin_timer > 0.0f;
    }

    void pickup_react::update(F32 dt)
    {
        spin_timer -= dt;
        if (xEntGetAnimFlags(owner) & 0x1) {
            move_to(target_pos, dt, false, false, true);
        }
    }

    void pickup_react::reset()
    {
        spin_timer = 0.0f;
        npc_move::reset();
    }

    void pickup_react::setup()
    {
        owner->get_parameter("PickupReactionDistance", &backup_distance, 2.5f);
        owner->get_parameter("PickupReactionSpinTime", &max_timer, 3.0f);
        owner->get_parameter("PickupReactionKnockback", &knockback, 100.0f);
        spin_timer = 0.0f;
        npc_move::setup();
    }

    const xBallPhysicsProperties melee_bot::physics_properties = {
#if IN_JUL19
        0.5f, 0.4f, 10.0f, 0.85f, 25.0f, "Melee Bot Splash"
#else
        0.5f, 0.4f, 10.0f, 0.85f, 25.0f, 1.0f, "Melee Bot Splash", 0, 0, 0.0f, 0.0f
#endif
    };

    melee_bot::fx_context* melee_bot::fx_buffer;
    melee_bot::fx_context* melee_bot::fx_stack;

    void melee_bot::type_scene_enter()
    {
        model_atomics = -1;
        fx_buffer = NULL;
    }

    void melee_bot::type_setup()
    {
        physics_death::static_setup();
#if IN_JUL19
        tweak::add_tweaks();
#else
        melee_bot_tweak::add_tweaks();
#endif
    }

    void melee_bot::type_reset()
    {
        reset_fx();
    }

    bool melee_bot::grabbable(GrabType grabType)
    {
        bool result = get_current_behavior() && get_current_behavior()->grabbable(grabType);
        if (!result && get_combat()->currentHitPoints > 0) {
            pickup_state.pickup_attempt();
        }
        return result;
    }

    melee_bot::melee_bot()
        : player_hit_state("PH_T_React01", "PlayerHitReactDist", 1, charge_attack_state),
          patrol_return_state(&bot_sleep_state), bot_sleep_state(1), bot_jump_state(1),
          ball_physics_state(physics_properties), launch_death_state(&ball_physics_state),
          timebomb_death_state(&explode_state)
    {
        add_behavior(&patrol_return_state, -1);
        add_behavior(&stuck_state, -1);
        add_behavior(&on_edge_state, -1);
        add_behavior(&charge_attack_state, -1);
        add_behavior(&bot_sleep_state, -1);
        add_behavior(&player_hit_state, -1);
        add_behavior(&pickup_state, -1);
        add_behavior(&bot_jump_state, -1);
        add_behavior(&explode_state, -1);
        add_behavior(&timebomb_death_state, -1);
        add_behavior(&launch_death_state, -1);
        add_behavior(&ball_physics_state, -1);
        add_behavior(&NPCSmokeBehaviorState, -1);
    }

    void melee_bot::reset()
    {
        common::reset();
        damage_timer = 0.0f;
    }

    void melee_bot::setup()
    {
        common::setup();
        damage_timer = 0.0f;

        S32 i;
        xModelInstance* m;
        for (i = 0, m = model; m != NULL && i < 1; i++) {
            m = m->Next;
        }
        m->Flags &= (U16)~(ModelInstance_Render | ModelInstance_Eval);

        get_parameter("CarryKnockback", &away_speed, 16.0f);
        get_parameter("CarryDamage", &carry_damage, 10);
        create_fx(model);
    }

    void melee_bot::destroy()
    {
        destroy_fx();
    }

    void melee_bot::update_npc(F32 dt)
    {
        if (damage_timer > 0.0f) {
            damage_timer -= dt;
            if (damage_timer <= 0.0f) {
                xVec3 knockback = ZPLAYER->frame->mat.at * -away_speed;
                ZPLAYER->Damage(zCombatDamageInfo(this, carry_damage, zHS_GENERAL, zHT_GENERAL, knockback,
                                                  xVec3::m_Null, xVec3::m_Null));
            }
        }

        refresh_fx();
        if (fx != NULL) {
            update_blur(dt);
            update_scan(dt);
        }

        common::update_npc(dt);

        xSphere sphere;
        xBoundGetSphere(sphere, bound);
        zReactiveAffectArea(sphere, 1.5f);
    }

    void melee_bot::scene_setup()
    {
        if (!zThrowableSystemModelAdded(asset->modelInfoID)) {
            zThrowableSystemRegister(asset->modelInfoID, HASH_boT, 30.0f, 30.0f, 3.0f, 6.0f * M_PI, 25.0f,
                                     zThrowableSystemSmallCollideCB, NULL, RobotDestroyCB, NULL, NULL,
#if IN_JUL19
                                     physics_properties.splash_name);
#else
                                     physics_properties.splash_name, 0, NULL, NULL);
#endif
        }
        common::scene_setup();
    }

    void melee_bot::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 bone_count)
    {
        common::before_anim_matrices(play, quat, tran, bone_count);
        anim_blades(quat[3]);
    }

    void melee_bot::render_npc()
    {
        if (!xEntIsVisible(this) || (model->Flags & ModelInstance_NoRender)) {
            return;
        }

        if (fx != NULL) {
            refresh_blur();
            prepare_render_scan();
        }

        render_with_simple_shadow();
#if !IN_JUL19
        manager.render();
#endif
    }

    void melee_bot::render_extra()
    {
        if (!xEntIsVisible(this)) {
            return;
        }

        if (fx != NULL) {
            render_scan();
        }

        common::render_extra();
    }

    void melee_bot::culling_changed()
    {
        refresh_fx();
    }

    void melee_bot::activate()
    {
        common::activate();
        refresh_fx();
    }

    void melee_bot::deactivate()
    {
        common::deactivate();
        refresh_fx();
    }

    void melee_bot::render_with_simple_shadow()
    {
        _isCulled = 0;

        if (!(flags & k_XENT_NO_SHADOW)) {
            S32 shadowOutside;
            if (xModelCullGroupPlusShadow(model, 10.0f, &shadowOutside)) {
                if (shadowOutside) {
                    _isCulled = 1;
                    return;
                }
                goto shadow;
            }
        } else if (xModelCullGroup(model)) {
            _isCulled = 1;
            return;
        }

        xModelRender(model);
        render_blur();

    shadow:
        if (!(flags & k_XENT_NO_SHADOW)) {
            zLightAddLocal(this);
            xShadowSimple_Add(simpShadow, this, bound.sph.r);
        }
    }

    struct melee_bot::fx_context
    {
        fx_context* next;
        xQuat last_blade_quat;
        xModelInstance* blur_model;
        xModelInstance* blur_model2;
        xModelInstance* blade_model;
        xModelInstance* laser_model;
        xModelInstance* volume_model;
        zDustRingEmitter dust_ring;
        F32 blur_blade_ang;
        F32 blur_blade2_ang;
        RwMatrix* old_volume_mat;
        RwMatrix laser_uvmat;
        F32 laser_v;
        scan_state_enum scan_state;
        scan_curve_node scan_values;
        F32 scan_age_rate;
        xLightVolumeModel laser_light_volume;
    };

#define MAX_FX_CONTEXTS 8

    void melee_bot::create_fx(xModelInstance* model)
    {
        if (fx_buffer != NULL) {
            return;
        }

        if (model_atomics < 0) {
            model_atomics = count_model_atomics(model);
        }

        create_flat_laser_atomic(model);

        fx_buffer = new (eMemStaticType_0, 0) fx_context[MAX_FX_CONTEXTS];

        fx_context* fx = fx_buffer;
        fx_context* endfx = fx_buffer + MAX_FX_CONTEXTS;
        while (fx != endfx) {
            fx->dust_ring.create();
            fx->laser_light_volume.create();
            fx++;
        }

        scan_show_curve.reset(6, scan_show_nodes, ARRAY_LENGTH(scan_show_nodes));
        scan_hide_curve.reset(6, scan_hide_nodes, ARRAY_LENGTH(scan_hide_nodes));

        reset_fx();
    }

    void melee_bot::destroy_fx()
    {
        if (fx_buffer != NULL) {
            destroy_atomic(flat_laser_atomic);
            flat_laser_atomic = NULL;
            fx_buffer = NULL;
        }
    }

    void melee_bot::reset_fx()
    {
        if (fx_buffer == NULL) {
            return;
        }

        fx_context* fx = fx_buffer;
        fx_context* endfx = fx_buffer + MAX_FX_CONTEXTS;
        while (fx != endfx - 1) {
            fx->next = fx + 1;
            fx++;
        }
        fx->next = NULL;

        fx_stack = fx_buffer;
        for (fx = fx_buffer; fx != endfx; fx++) {
            fx->dust_ring.reset();
        }
    }

    void melee_bot::create_flat_laser_atomic(xModelInstance* model)
    {
        xModelInstance* m = model;
        for (S32 i = 0; m != NULL; i++) {
            if (i == 5) {
                break;
            }
            m = m->Next;
        }

        RpAtomic* laser_atomic = m->Data;
        xModelCloneAtomic(&flat_laser_atomic, 1, laser_atomic);

        RpGeometry* geom = RpAtomicGetGeometry(flat_laser_atomic);
#if IN_JUL19
        RpAtomicSetFrame(flat_laser_atomic, RwFrameCreate());
#endif
        RpGeometrySetFlags(geom, rpGEOMETRYPRELIT | rpGEOMETRYMODULATEMATERIALCOLOR);
        RpGeometryLock(geom, rpGEOMETRYLOCKPRELIGHT);
        S32 vert_size = RpGeometryGetNumVertices(geom);
        xMemorySetV32A32(geom->preLitLum, *(const U32*)&g_WHITE, vert_size * sizeof(RwRGBA));
        RpGeometryUnlock(geom);

        S32 materials = RpGeometryGetNumMaterials(geom);
        for (S32 i = 0; i < materials; i++) {
            RpMaterial* material = RpGeometryGetMaterial(geom, i);
            RpMaterialSetTexture(material, NULL);
            material->color = *(const RwRGBA*)&g_WHITE;
        }
    }

    void melee_bot::refresh_fx()
    {
        if (commonFlags.active && xEntIsVisible(this) && !(baseFlags & k_XBASE_IS_UPDATE_CULLED) &&
            !(model->Flags & ModelInstance_NoRender)) {
            activate_fx();
        } else {
            deactivate_fx();
        }
    }

    void melee_bot::activate_fx()
    {
        if (fx != NULL) {
            return;
        }

        if (fx_stack == NULL) {
            return;
        }

        fx = fx_stack;
        fx_stack = fx->next;
        fx->volume_model = NULL;
        fx->blur_model2 = NULL;

        refresh_models();
        setup_dust();
        setup_blur();
        activate_scan();
    }

    void melee_bot::deactivate_fx()
    {
        if (fx == NULL) {
            return;
        }

        fx->dust_ring.deactivate();
        if (fx->laser_light_volume.active()) {
            fx->laser_light_volume.deactivate();
        }

        xModelInstanceFree(fx->blur_model2);
        fx->blur_model2 = NULL;
        deactivate_scan();

        fx->next = fx_stack;
        fx_stack = fx;
        fx = NULL;
    }

    void melee_bot::refresh_models()
    {
        fx->laser_model = NULL;
        fx->blade_model = NULL;
        fx->blur_model = NULL;

        xModelInstance* m = model;
        for (S32 i = 0; m != NULL; i++, m = m->Next) {
            if (i == 3) {
                fx->blade_model = m;
            } else if (i == 4) {
                fx->blur_model = m;
            } else if (i == 5) {
                fx->laser_model = m;
            } else if (i == 1 && i != 0) {
                m->Flags &= (U16)~(ModelInstance_Render | ModelInstance_Eval);
            }
        }
    }

    void melee_bot::setup_dust()
    {
        fx->dust_ring.create();
#if IN_JUL19
        fx->dust_ring.set_config(&dust_config);
#else
        fx->dust_ring.set_config(&melee_bot_dust_config);
#endif
    }

    void melee_bot::setup_blur()
    {
        fx->blur_model->Pipe.Flags =
            (fx->blur_model->Pipe.Flags & ~(eCULL_MASK | eSRCBLEND_MASK | eDESTBLEND_MASK | eZBUFFER_MASK)) |
            ePIPECULL_DOUBLESIDED | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) |
            (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT) | ePIPEZBUFFER_DISABLE;
        fx->blur_model->Pipe.Layer = 26;
        fx->blur_model2 = xModelInstanceAlloc(fx->blur_model->Data, this, 0);
        fx->blur_model2->Pipe = fx->blur_model->Pipe;
        fx->blur_model2->LightKit = fx->blur_model->LightKit;
        fx->blur_model2->Scale = fx->blur_model->Scale;
        fx->last_blade_quat.s = 0.0f;
    }

    void melee_bot::update_blur(F32 dt)
    {
        fx->blur_blade_ang += -0.9f * dt;
        if (fx->blur_blade_ang < -M_PI) {
            fx->blur_blade_ang += 2.0f * M_PI;
        }

        fx->blur_blade2_ang += 0.5f * dt;
        if (fx->blur_blade2_ang > M_PI) {
            fx->blur_blade2_ang -= 2.0f * M_PI;
        }
    }

    void melee_bot::emit_dust(F32 force)
    {
        if (force <= 0.0f) {
            if (fx->dust_ring.active()) {
                fx->dust_ring.deactivate();
            }
            return;
        }

        xVec3& center = xEntGetFrame(this)->pos;
        xVec3 cam_offset = globals.cam->mat.pos;
        cam_offset -= center;
        if (cam_offset.length2() >= xsqr(20.0f)) {
            if (fx->dust_ring.active()) {
                fx->dust_ring.deactivate();
            }
            return;
        }

        if (!fx->dust_ring.active()) {
            fx->dust_ring.activate();
        }

        if (fx->dust_ring.active()) {
            fx->dust_ring.kickup(center, force, globals.update_dt);
        }
    }

    void melee_bot::anim_blades(const xQuat& quat)
    {
        if (fx == NULL) {
            return;
        }

        F32 spin_vel;
        if (fx->last_blade_quat.s == 0.0f) {
            spin_vel = 0.0f;
        } else {
            spin_vel = xQuatGetAngleDiff(&fx->last_blade_quat, &quat);
            spin_vel /= globals.update_dt;
        }
        fx->last_blade_quat = quat;

        if (spin_vel <= M_PI) {
            fx->blade_model->Flags |= ModelInstance_Render | ModelInstance_Eval;
            fx->blur_model->Flags &= (U16)~(ModelInstance_Render | ModelInstance_Eval);
            fx->blur_model2->Flags &= (U16)~(ModelInstance_Render | ModelInstance_Eval);
            fx->blade_model->Flags &= (U16)~ModelInstance_ExternalColor;
            fx->blade_model->Alpha = 1.0f;
            fx->blur_model->Alpha = 0.0f;
            fx->blur_model2->Alpha = 0.0f;
            emit_dust(0.0f);
        } else if (spin_vel >= 5.0f * M_PI) {
            fx->blade_model->Flags &= (U16)~(ModelInstance_Render | ModelInstance_Eval);
            fx->blur_model->Flags |= ModelInstance_Render | ModelInstance_Eval;
            fx->blur_model->Flags &= (U16)~ModelInstance_ExternalColor;
            fx->blur_model->Alpha = 0.5f;
            fx->blur_model2->Flags |= ModelInstance_Render | ModelInstance_Eval;
            fx->blur_model2->Flags &= (U16)~ModelInstance_ExternalColor;
            fx->blur_model2->Alpha = 0.5f;
            emit_dust(1.0f);
        } else {
            F32 t = (1.0f / (5.0f * M_PI - M_PI)) * (spin_vel - M_PI);
            fx->blade_model->Flags |= ModelInstance_Render | ModelInstance_Eval | ModelInstance_ExternalColor;
            fx->blur_model->Flags |= ModelInstance_Render | ModelInstance_Eval | ModelInstance_ExternalColor;
            fx->blur_model2->Flags |= ModelInstance_Render | ModelInstance_Eval | ModelInstance_ExternalColor;
            fx->blade_model->Alpha = 1.0f - t;
            fx->blur_model->Alpha = 0.5f * t;
            fx->blur_model2->Alpha = 0.5f * t;
            emit_dust(t);
        }
    }

    void melee_bot::refresh_blur()
    {
        if (!(fx->blur_model->Flags & ModelInstance_Render)) {
            return;
        }

        xMat4x3& blur_mat = *(xMat4x3*)fx->blur_model->Mat;
        xMat4x3& blur2_mat = *(xMat4x3*)fx->blur_model2->Mat;
        xModelGetBoneMat(blur_mat, *model, 3);
        blur2_mat = blur_mat;

        xMat3x3LMulRotY(&blur_mat, &blur_mat, fx->blur_blade_ang);
        xVec3AddScaled(blur_mat.pos, blur_mat.up, 0.05f);
        xMat3x3LMulRotY(&blur2_mat, &blur2_mat, fx->blur_blade2_ang);
        xVec3AddScaled(blur2_mat.pos, blur2_mat.up, 0.15f);

        fx->blur_model2->LightKit = fx->blur_model->LightKit;
    }

    void melee_bot::activate_scan()
    {
        fx->scan_state = SCAN_NOT;
        fx->laser_model->LightKit = NULL;
        fx->laser_model->Pipe.Flags = (fx->laser_model->Pipe.Flags & ePIPELINE_MASK) | eFOGDISABLE |
                                      ePIPECULL_FRONTONLY | ePIPELIGHT_PRELIGHTONLY |
                                      (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ONE << eDESTBLEND_SHIFT) |
                                      ePIPEZBUFFER_DISABLE | eBRIGHT;
        fx->laser_model->Flags &= (U16)~(ModelInstance_Render | ModelInstance_Eval);

        fx->volume_model = xModelInstanceAlloc(flat_laser_atomic, this, 0);
        fx->old_volume_mat = fx->volume_model->Mat;
        fx->volume_model->Mat = fx->laser_model->Mat;
        fx->laser_light_volume.model = fx->volume_model;
        fx->laser_light_volume.inside = false;
        fx->laser_light_volume.single = true;

        RwMatrixSetIdentity(&fx->laser_uvmat);
        fx->laser_v = 0.5f * xurand();
        uvanim_enable(fx->laser_model->Data, &fx->laser_uvmat);
    }

    void melee_bot::deactivate_scan()
    {
        if (fx->laser_light_volume.active()) {
            fx->laser_light_volume.deactivate();
        }

        fx->volume_model->Mat = fx->old_volume_mat;
        xModelInstanceFree(fx->volume_model);
        fx->volume_model = NULL;
    }

    void melee_bot::start_scan()
    {
        if (fx->scan_state != SCAN_NOT) {
            return;
        }

        fx->scan_values.t = 0.0f;
        fx->scan_age_rate = 2.0f;
        fx->scan_state = SCAN_SHOW;
#if IN_JUL19
        fx->laser_light_volume.color = tweak::scan::light_color;
#else
        fx->laser_light_volume.color = melee_bot_tweak::scan::light_color;
#endif
        fx->laser_light_volume.activate();

        fx->laser_model->Flags |= ModelInstance_ExternalColor;
#if IN_JUL19
        fx->laser_model->RedMultiplier = (1.0f / 255.0f) * tweak::scan::laser_color.r;
        fx->laser_model->GreenMultiplier = (1.0f / 255.0f) * tweak::scan::laser_color.g;
        fx->laser_model->BlueMultiplier = (1.0f / 255.0f) * tweak::scan::laser_color.b;
        fx->laser_model->Alpha = (1.0f / 255.0f) * tweak::scan::laser_color.a;
#else
        fx->laser_model->RedMultiplier = (1.0f / 255.0f) * melee_bot_tweak::scan::laser_color.r;
        fx->laser_model->GreenMultiplier = (1.0f / 255.0f) * melee_bot_tweak::scan::laser_color.g;
        fx->laser_model->BlueMultiplier = (1.0f / 255.0f) * melee_bot_tweak::scan::laser_color.b;
        fx->laser_model->Alpha = (1.0f / 255.0f) * melee_bot_tweak::scan::laser_color.a;
#endif
    }

    void melee_bot::stop_scan()
    {
        if (fx->scan_state == SCAN_NOT || fx->scan_state == SCAN_HIDE) {
            return;
        }

        fx->scan_state = SCAN_HIDE;
        fx->scan_values.t = 0.0f;
        fx->scan_age_rate = 2.0f;
    }

    void melee_bot::update_scan(F32 dt)
    {
        if (model->Anim->Single->State->ID == HASH_CA_T_Scan01) {
            start_scan();
        } else {
            stop_scan();
        }

        if (fx->scan_state == SCAN_NOT) {
            return;
        }

        switch (fx->scan_state) {
        case SCAN_NOT:
            return;

        case SCAN_SHOW:
            fx->scan_values.t += fx->scan_age_rate * dt;
            if (fx->scan_values.t < 1.0f) {
                scan_show_curve.eval_linear(fx->scan_values.t, &fx->scan_values.scalex);
            } else {
                scan_show_curve.eval_linear(1.0f, &fx->scan_values.scalex);
                fx->scan_state = SCAN_HOLD;
            }
            break;

        case SCAN_HIDE:
            fx->scan_values.t += fx->scan_age_rate * dt;
            if (fx->scan_values.t < 1.0f) {
                scan_hide_curve.eval_linear(fx->scan_values.t, &fx->scan_values.scalex);
            } else {
                fx->scan_state = SCAN_NOT;
                if (fx->laser_light_volume.active()) {
                    fx->laser_light_volume.deactivate();
                }
                return;
            }
            break;
        }

        fx->laser_v = xrmod(fx->laser_v + 35.0f * fx->scan_values.uvvel * dt);
        fx->laser_uvmat.pos.y = 0.5f * isin(fx->laser_v);

        F32 intensity = fx->scan_values.intensity;
        if (intensity > 1.0f) {
            intensity = 1.0f;
        }

#if IN_JUL19
        fx->laser_light_volume.color.r = (U8)(tweak::scan::light_color.r * intensity + 0.5f);
        fx->laser_light_volume.color.g = (U8)(tweak::scan::light_color.g * intensity + 0.5f);
        fx->laser_light_volume.color.b = (U8)(tweak::scan::light_color.b * intensity + 0.5f);
        fx->laser_light_volume.color.a = (U8)((tweak::scan::light_color.a - 128.0f) * intensity + 128.5f);
#else
        fx->laser_light_volume.color.r = (U8)(melee_bot_tweak::scan::light_color.r * intensity + 0.5f);
        fx->laser_light_volume.color.g = (U8)(melee_bot_tweak::scan::light_color.g * intensity + 0.5f);
        fx->laser_light_volume.color.b = (U8)(melee_bot_tweak::scan::light_color.b * intensity + 0.5f);
        fx->laser_light_volume.color.a = (U8)((melee_bot_tweak::scan::light_color.a - 128.0f) * intensity + 128.5f);
#endif
    }

    void melee_bot::prepare_render_scan()
    {
        if (fx->scan_state == SCAN_NOT) {
            return;
        }

        xMat4x3& mat = *(xMat4x3*)fx->laser_model->Mat;
        xModelGetBoneMat(mat, *model, 13);

        xVec3 offset = { 0.0f, -0.25f, 0.2f };
        xMat3x3RMulVec(&offset, &mat, &offset);
        mat.pos += offset;

        xVec3& scale = fx->laser_model->Scale;
        scale.x = 0.02f * fx->scan_values.scalex;
        scale.y = 1.5f * fx->scan_values.scaley;
        scale.z = fx->scan_values.scalez;

        RpAtomic* laser_atomic = fx->laser_model->Data;
        xSphere& laser_sphere = *(xSphere*)&laser_atomic->boundingSphere;
        xSphere& laser_wsphere = *(xSphere*)&laser_atomic->worldBoundingSphere;
        xMat4x3Toworld(&laser_wsphere.center, &mat, &laser_sphere.center);
        laser_wsphere.r = laser_sphere.r * MAX3(scale.x, scale.y, scale.z);

        RpAtomic* volume_atomic = fx->volume_model->Data;
        fx->laser_light_volume.model->Scale = scale;
        volume_atomic->worldBoundingSphere = laser_atomic->worldBoundingSphere;

        fx->laser_model->Flags |= ModelInstance_ExternalColor;
#if IN_JUL19
        fx->laser_model->RedMultiplier =
            (1.0f / 255.0f) * tweak::scan::laser_color.r * fx->scan_values.intensity;
        fx->laser_model->GreenMultiplier =
            (1.0f / 255.0f) * tweak::scan::laser_color.g * fx->scan_values.intensity;
        fx->laser_model->BlueMultiplier =
            (1.0f / 255.0f) * tweak::scan::laser_color.b * fx->scan_values.intensity;
        fx->laser_model->Alpha = (1.0f / 255.0f) * tweak::scan::laser_color.a * fx->scan_values.glow;
#else
        fx->laser_model->RedMultiplier =
            (1.0f / 255.0f) * melee_bot_tweak::scan::laser_color.r * fx->scan_values.intensity;
        fx->laser_model->GreenMultiplier =
            (1.0f / 255.0f) * melee_bot_tweak::scan::laser_color.g * fx->scan_values.intensity;
        fx->laser_model->BlueMultiplier =
            (1.0f / 255.0f) * melee_bot_tweak::scan::laser_color.b * fx->scan_values.intensity;
        fx->laser_model->Alpha = (1.0f / 255.0f) * melee_bot_tweak::scan::laser_color.a * fx->scan_values.glow;
#endif

        if (fx->laser_model->RedMultiplier > 1.0f) {
            fx->laser_model->RedMultiplier = 1.0f;
        }
        if (fx->laser_model->GreenMultiplier > 1.0f) {
            fx->laser_model->GreenMultiplier = 1.0f;
        }
        if (fx->laser_model->BlueMultiplier > 1.0f) {
            fx->laser_model->BlueMultiplier = 1.0f;
        }
        if (fx->laser_model->Alpha > 1.0f) {
            fx->laser_model->Alpha = 1.0f;
        }
    }

    void melee_bot::render_scan()
    {
        if (fx->scan_state == SCAN_NOT) {
            return;
        }

        zRenderState(SDRS_LaserBeam);
        xFXHighDynamicRangeBrighten(true);
        xFXHighDynamicRangeSetGlowClamp(xFXHighDynamicRangeGetBackgroundGlow());

        fx->laser_model->Flags |= ModelInstance_Render | ModelInstance_Eval;
        uvanim_set_matrix(fx->laser_model->Data, &fx->laser_uvmat);
        xModelRenderSingle(fx->laser_model);
        fx->laser_model->Flags &= (U16)~(ModelInstance_Render | ModelInstance_Eval);

        xFXHighDynamicRangeResetGlowClamp();
        xFXHighDynamicRangeBrighten(false);
    }

    void melee_bot::render_blur()
    {
        if (fx != NULL) {
            xModelRender(fx->blur_model2);
        }
    }
} // namespace zNPC
