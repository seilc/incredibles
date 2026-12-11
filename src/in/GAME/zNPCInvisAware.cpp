#include "xCommon.h"
#include "zNPCInvisAware.h"

#include "xCam.h"
#include "xEvent.h"
#include "xIm3DHelper.h"
#include "xOneLinerManager.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xString.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zNPCShooter.h"
#include "zScene.h"
#include "zUIIncredibles.h"

namespace
{
    RwRaster* exclamation;
    RwRaster* question;
#if !IN_JUL19
    xBase* alert_counter;
#endif
} // namespace

namespace zNPC
{
    void activating::setup()
    {
        move::setup();
        owner->get_parameter("ActivationDelay", &activationDelay, 3.0f);
        reset();
    }

    void activating::reset()
    {
        activationTimer = activationDelay;
    }

    void activating::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "AC_L_Point01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    bool activating::runnable(F32 dt)
    {
        return activationTimer > 0.0f && owner->senses.HasTarget();
    }

    void activating::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state("AC_L_Point01", 0.15f, NULL);
    }

    void activating::update(F32 dt)
    {
        turn_to_face(&owner->senses.targetDir, dt);
    }

#if !IN_JUL19
    void violet_enemy::set_state(eVioletEnemyState new_state)
    {
        if (new_state == eVioletEnemyState_SURPRISED) {
            if (state != eVioletEnemyState_SURPRISED) {
                ZPLAYER->pOneLinerSys->Inform(eOL_DETECTED, (void*)NULL, -1.0f);
                if (alert_counter != NULL) {
                    zEntEvent(alert_counter, eEventIncrement);
                }
            }
        } else if (state == eVioletEnemyState_SURPRISED) {
            if (alert_counter != NULL) {
                zEntEvent(alert_counter, eEventDecrement);
            }
        }
        state = new_state;
    }
#endif

    void violet_enemy::render_extra()
    {
        if (state != eVioletEnemyState_NONE) {
            xVec3 width;
            xVec3Cross(width, globals.cam->mat.at, xVec3::m_UnitAxisY);
            xVec3 up;
            xVec3Cross(up, globals.cam->mat.at, width);
            xVec3ScaleC(up, 0.4f);
            xVec3ScaleC(width, 0.4f);

            xVec3 pos;
            xVec3Copy(&pos, &frame->mat.pos);
            pos.y += 2.5f;

            U32 old_cull = xIm3DHelperSetRenderState(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
            U32 old_src = xIm3DHelperSetRenderState(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
            U32 old_dst = xIm3DHelperSetRenderState(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);

            if (state == eVioletEnemyState_SURPRISED) {
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, exclamation);
            } else if (state == eVioletEnemyState_PUZZLED) {
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, question);
            }

            RwIm3DVertex vert[4];
            xIm3DHelperMakeQuadStrip(vert, pos, width, up, g_WHITE);
#if IN_JUL19
            RwIm3DTransform(vert, 4, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
            RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
            RwIm3DEnd();
#else
            xIMRenderLegacy(vert, 4, NULL, rwPRIMTYPETRISTRIP);
#endif

            xIm3DHelperRestoreRenderState(old_cull, rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
            xIm3DHelperRestoreRenderState(old_src, rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
            xIm3DHelperRestoreRenderState(old_dst, rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
        }

        common::render_extra();
    }

    void search::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SR_L_Search01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void search::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        ((violet_enemy*)owner)->set_state(eVioletEnemyState_PUZZLED);
        set_state("SR_L_Search01", 0.15f, NULL);
        stats::add("Enemies Avoided", 1.0f);
    }

    void search::setup()
    {
        owner->get_parameter("AlertTime", &max_alert_time, 24.0f);
        alert_timer = 0.0f;
    }

    bool search::runnable(F32 dt)
    {
        alert_timer -= dt;
        return searching();
    }

    void search::reset()
    {
        alert_timer = 0.0f;
    }

    void search::exit_state()
    {
        ((violet_enemy*)owner)->set_state(eVioletEnemyState_NONE);
    }

    void violet_shoot::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "VS_T_Notice01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "VS_L_Turn01", AnimState_EndLoop, 0x2, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "VS_T_WhosThere01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
        xAnimTableNewState(table, "VS_T_Fire01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "VS_L_FirePause01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "VS_L_WaitWatch01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void violet_shoot::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "VS_T_Notice01", "VS_L_Turn01", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "VS_L_Turn01", "VS_T_Fire01", anshould_fire, anfire, 0, 0, 0.0f, 0.0f, 1, 0,
                                0.1f);
        xAnimTableNewTransition(table, "VS_L_Turn01", "VS_T_WhosThere01", anis_facing_player, anconfuse, 0, 0,
                                0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "VS_T_WhosThere01", "VS_T_Fire01", NULL, anfire, AnimTransition_Default, 0,
                                0.0f, 0.0f, 0, 0, 0.1f);
#if IN_JUL19
        xAnimTableNewTransition(table, "VS_T_Fire01", "VS_L_FirePause01", anis_visible, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
#else
        xAnimTableNewTransition(table, "VS_T_Fire01", "VS_L_FirePause01", anis_visible, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
#endif
        xAnimTableNewTransition(table, "VS_T_Fire01", "VS_L_WaitWatch01", NULL, anwait, AnimTransition_Default, 0,
                                0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "VS_L_FirePause01", "VS_L_WaitWatch01", anis_invisible, anwait, 0, 0, 0.0f,
                                0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "VS_L_FirePause01", "VS_T_Fire01", anis_timer_up, anfire, 0, 0, 0.0f, 0.0f,
                                1, 0, 0.1f);
    }

    U32 violet_shoot::confuse(xAnimTransition* tran, xAnimSingle* anim)
    {
        ((violet_enemy*)owner)->set_state(eVioletEnemyState_PUZZLED);
        stats::add("Gazes Dodged", 1.0f);
        return 0;
    }

    U32 violet_shoot::is_facing_player(xAnimTransition* tran, xAnimSingle* anim)
    {
        return facing_player;
    }

    U32 violet_shoot::should_fire(xAnimTransition* tran, xAnimSingle* anim)
    {
        return facing_player && (ZPLAYER->IsVisible() || owner->get_target_dist() < shoot_first_radius ||
                                 search_state.searching());
    }

    U32 violet_shoot::wait(xAnimTransition* tran, xAnimSingle* anim)
    {
        shooting = false;
        search_state.start_search();
        return 0;
    }

    U32 violet_shoot::is_visible(xAnimTransition* tran, xAnimSingle* anim)
    {
        return ZPLAYER->IsVisible() && owner->senses.CanSeeTarget();
    }

    U32 violet_shoot::is_invisible(xAnimTransition* tran, xAnimSingle* anim)
    {
        return !is_visible(tran, anim);
    }

    U32 violet_shoot::is_timer_up(xAnimTransition* tran, xAnimSingle* anim)
    {
        return shot_timer < 0.0f;
    }

    U32 violet_shoot::fire(xAnimTransition* tran, xAnimSingle* anim)
    {
        facing_player = false;
        shot_timer = shot_delay;

        for (S32 i = 0; i < laser_bones.size(); i++) {
            xVec3 dir;
            if (ZPLAYER->IsVisible()) {
                xVec3Sub(dir, owner->get_aim_pos(), laser_bones[i].get_position());
                dir.normalize();
            } else {
                dir = estimate_fire_dir(owner->frame->mat.pos, owner->frame->mat.at, laser_bones[i].get_position(),
                                        owner->get_aim_pos().y, owner->get_target_dist_2d());
            }

            laser_bones[i].fire(dir, 0.0f);
            stats::add("Daring Escapes", 1.0f);
        }

        return 0;
    }

    void violet_shoot::update(F32 dt)
    {
        if (xEntGetAnimFlags(owner) & 0x2) {
            F32 angle_diff = xabs(face_player(dt, -1.0f));
            if ((ZPLAYER->IsVisible() && angle_diff < angle_diff_coeff * max_angle_diff_seen) ||
                (!ZPLAYER->IsVisible() && angle_diff < angle_diff_coeff * max_angle_diff_unseen)) {
                owner->senses.nextLOSCheckTime = 0.0f;
                owner->senses.Update(owner, 0.0f);
                facing_player = true;
#if IN_JUL19
                angle_diff_coeff *= accuracy_adjuster;
#else
                angle_diff_coeff = MAX(0.02f, accuracy_adjuster * angle_diff_coeff);
#endif
            }
        } else if (xEntGetAnimFlags(owner) & 0x40) {
            shot_timer -= dt;
            face_player(dt, -1.0f);
        }
    }

    void violet_shoot::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        old_violet_pos = owner->senses.aimPos;
        set_state("VS_T_Notice01", 0.15f, NULL);
        facing_player = false;
        shooting = true;
        shot_timer = 0.0f;
        if (!search_state.searching()) {
            angle_diff_coeff = 1.0f;
        }
        ((violet_enemy*)owner)->set_state(eVioletEnemyState_SURPRISED);
    }

    bool violet_shoot::runnable(F32 dt)
    {
        return owner->senses.HasTarget() || shooting;
    }

    void violet_shoot::setup()
    {
#if !IN_JUL19
        angle_diff_coeff = 1.0f;
#endif
        move::setup();
        owner->get_parameter("ShootFirstRadius", &shoot_first_radius, 10.0f);
        owner->get_parameter("AngleDiffForFacingSeen", &max_angle_diff_seen, 10.0f);
        owner->get_parameter("AngleDiffForFacingUnseen", &max_angle_diff_unseen, 30.0f);
        owner->get_parameter("ShotDelay", &shot_delay, 0.15f);
        owner->get_parameter("AccuracyAdjuster", &accuracy_adjuster, 0.5f);
        max_angle_diff_seen = DEG2RAD(max_angle_diff_seen);
        max_angle_diff_unseen = DEG2RAD(max_angle_diff_unseen);
    }

    void violet_shoot::init()
    {
        owner->add_behavior(&laser_bones, -1);
        laser_bones.init();
    }

    void violet_shoot::exit_state()
    {
        ((violet_enemy*)owner)->set_state(eVioletEnemyState_NONE);
    }

    void violet_shoot::reset()
    {
        shooting = false;
#if !IN_JUL19
        angle_diff_coeff = 1.0f;
#endif
        move::reset();
    }

    void violet_attack::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        ((violet_enemy*)owner)->set_state(eVioletEnemyState_SURPRISED);
        run_attack::enter_state(prev_behavior);
    }

    void violet_attack::exit_state()
    {
        ((violet_enemy*)owner)->set_state(eVioletEnemyState_NONE);
        search_state.start_search();
    }

    violet_gun::violet_gun() : shoot_state(search_state), attack_state(search_state)
    {
        add_behavior(&defend_state, -1);
        add_behavior(&patrol_state, -1);
        add_behavior(&search_state, -1);
        add_behavior(&shoot_state, -1);
        add_behavior(&attack_state, -1);
#if !IN_JUL19
        add_behavior(&damage_state, -1);
#endif
        senses.updateVarsAlways = false;
    }

#if !IN_JUL19
    void violet_gun::setup()
    {
        violet_enemy::setup();
        alert_counter = zSceneFindObject(xStrHash("ALERT_COUNTER"));
    }

    void violet_gun::reset()
    {
        violet_enemy::reset();
        patrol_state.set_state("PT_L_Patrol01", 0.15f, NULL);
    }
#endif

    void violet_gun::static_scene_setup()
    {
        RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("question"));
        question = texture != NULL ? texture->raster : NULL;
        texture = (RwTexture*)xSTFindAsset(xStrHash("exclamation"));
        exclamation = texture != NULL ? texture->raster : NULL;
    }

    void alarm::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "AL_L_Siren01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void alarm::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state("AL_L_Siren01", 0.15f, NULL);
        zEntEvent(owner, eEventNPCAlert);
        security_bird* pBird = (security_bird*)owner;
        pBird->hAlarm = xSndMgrPlay(security_bird::hAlarmGroup, xSnd_FOLLOW, NULL, NULL, pBird);
    }

    void alarm::update(F32 dt)
    {
        face_player(dt, -1.0f);
    }

    xSndGroupHandle security_bird::hAlarmGroup = ISND_INVALID_SND_GROUP_HANDLE;

    security_bird::security_bird()
    {
        manager.set_manual_update(true);
        add_behavior(&idle_state, -1);
        add_behavior(&reaction_state, -1);
        add_behavior(&alarm_state, -1);
        hAlarmGroup = xSndMgrGetSoundGroup(xStrHash("Alarm"));
        hAlarm = XSNDMGR_INVALID_SND_HANDLE;
    }

    void security_bird::setup()
    {
        common::setup();
        senses.updateVarsAlways = false;
        get_parameter("reactionTime", &reactionTime, 3.0f);
    }

    bool security_bird::system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                                     U32 to_param_widget_id)
    {
        return common::system_event(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
    }

    void security_bird::update_npc(F32 dt)
    {
        common::update_npc(dt);
    }

    void security_bird::BehaviorUpdate(F32 dt)
    {
        behavior* current = get_current_behavior();
        if (current == NULL) {
            set_behavior(&idle_state);
        } else if (current == &idle_state && senses.CanSeeTarget()) {
            set_behavior(&reaction_state);
            behaviorTimer = 0.0f;
        }

        if (current == &reaction_state) {
            behaviorTimer += dt;
            if (behaviorTimer > reactionTime) {
                set_behavior(&alarm_state);
            } else if (!senses.CanSeeTarget()) {
                set_behavior(NULL);
                if (hAlarm != XSNDMGR_INVALID_SND_HANDLE) {
                    xSndMgrStop(hAlarm);
                }
            }
        }
    }
} // namespace zNPC
