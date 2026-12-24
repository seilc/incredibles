#include "xCommon.h"
#include "zNPCCommon.h"

#include "xOneLinerManager.h"
#include "zScene.h"
#include "zCombatSystem.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zTransient.h"
#include "xstransvc.h"
#include "zGrid.h"
#include "zCombo.h"
#include "zNPCTypes.h"
#include "zUIIncredibles.h"
#include "xEvent.h"
#include "zDuplicator.h"
#include "xString.h"
#include "zNPCCombat.h"
#include "xModelAsset.h"

#include "decomp.h"

#include <string.h>

#define MAX_TRANSIENT_HITS 8 // GUESSED NAME

DECOMP_FORCEFLOAT(0.0f)
DECOMP_FORCEFLOAT(1.0f)
DECOMP_FORCEFLOAT(EPSILON)
DECOMP_FORCEBLOCK(() { xMat3x3RMulVec(NULL, NULL, NULL); })

namespace
{
    void scale_model(xModelInstance* model, F32 scale)
    {
        if (scale == 1.0f) {
            return;
        }

        do {
            model->Scale.assign(scale);
            model = model->Next;
        } while (model);
    }
} // namespace

namespace zNPC
{
    static xBase* update_cull_cb(xBase* b, zScene*, void*)
    {
        ((common*)b)->set_update_cull();
        return b;
    }

    void set_update_cull()
    {
        zSceneForAllBase(update_cull_cb, eBaseTypeNPC);
    }

    namespace
    {
        void update_wrapper(xEnt* ent, xScene* xscn, F32 dt)
        {
            if (!xEntIsVisible(ent)) {
                return;
            }

            if (ent->model && ent->frame) {
                xVec3Copy(&ent->frame->oldvel, &ent->frame->vel);
                ent->frame->oldmat = ent->frame->mat;
                xRotCopy(&ent->frame->oldrot, &ent->frame->rot);

                xMat4x3Copy(&ent->frame->mat, xModelGetFrame(ent->model));
                xVec3Init(ent->frame->setDpos(), 0.0f, 0.0f, 0.0f);
                ent->frame->mode = 0;
            }

            if (((common*)ent)->alive()) {
                common* npc = (common*)ent;

                npc->update_npc(dt);

                if (npc->commonFlags.cast_shadow && !npc->commonFlags.complex_shadow &&
#if IN_JUL19
                    npc->simpShadow_embedded.alpha != 0) {
#else
                    npc->simpShadow->alpha != 0) {
#endif
                    xShadowSimple_Add(npc->simpShadow, npc, npc->shadow_radius);
                }
            }

            if (((common*)ent)->alive()) {
                if (ent->model) {
                    xModelUpdate(ent->model, dt);
                }

                if (zCombatGetFrom(ent)) {
                    zCombatSystemUpdateEntity(ent, dt);
                }
            }

            xEntEndUpdate(ent, xscn, dt);
        }

        void move_wrapper(xEnt* ent, xScene*, F32, xEntFrame*)
        {
            if (((common*)ent)->alive())
                ((common*)ent)->move();
        }

        void bupdate_wrapper(xEnt* ent, xVec3*)
        {
            if (((common*)ent)->alive())
                ((common*)ent)->update_bounds();
        }

        void event_wrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                           xBase* toParamWidget, U32 toParamWidgetID)
        {
            ((common*)to)->system_event(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
        }

        void render_wrapper(xEnt* ent)
        {
            if (xEntIsVisible(ent) && !(ent->model->Flags & ModelInstance_NoRender)) {
                ((common*)ent)->render_npc();
            }
        }
    } // namespace

    common::common()
    {
    }

    common::~common()
    {
        manager.exit();
    }

    void common::apply_anim_physics()
    {
        if (model->Anim && model->Anim->Single->SingleFlags & AnimSingle_PhysDisp) {
            model->Anim->Single->State->Speed = move_speed_multiply;
            model->Anim->Single->CurrentSpeed = move_speed_multiply;

            xVec3 disp;
            xMat3x3RMulVec(&disp, &frame->mat, &model->Anim->Single->PhysDisp);
            xVec3AddTo(frame->setDpos(), disp);

            xVec3Init(&model->Anim->Single->PhysDisp, 0.0f, 0.0f, 0.0f);
        }
    }

    bool common::can_attack()
    {
#if IN_JUL19
        if (globals.player.ControlOff) {
#else
        if (globals.player.ControlOff && invincible) {
#endif
            return false;
        }

#if !IN_JUL19
        return can_attack_cinematic();
    }

    bool common::can_attack_cinematic()
    {
#endif
        if (group_data) {
            return group_data->can_attack();
        }

        return true;
    }

    void common::check_transient_damage()
    {
        zTransient::damage_result hits[MAX_TRANSIENT_HITS];
        xBox box;

        xBoundGetBox(box, bound);

        S32 hits_found = zTransient::check_damage(hits, box, MAX_TRANSIENT_HITS, 8, 3);

        zTransient::damage_result* hit = hits;
        zTransient::damage_result* end_hit = hits + hits_found;

        while (hit != end_hit) {
            if (xBoundHitsBound(bound, hit->bound)) {
                xVec3* npccenter = xBoundCenter(&bound);
                xVec3* hitcenter = xBoundCenter(&hit->bound);

                xVec3 hitdir = { npccenter->x - hitcenter->x, npccenter->y - hitcenter->y, npccenter->z - hitcenter->z };

                hitdir.up_normalize();

                zCombatDamageInfo info;
                info.from = NULL;
                info.damage = (S32)hit->damage;
                info.source = hit->source;
                info.target = zHT_GENERAL;
                info.knockback.x = hitdir.x * hit->knockback;
                info.knockback.y = hitdir.y * hit->knockback;
                info.knockback.z = hitdir.z * hit->knockback;
                info.hitLocation = *hitcenter;

                zCombatDamage(this, info);
            }
            hit++;
        }
    }

    void common::update_npc(F32 dt)
    {
        check_transient_damage();

        senses.Update(this, dt);
        BehaviorUpdate(dt);

        apply_anim_physics();

#if !IN_JUL19
        if (!alive()) {
            return;
        }
#endif

        manager.update(dt);

#if !IN_JUL19
        if (!alive()) {
            return;
        }
#endif

        if (navigation_behavior) {
            navigation_behavior->collide(dt);
            navigation_behavior->apply_dpos(dt);
            navigation_behavior->update_stuck(dt);
        }

        base::update_npc(dt);

#if IN_JUL19
        if (senses.targetDist <= near_target_radius) {
#else
        if (senses.targetDist <= near_target_radius &&
            (!get_combat() || get_combat()->currentHitPoints > 0)) {
#endif
            ZPLAYER->SetEnemyIsNear(true);
        }
    }

    void common::add_states(xAnimTable* table)
    {
        manager.add_states(table);
    }

    void common::add_transitions(xAnimTable* table)
    {
        manager.add_transitions(table);
    }

    zCombat* common::get_combat()
    {
        return zCombatGetFrom(this);
    }

    void common::deliver_damage(const zCombatDamageInfo& damageInfo)
    {
        if (damageInfo.from && damageInfo.from->baseType == eBaseTypeNPC) {
            switch (damageInfo.source) {
            case zHS_MELEE_HIGH:
            case zHS_MELEE_MID:
            case zHS_MELEE_LOW:
            case zHS_MELEE_UP:
            case zHS_MELEE_BACK:
                return;
            }
        }

        if (damageInfo.from == this)
            return;

        zCombat* combat = get_combat();

        if (!combat) {
            return;
        }
        combat->currentHitPoints -= damageInfo.damage;

        if (combat->currentHitPoints <= 0) {
            combat->currentHitPoints = 0;
        }

        combat->lastHitDamage = damageInfo.damage;
        combat->lastHitSource = damageInfo.source;
        combat->lastHitTarget = damageInfo.target;

        if (ZPLAYER == damageInfo.from) {
            if (is_human()) {
                ZPLAYER->pOneLinerSys->Inform(eOL_STRUCK_HUMANS, this, -1.0f);
            } else {
                ZPLAYER->pOneLinerSys->Inform(eOL_STRUCK_ROBOTS, this, -1.0f);
            }
        }
    }

    bool common::valid_damage(const zCombatDamageInfo& damageInfo)
    {
#if IN_JUL19
        if (invincible) {
#else
        if (commonFlags.invincible) {
#endif
            return false;
        }

        if (!damageInfo.from)
            return true;

        if (damageInfo.from->baseType == eBaseTypeNPC) {
            switch (damageInfo.source) {
            case zHS_MELEE_HIGH:
            case zHS_MELEE_MID:
            case zHS_MELEE_LOW:
            case zHS_MELEE_UP:
            case zHS_MELEE_BACK:
                return false;
            }
        }

        return damageInfo.from != this;
    }

    void common::damage(const zCombatDamageInfo& damageInfo)
    {
        if (!valid_damage(damageInfo)) {
            return;
        }

        zCombatDamageInfo newInfo = damageInfo;

        manager.damage(newInfo);
        deliver_damage(newInfo);
    }

    void common::scene_setup()
    {
        manager.scene_setup();
    }

    void common::BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
    {
        ((common*)play->Object)->before_anim_matrices(play, quat, tran, boneCount);
    }

    void common::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
    {
        manager.before_anim_matrices(play, quat, tran, boneCount);
    }

    void common::init_npc(xEntAsset* asset)
    {
        duplicator = NULL;
#if !IN_JUL19
        shadow_cache_fudge_factor = 1.5f;
#endif

        xEntInit(this, asset);

        navigation_behavior = NULL;
        collType = k_XENT_COLLTYPE_NPC;
        collLev = k_XENT_COLLLEV_BOUND;
        bound.type = k_XBOUNDTYPE_SPHERE;
        moreFlags |= k_MORE_FLAGS_HITTABLE;
        collis = NULL;
        baseFlags |= k_XBASE_IS_NPC;

        zEntParseModelInfo(this, asset->modelInfoID);
        xEntInitForType(this);

        chkby |= k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC;
        commonFlags.old_chkby = chkby;

        frame = (xEntFrame*)xMEMALLOC(sizeof(xEntFrame), 0);
        memset(frame, 0, sizeof(xEntFrame));

        xEnt::eventFunc = event_wrapper;
        xEnt::update = update_wrapper;
        xEnt::move = move_wrapper;
        xEnt::bupdate = bupdate_wrapper;
        xEnt::render = render_wrapper;

        npc_asset = (xEntNPCAssetIN*)(asset + 1);

        if (linkCount != 0)
            link = (xLinkAsset*)(npc_asset + 1);
        else
            link = NULL;

        global_parameters = zEntGetModelParams(asset->modelInfoID, &global_parameters_size);

        if (npc_asset && npc_asset->settings != 0) {
            U32 bufsize;
            void* info = xSTFindAsset(npc_asset->settings, &bufsize);

            local_parameters_size = bufsize - sizeof(U32);
            local_parameters = (xModelAssetParam*)((U32*)info + 1);
        } else {
            local_parameters_size = 0;
            local_parameters = NULL;
        }

        if (movepoint_asset_id != 0) {
            movepoint = (xMovePoint*)zSceneFindObject(movepoint_asset_id);
        } else {
            movepoint = NULL;
        }

        bool tempBool;

#if !IN_JUL19
        get_parameter("Collision", &tempBool, true);
        get_parameter("NoAttackDuringCinematic", &invincible, true);

        if (!tempBool) {
            chkby &= (U8)~k_XENT_COLLTYPE_PC;
            commonFlags.old_chkby = chkby;
        }
#endif

        simpShadow = NULL;
        entShadow = NULL;

        get_parameter("CastShadow", &tempBool, true);
        commonFlags.cast_shadow = tempBool;

        get_parameter("ComplexShadow", &tempBool, false);
        commonFlags.complex_shadow = tempBool;

#if IN_JUL19
        if (commonFlags.cast_shadow) {
            simpShadow = (xShadowSimpleCache*)xMEMALLOC(sizeof(xShadowSimpleCache), 0);

            if (commonFlags.complex_shadow) {
                entShadow = (xEntShadow*)xMEMALLOC(sizeof(xEntShadow), 0);

                xVec3Copy(&entShadow->pos, &asset->pos);
                xVec3Init(&entShadow->vec, 0.0f, 1.0f, 0.0f);

                entShadow->shadowModel = NULL;
            }
        }
#endif

        manager.init();
    }

    void common::revive()
    {
        activate();
    }

    void common::activate()
    {
        commonFlags.active = true;
        chkby = commonFlags.old_chkby;
#if !IN_JUL19
        penby = k_XENT_COLLTYPE_PC;
#endif

        xGridAdd(&npcs_grid, this);
        xEntShow(this);
    }

    void common::deactivate()
    {
        if (model->Anim) {
            xAnimPlaySetState(model->Anim->Single, xAnimTableGetState(model->Anim->Table, "ERROR"));
        }

        commonFlags.active = false;
        chkby = k_XENT_COLLTYPE_NONE;
#if !IN_JUL19
        penby = k_XENT_COLLTYPE_NONE;
#endif

        xGridRemove(&gridb);
        xEntHide(this);
    }

    void common::imminent_death()
    {
        if (commonFlags.dying) {
            return;
        }

        if (incredi_power_points != 0 && commonFlags.shouldGivePower) {
            S32 powerMult = zCombo_GetPowerMult();

            ZPLAYER->GiveIncrediPower(incredi_power_points * powerMult, false);
        }

        commonFlags.dying = true;
    }

#if IN_JUL19
    void common::kill()
#else
    void common::kill(bool still_collide)
#endif
    {
#if !IN_JUL19
        if (commonFlags.active && get_type() != NPC_TYPE_MINE) {
            stats::add("Killed", 1.0f);
        }
#endif

        imminent_death();

#if IN_JUL19
        deactivate();
#else
        if (!still_collide) {
            deactivate();
        } else {
            commonFlags.active = false;
        }
#endif

        manager.exit_states();
        manager.kill();

#if IN_JUL19
        stats::add("Killed", 1.0f);
#else
        if (navigation_behavior) {
            navigation_behavior->remove();
        }
#endif

        zEntEvent(this, eEventDeath);

        commonFlags.dying = false;
        commonFlags.shouldGivePower = true;
#if !IN_JUL19
        commonFlags.carried = false;
#endif
    }

    bool common::alive()
    {
        return commonFlags.active;
    }

    bool common::grabbable(GrabType grabType)
    {
        if (manager.get_current_behavior()) {
            return manager.get_current_behavior()->grabbable(grabType);
        }

        return false;
    }

    S32 common::grabOffset(xVec3* offset)
    {
        if (offset) {
            xVec3Copy(offset, &grab_offset);
        }

        return grab_bone;
    }

    bool common::punchable()
    {
        if (manager.get_current_behavior()) {
            return manager.get_current_behavior()->punchable();
        }

        return false;
    }

    void common::render_extra()
    {
        if (!xEntIsVisible(this) || (model->Flags & ModelInstance_NoRender)) {
            return;
        }

        manager.render_extra();
    }

    void common::debug_render()
    {
    }

    bool common::system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param,
                              xBase* to_param_widget, U32 to_param_widget_id)
    {
        if (duplicator && from != duplicator && to_event != eEventExplode) {
            zEntEvent(this, duplicator, to_event, to_param, to_param_widget, to_param_widget_id);
        }

        switch (to_event) {
#if !IN_JUL19
        case eEventThrown:
        case eEventDrop:
        {
            commonFlags.carried = false;
            break;
        }
        case eEventPickup:
        {
            commonFlags.carried = true;
            break;
        }
#endif
        case eEventSetSpeed:
        {
            move_speed_multiply = to_param[0];
            break;
        }
        case eEventReset:
        {
            reset();
            break;
        }
        case eEventVisible:
        case eEventFastVisible:
        {
            xEntShow(this);
            break;
        }
        case eEventInvisible:
        case eEventFastInvisible:
        {
            xEntHide(this);
            break;
        }
        case eEventSetUpdateDistance:
        {
            if (globals.updateMgr) {
                if (to_param[0] <= 0.0f) {
                    xUpdateCull_SetCB(globals.updateMgr, this, xUpdateCull_AlwaysTrueCB, NULL);
                } else {
                    FloatAndVoid dist;
                    dist.f = xsqr(to_param[0]);

                    xUpdateCull_SetCB(globals.updateMgr, this, xUpdateCull_DistanceSquaredCB,
                                      dist.v);
                }
            }

            break;
        }
        case eEventSetLightKit:
        {
            xModelSetLightKit(model, (xLightKit*)to_param_widget);
            break;
        }
        case eEventNPCSetActiveOn:
        {
            revive();
            break;
        }
        case eEventNPCSetActiveOff:
        {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            if (ZPLAYER->GetCarriedEntity() != this) {
#endif
                deactivate();
                manager.exit_states();
                manager.kill();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            }
#endif

            break;
        }
        case eEventNPCAlert:
        {
            senses.AlertTargetPos(this, *xEntGetPos(ZPLAYER));
            break;
        }
        case eEventTarget:
        {
            if (to_param_widget && xBaseIsEntity(to_param_widget)) {
                senses.targetEnt = (xEnt*)to_param_widget;
            }

            break;
        }
        case eEventNPCTakeNoDamageOn:
        {
#if IN_JUL19
            invincible = true;
#else
            commonFlags.invincible = true;
#endif
            break;
        }
        case eEventNPCTakeNoDamageOff:
        {
#if IN_JUL19
            invincible = false;
#else
            commonFlags.invincible = false;
#endif
            break;
        }
        case eEventKill:
        {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            if (ZPLAYER->GetCarriedEntity() != this) {
#endif
                zCombat* combat = get_combat();

                if (combat) {
                    zCombatDamageInfo info;
                    info.damage = combat->currentHitPoints;
                    info.from = NULL;
                    info.hitLocation = frame->mat.pos;
                    info.knockback = g_O3;
                    info.source = zHS_GENERAL;
                    info.target = zHT_GENERAL;

                    zCombatDamage(this, info);
                }
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            }
#endif

            break;
        }
#if !IN_JUL19
        case eEventNPCDetectOff:
        {
            senses.canDetect = false;
            break;
        }
        case eEventNPCDetectOn:
        {
            senses.canDetect = true;
            break;
        }
#endif
        case eEventUnknown:
        {
            break;
        }
        }

        return manager.system_event(from, to, to_event, to_param, to_param_widget,
                                    to_param_widget_id);
    }

    void common::set_shadow_strength(F32 percent)
    {
        if (!commonFlags.cast_shadow) {
            return;
        }

        if (commonFlags.complex_shadow) {
            shadow_strength = 0.3f * percent;
        } else {
            if (xeq(percent, 1.0f, EPSILON)) {
#if IN_JUL19
                simpShadow_embedded.alpha = 80;
#else
                simpShadow->alpha = 80;
#endif
            } else {
#if IN_JUL19
                simpShadow_embedded.alpha = 0;
#else
                simpShadow->alpha = 0;
#endif
            }
        }
    }

    void common::setup()
    {
#if !IN_JUL19
        if (!duplicator && get_type() != NPC_TYPE_MINE) {
#endif
            stats::add("Created", 1.0f);
#if !IN_JUL19
        }
#endif

#if IN_JUL19
        invincible = false;
#else
        commonFlags.invincible = false;

        if (commonFlags.cast_shadow) {
            simpShadow = (xShadowSimpleCache*)xMEMALLOC(sizeof(xShadowSimpleCache), 0);

            if (commonFlags.complex_shadow) {
                entShadow = (xEntShadow*)xMEMALLOC(sizeof(xEntShadow), 0);

                xVec3Copy(&entShadow->pos, &asset->pos);
                xVec3Init(&entShadow->vec, 0.0f, 1.0f, 0.0f);

                entShadow->shadowModel = NULL;
            }
        }
#endif

        xEntSetup(this);

        pflags &= (U8)~0x4;

        S32 hit_points;
        const char* table;

        get_parameter("HitPoints", &hit_points, 50);
        get_parameter("MoveSpeedMult", &move_speed_multiply, 1.0f);

        F32 scale = 1.0f;

        get_parameter("Scale", &scale, 1.0f);
        get_parameter("AttackTable", &table, "");

        xEntReset(this);

        frame->drot.axis = xVec3::m_UnitAxisY;
        frame->rot.axis = xVec3::m_UnitAxisY;
        frame->rot.angle = xatan2(frame->mat.at.x, frame->mat.at.z);

        scale_model(model, scale);
        initialize_bounds(scale);

        if (commonFlags.cast_shadow) {
            xShadowSimple_CacheInit(simpShadow, this);

            if (commonFlags.complex_shadow) {
                shadow_strength = 0.3f;
            } else {
                xSphere s;
                xBoundGetSphere(s, bound);

                get_parameter("ShadowRadius", &shadow_radius, 1.25f * s.r);

#if IN_JUL19
                simpShadow_embedded.alpha = 80;
#else
                simpShadow->alpha = 80;
#endif
            }
        }

        xEnt::eventFunc = event_wrapper;
        xEnt::update = update_wrapper;
        xEnt::move = move_wrapper;
        xEnt::bupdate = bupdate_wrapper;
        xEnt::render = render_wrapper;

        get_parameter("IncrediPowerPoints", &incredi_power_points, 0);
        get_parameter("GrabBone", &grab_bone, -1);
        get_parameter("GrabOffset", &grab_offset, g_O3);
        get_parameter("Mass", &mass, 1.0f);

        const char* group_name;
        get_parameter("NPCGroup", &group_name, "default_group");

        group_data = (group*)zSceneFindObject(xStrHash(group_name));

        model->Anim->BeforeAnimMatrices = BeforeAnimMatrices;

        if (model_asset->CombatID != 0) {
            char prefix[128] = {};

            zNPCCombatSetCombat(this, model_asset->CombatID, prefix, xStrHash(table),
                                asset->modelInfoID, hit_points, scale);

            get_parameter("HitPoints", &get_combat()->currentHitPoints, 50);
        } else {
            user_data = NULL;
        }

        senses.Setup(this);
        manager.setup();

        commonFlags.active = xEntIsEnabled(this) != 0;
#if !IN_JUL19
        commonFlags.carried = false;
#endif

        get_parameter("NearPlayerRadius", &near_target_radius, 15.0f);

        if (!alive() || (npc_asset->npcFlags & 0x1)) {
            deactivate();
        }

        switch (get_type()) {
        case NPC_TYPE_MELEE:
        case NPC_TYPE_SHOOTER:
        case NPC_TYPE_VIOLET_GUN:
        case NPC_TYPE_FIRE_STREAMER:
        case NPC_TYPE_WATER_STREAMER:
        case NPC_TYPE_FRIENDLY:
        case NPC_TYPE_MELEE_SHIELDED:
        case NPC_TYPE_LOBBER:
            commonFlags.human = true;
            break;
        default:
            commonFlags.human = false;
            break;
        }
    }

    void common::set_update_cull()
    {
        get_parameter("UpdateCullDistance", &cull_distance, 30.0f);

        cull_distance = xsqr(cull_distance);

        if (cull_distance == 0.0f) {
            xUpdateCull_SetCB(globals.updateMgr, this, xUpdateCull_AlwaysTrueCB, NULL);
        } else {
            FloatAndVoid dist;
            dist.f = cull_distance;

            xUpdateCull_SetCB(globals.updateMgr, this, xUpdateCull_DistanceSquaredCB, dist.v);
        }
    }

    void common::reset()
    {
#if IN_JUL19
        invincible = false;
#endif
        xEntReset(this);

        if (navigation_behavior) {
            navigation_behavior->reset();
        }

        frame->drot.axis = xVec3::m_UnitAxisY;
        frame->rot.axis = xVec3::m_UnitAxisY;
        frame->rot.angle = xatan2(frame->mat.at.x, frame->mat.at.z);

        F32 scale = 1.0f;

        get_parameter("Scale", &scale, 1.0f);

        scale_model(model, scale);
        initialize_bounds(scale);

        chkby = commonFlags.old_chkby;
#if !IN_JUL19
        penby = k_XENT_COLLTYPE_PC;
#endif

        if (commonFlags.cast_shadow) {
            if (commonFlags.complex_shadow) {
                shadow_strength = 0.3f;
            } else {
#if IN_JUL19
                simpShadow_embedded.alpha = 80;
#else
                simpShadow->alpha = 80;
#endif
            }
        }

        if (get_combat()) {
#if IN_JUL19
            get_parameter("HitPoints", &get_combat()->currentHitPoints, 50);
#else
            get_combat()->currentHitPoints = get_combat()->maximumHitPoints;
#endif
        }

        senses.Reset(this);
        manager.reset();

        commonFlags.active = xEntIsEnabled(this);
        commonFlags.dying = false;
        commonFlags.shouldGivePower = true;
        commonFlags.not_throw_target = false;
#if !IN_JUL19
        commonFlags.carried = false;
        commonFlags.invincible = false;
#endif

        if (!alive() || (npc_asset->npcFlags & 0x1)) {
            deactivate();
        }
    }

    void common::render_npc()
    {
        xEntRender(this);
        manager.render();

        zCombat* combat = get_combat();

        if (combat)
            combat->RenderEffectModel(this);
    }

    void init_system()
    {
    }
} // namespace zNPC