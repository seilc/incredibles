#include "xCommon.h"
#include "zNPCFriendly.h"

#include "zRocket.h"
#include "zGlobals.h"
#include "zScene.h"
#include "zSymbol.h"
#include "zTaskBox.h"
#include "xEvent.h"
#include "xJaw.h"

namespace zNPC
{
    static z::JetParticleSystem::config fire_config;

    speak::speak()
    {
        speaking = false;
    }

    // GUESSED NAMES: args
    bool speak::system_event(xBase*, xBase*, U32 toEvent, const F32*, xBase*, U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventNPCSpeakStart:
            speaking = true;
            soundgroup = xSndMgrGetSoundGroup(toParamWidgetID);
            jawdata = xJaw_FindData(xSndMgrGetSoundId(soundgroup, 0));
            tmr_minTalk = 0.25f;
            jawtime = 0.0f;
            return false;
        case eEventNPCSpeakStop:
            speaking = false;
            return false;
        }
        return true;
    }

    void speak::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SP_L_Talk01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void speak::enter_state(const behavior_implementation<common>*)
    {
        jawtime = 0.0f;
        tmr_cycleAnim = 5.0f;
        tmr_minTalk = 0.25f;
        if (soundgroup != ISND_INVALID_SND_GROUP_HANDLE) {
            soundhandle = xSndMgrPlay(soundgroup, 0, NULL);
        }
        set_state("SP_L_Talk01", 0.15f, NULL);
    }

    void speak::exit_state()
    {
        tmr_minTalk = 0.0f;
        speaking = false;
        xSndMgrStop(soundhandle);
    }

    void speak::reset()
    {
        speaking = false;
    }

    void speak::setup()
    {
        owner->get_parameter("Talkative", &talkative, true);
        if (talkative) {
            owner->get_parameter("MaxTalkDistance", &max_talk_distance_2, 6.0f);
            max_talk_distance_2 = xsqr(max_talk_distance_2);
            owner->get_parameter("StartConversationDistance", &speak_distance_2, 6.0f);
            speak_distance_2 = xsqr(speak_distance_2);
            z::symbol::register_symbol("L1_BUTTON", "fx_glyph_talk");
            task = (ztaskbox*)zSceneFindObject(owner->npc_asset->taskWidgetPrime);
            npc_move::setup();
        }
    }

    void speak::update(F32 dt)
    {
        xVec3 dir = owner->get_target_pos() - *xEntGetPos(owner); // GUESSED NAME
        if (dir.y > 6.0f || dir.length2() > max_talk_distance_2) {
            speaking = false;
        }
        dir.safe_normalize(owner->frame->mat.at);
        turn_to_face(&dir, dt);
        tmr_minTalk -= dt;
        tmr_cycleAnim -= dt;
        if (jawdata) {
            xprintf("jawtime = %.2f\n", jawtime);
            jawtime += dt;
            F32 jawval = xJaw_EvalData(jawdata, jawtime); // GUESSED NAME
            owner->model->Anim->Single->BilinearLerp[0] = jawval;
            xprintf("jawval = %.2f\n", jawval);
        } else {
            owner->model->Anim->Single->BilinearLerp[0] = 1.0f;
        }
    }

    void speak::render()
    {
        if (draw_talk_symbol) {
            z::symbol::render(owner->frame->mat.pos + owner->frame->mat.up * 2.0f, "L1_BUTTON");
        }
    }

    bool speak::runnable(F32)
    {
        draw_talk_symbol = false;
        if (!talkative) {
            return false;
        }
        if (speaking || tmr_minTalk > 0.0f) {
            return true;
        }
        if (!task || !task->enabled()) {
            return false;
        }
        if ((owner->get_target_pos() - *xEntGetPos(owner)).length2() < speak_distance_2) {
            draw_talk_symbol = true;
            if (!globals.player.ControlOff && (globals.pad0->pressed & k_XPAD_R1) && task) {
                task->start_talk(owner);
            }
        }
        return false;
    }

    void idle::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "ID_L_Idle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void idle::enter_state(const behavior_implementation<common>*)
    {
        set_state("ID_L_Idle01", 0.3f, NULL);
    }

#if !IN_JUL19
    void buddy_anim::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "BA_L_Cycle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "BA_T_Hit01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void buddy_anim::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "BA_T_Hit01", "BA_L_Cycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f,
                                0, 0, 0.1f);
    }

    void buddy_anim::enter_state(const behavior_implementation<common>*)
    {
        set_state("BA_L_Cycle01", 0.15f, NULL);
    }

    bool buddy_anim::system_event(xBase*, xBase*, U32 toEvent, const F32* toParam, xBase*, U32)
    {
        switch (toEvent) {
        case eEventHit:
            set_state("BA_T_Hit01", toParam[0], NULL);
            break;
        }
        return true;
    }
#endif

    friendly::friendly()
    {
#if IN_JUL19
        add_behavior(&idle_state, 0);
        add_behavior(&speak_state, 1);
#else
        add_behavior(&anim_state, -1);
#endif
    }

    void friendly::setup()
    {
        common::setup();
        z::JetParticleSystem::setup();
        jet_offset = 0.1f;
        fire_config = z::JetParticleSystem::default_config;
#if IN_JUL19
        fire_config.fade_start = 0.1f;
#else
        fire_config.fade_start = 0.0f;
#endif
        fire_config.max_life = 0.1f;
        fire_config.slow = 0.0f;
        fire_config.start_velocity.y = 0.0f;
        fire_config.g = 70;
        fire_config.min_life = 0.2f;
        fire_config.min_size = 0.1f;
        fire_config.normal_emit_speed = 0.6f;
        fire_config.r = 70;
        fire_config.size_delta = 1.0f;
        fire_config.velocity = 1.7f;
        left_emit_remaining = 0.0f;
        right_emit_remaining = 0.0f;
        left_jet_bone = 50;
        right_jet_bone = 54;
    }

    void friendly::reset()
    {
        common::reset();
        left_emit_remaining = 0.0f;
        right_emit_remaining = 0.0f;
    }

    void friendly::update_npc(F32 dt)
    {
        common::update_npc(dt);
        xVec3 left_pos = get_bone_world_position(left_jet_bone);
        xVec3 right_pos = get_bone_world_position(right_jet_bone);
        xVec3 left_dir = get_bone_world_direction(left_jet_bone, -g_Y3);
        xVec3 right_dir = get_bone_world_direction(right_jet_bone, -g_Y3);
        left_pos += left_dir * jet_offset;
        right_pos += right_dir * jet_offset;
        z::JetParticleSystem::emit(left_pos, left_dir, left_emit_remaining, g_O3, dt,
                                   (xMat4x3*)model->Mat, &fire_config);
        z::JetParticleSystem::emit(right_pos, right_dir, right_emit_remaining, g_O3, dt,
                                   (xMat4x3*)model->Mat, &fire_config);
    }
} // namespace zNPC
