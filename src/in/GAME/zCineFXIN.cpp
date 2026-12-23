#include "xCommon.h"
#include "zCineFXIN.h"

#include "iAnim.h"
#include "xModel.h"
#include "xModelBlur.h"
#include "xModelBucket.h"
#include "xString.h"
#include "xstransvc.h"
#include "zCineFX.h"
#include "zCineFXShared.h"
#include "zCutsceneMgr.h"
#include "zExplosion.h"
#include "zFrozoneIce.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zIncrediBallEffect.h"
#include "zMain.h"
#include "zNPCBotLeap.h"
#include "zParticleFXCommon.h"
#include "zParticleSystemHelper.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zRocket.h"
#include "zScene.h"
#include "zShrapnel.h"

struct dust_settings
{
    F32 emit_remaining;
    xVec3 last_position;
    bool birth;
};

struct bomb_glow
{
    F32 delay_start;
    F32 delay_change;
    F32 on_time;
    char* model_name;
    xVec3 scale;
    bool on;
    F32 time;
    F32 delay;
    xModelInstance* model;
};

static void zCinFX_LightDust_Twk(const char*, NCINEntry*)
{
}

static void zCinFX_Smoke_Twk(const char*, NCINEntry*)
{
}

static void zCinFX_Particle_Upd(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        return;
    }

    if (fxrec->flg_stat & NCIN_FXF_START) {
#if IN_JUL19
        dust_settings* settings = (dust_settings*)fxrec->userFXData;
        settings->emit_remaining = 0.0f;
        settings->birth = true;
#else
        if (fxrec->info.fxTypeID == 1) {
            dust_settings* settings = (dust_settings*)fxrec->userFXData;
            settings->emit_remaining = 0.0f;
            settings->birth = true;
        } else if (fxrec->info.fxTypeID == 3) {
            dust_settings* settings = (dust_settings*)fxrec->userFXData;
            settings->emit_remaining = 0.0f;
            settings->birth = true;
        } else {
            *(F32*)fxrec->userFXData = 0.0f;
        }
#endif
    }
}

static void zCinFX_LightDust_AR(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32 animIndex,
#if IN_JUL19
                                U32)
#else
                                U32, U32&)
#endif
{
    S32& idx_animInterest = fxrec->index.idx_anim;

    if (animIndex == idx_animInterest) {
        xVec3 position;

        if (fxrec->index.idx_bone != -1) {
            position = *(xVec3*)&animMat[0].pos + *(xVec3*)&animMat[fxrec->index.idx_bone + 1].pos;

            xVec3 offset = fxrec->basic.pos_A[0];
            xMat3x3RMulVec(&offset, (xMat3x3*)&animMat[fxrec->index.idx_bone + 1], &offset);
            xMat3x3RMulVec(&offset, (xMat3x3*)animMat, &offset);
            position += offset;
        } else {
            position = fxrec->basic.pos_B[0];
        }

        dust_settings* settings = (dust_settings*)fxrec->userFXData;

        if (settings->birth) {
            settings->birth = false;
            settings->last_position = position;
        }

        xVec3 dpos = position - settings->last_position;
        xVec3 velocity = dpos / globals.update_dt;

        zNPC::light_dust::emit(settings->last_position, fxrec->basic.pos_B[1], settings->emit_remaining, velocity,
                               globals.update_dt, (zNPC::light_dust::config*)fxrec->input.fxparm);

        settings->last_position = position;
    }
}

static void zCinFX_Smoke_AR(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32 animIndex,
#if IN_JUL19
                            U32)
#else
                            U32, U32&)
#endif
{
    S32& idx_animInterest = fxrec->index.idx_anim;

    if (animIndex == idx_animInterest) {
        xVec3 position;

        if (fxrec->index.idx_bone != -1) {
            position = *(xVec3*)&animMat[0].pos + *(xVec3*)&animMat[fxrec->index.idx_bone + 1].pos;

            xVec3 offset = fxrec->basic.pos_A[0];
            xMat3x3RMulVec(&offset, (xMat3x3*)&animMat[fxrec->index.idx_bone + 1], &offset);
            xMat3x3RMulVec(&offset, (xMat3x3*)animMat, &offset);
            position += offset;
        } else {
            position = fxrec->basic.pos_B[0];
        }

#if IN_JUL19
        z::smoke_trail::emit(*(F32*)fxrec->userFXData, position, g_O3, globals.update_dt,
                             (z::smoke_trail::smoke_config*)fxrec->input.fxparm);
#else
        dust_settings* settings = (dust_settings*)fxrec->userFXData;

        if (settings->birth) {
            settings->birth = false;
            settings->last_position = position;
        }

        xVec3 dpos = position - settings->last_position;
        xVec3 velocity = dpos / globals.update_dt;

        z::smoke_trail::emit(settings->emit_remaining, position, velocity, globals.update_dt,
                             (z::smoke_trail::smoke_config*)fxrec->input.fxparm);

        settings->last_position = position;
#endif
    }
}

static void zCinFX_Bomb_Glow_Twk(const char*, NCINEntry*)
{
}

static void zCinFX_Bomb_Glow_Upd(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        bomb_glow* glow = (bomb_glow*)fxrec->input.fxparm;

        if (glow->model) {
            xModelInstanceFree(glow->model);
            glow->model = NULL;
        }

        fxrec->flg_stat |= NCIN_FXF_DONE;
    } else if (fxrec->flg_stat & NCIN_FXF_START) {
        bomb_glow* glow = (bomb_glow*)fxrec->input.fxparm;

        glow->time = glow->on_time;
        glow->delay = glow->delay_start;
        glow->on = true;

        RpAtomic* model = (RpAtomic*)xSTFindAsset(xStrHash(glow->model_name));

        if (model) {
            glow->model = xModelInstanceAlloc(model, NULL, 0);

            if (globals.sceneCur->zen->easset->objectLightKit) {
                xLightKit* objLightKit = (xLightKit*)xSTFindAsset(globals.sceneCur->zen->easset->objectLightKit);
                xModelSetLightKit(glow->model, objLightKit);
            }

            glow->model->Pipe.Flags |= eBRIGHT;
            glow->model->Alpha = 0.999f;
        }
    }
}

static void zCinFX_Bomb_Glow_AR(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32 animIndex,
#if IN_JUL19
                                U32)
#else
                                U32, U32&)
#endif
{
    S32& idx_animInterest = fxrec->index.idx_anim;

    if (animIndex == idx_animInterest) {
        bomb_glow* glow = (bomb_glow*)fxrec->input.fxparm;

        glow->time -= globals.update_dt;

        while (glow->time < 0.0f && glow->delay > 0.0f) {
            if (glow->on) {
                glow->time += glow->delay;
                glow->delay = MAX(glow->on_time, glow->delay * glow->delay_change);
            } else {
                glow->time = glow->on_time;
            }

            glow->on = !glow->on;
        }

        if (glow->on && glow->model) {
            xMat4x3Copy((xMat4x3*)glow->model->Mat, (xMat4x3*)animMat);

            xMat3x3 mat;
            xMat3x3Scale(&mat, &glow->scale);
            xMat3x3Mul((xMat3x3*)glow->model->Mat, (xMat3x3*)glow->model->Mat, &mat);
            xModelBucket_Add(glow->model);
        }
    }
}

static void zCinFX_Shrapnel_AR(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic* model, RwMatrix* animMat, U32 animIndex,
#if IN_JUL19
                               U32)
#else
                               U32, U32&)
#endif
{
    if (animIndex == fxrec->index.idx_anim) {
        zShrapnelAsset* shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(fxrec->input.str_fx));
        zShrapnel_CinematicInit(shrapnel, model, animMat, NULL, NULL);
    }
}

static void zCinFX_Explosion_AR(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32 animIndex,
#if IN_JUL19
                                U32)
#else
                                U32, U32&)
#endif
{
    if (animIndex == fxrec->index.idx_anim) {
        S32 type = zExplosion::find_type(xStrHash(fxrec->input.str_fx));
        xVec3 position;

        if (fxrec->index.idx_bone != -1) {
            position = *(xVec3*)&animMat[0].pos + *(xVec3*)&animMat[fxrec->index.idx_bone + 1].pos;
        } else {
            position = fxrec->basic.pos_A[0];
        }

        zExplosion::emit(type, position);
    }
}

struct blur_settings
{
    F32 lifetime;
    F32 alpha;
    F32 fade_time;
    xModelBlur::config_data config;
    xModelInstance* model;
    xModelBlur blur;
    RwMatrix* Mat;
};

static void zCinFX_ModelBlur_Upd(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    blur_settings* settings = (blur_settings*)fxrec->input.fxparm;

    if (killit) {
        if (settings->model) {
            while (settings->model) {
                xModelInstance* next_model = settings->model->Next;
                xModelInstanceFree(settings->model);
                settings->model = next_model;
            }

            settings->model = NULL;
        }

        settings->blur.deactivate();
        fxrec->flg_stat |= NCIN_FXF_DONE;
    } else if (fxrec->flg_stat & NCIN_FXF_START) {
        settings->blur.create();
    }
}

static void zCinFX_ModelBlur_Twk(const char*, NCINEntry*)
{
}

static void zCinFX_ModelBlur_AR(const zCutsceneMgr* csnmgr, NCINEntry* fxrec, RpAtomic* model, RwMatrix* animMat,
#if IN_JUL19
                                U32 animIndex, U32)
#else
                                U32 animIndex, U32, U32&)
#endif
{
    S32& idx_animInterest = fxrec->index.idx_anim;

    if (animIndex == idx_animInterest) {
        blur_settings* settings = (blur_settings*)fxrec->input.fxparm;
        xModelBlur& blur = settings->blur;

        if (!blur.active()) {
            RpAtomic* tmpModel = model;

            while (tmpModel) {
                xModelInstance* old_model = settings->model;
                settings->model = xModelInstanceAlloc(tmpModel, NULL, 0);
                settings->model->Next = old_model;
                tmpModel = iModelFile_RWMultiAtomic(tmpModel);
            }

#if !IN_JUL19
            if (!settings->model->LightKit) {
                xModelSetLightKit(settings->model, ZPLAYER->model->LightKit);
            }
#endif

            if (!blur.activate(settings->lifetime, settings->alpha, settings->config, settings->model)) {
                fxrec->flg_stat |= NCIN_FXF_DONE;

                if (settings->model) {
                    while (settings->model) {
                        xModelInstance* next_model = settings->model->Next;
                        xModelInstanceFree(settings->model);
                        settings->model = next_model;
                    }

                    settings->model = NULL;
                }
            }
        }

        F32 time_to_end = fxrec->info.tym_end - csnmgr->csn->Time;

#if !IN_RETAIL
        if (time_to_end < settings->fade_time) {
#else
        if (time_to_end < settings->fade_time && 0.0f != settings->fade_time) {
#endif
            blur.set_alpha(settings->alpha * time_to_end / settings->fade_time, 0.0f);
        }

        for (xModelInstance* m = settings->model; m; m = m->Next) {
            xMat3x3Copy((xMat3x3*)m->Mat, &g_I3);
            xVec3Copy((xVec3*)&m->Mat->pos, (xVec3*)&animMat->pos);

            for (S32 i = 1; i < m->BoneCount; i++) {
                xMat4x3Copy((xMat4x3*)&m->Mat[i], (xMat4x3*)&animMat[i]);
            }
        }

        for (xModelInstance* m = settings->model; m; m = m->Next) {
            iModelAnimBoundWorld(&m->animBound, NULL, m->Data, animMat, &animMat[1]);
        }

        blur.move(*(xVec3*)&settings->model->Mat->pos);
        blur.update(globals.update_dt);
    }
}

static xModelInstance* AllocModels(S32 count, xMemFreeFunc func, void* param)
{
    if (count < 1 || count > 99) {
        return NULL;
    }

    xModelInstance* models = (xModelInstance*)xMemAllocFreeable(
        xMEMALLOC(count * sizeof(xModelInstance) + sizeof(xMemFreeLink), 0), count * sizeof(xModelInstance),
        func, param);
    memset(models, 0, count * sizeof(xModelInstance));

    for (S32 i = 0; i < count; i++) {
        models[i].Mat = (RwMatrix*)xMEMALLOC((IANIM_MAX_BONES + 1) * sizeof(RwMatrix), 0);
        models[i].Bucket = (xModelBucket**)xMEMALLOC(2 * sizeof(xModelBucket*), 0);
        models[i].Bucket[0] = models[i].Bucket[1] = (xModelBucket*)xMEMALLOC(sizeof(xModelBucket), 0);
    }

    return models;
}

struct violet_invis
{
    F32 start_time;
    F32 start_alpha;
    F32 end_time;
    F32 end_alpha;
};

static void zCinFX_Violet_Init(); // UNUSED

static void zCinFX_Violet_Update(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
    }
}

static void zCinFX_Violet_AR(const zCutsceneMgr* csnmgr, NCINEntry* fxrec, RpAtomic* model, RwMatrix*, U32 animIndex,
#if IN_JUL19
                             U32)
#else
                             U32, U32&)
#endif
{
    if (animIndex == fxrec->index.idx_anim) {
        violet_invis* params = (violet_invis*)fxrec->input.fxparm;
        F32 alpha;

        if (csnmgr->csn->Time <= params->start_time) {
            alpha = params->start_alpha;
        } else if (csnmgr->csn->Time >= params->end_time) {
            alpha = params->end_alpha;
        } else {
            F32 frac = (csnmgr->csn->Time - params->start_time) / (params->end_time - params->start_time);
            alpha = frac * (params->end_alpha - params->start_alpha) + params->start_alpha;
        }

        if (alpha < 0.0f) {
            alpha = 0.0f;
        } else if (alpha > 255.0f) {
            alpha = 255.0f;
        }

        for (RpAtomic* atomic = model; atomic; atomic = iModelFile_RWMultiAtomic(atomic)) {
            atomic->geometry->matList.materials[0]->color.alpha = alpha;
        }
    }
}

#if !IN_JUL19
static void zCinFX_IB_Twk(const char*, NCINEntry*)
{
}

struct incrediball_params
{
    S32 ball_index;
    F32 scale; // GUESSED NAME
    F32 height_offset; // GUESSED NAME
    S32 num_models_inside;
    S32 models_inside_indices[3];
    U8 model_falls_out;
    F32 fall_out_time;
    S32 fall_out_index;
    // GUESSED NAMES
    F32 impact_amount_scale;
    F32 impact_amount_min;
    F32 impact_amount_max;
    F32 impact_radius;
    F32 impact_threshold;
    F32 ground_radius;
    F32 ground_amount;
    F32 roll_radius;
    F32 roll_scale;

    struct _runtime
    {
        bool valid;
        S32 num_model_pointer_found;
        RpAtomic* models_inside[3];
        S32 total_number_atomics;
        S32 first_fake_index[3];
        xModelInstance* models;
        S32* dest_to_source_index;
        U8 model_fallen_out;
        // GUESSED NAMES
        xVec3 last_vel;
        xMat3x3 rot;
    } runtime;
};

static xMat4x3 zCinFX_Incrediball_position;
static incrediball_params* current_incrediball;

static void incrediball_params_free(incrediball_params* params)
{
    memset(&params->runtime, 0, sizeof(params->runtime));
}

static void zCinFX_Incrediball_render_inards_callback(void*)
{
    if (current_incrediball) {
        zRenderState(SDRS_OpaqueModels);

        for (S32 i = 0; i < current_incrediball->runtime.total_number_atomics; i++) {
            xModelInstance* model = &current_incrediball->runtime.models[i];

            if (current_incrediball->model_falls_out != 1 || current_incrediball->runtime.model_fallen_out != 1 ||
                current_incrediball->fall_out_index != current_incrediball->runtime.dest_to_source_index[i]) {
                iModelAnimBoundWorld(&model->animBound, NULL, model->Data, model->Mat, &model->Mat[1]);
                xModelRenderSingle(model);
            }
        }
    }
}

static void zCinFX_Incrediball_delayed_render()
{
    if (current_incrediball && current_incrediball->runtime.valid) {
        zIncrediBallRender(zCinFX_Incrediball_render_inards_callback, NULL);
        current_incrediball = NULL;
    }
}

static void zCinFX_Incrediball_Init(incrediball_params* params)
{
    if (!params->runtime.models) {
        params->runtime.models =
            AllocModels(params->runtime.total_number_atomics, (xMemFreeFunc)incrediball_params_free, params);
        params->runtime.dest_to_source_index = (S32*)xMEMALLOC(params->runtime.total_number_atomics * sizeof(S32), 0);
    }

    S32 cur_fake_index = 0;

    for (S32 real_index = 0; real_index < params->num_models_inside; real_index++) {
        RpAtomic* real_model = params->runtime.models_inside[real_index];
        params->runtime.first_fake_index[real_index] = cur_fake_index;

        for (RpAtomic* source_atomic = real_model; source_atomic;
             source_atomic = iModelFile_RWMultiAtomic(source_atomic), cur_fake_index++) {
            params->runtime.dest_to_source_index[cur_fake_index] = params->models_inside_indices[real_index];

            xModelInstance* fake = &params->runtime.models[cur_fake_index];
            fake->RedMultiplier = 1.0f;
            fake->GreenMultiplier = 1.0f;
            fake->BlueMultiplier = 1.0f;
            fake->Alpha = 1.0f;
            fake->Data = source_atomic;
            fake->BoneCount = 62;
            fake->Flags = ModelInstance_Render;
            fake->FadeStart = 100000.0f;
            fake->FadeEnd = 100000.0f;
            fake->Bucket[0]->Data = source_atomic;
            fake->LightKit = gLastLightKit;
            fake->Pipe.Flags = (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT);
            fake->Pipe.Layer = 19;
        }
    }

    params->runtime.valid = true;
}

static void zCinFX_Incrediball_Update(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    incrediball_params* params = (incrediball_params*)fxrec->input.fxparm;

    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
    } else if (fxrec->flg_stat & NCIN_FXF_START) {
        xModelInstance* allocated_models = params->runtime.models;
        S32* allocated_mapping = params->runtime.dest_to_source_index;

        memset(&params->runtime, 0, sizeof(params->runtime));
        params->runtime.models = allocated_models;
        params->runtime.dest_to_source_index = allocated_mapping;
        params->runtime.rot = g_I3;
        zCinFX_Incrediball_position.pos.x = -HUGE;
    }
}

static void zCinFX_Incrediball_AR(const zCutsceneMgr* csnmgr, NCINEntry* fxrec, RpAtomic* model, RwMatrix* animMat,
                                  U32 animIndex, U32, U32& visFlags)
{
    incrediball_params* params = (incrediball_params*)fxrec->input.fxparm;

    if (animIndex == params->ball_index) {
        visFlags = 0;

        xMat4x3 mat;
        mat = *(const xMat4x3*)animMat;
        xMat3x3MulScaleC(mat, params->scale);
        mat.pos.y += params->height_offset;

        if (zCinFX_Incrediball_position.pos.x != -HUGE) {
            xVec3 delta = mat.pos;
            delta -= zCinFX_Incrediball_position.pos;

            F32 angle = -delta.length() / params->roll_radius;

            xVec3 axis;
            axis.cross_ypos(delta);
            axis.safe_normalize(g_Z3);

            xMat3x3 rot;
            xMat3x3Rot(&rot, &axis, params->roll_scale * angle);
            xMat3x3Mul(&params->runtime.rot, &params->runtime.rot, &rot);
            xMat3x3Normalize(&params->runtime.rot, &params->runtime.rot);

            (xMat3x3&)mat = params->runtime.rot;
            xMat3x3MulScaleC(mat, params->scale);
            zIncrediBallMove(mat);

            xVec3 vel = delta;
            vel /= xglobals->update_dt;

            xVec3 accel = vel;
            accel -= params->runtime.last_vel;
            params->runtime.last_vel = vel;

            F32 len = accel.length();
            if (len > params->impact_threshold) {
                F32 amount = params->impact_amount_scale * len;
                amount = CLAMP(amount, params->impact_amount_min, params->impact_amount_max);
                xVec3 loc = { mat.pos.x - accel.x, mat.pos.y - accel.y, mat.pos.z - accel.z };
                zIncrediBallImpact(loc, params->impact_radius, -amount, false);
            }
        } else {
            zIncrediBallMove(mat);
        }

        xVec3 loc = { mat.pos.x, mat.pos.y - 1.0f, mat.pos.z };
        zIncrediBallImpact(loc, params->ground_radius, -params->ground_amount, true);

        zCinFX_Incrediball_position = mat;
        current_incrediball = params;
        zSceneSpecialRenderSet(zCinFX_Incrediball_delayed_render);
        return;
    }

    bool is_inside_ball = false;
    S32 inside_model_index;

    for (inside_model_index = 0; inside_model_index < params->num_models_inside; inside_model_index++) {
        if (animIndex == params->models_inside_indices[inside_model_index]) {
            is_inside_ball = true;
            break;
        }
    }

    if (is_inside_ball) {
        if (params->model_falls_out == 1 && csnmgr->csn->Time >= params->fall_out_time) {
            params->runtime.model_fallen_out = 1;

            if (params->fall_out_index == animIndex) {
                return;
            }
        }

        visFlags = 0;

        if (!params->runtime.models_inside[inside_model_index]) {
            params->runtime.models_inside[inside_model_index] = model;
            params->runtime.num_model_pointer_found++;

            for (RpAtomic* atomic = model; atomic; atomic = iModelFile_RWMultiAtomic(atomic)) {
                params->runtime.total_number_atomics++;
            }

            if (params->num_models_inside == params->runtime.num_model_pointer_found) {
                zCinFX_Incrediball_Init(params);
                return;
            }
        }

        if (params->num_models_inside == params->runtime.num_model_pointer_found) {
            params->runtime.valid = true;

            xModelInstance* fake_model =
                &params->runtime.models[params->runtime.first_fake_index[inside_model_index]];

            for (RpAtomic* atomic = model; atomic; atomic = iModelFile_RWMultiAtomic(atomic), fake_model++) {
                memcpy(fake_model->Mat, animMat, (IANIM_MAX_BONES + 1) * sizeof(RwMatrix));
            }
        }
    }
}

static void zCinFX_Incrediball_Render(const zCutsceneMgr*, NCINEntry*)
{
    zIncrediBallUpdate(xglobals->update_dt);
}
#endif

struct blade
{
    F32 rotation_speed;
    char* model_name;
    xVec3 axis;
    xVec3 position;
    S32 position_bone;
    S32 orientation_bone;
    xVec3 position_offset;
    xModelTag tag;
    xModelInstance* blade_model;
    F32 rotation;
    bool need_tag_setup;
};

static void zCinFX_Blade_Upd(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    blade* settings = (blade*)fxrec->input.fxparm;

    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;

        if (settings->blade_model) {
            xModelInstanceFree(settings->blade_model);
        }
    } else {
        if (fxrec->flg_stat & NCIN_FXF_START) {
            settings->need_tag_setup = true;

            RpAtomic* model = (RpAtomic*)xSTFindAsset(xStrHash(settings->model_name));
            settings->blade_model = xModelInstanceAlloc(model, NULL, 0);

            if (globals.sceneCur->zen->easset->objectLightKit) {
                xLightKit* objLightKit = (xLightKit*)xSTFindAsset(globals.sceneCur->zen->easset->objectLightKit);
                xModelSetLightKit(settings->blade_model, objLightKit);
            }

            settings->blade_model->Pipe.Flags =
                (settings->blade_model->Pipe.Flags & ~(eCULL_MASK | eSRCBLEND_MASK | eDESTBLEND_MASK | eZBUFFER_MASK)) |
                ePIPECULL_DOUBLESIDED | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) |
                (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT) | ePIPEZBUFFER_DISABLE;
            settings->blade_model->Pipe.Layer = 26;
            settings->rotation = 2.0f * M_PI * (xurand() - 0.5f);
        }

        settings->rotation += settings->rotation_speed * globals.update_dt;
    }
}

static void zCinFX_Blade_Twk(const char*, NCINEntry*)
{
}

static void zCinFX_Blade_AR(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic* model, RwMatrix* animMat, U32 animIndex,
#if IN_JUL19
                            U32)
#else
                            U32, U32&)
#endif
{
    S32& idx_animInterest = fxrec->index.idx_anim;

    if (animIndex == idx_animInterest) {
        blade* settings = (blade*)fxrec->input.fxparm;

        if (settings->need_tag_setup) {
            iModelTagSetup(&settings->tag, model, settings->position.x, settings->position.y, settings->position.z);
            settings->need_tag_setup = false;
        }

        xMat4x3* blade_mat = (xMat4x3*)settings->blade_model->Mat;

        if (settings->position_bone == -1) {
            iModelTagEval(model, &settings->tag, animMat, &blade_mat->pos);
        } else {
            xMat4x3Toworld(&blade_mat->pos, (xMat4x3*)animMat, (xVec3*)&animMat[settings->position_bone + 1].pos);
        }

        xVec3 position;
        xMat3x3RMulVec(&position, (xMat3x3*)&animMat[2], &settings->position_offset);
        blade_mat->pos += position;

        xMat3x3 rot;
        xMat3x3Rot(&rot, &settings->axis, settings->rotation);

        if (settings->orientation_bone != -1) {
            xMat3x3Mul(blade_mat, (xMat3x3*)&animMat[settings->orientation_bone + 1], (xMat3x3*)animMat);
        }

        xMat3x3Mul(blade_mat, &rot, blade_mat);
#if IN_JUL19
        xModelRender(settings->blade_model);
#else
        xModelBucket_Add(settings->blade_model);
#endif
    }
}

struct zCinFX_SparkDisk_param
{
    xVec3 pos;
    xVec3 dir;
    F32 num_sparks;
    F32 angle;
    F32 gravity;
    F32 lifetime;
    F32 vel;
};

class CinSparkDiskSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeSurface<zParticleColorWhiteFadeOut<zParticleMoverGravity<zParticleRadiusConst<zParticlePoolType<ptank_pool__pos_color_size, zParticleBase> > > > >, CinSparkDiskSystem>
{
public:
#if !IN_JUL19
    CinSparkDiskSystem()
    {
        SceneInit();
    }
#endif

    void Register()
    {
        U32 texture_name_hash = HASH_spark_single_muzzle;
        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDONE, 0, NULL, texture);
    }
};

static void zCinFX_Sparks_Once(const zCutsceneMgr*, NCINEntry* fxrec)
{
    zCinFX_SparkDisk_param& params = *(zCinFX_SparkDisk_param*)fxrec->userFXData;
    CinSparkDiskSystem::EmitState emit_state;

    emit_state.radius = 0.35f;
    emit_state.vel = 0.5f * params.vel;
    emit_state.vel_rand = 0.5f * params.vel;
    emit_state.start = params.pos;
    emit_state.life = params.lifetime;
    emit_state.life_rand = 0.05f;
    emit_state.gravity = params.gravity;
    xMat3x3LookVec(params.dir, emit_state.plane_x, emit_state.plane_y);
    emit_state.dir = params.dir;
    emit_state.out = 0.0f;
    emit_state.out_rand = isin(params.angle);

    F32 num_emit = params.num_sparks;

    static CinSparkDiskSystem spark_system;
    spark_system.Emit(num_emit, emit_state);
}

static void zCinFX_Rocket_Once(const zCutsceneMgr*, NCINEntry* fxrec)
{
    xVec3 dir;
    xVec3Sub(dir, fxrec->basic.pos_B[0], fxrec->basic.pos_A[0]);

    if (0.0f == xVec3NormalizeSafe(dir)) {
        dir = fxrec->basic.pos_A[1];
    }

    z::rocket new_rocket(&fxrec->basic.pos_B[0], 0.0f, NULL, fxrec->basic.pos_A[0], dir, 7.0f,
                         fxrec->basic.pos_B[1].x);
    z::rocket::add(new_rocket);
}

struct zCinFX_Rubble_param
{
    F32 num_particles;
    F32 angle;
    F32 gravity;
    F32 lifetime;
    F32 vel;
};

static void zCinFX_Rubble_Once(const zCutsceneMgr*, NCINEntry* fxrec)
{
    zCinFX_Rubble_param& params = *(zCinFX_Rubble_param*)fxrec->userFXData;

    zParticleFXCommon_EmitRubble(params.num_particles, fxrec->basic.pos_A[0], fxrec->basic.pos_A[1], params.vel,
                                 params.gravity, params.angle, params.lifetime, 0.5f, 0.5f);
}

static void zCinFX_Model_Upd(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    xModelInstance* model = (xModelInstance*)fxrec->userFXData;

    if (killit) {
        fxrec->flg_stat |= NCIN_FXF_DONE;
        xModelInstanceFree(model);
        fxrec->userFXData = NULL;
    } else if (fxrec->flg_stat & NCIN_FXF_START) {
        fxrec->userFXData = xModelInstanceAlloc(xModelFindAtomic(fxrec->input.int_val), NULL, 1);
    }
}

static void zCinFX_Model_Twk(const char*, NCINEntry*)
{
}

static void zCinFX_Model_AR(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32 animIndex,
#if IN_JUL19
                            U32)
#else
                            U32, U32&)
#endif
{
    if (animIndex == fxrec->index.idx_anim) {
        xModelInstance* model = (xModelInstance*)fxrec->userFXData;
        xVec3& scale = fxrec->basic.pos_A[1];

        xMat4x3 rot;
        xMat3x3Euler(&rot, &fxrec->basic.pos_B[0]);

        if (0.0f != scale.x) {
            xMat3x3MulScale(&rot, &rot, &scale);
        }

        rot.pos = fxrec->basic.pos_A[0];

        S32 bone = fxrec->index.idx_bone;
        xMat4x3 mat;
        mat = *(xMat4x3*)&animMat[bone];

        if (bone) {
            mat.pos += *(xVec3*)&animMat->pos;
        }

        xMat4x3Mul((xMat4x3*)model->Mat, &rot, &mat);

        if (0.0f != scale.x) {
            F32 max_scale = scale.x;

            if (max_scale < scale.y) {
                max_scale = scale.y;
            }

            if (max_scale < scale.z) {
                max_scale = scale.z;
            }

            model->Data->worldBoundingSphere.radius = max_scale * model->Data->boundingSphere.radius;
        }

        xModelBucket_Add(model);
    }
}

static blade bv_hench1_fly_blade = {
    1440.0f, "hench_bv_fly_blur", { 0.0f, 1.0f, 0.0f }, { 0.0f, 5.924f, -1.22f }, 14, 13
};

static blade bv_hench2_fly_blade = {
    1440.0f, "hench_bv_fly_blur", { 0.0f, 1.0f, 0.0f }, { 0.0f, 5.924f, -1.22f }, 14, 13
};

static blade bv_hench3_fly_blade = {
    1440.0f, "hench_bv_fly_blur", { 0.0f, 1.0f, 0.0f }, { 0.0f, 5.924f, -1.22f }, 14, 13
};

static blade bv_hench4_fly_blade = {
    1440.0f, "hench_bv_fly_blur", { 0.0f, 1.0f, 0.0f }, { 0.0f, 5.924f, -1.22f }, 14, 13
};

static blade bv_helicopter_main_blade = {
#if IN_JUL19
    1440.0f, "helicopter_BV_rotor_main", { 0.0f, 1.0f, 0.0f }, { 0.0f, 5.924f, -1.22f }, 3, 1
#else
    1440.0f, "helicopter_BV_rotor_main", { 0.0f, 1.0f, 0.0f }, { 0.0f, 5.924f, -1.22f }, 2, 1, { 0.0f, 1.4f, 0.0f }
#endif
};

static blade bv_helicopter_tail_blade = {
#if IN_JUL19
    1440.0f, "helicopter_BV_rotor_tail", { 1.0f, 0.0f, 0.0f }, { 0.037f, 3.6f, -11.081f }, 4, 1
#else
    1440.0f, "helicopter_BV_rotor_tail", { 1.0f, 0.0f, 0.0f }, { 0.037f, 3.6f, -11.081f }, 3, 1, { 0.2f, 0.3f, -5.2f }
#endif
};

static blade bv_helicopter_tail_blade_2 = {
    1440.0f, "helicopter_BV_rotor_tail", { 1.0f, 0.0f, 0.0f }, { 0.037f, 3.6f, -11.081f }, 3, 1, { 0.3f, -1.3f, -5.2f }
};

static blade bv_boss_helicopter_main_blade = {
    1440.0f, "helicopter_BV_rotor_main", { 0.0f, 1.0f, 0.0f }, { 0.0f, 5.924f, -1.22f }, 2, 1, { 0.0f, 1.4f, 0.0f }
};

static blade bv_boss_helicopter_tail_blade = {
    1440.0f, "helicopter_BV_rotor_tail", { 1.0f, 0.0f, 0.0f }, { 0.037f, 3.6f, -11.081f }, 2, 1,
    { -0.3f, -1.5f, -10.5f }
};

static blade bv_boss_helicopter_tail_blade_2 = {
    1440.0f, "helicopter_BV_rotor_tail", { 1.0f, 0.0f, 0.0f }, { 0.037f, 3.6f, -11.081f }, 2, 1, { 0.3f, -1.0f, -9.9f }
};

static blade bv_police_helicopter_main_blade = {
    1440.0f, "helicopter_om_police_main", { 0.0f, 1.0f, 0.0f }, { 0.0f, 5.944f, 0.0f }, 2, 1
};

static blade bv_police_helicopter_tail_blade = {
    1440.0f, "helicopter_om_police_tail", { 1.0f, 0.0f, 0.0f }, { -0.25f, 3.476f, -8.023f }, 4, 1
};

static blade bv_police_helicopter_tail_blade_2 = {
    1440.0f, "helicopter_om_police_tail", { 1.0f, 0.0f, 0.0f }, { -0.25f, 3.476f, -8.023f }, 4, 1,
    { 0.1f, 0.0f, -0.56f }
};

zNPC::light_dust::config cinfx_om04_opening_bv_dust = {
    0.7f, 0.7f, 0.1f, 0.2f, 2.0f, 4.0f, 800.0f, 0.0f, 0.2f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.05f, -5.0f, 5.0f, 0.6f
};

zNPC::light_dust::config cinfx_om04_opening_bv_bounce_dust = {
    0.6f, 0.6f, 0.1f, 0.2f, 0.0f, 1.2f, 800.0f, 0.0f, 0.2f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.03f, -5.0f, 5.0f, 0.3f
};

z::smoke_trail::smoke_config cinfx_om04_opening_bv_smoke = {
    -10000.0f, -0.1f, 0.7f, 0.8f, { 0.0f, 1.6f, 0.0f }, 100.0f, -2.0f, 2.0f, 0.7f, 3.0f, 0.3f
};

z::smoke_trail::smoke_config cinfx_om04_ending_bv_helicopter_smoke = {
    -10000.0f, -0.4f, 7.0f, 3.0f, { 0.0f, 1.0f, 0.0f }, 400.0f, -2.0f, 2.0f, 0.3f, 15.0f, 0.7f
};

#if !IN_JUL19
static bomb_glow cinfx_om04_bomb_glow = { 0.4f, 0.8f, 0.05f, "prop_bomb_bv_glow", { 2.445f, 2.445f, 2.445f } };
#endif

static dust_settings cinfx_om04_opening_bv_dust_settings;

static F32 cinfx_om04_opening_bv_smoke_1_emit_remaining;

static dust_settings cinfx_om04_opening_bv_smoke_1_settings;

static F32 cinfx_om04_opening_bv_smoke_2_emit_remaining;

static dust_settings cinfx_om04_opening_bv_smoke_2_settings;

static dust_settings cinfx_om04_opening_bv_bounce_1_dust_settings;

static dust_settings cinfx_om04_opening_bv_bounce_2_dust_settings;

NCINEntry cinfx_om04_opening_bv[] = {
#if !IN_JUL19
    { { 10, 4.5f, 1000.0f, "Bomb Glow" },
      { zCinFX_Bomb_Glow_Upd, zCinFX_Bomb_Glow_AR, NULL, zCinFX_Bomb_Glow_Twk },
      { 4 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om04_bomb_glow },
#endif
    { { 1, 3.35f, 3.5f, "Mr I Land" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -12.0f, 72.7f, 126.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om04_opening_bv_dust,
      &cinfx_om04_opening_bv_dust_settings },
    { { 1, 3.96f, 4.04f, "Bomb Bounce 1" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -0.47f, 72.6f, 126.84f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om04_opening_bv_dust,
      &cinfx_om04_opening_bv_bounce_2_dust_settings },
    { { 1, 4.38f, 4.46f, "Bomb Bounce 2" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -0.32f, 72.6f, 127.5f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om04_opening_bv_bounce_dust,
      &cinfx_om04_opening_bv_bounce_1_dust_settings },
    { { 2, 7.0f, 1000.0f, "Bomb Explode" },
      { zCinFX_CycleOnce_Upd, zCinFX_Shrapnel_AR, NULL, NULL },
#if IN_JUL19
      { 2 },
#else
      { 4 },
#endif
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"big_bomb_shrapnel" },
    { { 6, 0.0f, 1000.0f, "Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 5 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
#if IN_JUL19
      &bv_helicopter_main_blade },
#else
      &bv_boss_helicopter_main_blade },
#endif
    { { 6, 0.0f, 1000.0f, "Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 5 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
#if IN_JUL19
      &bv_helicopter_tail_blade },
#else
      &bv_boss_helicopter_tail_blade },
#endif
    { { 3, 7.0f, 1000.0f, "Bomb Smoke 1" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 0, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -0.3f, 73.0f, 128.7f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om04_opening_bv_smoke,
#if IN_JUL19
      &cinfx_om04_opening_bv_smoke_1_emit_remaining },
#else
      &cinfx_om04_opening_bv_smoke_1_settings },
#endif
    { { 3, 7.0f, 1000.0f, "Bomb Smoke 2" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 0, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -4.0f, 72.9f, 126.5f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om04_opening_bv_smoke,
#if IN_JUL19
      &cinfx_om04_opening_bv_smoke_2_emit_remaining },
#else
      &cinfx_om04_opening_bv_smoke_2_settings },
#endif
    { 0 }
};

static F32 cinfx_om04_ending_bv_helicopter_smoke_emit_remaining;

static dust_settings cinfx_om04_ending_bv_helicopter_smoke_settings;

NCINEntry cinfx_om04_ending_bv[] = {
    { { 6, 0.0f, 1000.0f, "Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
#if IN_JUL19
      { 0 },
#else
      { 1, 11 },
#endif
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
#if IN_JUL19
      &bv_helicopter_main_blade },
#else
      &bv_boss_helicopter_main_blade },
#endif
    { { 6, 0.0f, 1000.0f, "Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
#if IN_JUL19
      { 0 },
#else
      { 1, 11 },
#endif
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
#if IN_JUL19
      &bv_helicopter_tail_blade },
#else
      &bv_boss_helicopter_tail_blade },
#endif
    { { 3, 0.0f, 1000.0f, "Helicopter Smoke Trail" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
#if IN_JUL19
      { 0, 14 },
#else
      { 1, 11 },
#endif
      { { { 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om04_ending_bv_helicopter_smoke,
#if IN_JUL19
      &cinfx_om04_ending_bv_helicopter_smoke_emit_remaining },
#else
      &cinfx_om04_ending_bv_helicopter_smoke_settings },
#endif
    { 0 }
};

void zCineFX_Register_SceneOM04()
{
    static NCINMap cutmap[] = {
        { "om04_opening_bv", cinfx_om04_opening_bv, 0 },
        { "om04_ending_bv", cinfx_om04_ending_bv, 0 },
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

zNPC::light_dust::config cinfx_om01_opening_dust = {
    1.5f, 0.7f, 3.0f, 4.0f, 160.0f, 180.0f, 300.0f, 900.0f, 1.0f, 1.0f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.12f, -5.0f, 5.0f,
    5.0f, { 5.0f, 5.0f, 5.0f }
};

namespace {

const zFrozoneIceRecordEntry record_om01_heli_escape[] = {
    {  0.000000f, { -32.41783f,  79.21278f, -32.65969f } },
    {  4.184432f, { -32.37340f,  79.21278f, -31.69874f } },
    {  4.231644f, { -32.33234f,  79.21278f, -30.81086f } },
    {  4.279133f, { -32.29105f,  79.21278f, -29.91777f } },
    {  4.328081f, { -32.24849f,  79.21278f, -28.99726f } },
    {  4.375453f, { -32.20729f,  79.21278f, -28.10638f } },
    {  4.416710f, { -31.88243f,  79.28558f, -27.24138f } },
    {  4.446136f, { -31.34721f,  79.41977f, -26.52748f } },
    {  4.475370f, { -30.81422f,  79.56343f, -25.81218f } },
    {  4.504276f, { -30.28638f,  79.71158f, -25.10139f } },
    {  4.534017f, { -29.74333f,  79.86394f, -24.37013f } },
    {  4.563942f, { -29.19811f,  80.01440f, -23.63634f } },
    {  4.593509f, { -28.65941f,  80.15406f, -22.91599f } },
    {  4.623102f, { -28.12279f,  80.28046f, -22.20267f } },
    {  4.652432f, { -27.59323f,  80.38828f, -21.50630f } },
    {  4.681351f, { -27.07396f,  80.47355f, -20.83186f } },
    {  4.710440f, { -26.55534f,  80.53413f, -20.16776f } },
    {  4.739952f, { -26.03286f,  80.57041f, -19.50853f } },
    {  4.770703f, { -25.49043f,  80.59574f, -18.82863f } },
    {  4.801282f, { -24.95095f,  80.62510f, -18.14964f } },
    {  4.832075f, { -24.40607f,  80.65856f, -17.46283f } },
    {  4.862996f, { -23.85974f,  80.69505f, -16.77213f } },
    {  4.893982f, { -23.31230f,  80.73319f, -16.07805f } },
    {  4.924630f, { -22.77016f,  80.77198f, -15.39045f } },
    {  4.956626f, { -22.20464f,  80.81290f, -14.67238f } },
    {  4.987775f, { -21.65432f,  80.85207f, -13.97332f } },
    {  5.018898f, { -21.10445f,  80.88968f, -13.27614f } },
    {  5.052072f, { -20.51888f,  80.92714f, -12.53458f } },
    {  5.083353f, { -19.96709f,  80.95922f, -11.83695f } },
    {  5.114872f, { -19.41150f,  80.98750f, -11.13658f } },
    {  5.146979f, { -18.84642f,  81.01118f, -10.42634f } },
    {  5.179396f, { -18.27638f,  81.02900f,  -9.71294f } },
    {  5.211015f, { -17.72099f,  81.03950f,  -9.02128f } },
    {  5.242412f, { -17.17086f,  81.04240f,  -8.33887f } },
    {  5.273817f, { -16.62142f,  81.03671f,  -7.66165f } },
    {  5.305164f, { -16.07394f,  81.02214f,  -6.99178f } },
    {  5.336183f, { -15.53370f,  80.99754f,  -6.33500f } },
    {  5.367227f, { -14.99383f,  80.96248f,  -5.68467f } },
    {  5.398475f, { -14.45124f,  80.91498f,  -5.03749f } },
    {  5.435086f, { -13.81850f,  80.84303f,  -4.28945f } },
    {  5.471889f, { -13.18383f,  80.75138f,  -3.54927f } },
    {  5.508564f, { -12.55357f,  80.64022f,  -2.82441f } },
    {  5.545648f, { -11.91852f,  80.50589f,  -2.10601f } },
    {  5.583677f, { -11.27010f,  80.34407f,  -1.38487f } },
    {  5.620637f, { -10.64274f,  80.16212f,  -0.69894f } },
    {  5.657236f, { -10.03032f,  79.95738f,  -0.04077f } },
    {  5.693636f, {  -9.43955f,  79.73128f,   0.58355f } },
    {  5.735986f, {  -8.77703f,  79.44215f,   1.27134f } },
    {  5.778745f, {  -8.13435f,  79.12175f,   1.92197f } },
    {  5.820683f, {  -7.52414f,  78.78463f,   2.52566f } },
    {  5.862138f, {  -6.93826f,  78.43103f,   3.08961f } },
    {  5.909598f, {  -6.28641f,  78.00168f,   3.69364f } },
    {  5.958178f, {  -5.63276f,  77.54003f,   4.27379f } },
    {  6.008490f, {  -4.97667f,  77.04105f,   4.83692f } },
    {  6.060288f, {  -4.33284f,  76.50865f,   5.37882f } },
    {  6.109837f, {  -3.75981f,  75.98551f,   5.86658f } },
    {  6.166131f, {  -3.16732f,  75.37933f,   6.39056f } },
    {  6.223668f, {  -2.62759f,  74.75072f,   6.87985f } },
    {  6.286195f, {  -2.08822f,  74.06464f,   7.35284f } },
    {  6.348944f, {  -1.59179f,  73.37923f,   7.77417f } },
    {  6.413191f, {  -1.12062f,  72.68787f,   8.15937f } },
    {  6.482379f, {  -0.64646f,  71.96368f,   8.53380f } },
    {  6.557301f, {  -0.16887f,  71.21375f,   8.90520f } },
    {  6.639514f, {   0.29478f,  70.44525f,   9.29046f } },
    {  6.727706f, {   0.71576f,  69.70170f,   9.70073f } },
    {  6.829088f, {   1.09783f,  68.97388f,  10.19167f } },
    {  6.956540f, {   1.49001f,  68.25645f,  10.70080f } },
    {  7.131670f, {   1.95562f,  67.58087f,  11.26094f } },
    {  7.330655f, {   2.46704f,  67.17520f,  12.00677f } },
    {  7.478953f, {   2.89693f,  67.06715f,  12.86107f } },
    {  7.574958f, {   3.24260f,  67.05904f,  13.78559f } },
    {  7.626396f, {   3.49860f,  67.05882f,  14.74310f } },
    {  7.666160f, {   3.72004f,  67.05882f,  15.63910f } },
    {  7.705083f, {   3.94504f,  67.05882f,  16.56632f } },
    {  7.743878f, {   4.16274f,  67.05882f,  17.45415f } },
    {  7.762985f, {   4.26612f,  67.05882f,  17.86443f } },
    { -1.0f },
    {  8.000401f, {   2.63425f,  71.21542f, -10.44750f } },
    {  8.045747f, {   2.31380f,  72.02738f, -10.05302f } },
    {  8.082008f, {   2.05754f,  72.66962f,  -9.50584f } },
    {  8.117146f, {   1.80923f,  73.28281f,  -8.82693f } },
    {  8.146626f, {   1.60089f,  73.78844f,  -8.18526f } },
    {  8.176229f, {   1.39143f,  74.28672f,  -7.50836f } },
    {  8.205791f, {   1.18186f,  74.77323f,  -6.83169f } },
    {  8.240911f, {   0.93367f,  75.33366f,  -6.07753f } },
    {  8.276575f, {   0.68163f,  75.88175f,  -5.42247f } },
    {  8.323873f, {   0.34738f,  76.57206f,  -4.81676f } },
    {  8.382562f, {  -0.06737f,  77.10909f,  -4.18693f } },
    {  8.435459f, {  -0.44119f,  77.20635f,  -3.37255f } },
    {  8.488553f, {  -0.81640f,  77.23833f,  -2.46407f } },
    {  8.543240f, {  -0.89730f,  77.25663f,  -1.54246f } },
    {  8.597923f, {  -0.89729f,  77.25663f,  -0.56979f } },
    {  8.652689f, {  -0.89730f,  77.25663f,   0.41315f } },
    {  8.695317f, {  -1.61940f,  77.16574f,   0.86886f } },
    {  8.732653f, {  -2.56488f,  77.04326f,   1.12990f } },
    {  8.769144f, {  -3.49584f,  76.91966f,   1.37623f } },
    {  8.805577f, {  -4.42978f,  76.79401f,   1.61811f } },
    {  8.842249f, {  -5.37427f,  76.66705f,   1.85973f } },
    {  8.878554f, {  -6.31267f,  76.54224f,   2.10113f } },
    {  8.909414f, {  -7.11168f,  76.43792f,   2.30978f } },
    {  8.946224f, {  -8.06685f,  76.31677f,   2.56577f } },
    {  8.982718f, {  -9.01428f,  76.20180f,   2.83059f } },
    {  9.019210f, {  -9.96226f,  76.09335f,   3.10800f } },
    {  9.051806f, { -10.80842f,  76.00319f,   3.37069f } },
    {  9.082644f, { -11.60817f,  75.92471f,   3.63318f } },
    {  9.113622f, { -12.41004f,  75.85340f,   3.91264f } },
    {  9.145151f, { -13.22374f,  75.78619f,   4.20788f } },
    {  9.176018f, { -14.01769f,  75.71873f,   4.49403f } },
    {  9.212728f, { -14.95807f,  75.63141f,   4.82150f } },
    {  9.243816f, { -15.75104f,  75.55449f,   5.09282f } },
    {  9.280812f, { -16.68867f,  75.46304f,   5.41560f } },
    {  9.318075f, { -17.62639f,  75.37456f,   5.74970f } },
    {  9.350984f, { -18.44833f,  75.30271f,   6.05740f } },
    {  9.383054f, { -19.24281f,  75.24119f,   6.37417f } },
    {  9.414377f, { -20.01220f,  75.19154f,   6.70506f } },
    {  9.445768f, { -20.77652f,  75.15459f,   7.06284f } },
    {  9.476928f, { -21.52747f,  75.13295f,   7.44831f } },
    {  9.508206f, { -22.27360f,  75.12864f,   7.87077f } },
    {  9.540257f, { -23.02903f,  75.14495f,   8.34506f } },
    {  9.571738f, { -23.76244f,  75.18394f,   8.85631f } },
    {  9.603118f, { -24.48307f,  75.24753f,   9.41640f } },
    {  9.634268f, { -25.18953f,  75.33755f,  10.02604f } },
    {  9.665854f, { -25.89317f,  75.46539f,  10.68238f } },
    {  9.697488f, { -26.58685f,  75.63373f,  11.35684f } },
    {  9.723000f, { -27.13459f,  75.79595f,  11.91306f } },
    {  9.749775f, { -27.70000f,  75.98440f,  12.50618f } },
    {  9.775277f, { -28.22816f,  76.17957f,  13.08004f } },
    {  9.800866f, { -28.74675f,  76.38877f,  13.66442f } },
    {  9.826336f, { -29.24596f,  76.61115f,  14.25633f } },
    {  9.851882f, { -29.73334f,  76.84138f,  14.85770f } },
    {  9.877548f, { -30.20925f,  77.07776f,  15.46860f } },
    {  9.909270f, { -30.77465f,  77.37410f,  16.23350f } },
    {  9.934470f, { -31.20693f,  77.60996f,  16.84827f } },
    {  9.961142f, { -31.63985f,  77.85555f,  17.50688f } },
    {  9.992949f, { -32.13076f,  78.14007f,  18.29963f } },
    { 10.024605f, { -32.58684f,  78.40865f,  19.09692f } },
    { 10.052581f, { -32.96071f,  78.62933f,  19.80725f } },
    { 10.085068f, { -33.36126f,  78.86257f,  20.63868f } },
    { 10.117167f, { -33.71823f,  79.06277f,  21.46594f } },
    { 10.148906f, { -34.02669f,  79.22994f,  22.28813f } },
    { 10.180931f, { -34.28537f,  79.37003f,  23.12197f } },
    { 10.212415f, { -34.48764f,  79.47911f,  23.94499f } },
    { 10.244179f, { -34.64541f,  79.55570f,  24.77742f } },
    { 10.276059f, { -34.76311f,  79.59395f,  25.61468f } },
    { 10.307714f, { -34.84437f,  79.58894f,  26.44677f } },
    { 10.345495f, { -34.90276f,  79.51768f,  27.43952f } },
    { 10.377970f, { -34.92875f,  79.39730f,  28.29126f } },
    { 10.409457f, { -34.93727f,  79.21394f,  29.11504f } },
    { 10.440965f, { -34.93558f,  78.94036f,  29.93677f } },
    { 10.472534f, { -34.92877f,  78.57314f,  30.75617f } },
    { 10.505124f, { -34.92332f,  78.12280f,  31.59826f } },
    { 10.537258f, { -34.92417f,  77.63577f,  32.42211f } },
    { 10.569591f, { -34.93925f,  77.12976f,  33.24456f } },
    { 10.603169f, { -34.97525f,  76.61697f,  34.09146f } },
    { 10.662215f, { -35.03020f,  76.18916f,  34.84469f } },
    { -1.0f },
    { 10.755189f, { -44.95879f,  63.97491f,  28.42137f } },
    { 10.811574f, { -44.36605f,  63.31121f,  28.77007f } },
    { 10.880472f, { -43.64429f,  62.80046f,  29.00545f } },
    { 10.957561f, { -42.80851f,  62.36728f,  29.13118f } },
    { 11.035798f, { -41.89261f,  62.05425f,  29.14430f } },
    { 11.108130f, { -40.94794f,  61.91546f,  29.11519f } },
    { 11.173448f, { -39.98516f,  61.87950f,  29.08017f } },
    { 11.227004f, { -39.10383f,  61.85308f,  28.84862f } },
    { 11.276852f, { -38.22556f,  61.83588f,  28.55282f } },
    { 11.326433f, { -37.31674f,  61.81746f,  28.24430f } },
    { 11.376194f, { -36.38569f,  61.79893f,  27.92553f } },
    { 11.425801f, { -35.45531f,  61.78120f,  27.60425f } },
    { 11.476048f, { -34.52957f,  61.76535f,  27.28063f } },
    { 11.527436f, { -33.61773f,  61.75203f,  26.95518f } },
    { 11.578030f, { -32.77577f,  61.74352f,  26.64773f } },
    { 11.634067f, { -31.92292f,  61.74035f,  26.32553f } },
    { 11.702844f, { -31.05117f,  61.74284f,  25.97116f } },
    { 11.808255f, { -30.19740f,  61.74713f,  25.52450f } },
    { 12.100392f, { -30.17781f,  62.29580f,  24.71353f } },
    { 12.214803f, { -31.05699f,  62.65290f,  24.48631f } },
    { 12.298063f, { -31.94481f,  62.96276f,  24.34014f } },
    { 12.367404f, { -32.81806f,  63.26468f,  24.22603f } },
    { 12.429811f, { -33.68811f,  63.57824f,  24.12877f } },
    { 12.485608f, { -34.52234f,  63.89470f,  24.04936f } },
    { 12.540695f, { -35.40497f,  64.22908f,  24.00092f } },
    { 12.589190f, { -36.23257f,  64.53798f,  23.99594f } },
    { 12.637707f, { -37.09830f,  64.85804f,  24.02568f } },
    { 12.685784f, { -37.99199f,  65.18600f,  24.09289f } },
    { 12.733146f, { -38.89684f,  65.51697f,  24.19327f } },
    { 12.773749f, { -39.69211f,  65.80682f,  24.31265f } },
    { 12.814421f, { -40.49991f,  66.10160f,  24.46059f } },
    { 12.854938f, { -41.31267f,  66.39867f,  24.63684f } },
    { 12.895311f, { -42.12753f,  66.69713f,  24.84107f } },
    { 12.935487f, { -42.94022f,  66.99626f,  25.07594f } },
    { 12.974154f, { -43.71986f,  67.28539f,  25.33371f } },
    { 13.013457f, { -44.50788f,  67.57957f,  25.62528f } },
    { 13.052627f, { -45.28604f,  67.87220f,  25.94720f } },
    { 13.091397f, { -46.04472f,  68.16095f,  26.29606f } },
    { 13.129575f, { -46.77875f,  68.44344f,  26.67164f } },
    { 13.167449f, { -47.49080f,  68.72108f,  27.07495f } },
    { 13.205267f, { -48.18139f,  68.99532f,  27.51250f } },
    { 13.249062f, { -48.95369f,  69.30802f,  28.06044f } },
    { 13.292966f, { -49.69642f,  69.61577f,  28.65221f } },
    { 13.330557f, { -50.29704f,  69.87455f,  29.23916f } },
    { 13.368320f, { -50.86108f,  70.13188f,  29.96970f } },
    { 13.399664f, { -51.30150f,  70.34349f,  30.67531f } },
    { 13.431224f, { -51.72168f,  70.55518f,  31.47014f } },
    { 13.462988f, { -52.12549f,  70.76691f,  32.33776f } },
    { 13.488743f, { -52.44086f,  70.93774f,  33.08717f } },
    { 13.514672f, { -52.75005f,  71.10919f,  33.87156f } },
    { 13.540699f, { -53.05316f,  71.28080f,  34.68467f } },
    { 13.566758f, { -53.35096f,  71.45213f,  35.51959f } },
    { 13.592673f, { -53.64141f,  71.62250f,  36.37044f } },
    { 13.618670f, { -53.93097f,  71.79317f,  37.23079f } },
    { 13.644655f, { -54.21969f,  71.96366f,  38.09338f } },
    { 13.670487f, { -54.50708f,  72.13317f,  38.94939f } },
    { 13.696198f, { -54.79524f,  72.30198f,  39.79265f } },
    { 13.721853f, { -55.08761f,  72.47081f,  40.61821f } },
    { 13.747399f, { -55.38383f,  72.63924f,  41.42091f } },
    { 13.772960f, { -55.68631f,  72.80812f,  42.20118f } },
    { 13.964518f, { -56.01476f,  72.98734f,  42.99629f } },
};

const cinfx_frobridge_context frotext_om01_heli_escape1 = {
    CINFX_FROBRIDGE_KEEP_ACTIVE, record_om01_heli_escape, ARRAY_LENGTH(record_om01_heli_escape)
};

const cinfx_frobridge_context frotext_om01_heli_escape2 = {
    CINFX_FROBRIDGE_KEEP_ACTIVE, record_om01_heli_escape, ARRAY_LENGTH(record_om01_heli_escape)
};

const cinfx_frobridge_context frotext_om01_heli_escape3 = {
    0, record_om01_heli_escape, ARRAY_LENGTH(record_om01_heli_escape)
};

} // namespace

NCINEntry cinfx_om01_heli_escape[] = {
    { { 6, 0.0f, 1000.0f, "Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
#if IN_JUL19
      { 0 },
#else
      { 2 },
#endif
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
#if IN_JUL19
      { 0 },
#else
      { 2 },
#endif
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
#if IN_JUL19
      &bv_helicopter_tail_blade },
#else
      &bv_helicopter_tail_blade_2 },
#endif
    { { 7, 10.45f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, NULL, zCinFX_Rocket_Once, NULL },
      { 0 },
      { { { -58.6f, 70.8f, 16.4f }, { 0.8f, -0.1f, 0.6f } }, { { -46.4f, 63.5f, 33.0f }, { 34.0f, 0.0f, 0.0f } } } },
    { { 8, 11.1f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -46.4f, 63.5f, 33.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
    { { 7, 10.85f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, NULL, zCinFX_Rocket_Once, NULL },
      { 0 },
      { { { -66.5f, 71.9f, 19.4f }, { 0.8f, -0.1f, 0.6f } }, { { -41.1f, 66.0f, 34.0f }, { 34.0f, 0.0f, 0.0f } } } },
    { { 8, 11.7f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -41.1f, 66.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
#if !IN_JUL19
    { { 1, 0.0f, 7.7f, "om01_heli_escape Ice 1" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 0, 51 },
      { 0 },
      (void*)&frotext_om01_heli_escape1 },
    { { 1, 8.0f, 10.26f, "om01_heli_escape Ice 2" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 0, 51 },
      { 0 },
      (void*)&frotext_om01_heli_escape2 },
    { { 1, 10.7f, 1000.0f, "om01_heli_escape Ice 3" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 0, 51 },
      { 0 },
      (void*)&frotext_om01_heli_escape3 },
#endif
    { 0 }
};

zNPC::light_dust::config cinfx_om01_towers_dust = {
    1.5f, 0.7f, 2.0f, 4.0f, 24.0f, 40.0f, 800.0f, 40.0f, 0.2f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.05f, -5.0f, 5.0f, 10.0f,
    { 5.0f, 5.0f, 5.0f }
};

namespace {

const zFrozoneIceRecordEntry record_om01_frozone_chase[] = {
    {  0.000000f, { -17.08978f, 102.77472f,  -6.18162f } },
    {  0.087953f, { -19.04145f, 101.60365f,  -2.94938f } },
    {  0.175021f, { -20.95832f, 100.41994f,   0.25029f } },
    {  0.259489f, { -22.80992f,  99.25731f,   3.35748f } },
    {  0.339200f, { -24.55476f,  98.15672f,   6.28985f } },
    {  0.418972f, { -26.30370f,  97.05998f,   9.22623f } },
    {  0.503884f, { -28.17393f,  95.90594f,  12.35138f } },
    {  0.592701f, { -30.14652f,  94.72521f,  15.62348f } },
    {  0.677244f, { -32.04560f,  93.63511f,  18.73811f } },
    {  0.761526f, { -33.96569f,  92.59131f,  21.84312f } },
    {  0.846019f, { -35.92437f,  91.59843f,  24.95708f } },
    {  0.930515f, { -37.92957f,  90.65917f,  28.07185f } },
    {  1.014993f, { -40.01965f,  89.75295f,  31.18658f } },
    {  1.099413f, { -42.17616f,  88.87200f,  34.30021f } },
    {  1.183919f, { -44.38753f,  88.01377f,  37.41658f } },
    {  1.268396f, { -46.62941f,  87.17670f,  40.53182f } },
    {  1.346293f, { -48.70852f,  86.42256f,  43.40464f } },
    {  1.426562f, { -50.84574f,  85.66025f,  46.36486f } },
    {  1.508623f, { -53.00897f,  84.89569f,  49.39112f } },
    {  1.588842f, { -55.08487f,  84.16046f,  52.34949f } },
    {  1.672887f, { -57.20041f,  83.40024f,  55.44882f } },
    {  1.761651f, { -59.35049f,  82.60767f,  58.71895f } },
    {  1.846783f, { -61.30759f,  81.85450f,  61.85830f } },
    {  1.933959f, { -63.19017f,  81.08814f,  65.06994f } },
    {  2.024874f, { -64.99107f,  80.29258f,  68.41970f } },
    {  2.115801f, { -66.64906f,  79.50150f,  71.76916f } },
    {  2.206861f, { -68.24485f,  78.72346f,  75.12081f } },
    {  2.303142f, { -69.87176f,  77.91705f,  78.66454f } },
    {  2.397272f, { -71.40530f,  77.14432f,  82.12682f } },
    {  2.493110f, { -72.91608f,  76.37463f,  85.64878f } },
    {  2.590516f, { -74.40329f,  75.60867f,  89.22839f } },
    {  2.687250f, { -75.83759f,  74.86523f,  92.78143f } },
    {  2.784494f, { -77.24213f,  74.13498f,  96.34619f } },
    {  2.881939f, { -78.61624f,  73.42084f,  99.92137f } },
    {  2.980620f, { -79.97991f,  72.71506f, 103.53577f } },
    {  3.078509f, { -81.31057f,  72.03451f, 107.12004f } },
    {  3.175994f, { -82.61867f,  71.39192f, 110.68778f } },
    {  3.273453f, { -83.91447f,  70.78428f, 114.24844f } },
    {  3.371189f, { -85.20773f,  70.20334f, 117.81888f } },
    {  3.471172f, { -86.52883f,  69.62988f, 121.46575f } },
    {  3.570507f, { -87.84715f,  69.07374f, 125.08559f } },
    {  3.670437f, { -89.18300f,  68.51939f, 128.72412f } },
    {  3.771055f, { -90.54373f,  67.95923f, 132.38187f } },
    {  3.872943f, { -91.94464f,  67.38039f, 136.07962f } },
    {  3.931281f, { -92.75935f,  67.04136f, 138.19684f } },
    { -1.0f },
    {  4.801665f, { -93.89935f,  68.10909f, 147.73396f } },
    {  4.891004f, { -93.89934f,  67.96793f, 148.70834f } },
    {  4.960912f, { -93.89934f,  67.94176f, 149.66400f } },
    {  5.023192f, { -93.89934f,  67.96226f, 150.65407f } },
    {  5.077300f, { -93.89934f,  67.99955f, 151.59422f } },
    {  5.127919f, { -93.89934f,  68.04060f, 152.53596f } },
    {  5.174279f, { -93.89935f,  68.07607f, 153.48616f } },
    {  5.217115f, { -93.89934f,  68.10004f, 154.46274f } },
    {  5.255864f, { -93.89934f,  68.11089f, 155.44230f } },
    {  5.289825f, { -93.89934f,  68.11266f, 156.36720f } },
    {  5.410895f, { -93.89935f,  68.11266f, 159.85529f } },
    {  5.533550f, { -93.89934f,  68.11266f, 163.75343f } },
    {  5.641974f, { -93.89934f,  68.11266f, 167.64366f } },
    {  5.741729f, { -93.89934f,  68.11266f, 171.53258f } },
    {  5.836287f, { -93.89935f,  68.11266f, 175.37460f } },
    {  5.930615f, { -93.89934f,  68.11266f, 179.31260f } },
    {  6.023301f, { -93.89935f,  68.11266f, 183.23915f } },
    {  6.116769f, { -93.89934f,  68.11266f, 187.21385f } },
    {  6.211285f, { -93.89934f,  68.11266f, 191.20456f } },
    {  8.297366f, { -93.89934f,  68.11266f, 193.51419f } },
};

const cinfx_frobridge_context frotext_om01_frozone_chase1 = {
    CINFX_FROBRIDGE_KEEP_ACTIVE, record_om01_frozone_chase, ARRAY_LENGTH(record_om01_frozone_chase)
};

const cinfx_frobridge_context frotext_om01_frozone_chase2 = {
    0, record_om01_frozone_chase, ARRAY_LENGTH(record_om01_frozone_chase)
};

} // namespace

NCINEntry cinfx_om01_frozone_chase[] = {
    { { 6, 0.0f, 1000.0f, "Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 2 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 2 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_helicopter_tail_blade },
    { { 7, 3.33f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, NULL, zCinFX_Rocket_Once, NULL },
      { 0 },
      { { { -49.5f, 79.1f, 78.0f }, { 0.8f, -0.1f, 0.6f } }, { { -75.4f, 62.0f, 128.2f }, { 80.0f, 0.0f, 0.0f } } } },
    { { 8, 4.0f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -75.4f, 62.0f, 128.2f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
    { { 7, 3.67f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, NULL, zCinFX_Rocket_Once, NULL },
      { 0 },
      { { { -55.9f, 75.8f, 87.0f }, { 0.8f, -0.1f, 0.6f } }, { { -76.3f, 64.3f, 129.1f }, { 70.0f, 0.0f, 0.0f } } } },
    { { 8, 4.33f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -76.3f, 64.3f, 129.1f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
#if !IN_JUL19
    { { 1, 0.0f, 3.93f, "om01_frozone_chase Ice 1" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 0, 51 },
      { 0 },
      (void*)&frotext_om01_frozone_chase1 },
    { { 1, 4.42f, 1000000000.0f, "om01_frozone_chase Ice 2" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 0, 51 },
      { 0 },
      (void*)&frotext_om01_frozone_chase2 },
#endif
    { 0 }
};

z::smoke_trail::smoke_config cinfx_om01_opening_bv_rocket_smoke = {
    -10000.0f, -0.5f, 0.7f, 0.7f, { 0.0f, 0.0f, 0.0f }, 3.0f, -2.0f, 2.0f, 0.7f, 0.5f, 1.0f, true
};

static F32 cinfx_om01_towers_smoke_emit_remaining;

static dust_settings cinfx_om01_towers_smoke_settings;

static dust_settings cinfx_om01_towers_dust_settings;

static dust_settings cinfx_om01_opening_dust_settings;

static dust_settings cinfx_om01_opening_bv_rocket_1_smoke_settings;

static dust_settings cinfx_om01_opening_bv_rocket_2_smoke_settings;

NCINEntry cinfx_om01_opening[] = {
#if IN_JUL19
    { { 7, 18.43f, 1000.0f, "Rocket Fire" },
      { zCinFX_CycleOnce_Upd, NULL, zCinFX_Rocket_Once, NULL },
      { 0 },
      { { { -12.4f, 85.0f, -80.1f }, { 0.2f, -0.1f, 1.0f } }, { { -3.0f, 78.0f, -52.0f }, { 14.0f, 0.0f, 0.0f } } } },
#else
    { { 3, 17.8f, 1000.0f, "Rocket 1 smoke" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 3 },
      { { { 0.0f, 0.0f, -0.2f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om01_opening_bv_rocket_smoke,
      &cinfx_om01_opening_bv_rocket_1_smoke_settings },
    { { 3, 18.0f, 1000.0f, "Rocket 2 smoke" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 4 },
      { { { 0.0f, 0.0f, -0.2f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om01_opening_bv_rocket_smoke,
      &cinfx_om01_opening_bv_rocket_2_smoke_settings },
    { { 8, 20.2f, 1000.0f, "Shot 1" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -4.0f, 78.1f, -52.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Velocipod Explosion" },
    { { 8, 19.5f, 1000.0f, "Shot 2" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -1.4f, 73.0f, -102.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Velocipod Explosion" },
#endif
    { { 1, 23.0f, 25.0f, "Tower Land Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -1.0f, 78.0f, -38.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om01_opening_dust,
      &cinfx_om01_opening_dust_settings },
    { { 6, 0.0f, 1000.0f, "Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
#if IN_JUL19
      { 0 },
#else
      { 1 },
#endif
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
#if IN_JUL19
      { 0 },
#else
      { 1 },
#endif
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_helicopter_tail_blade },
    { 0 }
};

z::smoke_trail::smoke_config cinfx_hs01_ending_smoke = {
    -10000.0f, -0.5f, 1.0f, 1.0f, { 0.0f, 0.0f, 0.0f }, 3.0f, -2.0f, 2.0f, 0.7f, 0.5f, 1.0f, true
};

z::smoke_trail::smoke_config cinfx_om01_towers_smoke = {
    -10000.0f, -0.1f, 2.0f, 5.0f, { 8.0f, 10.0f, 8.0f }, 150.0f, -2.0f, 2.0f, 0.7f, 20.0f, 0.2f
};

blur_settings cinfx_om01_towers_helicopter_blur = {
    1.0f, 0.4f, 0.9f, { 8, 15.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 32 }
};

static zCinFX_SparkDisk_param om01_towers_sparks = {
    { -100.0f, 63.3f, 104.0f }, { 0.0f, 1.0f, 0.0f }, 200.0f, 0.77f, -6.0f, 2.0f, 5.0f
};

NCINEntry cinfx_om01_towers[] = {
    { { 4, 1.65f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, NULL, zCinFX_Sparks_Once, NULL },
      { 0 },
      { 0 },
      NULL,
      &om01_towers_sparks },
    { { 3, 0.0f, 2.3f, "Tower Base Smoke" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 2 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om01_towers_smoke,
#if IN_JUL19
      &cinfx_om01_towers_smoke_emit_remaining },
#else
      &cinfx_om01_towers_smoke_settings },
#endif
    { { 1, 1.6f, 1.7f, "Tower Land Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 2 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om01_towers_dust,
      &cinfx_om01_towers_dust_settings },
    { { 6, 0.0f, 1000.0f, "Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 0 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 0 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_helicopter_tail_blade },
    { { 5, 4.0f, 4.77f, "Helicopter Escape Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
      { 0 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om01_towers_helicopter_blur },
    { 0 }
};

void zCineFX_Register_SceneOM01()
{
    static NCINMap cutmap[] = {
        { "om01_opening", cinfx_om01_opening, 0 },
        { "om01_tower", cinfx_om01_towers, 0 },
        { "om01_heli_escape", cinfx_om01_heli_escape, 0 },
        { "om01_frozone_chase", cinfx_om01_frozone_chase, 0 },
        { NULL, NULL, 0 }
    };

#if !IN_JUL19
    char* code = xSTGetLocalizationCode();
    if ((code[1] == 'U' && code[2] == 'S') || (code[1] == 'U' && code[2] == 'K') ||
        (code[1] == 'D' && code[2] == 'E') || (code[1] == 'D' && code[2] == 'K') ||
        (code[1] == 'E' && code[2] == 'S') || (code[1] == 'F' && code[2] == 'I') ||
        (code[1] == 'F' && code[2] == 'R') || (code[1] == 'I' && code[2] == 'T') ||
        (code[1] == 'J' && code[2] == 'P') || (code[1] == 'K' && code[2] == 'R') ||
        (code[1] == 'N' && code[2] == 'O') || (code[1] == 'N' && code[2] == 'L') ||
        (code[1] == 'S' && code[2] == 'E') || (code[1] == 'P' && code[2] == 'T')) {
        cutmap[2].cinfxtab[0].index.idx_anim = 3;
        cutmap[2].cinfxtab[1].index.idx_anim = 3;
    }
#endif

    zCineFXRegisterTable(cutmap);
}

zNPC::light_dust::config cinfx_ld04_opening_dash_dust = {
    0.3f, 0.5f, 0.2f, 0.2f, 2.0f, 2.0f, 100.0f, 40.0f, 0.2f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.07f, -5.0f, 5.0f, 2.0f,
    { 0.0f, 2.0f, 0.0f }
};

blur_settings cinfx_ld04_opening_dash_blur = { 0.2f, 0.4f, 0.0f, { 8, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.1f, 0.0f, 32 } };

z::smoke_trail::smoke_config cinfx_ld04_opening_dash_smoke = {
    -10000.0f, -0.15f, 1.5f, 0.5f, { 2.0f, 1.0f, 0.0f }, 400.0f, -2.0f, 2.0f, 0.7f, 1.0f, 0.1f
};

static dust_settings cinfx_ld04_opening_dash_dust_settings;

static F32 cinfx_ld04_opening_dash_smoke_emit_remaining;

static dust_settings cinfx_ld04_opening_dash_smoke_settings;

NCINEntry cinfx_ld04_opening_dash[] = {
    { { 5, 0.0f, 1000.0f, "Dash Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
      { 1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ld04_opening_dash_blur },
#if IN_JUL19
    { { 3, 0.0f, 3.0f, "Bus Exhaust" },
#else
    { { 3, 9.0f, 11.0f, "Bus Exhaust" },
#endif
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 0 },
      { { { 6.0f, 0.0f, 1.1f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ld04_opening_dash_smoke,
#if IN_JUL19
      &cinfx_ld04_opening_dash_smoke_emit_remaining },
    { { 1, 7.8f, 1000.0f, "Dash run dust" },
#else
      &cinfx_ld04_opening_dash_smoke_settings },
    { { 1, 16.0f, 1000.0f, "Dash run dust" },
#endif
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 1 },
      { { { 0.0f, -0.4f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ld04_opening_dash_dust,
      &cinfx_ld04_opening_dash_dust_settings },
    { 0 }
};

NCINEntry cinfx_ld04_ending_dash[] = {
    { { 5, 0.0f, 1000.0f, "Dash Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
      { 1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ld04_opening_dash_blur },
    { { 3, 0.0f, 1000.0f, "Bus Exhaust" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 1 },
      { { { 4.0f, 0.0f, -4.8f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ld04_opening_dash_smoke,
#if IN_JUL19
      &cinfx_ld04_opening_dash_smoke_emit_remaining },
#else
      &cinfx_ld04_opening_dash_smoke_settings },
#endif
    { { 1, 1.9f, 2.6f, "Dash run dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0 },
      { { { -0.8f, -0.4f, 0.2f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ld04_opening_dash_dust,
      &cinfx_ld04_opening_dash_dust_settings },
    { 0 }
};

void zCineFX_Register_SceneLD04()
{
    static NCINMap cutmap[] = {
        { "ld02_opening_dash", cinfx_ld04_opening_dash, 0 },
        { "ld02_ending_dash", cinfx_ld04_ending_dash, 0 },
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

#if !IN_JUL19
static incrediball_params cinfx_hs01_incrediball_intro_ball = {
    7, 1.0f, 1.0f, 3, { 4, 5, 6 }, 0, 0.0f, 0, 0.05f, 0.1f, 0.4f, 0.2f, 10.0f, 0.1f, 0.15f, 1.015f, 0.15f
};
#endif

#if IN_JUL19
static zCinFX_Rubble_param cinfx_hs01_incrediball_intro_rubble = { 200.0f, 0.0f, -6.0f, 2.0f, 5.0f };
#else
static zCinFX_Rubble_param cinfx_hs01_incrediball_intro_rubble = { 200.0f, 0.0f, -15.0f, 2.0f, 12.0f };
#endif

NCINEntry cinfx_hs01_incrediball_intro[] = {
#if !IN_JUL19
    { { 13, 0.0f, 1000.0f, "Incrediball Effect" },
      { zCinFX_Incrediball_Update, zCinFX_Incrediball_AR, zCinFX_Incrediball_Render, zCinFX_IB_Twk },
      { 0 },
      { 0 },
      &cinfx_hs01_incrediball_intro_ball },
#endif
    { { 9, 2.233f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, NULL, zCinFX_Rubble_Once, NULL },
      { 0 },
      { { { 8.4f, 0.0f, 61.6f }, { 0.0f, 1.0f, 0.0f } } },
      NULL,
      &cinfx_hs01_incrediball_intro_rubble },
#if IN_JUL19
    { { 9, 2.233f, 1000.0f, "" },
#else
    { { 9, 3.2366f, 1000.0f, "" },
#endif
      { zCinFX_CycleOnce_Upd, NULL, zCinFX_Rubble_Once, NULL },
      { 0 },
#if IN_JUL19
      { { { 8.4f, 0.0f, 61.6f }, { 0.0f, 1.0f, 0.0f } } },
#else
      { { { 22.15f, 0.0f, 53.57f }, { 0.0f, 1.0f, 0.0f } } },
#endif
      NULL,
      &cinfx_hs01_incrediball_intro_rubble },
#if IN_JUL19
    { { 9, 2.233f, 1000.0f, "" },
#else
    { { 9, 3.7f, 1000.0f, "" },
#endif
      { zCinFX_CycleOnce_Upd, NULL, zCinFX_Rubble_Once, NULL },
      { 0 },
#if IN_JUL19
      { { { 8.4f, 0.0f, 61.6f }, { 0.0f, 1.0f, 0.0f } } },
#else
      { { { 19.65f, 0.0f, 45.3f }, { 0.0f, 1.0f, 0.0f } } },
#endif
      NULL,
      &cinfx_hs01_incrediball_intro_rubble },
    { 0 }
};

#if !IN_JUL19
NCINEntry cinfx_hs01_ending[] = {
    { { 3, 0.0f, 1000.0f, "Rocket 1 smoke" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 1 },
      { { { 0.0f, 0.0f, -0.2f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_hs01_ending_smoke,
      &cinfx_om01_opening_bv_rocket_1_smoke_settings },
    { { 8, 3.0f, 1000.0f, "Explosion 1" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { 70.2f, 14.7f, 65.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"OM01 Bridge Explosion" },
    { 0 }
};

static incrediball_params cinfx_hs01_incrediball_ending_ball = {
    0, 1.0f, 1.0f, 3, { 4, 5, 6 }, 1, 6.68f, 6, 0.05f, 0.1f, 0.4f, 0.2f, 10.0f, 0.1f, 0.2f, 1.015f, 0.2f
};

NCINEntry cinfx_hs01_incrediball_ending[] = {
    { { 13, 0.0f, 1000.0f, "Incrediball Effect" },
      { zCinFX_Incrediball_Update, zCinFX_Incrediball_AR, zCinFX_Incrediball_Render, zCinFX_IB_Twk },
      { 0 },
      { 0 },
      &cinfx_hs01_incrediball_ending_ball },
    { { 8, 5.0f, 1000.0f, "Shot 1" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -2.6f, 0.0f, 43.7f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
    { { 8, 5.7f, 1000.0f, "Shot 2" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { 32.2f, 0.0f, 36.6f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
    { { 8, 6.2f, 1000.0f, "Shot 3" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { 59.2f, 0.0f, 38.5f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
    { 0 }
};
#endif

namespace {

const zFrozoneIceRecordEntry record_hs01_frozone[] = {
    {  0.037842f, {   0.33920f,   9.09655f,  86.28341f } },
    {  0.158914f, {   1.47210f,   8.79514f,  87.86815f } },
    {  0.283954f, {   2.63707f,   8.47795f,  89.45775f } },
    {  0.497537f, {   4.27376f,   7.54144f,  88.91596f } },
    {  0.586433f, {   4.70911f,   6.94424f,  87.06770f } },
    {  0.652649f, {   4.95996f,   6.44834f,  85.30653f } },
    {  0.711546f, {   5.15598f,   5.98044f,  83.52453f } },
    {  0.763990f, {   5.32574f,   5.54975f,  81.81013f } },
    {  0.816531f, {   5.50641f,   5.11013f,  80.00176f } },
    {  0.865027f, {   5.69265f,   4.70310f,  78.29031f } },
    {  0.917150f, {   5.93258f,   4.26941f,  76.43317f } },
    {  0.969527f, {   6.22058f,   3.84256f,  74.58302f } },
    {  1.021864f, {   6.57843f,   3.43213f,  72.78879f } },
    {  1.074145f, {   7.01718f,   3.03938f,  71.06231f } },
    {  1.121274f, {   7.54893f,   2.67651f,  69.42162f } },
    {  1.167741f, {   8.20112f,   2.30144f,  67.66506f } },
    {  1.187709f, {   8.51976f,   2.13821f,  66.87614f } },
    {  1.207573f, {   8.84470f,   1.97660f,  66.08786f } },
    {  1.230057f, {   9.22705f,   1.79510f,  65.18927f } },
    {  1.249933f, {   9.57492f,   1.63913f,  64.39953f } },
    {  1.269767f, {   9.92439f,   1.48573f,  63.61580f } },
    {  1.289671f, {  10.27741f,   1.33904f,  62.84761f } },
    {  1.302894f, {  10.51101f,   1.24329f,  62.34257f } },
    { -1.0f },
    {  3.000815f, {  21.62836f,  12.98274f,  39.27058f } },
    {  3.036759f, {  22.45098f,  13.08449f,  38.88725f } },
    {  3.075557f, {  23.33856f,  13.13203f,  38.50373f } },
    {  3.113759f, {  24.21181f,  13.12092f,  38.15576f } },
    {  3.152023f, {  25.08588f,  13.05572f,  37.83543f } },
    {  3.190896f, {  25.97317f,  12.93794f,  37.53691f } },
    {  3.229331f, {  26.84976f,  12.77379f,  37.26701f } },
    {  3.267565f, {  27.72138f,  12.56612f,  37.02318f } },
    {  3.306268f, {  28.60338f,  12.31235f,  36.80088f } },
    {  3.344609f, {  29.47619f,  12.02526f,  36.60105f } },
    {  3.382950f, {  30.34950f,  11.70621f,  36.42037f } },
    {  3.419802f, {  31.18791f,  11.37267f,  36.26396f } },
    {  3.457030f, {  32.03488f,  11.01230f,  36.12156f } },
    {  3.493477f, {  32.86409f,  10.63984f,  35.99606f } },
    {  3.529987f, {  33.69336f,  10.25033f,  35.88268f } },
    {  3.567135f, {  34.53836f,   9.84052f,  35.77892f } },
    {  3.603835f, {  35.37315f,   9.42521f,  35.68742f } },
    {  3.640618f, {  36.20832f,   9.00253f,  35.60456f } },
    {  3.678348f, {  37.06553f,   8.56585f,  35.52702f } },
    {  3.712219f, {  37.83557f,   8.17407f,  35.46313f } },
    {  3.750583f, {  38.70744f,   7.73372f,  35.39563f } },
    {  3.789058f, {  39.58175f,   7.29935f,  35.33180f } },
    {  3.823453f, {  40.36378f,   6.92040f,  35.27702f } },
    {  3.857805f, {  41.14421f,   6.55370f,  35.22350f } },
    {  3.897680f, {  42.05099f,   6.14503f,  35.16087f } },
    {  3.937599f, {  42.95900f,   5.76078f,  35.09582f } },
    {  3.977791f, {  43.87209f,   5.40299f,  35.02724f } },
    {  4.058589f, {  45.71182f,   4.78388f,  34.87130f } },
    {  4.138741f, {  47.53715f,   4.33450f,  34.68425f } },
    {  4.224684f, {  49.49787f,   4.06252f,  34.51764f } },
    {  4.307052f, {  51.37741f,   3.97514f,  34.43703f } },
    {  4.392159f, {  53.32414f,   4.02025f,  34.41887f } },
    {  4.475088f, {  55.22409f,   4.15195f,  34.44369f } },
    {  4.560568f, {  57.18719f,   4.33366f,  34.49539f } },
    {  4.643922f, {  59.10610f,   4.51095f,  34.55122f } },
    {  4.724748f, {  60.97087f,   4.64276f,  34.59502f } },
    {  4.805918f, {  62.87874f,   4.69665f,  34.61045f } },
    {  4.863409f, {  64.69398f,   4.70166f,  34.60899f } },
    {  4.926432f, {  66.60286f,   4.70662f,  34.60738f } },
    {  8.051879f, {  68.49873f,   5.24812f,  34.56246f } },
    {  8.175180f, {  70.26705f,   6.12571f,  34.76748f } },
    {  8.287569f, {  71.97124f,   6.90486f,  35.45050f } },
    {  8.335627f, {  72.75252f,   7.20354f,  35.81688f } },
    {  8.383890f, {  73.58586f,   7.46590f,  36.25071f } },
    {  8.426831f, {  74.37070f,   7.66501f,  36.69067f } },
    {  8.469956f, {  75.20689f,   7.81362f,  37.19515f } },
    {  8.508480f, {  75.98631f,   7.76493f,  37.69567f } },
    {  8.546264f, {  76.76682f,   7.52871f,  38.21944f } },
    {  8.578148f, {  77.43826f,   7.26292f,  38.68253f } },
    {  8.609946f, {  78.11803f,   7.00345f,  39.16082f } },
    {  8.641945f, {  78.81046f,   6.78638f,  39.65505f } },
    {  8.673899f, {  79.51060f,   6.58089f,  40.15795f } },
    {  8.705721f, {  80.21678f,   6.36080f,  40.66514f } },
    {  8.737622f, {  80.93065f,   6.16742f,  41.17681f } },
    {  8.769577f, {  81.65369f,   6.04469f,  41.68834f } },
    {  8.802107f, {  82.39415f,   6.03353f,  42.20558f } },
    {  8.834169f, {  83.12954f,   6.10035f,  42.70826f } },
    {  8.866306f, {  83.86947f,   6.18161f,  43.20175f } },
    {  8.898838f, {  84.62290f,   6.27760f,  43.68578f } },
    {  8.931519f, {  85.38269f,   6.38610f,  44.15340f } },
    {  8.963795f, {  86.13320f,   6.50412f,  44.59366f } },
    {  9.000916f, {  86.99944f,   6.65068f,  45.07071f } },
    {  9.037711f, {  87.85669f,   6.80702f,  45.50068f } },
    {  9.073855f, {  88.69814f,   6.96888f,  45.85841f } },
    {  9.110001f, {  89.53649f,   7.13694f,  46.13918f } },
    {  9.146164f, {  90.37234f,   7.30969f,  46.34967f } },
    {  9.188137f, {  91.33581f,   7.51367f,  46.51647f } },
    {  9.229414f, {  92.27652f,   7.71540f,  46.61086f } },
    {  9.270908f, {  93.21275f,   7.91682f,  46.64278f } },
    {  9.312164f, {  94.13110f,   8.11699f,  46.61355f } },
    {  9.353263f, {  95.03258f,   8.33377f,  46.49623f } },
    {  9.394174f, {  95.91664f,   8.57132f,  46.29269f } },
    {  9.434964f, {  96.78944f,   8.82330f,  46.02854f } },
    {  9.475721f, {  97.65579f,   9.08336f,  45.73185f } },
    {  9.516526f, {  98.52461f,   9.34358f,  45.43500f } },
    {  9.557403f, {  99.39715f,   9.59759f,  45.16402f } },
    { 10.630534f, {  99.59525f,   9.65440f,  45.10561f } },
};

const cinfx_frobridge_context frotext_hs01_frozone1 = {
    CINFX_FROBRIDGE_KEEP_ACTIVE, record_hs01_frozone, ARRAY_LENGTH(record_hs01_frozone)
};

const cinfx_frobridge_context frotext_hs01_frozone2 = { 0, record_hs01_frozone, ARRAY_LENGTH(record_hs01_frozone) };

} // namespace

#if !IN_JUL19
NCINEntry cinfx_hs01_frozone[] = {
    { { 1, 0.0f, 1.3f, "hs01_frozone Ice 1" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 6, 50 },
      { 0 },
      (void*)&frotext_hs01_frozone1 },
    { { 1, 2.9f, 1000000000.0f, "hs01_frozone Ice 2" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 6, 50 },
      { 0 },
      (void*)&frotext_hs01_frozone2 },
    { 0 }
};
#endif

zNPC::light_dust::config cinfx_hs01_elastigirl_dust = {
    0.7f, 0.7f, 3.0f, 2.0f, 6.0f, 9.0f, 800.0f, 0.0f, 0.2f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.05f, -5.0f, 5.0f, 0.6f,
    { 0.0f, 2.0f, 0.0f }
};

namespace {

const zFrozoneIceRecordEntry record_hs01_elastigirl[] = {
    {  3.433755f, { 131.66183f,   5.83625f, -11.63199f } },
    {  3.470748f, { 130.75430f,   5.80234f, -11.29068f } },
    {  3.508310f, { 129.83281f,   5.76967f, -10.93554f } },
    {  3.545681f, { 128.91602f,   5.73879f, -10.57610f } },
    {  3.583498f, { 127.98928f,   5.70883f, -10.20634f } },
    {  3.621137f, { 127.06689f,   5.68012f,  -9.83457f } },
    {  3.658805f, { 126.14279f,   5.65225f,  -9.45761f } },
    {  3.696510f, { 125.21780f,   5.62498f,  -9.07867f } },
    {  3.734203f, { 124.29510f,   5.59809f,  -8.69678f } },
    {  3.770572f, { 123.40287f,   5.57235f,  -8.32818f } },
    {  3.807174f, { 122.50493f,   5.54630f,  -7.95868f } },
    {  3.844255f, { 121.59525f,   5.51956f,  -7.58483f } },
    {  3.881542f, { 120.68139f,   5.49212f,  -7.21140f } },
    {  3.918821f, { 119.76796f,   5.46392f,  -6.84174f } },
    {  3.955767f, { 118.86157f,   5.43498f,  -6.47903f } },
    {  3.992444f, { 117.96180f,   5.40496f,  -6.12484f } },
    {  4.030063f, { 117.04086f,   5.37274f,  -5.76754f } },
    {  4.067854f, { 116.11382f,   5.33861f,  -5.41615f } },
    {  4.105670f, { 115.18608f,   5.30227f,  -5.07425f } },
    {  4.143382f, { 114.26093f,   5.26376f,  -4.74173f } },
    {  4.180964f, { 113.33981f,   5.22291f,  -4.42156f } },
    {  4.219026f, { 112.40719f,   5.17880f,  -4.10957f } },
    {  4.257721f, { 111.45789f,   5.13082f,  -3.80498f } },
    {  4.296428f, { 110.50830f,   5.07950f,  -3.51477f } },
    {  4.334225f, { 109.58305f,   5.02583f,  -3.24556f } },
    {  4.372251f, { 108.65018f,   4.96778f,  -2.99303f } },
    {  4.410475f, { 107.71246f,   4.90329f,  -2.76210f } },
    {  4.449202f, { 106.76238f,   4.82267f,  -2.57508f } },
    {  4.489040f, { 105.78640f,   4.72073f,  -2.44112f } },
    {  4.529107f, { 104.80412f,   4.60243f,  -2.35827f } },
    {  4.569378f, { 103.81616f,   4.47054f,  -2.32231f } },
    {  4.608986f, { 102.84502f,   4.33200f,  -2.32576f } },
    {  4.648784f, { 101.87015f,   4.18841f,  -2.35537f } },
    {  4.688872f, { 100.88667f,   4.04282f,  -2.40628f } },
    {  4.728283f, {  99.91982f,   3.90214f,  -2.46893f } },
    {  4.767112f, {  98.96925f,   3.76947f,  -2.53460f } },
    {  4.805954f, {  98.01638f,   3.64724f,  -2.59746f } },
    {  4.844922f, {  97.06039f,   3.53765f,  -2.64902f } },
    {  4.884051f, {  96.10044f,   3.44416f,  -2.68243f } },
    {  5.000831f, {  95.70917f,   3.38878f,  -2.73085f } },
};

const cinfx_frobridge_context frotext_hs01_elastigirl1 = {
    CINFX_FROBRIDGE_KEEP_ACTIVE, record_hs01_elastigirl, ARRAY_LENGTH(record_hs01_elastigirl)
};

const cinfx_frobridge_context frotext_hs01_elastigirl2 = {
    2, record_hs01_elastigirl, ARRAY_LENGTH(record_hs01_elastigirl)
};

} // namespace

blur_settings cinfx_hs01_car_blur = { 0.1f, 0.15f, 0.0f, { 8, 15.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -0.2f, 32 } };

static dust_settings cinfx_hs01_elastigirl_dust_settings;

#if !IN_JUL19
NCINEntry cinfx_hs01_elastigirl[] = {
    { { 1, 0.0f, 5.0f, "hs01_elastigirl Ice 1" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 5, 50 },
      { 0 },
      (void*)&frotext_hs01_elastigirl1 },
    { { 1, 0.0f, 5.0f, "hs01_elastigirl Ice 2" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 5, 50 },
      { 0 },
      (void*)&frotext_hs01_elastigirl2 },
    { { 5, 0.0f, 1000.0f, "Car Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
      { 9 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_hs01_car_blur },
    { { 1, 4.7f, 5.2f, "Car Land Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0, -1 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 94.7f, 2.0f, -4.2f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_hs01_elastigirl_dust,
      &cinfx_hs01_elastigirl_dust_settings },
    { 0 }
};
#endif

void zCineFX_Register_SceneHS01()
{
    static NCINMap cutmap[] = {
        { "hs01_incrediball_intro", cinfx_hs01_incrediball_intro, 0 },
#if !IN_JUL19
        { "hs01_incrediball_ending", cinfx_hs01_incrediball_ending, 0 },
        { "hs01_frozone", cinfx_hs01_frozone, 0 },
        { "hs01_elastigirl", cinfx_hs01_elastigirl, 0 },
        { "hs01_ending", cinfx_hs01_ending, 0 },
#endif
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

zNPC::light_dust::config cinfx_nj02_opening_dust = {
    0.7f, 0.8f, 0.25f, 0.25f, 9.0f, 7.0f, 300.0f, 40.0f, 0.5f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.1f, -5.0f, 5.0f, 2.5f
};

zNPC::light_dust::config cinfx_nj02_turret_pickup_dust = {
    0.7f, 0.8f, 0.25f, 0.25f, 9.0f, 7.0f, 300.0f, 40.0f, 0.5f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.1f, -5.0f, 5.0f, 2.5f
};

zNPC::light_dust::config cinfx_nj02_ending_dust = {
    0.7f, 0.8f, 0.25f, 0.25f, 9.0f, 7.0f, 300.0f, 40.0f, 0.5f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.1f, -5.0f, 5.0f, 2.5f
};

zNPC::light_dust::config cinfx_nj02_rolling_omni_dust = {
    1.0f, 4.3f, 0.1f, 2.0f, 8.0f, 12.0f, 500.0f, 10.0f, 2.5f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.2f, -5.0f, 5.0f, 4.2f
};

zNPC::light_dust::config cinfx_nj02_opening_omni_dust = {
    1.0f, 4.3f, 0.1f, 2.0f, 18.0f, 22.0f, 400.0f, 10.0f, 2.5f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.2f, -5.0f, 5.0f, 4.2f
};

static dust_settings cinfx_nj02_opening_dust_settings;

static dust_settings cinfx_nj02_ending_dust_settings;

static dust_settings cinfx_nj02_turret_pickup_dust_settings;

z::smoke_trail::smoke_config cinfx_nj02_omni_trees_smoke = {
    -10000.0f, -0.05f, 1.0f, 1.0f, { 0.0f, 1.0f, 0.0f }, 100.0f, -2.0f, 2.0f, 0.4f, 4.0f, 0.2f
};

static zCinFX_SparkDisk_param nj02_turret_pickup_sparks = {
    { -100.0f, 63.3f, 104.0f }, { 0.0f, 1.0f, 0.0f }, 200.0f, 0.3f, -6.0f, 2.0f, 5.0f
};

NCINEntry cinfx_nj02_turret_pickup[] = {
    { { 1, 0.4f, 0.6f, "Pickup Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 2 },
      { { { 0.8f, 0.2f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_turret_pickup_dust,
      &cinfx_nj02_turret_pickup_dust_settings },
    { { 4, 1.65f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, NULL, zCinFX_Sparks_Once, NULL },
      { 0 },
      { 0 },
      NULL,
      &nj02_turret_pickup_sparks },
    { 0 }
};

NCINEntry cinfx_nj02_turret_dropoff[] = {
    { { 1, 1.7f, 2.0f, "Pickup Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 1 },
      { { { 0.0f, 0.6f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_turret_pickup_dust,
      &cinfx_nj02_turret_pickup_dust_settings },
    { 0 }
};

NCINEntry cinfx_nj02_ending[] = {
#if IN_JUL19
    { { 1, 1.4f, 1.7f, "Attack Miss Dust" },
#else
    { { 5, 4.0f, 20.0f, "Mr I Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
      { 1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ld04_opening_dash_blur },
    { { 1, 1.8f, 2.1f, "Attack Miss Dust" },
#endif
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
#if IN_JUL19
      { 0, -1 },
#else
      { 0, 25 },
#endif
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -156.1f, 6.25f, -17.7f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_ending_dust,
      &cinfx_nj02_ending_dust_settings },
    { 0 }
};

NCINEntry cinfx_nj02_opening[] = {
#if !IN_JUL19
    { { 5, 0.0f, 10.0f, "Mr I Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
      { 2 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ld04_opening_dash_blur },
#endif
    { { 1, 0.6f, 1.0f, "Impact Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
#if IN_JUL19
      { 0 },
#else
      { 2 },
#endif
      { { { 0.0f, -1.2f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_opening_dust,
      &cinfx_nj02_opening_dust_settings },
#if IN_JUL19
    { { 8, 4.2f, 1000.0f, "Tree Hit 1" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -228.0f, 32.0f, -143.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
    { { 8, 4.5f, 1000.0f, "Tree Hit 2" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -230.0f, 28.0f, -152.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
    { { 8, 5.2f, 1000.0f, "Tree Hit 3" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -228.0f, 29.0f, -150.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
    { { 8, 5.6f, 1000.0f, "Tree Hit 3" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -228.0f, 29.0f, -147.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
#endif
    { 0 }
};

static dust_settings cinfx_nj02_rolling_omni_dust_settings;

static dust_settings cinfx_nj02_opening_omni_dust_settings;

static dust_settings cinfx_nj02_omni_trees_smoke_settings;

#if !IN_JUL19
NCINEntry cinfx_nj02_omni_trees[] = {
    { { 1, 0.8f, 1.4f, "Rolling Omni" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 1 },
      { { { 0.0f, -6.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_rolling_omni_dust,
      &cinfx_nj02_rolling_omni_dust_settings },
    { { 1, 2.1f, 2.3f, "Opening Omni" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 1 },
      { { { 0.0f, -3.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_opening_omni_dust,
      &cinfx_nj02_opening_omni_dust_settings },
    { { 3, 1.0f, 1000.0f, "Smoking velocipod" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 0, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -122.0f, 8.0f, 18.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_omni_trees_smoke,
      &cinfx_nj02_omni_trees_smoke_settings },
    { { 3, 1.4f, 1000.0f, "Smoking velocipod" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 0, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -135.0f, 7.0f, 11.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_omni_trees_smoke,
      &cinfx_nj02_omni_trees_smoke_settings },
    { { 3, 1.6f, 1000.0f, "Smoking velocipod" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 0, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -138.0f, 7.0f, 6.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_omni_trees_smoke,
      &cinfx_nj02_omni_trees_smoke_settings },
    { 0 }
};
#endif

void zCineFX_Register_SceneNJ02()
{
    static NCINMap cutmap[] = {
        { "nj02_opening", cinfx_nj02_opening, 0 },
        { "nj02_turret_pickup", cinfx_nj02_turret_pickup, 0 },
        { "nj02_turret_dropoff", cinfx_nj02_turret_dropoff, 0 },
        { "nj02_ending", cinfx_nj02_ending, 0 },
#if !IN_JUL19
        { "nj02_omni_trees", cinfx_nj02_omni_trees, 0 },
#endif
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

zNPC::light_dust::config cinfx_ni03_opening_omni_dust3 = {
    1.0f, 2.0f, 4.0f, 6.0f, 9.0f, 11.0f, 300.0f, 2.0f, 0.5f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.15f, -5.0f, 5.0f, 2.5f
};

static dust_settings cinfx_ni03_opening_omni_dust1_settings;

static dust_settings cinfx_ni03_opening_omni_dust2_settings;

static dust_settings cinfx_ni03_opening_omni_dust3_settings;

NCINEntry cinfx_ni03_opening_omni[] = {
    { { 1, 0.5f, 0.9f, "Mr I Land Dust 1" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0, -1 },
      { { { 0.0f, -0.3f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 59.5f, -7.6f, 52.8f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_ending_dust,
      &cinfx_ni03_opening_omni_dust1_settings },
    { { 1, 2.0f, 2.4f, "Mr I Land Dust 2" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0, -1 },
      { { { 0.0f, -0.3f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 61.0f, -7.5f, 55.75f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj02_ending_dust,
      &cinfx_ni03_opening_omni_dust2_settings },
    { { 1, 2.2f, 2.5f, "Omnidroid Land Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 1, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 41.7f, -7.5f, 71.7f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ni03_opening_omni_dust3,
      &cinfx_ni03_opening_omni_dust3_settings },
#if !IN_JUL19
    { { 14, 3.0f, 10.0f, "Omnidroid Eyeball" },
      { zCinFX_Model_Upd, zCinFX_Model_AR, NULL, zCinFX_Model_Twk },
      { 1, 5 },
      { { { 0.0f, -0.08f, 0.01f }, { 2.0f, 2.0f, 2.0f } } },
      (void*)HASH_omni_eye },
#endif
    { 0 }
};

#if !IN_JUL19
NCINEntry cinfx_ni03_ending[] = {
    { { 14, 0.0f, 2.0f, "Omnidroid Eyeball" },
      { zCinFX_Model_Upd, zCinFX_Model_AR, NULL, zCinFX_Model_Twk },
      { 0, 5 },
      { { { 0.0f, -0.08f, 0.01f }, { 2.0f, 2.0f, 2.0f } } },
      (void*)HASH_omni_eye },
    { 0 }
};
#endif

void zCineFX_Register_SceneNI03()
{
    static NCINMap cutmap[] = {
        { "ni03_opening_omni", cinfx_ni03_opening_omni, 0 },
#if !IN_JUL19
        { "ni03_ending", cinfx_ni03_ending, 0 },
#endif
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

zNPC::light_dust::config cinfx_ft01_dash_vine_dust = {
    1.2f, 1.8f, 0.25f, 0.25f, 4.0f, 8.0f, 300.0f, 40.0f, 0.8f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.07f, -5.0f, 5.0f, 2.0f
};

blur_settings cinfx_ft01_dash_vine_blur = { 0.1f, 0.1f, 0.9f, { 8, 15.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.02f, 0.0f, 32 } };

static dust_settings cinfx_ft01_dash_vine_dust_settings;

NCINEntry cinfx_ft01_dash_vine[] = {
    { { 5, 0.0f, 1000.0f, "Dash Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
      { 0 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ft01_dash_vine_blur },
    { { 1, 3.14f, 1000.0f, "Run Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0 },
      { { { 0.0f, -0.3f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ft01_dash_vine_dust,
      &cinfx_ft01_dash_vine_dust_settings },
    { { 1, 0.0f, 0.5f, "Run Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0 },
      { { { 0.0f, -0.3f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ft01_dash_vine_dust,
      &cinfx_ft01_dash_vine_dust_settings },
    { 0 }
};

void zCineFX_Register_SceneFT01()
{
    static NCINMap cutmap[] = {
        { "ft02_dash_vine", cinfx_ft01_dash_vine, 0 },
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

namespace {

const zFrozoneIceRecordEntry record_om03_opening[] = {
    {  0.000000f, { -99.32068f,  51.74769f, 127.62198f } },
    {  0.073127f, { -100.23318f,  52.26704f, 129.11957f } },
    {  0.115732f, { -101.18729f,  52.82119f, 130.73130f } },
    {  0.156566f, { -102.09387f,  53.35050f, 132.28730f } },
    {  0.198545f, { -103.01820f,  53.89280f, 133.89734f } },
    {  0.241313f, { -103.94950f,  54.44462f, 135.54912f } },
    {  0.283635f, { -104.86414f,  54.98880f, 137.19243f } },
    {  0.326266f, { -105.78046f,  55.53601f, 138.85625f } },
    {  0.369021f, { -106.69575f,  56.08480f, 140.53250f } },
    {  0.408832f, { -107.54270f,  56.59549f, 142.09877f } },
    {  0.451470f, { -108.44862f,  57.14120f, 143.78133f } },
    {  0.493539f, { -109.34087f,  57.68063f, 145.44557f } },
    {  0.533520f, { -110.18887f,  58.19260f, 147.03041f } },
    {  0.574305f, { -111.05389f,  58.71611f, 148.64911f } },
    {  0.616135f, { -111.94213f,  59.25362f, 150.31090f } },
    {  0.657510f, { -112.82393f,  59.78623f, 151.95549f } },
    {  0.698913f, { -113.70745f,  60.32040f, 153.60013f } },
    {  0.739537f, { -114.58244f,  60.84529f, 155.21202f } },
    {  0.780516f, { -115.46842f,  61.37734f, 156.83590f } },
    {  0.821143f, { -116.35265f,  61.90559f, 158.44197f } },
    {  0.861444f, { -117.23722f,  62.43240f, 160.03238f } },
    {  0.901903f, { -118.13391f,  62.96231f, 161.62367f } },
    {  0.942869f, { -119.05044f,  63.50245f, 163.22757f } },
    {  0.983919f, { -119.98036f,  64.04665f, 164.82785f } },
    {  1.024991f, { -120.92004f,  64.59291f, 166.42255f } },
    {  1.066062f, { -121.87180f,  65.14223f, 168.00920f } },
    {  1.106595f, { -122.82504f,  65.68835f, 169.56429f } },
    {  1.147604f, { -123.80320f,  66.24454f, 171.12688f } },
    {  1.187517f, { -124.77039f,  66.78931f, 172.63773f } },
    {  1.227448f, { -125.75134f,  67.33776f, 174.13768f } },
    {  1.267155f, { -126.74334f,  67.88658f, 175.61696f } },
    {  1.307250f, { -127.76299f,  68.44519f, 177.09630f } },
    {  1.347069f, { -128.79366f,  69.00527f, 178.55116f } },
    {  1.387517f, { -129.85904f,  69.57749f, 180.01451f } },
    {  1.428505f, { -130.95749f,  70.16270f, 181.48087f } },
    {  1.469444f, { -132.07927f,  70.75289f, 182.92839f } },
    {  1.510930f, { -133.23860f,  71.35700f, 184.37445f } },
    {  1.552417f, { -134.42049f,  71.96661f, 185.80199f } },
    {  1.593845f, { -135.62494f,  72.58084f, 187.20706f } },
    {  1.632107f, { -136.83998f,  73.20287f, 188.46540f } },
    {  1.670142f, { -138.26027f,  73.94264f, 189.64238f } },
    {  1.704555f, { -139.70369f,  74.69579f, 190.64522f } },
    {  1.735917f, { -141.12935f,  75.43366f, 191.50833f } },
    {  1.767501f, { -142.65560f,  76.21481f, 192.32758f } },
    {  1.798792f, { -144.24477f,  77.01118f, 193.08722f } },
    {  1.830157f, { -145.89441f,  77.81612f, 193.79909f } },
    {  1.861702f, { -147.59256f,  78.61859f, 194.46367f } },
    {  1.893104f, { -149.30263f,  79.39519f, 195.07545f } },
    {  1.924518f, { -151.01776f,  80.13547f, 195.63805f } },
    {  1.955799f, { -152.71446f,  80.82208f, 196.14839f } },
    {  1.986925f, { -154.37320f,  81.44128f, 196.60728f } },
    {  2.021281f, { -156.15030f,  82.03477f, 197.05746f } },
    {  2.056064f, { -157.87166f,  82.52045f, 197.45233f } },
    {  2.074852f, { -158.76120f,  82.72853f, 197.64078f } },
    {  2.093812f, { -159.62694f,  82.89706f, 197.81268f } },
    {  2.115997f, { -160.58083f,  83.02288f, 197.98650f } },
    {  2.138486f, { -161.51323f,  83.10551f, 198.14656f } },
    {  2.160672f, { -162.39532f,  83.13087f, 198.28650f } },
    {  2.183603f, { -163.30157f,  83.12898f, 198.42389f } },
    {  2.205914f, { -164.17911f,  83.10786f, 198.55217f } },
    {  2.228562f, { -165.06345f,  83.05941f, 198.67418f } },
    {  2.253965f, { -166.04730f,  82.97386f, 198.80019f } },
    {  2.279453f, { -167.02760f,  82.86335f, 198.91655f } },
    {  2.304570f, { -167.98703f,  82.73145f, 199.02110f } },
    {  2.329474f, { -168.93034f,  82.57437f, 199.11273f } },
    {  2.354163f, { -169.85475f,  82.39407f, 199.18920f } },
    {  2.378944f, { -170.77655f,  82.19539f, 199.25480f } },
    {  2.403991f, { -171.70236f,  81.97708f, 199.30939f } },
    {  2.428699f, { -172.60625f,  81.74104f, 199.34753f } },
    {  2.453693f, { -173.51132f,  81.48500f, 199.37007f } },
    {  2.478783f, { -174.41225f,  81.21509f, 199.37868f } },
    {  2.504284f, { -175.32002f,  80.92802f, 199.37236f } },
    {  2.529521f, { -176.20885f,  80.62923f, 199.34749f } },
    {  2.554760f, { -177.08803f,  80.31854f, 199.30222f } },
    {  2.580107f, { -177.96225f,  79.99847f, 199.24028f } },
    {  2.605169f, { -178.81786f,  79.67506f, 199.16257f } },
    {  2.630234f, { -179.66325f,  79.34499f, 199.06459f } },
    {  2.655437f, { -180.50325f,  79.00661f, 198.94283f } },
    {  2.680358f, { -181.32450f,  78.67008f, 198.80392f } },
    {  2.708087f, { -182.22675f,  78.29413f, 198.62611f } },
    {  2.735884f, { -183.11967f,  77.91600f, 198.42212f } },
    {  2.763710f, { -184.00043f,  77.53933f, 198.18721f } },
    {  2.791303f, { -184.86104f,  77.17035f, 197.92350f } },
    {  2.819067f, { -185.71430f,  76.80456f, 197.63002f } },
    {  2.847057f, { -186.56134f,  76.44363f, 197.30490f } },
    {  2.875387f, { -187.40518f,  76.08803f, 196.94481f } },
    {  2.903270f, { -188.22255f,  75.74863f, 196.55904f } },
    {  2.931139f, { -189.02510f,  75.42484f, 196.13792f } },
    {  2.959579f, { -189.83394f,  75.10020f, 195.66592f } },
    {  2.987721f, { -190.62796f,  74.77635f, 195.15802f } },
    {  3.012601f, { -191.32530f,  74.48614f, 194.67722f } },
    {  3.037628f, { -192.02437f,  74.19246f, 194.16785f } },
    {  3.061959f, { -192.69826f,  73.90258f, 193.64111f } },
    {  3.086286f, { -193.36818f,  73.61058f, 193.08742f } },
    {  3.110747f, { -194.03812f,  73.31487f, 192.51001f } },
    {  3.135236f, { -194.70473f,  73.01651f, 191.91173f } },
    {  3.159482f, { -195.35893f,  72.71781f, 191.29367f } },
    {  3.183892f, { -196.01420f,  72.41583f, 190.65332f } },
    {  3.208225f, { -196.66443f,  72.11335f, 189.99963f } },
    {  3.232730f, { -197.31610f,  71.80694f, 189.32585f } },
    {  3.256934f, { -197.95210f,  71.50169f, 188.64021f } },
    {  3.281245f, { -198.58788f,  71.19395f, 187.94096f } },
    {  3.305272f, { -199.21301f,  70.88869f, 187.24010f } },
    {  3.326627f, { -199.76428f,  70.61615f, 186.60735f } },
    {  3.350713f, { -200.38153f,  70.30749f, 185.88512f } },
    {  3.372082f, { -200.92657f,  70.03300f, 185.23946f } },
    {  3.393212f, { -201.46245f,  69.76099f, 184.59532f } },
    {  3.414847f, { -202.00726f,  69.48140f, 183.93188f } },
    {  3.436227f, { -202.54317f,  69.20461f, 183.27414f } },
    {  3.457567f, { -203.07330f,  68.92833f, 182.61519f } },
    {  3.481046f, { -203.65283f,  68.62435f, 181.88971f } },
    {  3.504384f, { -204.22539f,  68.32204f, 181.16873f } },
    {  3.527449f, { -204.78640f,  68.02258f, 180.45802f } },
    {  3.550534f, { -205.34343f,  67.72287f, 179.75010f } },
    {  3.573366f, { -205.89111f,  67.42643f, 179.05328f } },
    {  3.596360f, { -206.43848f,  67.12788f, 178.35683f } },
    {  3.618962f, { -206.97157f,  66.83514f, 177.68100f } },
    {  3.641711f, { -207.50502f,  66.54092f, 177.00685f } },
    {  3.664325f, { -208.03157f,  66.24899f, 176.34424f } },
    {  3.687294f, { -208.56107f,  65.95322f, 175.68475f } },
    {  3.710525f, { -209.09323f,  65.65496f, 175.02795f } },
    {  3.736672f, { -209.68764f,  65.32042f, 174.30328f } },
    {  3.762552f, { -210.27013f,  64.99014f, 173.60530f } },
    {  3.788408f, { -210.84500f,  64.66177f, 172.93085f } },
    {  3.814186f, { -211.41315f,  64.33626f, 172.27809f } },
    {  3.840140f, { -211.98080f,  64.01032f, 171.64227f } },
    {  3.866817f, { -212.56041f,  63.67677f, 171.01413f } },
    {  3.895808f, { -213.17903f,  63.31749f, 170.37036f } },
    {  3.924263f, { -213.78154f,  62.96751f, 169.77354f } },
    {  3.956105f, { -214.44743f,  62.57977f, 169.14912f } },
    {  3.987713f, { -215.10005f,  62.19854f, 168.57974f } },
    {  4.019710f, { -215.75255f,  61.81654f, 168.05678f } },
    {  4.054678f, { -216.45583f,  61.40533f, 167.55110f } },
    {  4.092813f, { -217.21086f,  60.96330f, 167.08244f } },
    {  4.131178f, { -217.94711f,  60.52498f, 166.70901f } },
    {  4.174434f, { -218.72543f,  60.03586f, 166.42761f } },
    {  4.220914f, { -219.50974f,  59.51622f, 166.26668f } },
    {  4.270440f, { -220.29301f,  58.96771f, 166.23894f } },
    {  4.321673f, { -221.04608f,  58.40806f, 166.36660f } },
    {  4.375495f, { -221.78970f,  57.82651f, 166.63559f } },
    {  4.429626f, { -222.49602f,  57.25077f, 167.03290f } },
    {  4.481934f, { -223.14490f,  56.70110f, 167.52065f } },
    {  4.534115f, { -223.77002f,  56.15969f, 168.08116f } },
    {  4.583402f, { -224.34648f,  55.65615f, 168.67230f } },
    {  4.630476f, { -224.89102f,  55.18092f, 169.26929f } },
    {  4.677696f, { -225.43692f,  54.70992f, 169.89110f } },
    {  4.724584f, { -225.98448f,  54.24825f, 170.51643f } },
    {  4.771735f, { -226.54681f,  53.78902f, 171.13782f } },
    {  4.818733f, { -227.12598f,  53.33865f, 171.73810f } },
    {  4.865740f, { -227.72704f,  52.89371f, 172.30727f } },
    {  4.915407f, { -228.39822f,  52.43003f, 172.85223f } },
    {  4.965544f, { -229.11084f,  51.96825f, 173.33928f } },
    {  5.015949f, { -229.88112f,  51.51193f, 173.73357f } },
    {  5.064340f, { -230.67703f,  51.09358f, 174.03786f } },
    {  5.112030f, { -231.54361f,  50.73980f, 174.29391f } },
    {  5.156356f, { -232.40990f,  50.45261f, 174.50612f } },
    {  5.200854f, { -233.33112f,  50.19271f, 174.69554f } },
    {  5.242656f, { -234.23730f,  49.96898f, 174.85313f } },
    {  5.283816f, { -235.15923f,  49.75402f, 174.99330f } },
    {  5.325639f, { -236.11699f,  49.53368f, 175.12257f } },
    {  5.363845f, { -237.00464f,  49.32287f, 175.23077f } },
};

const cinfx_frobridge_context frotext_om03_opening1 = { 0, record_om03_opening, ARRAY_LENGTH(record_om03_opening) };

} // namespace

NCINEntry cinfx_om03_opening[] = {
#if IN_JUL19
    { { 6, 0.0f, 1000.0f, "Police Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 7 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_police_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Police Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 7 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_police_helicopter_tail_blade },
#endif
    { { 6, 0.0f, 1000.0f, "Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
#if IN_JUL19
      { 6 },
#else
      { 1 },
#endif
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_boss_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
#if IN_JUL19
      { 6 },
#else
      { 1 },
#endif
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
#if IN_JUL19
      &bv_boss_helicopter_tail_blade },
    { { 6, 0.0f, 1000.0f, "Henchmen Blade 1" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 0 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_hench1_fly_blade },
    { { 6, 0.0f, 1000.0f, "Henchmen Blade 2" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 1 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_hench2_fly_blade },
    { { 6, 0.0f, 1000.0f, "Henchmen Blade 3" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 2 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_hench3_fly_blade },
    { { 6, 0.0f, 1000.0f, "Henchmen Blade 4" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 3 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_hench4_fly_blade },
#else
      &bv_boss_helicopter_tail_blade_2 },
    { { 1, 0.0f, CINFX_FRAMES(1000000000), "om03_opening Ice" },
      { cinfx_frobridge_update, cinfx_frobridge_animate, cinfx_frobridge_render, cinfx_frobridge_add_tweaks },
      { 4, 51 },
      { 0 },
      (void*)&frotext_om03_opening1 },
#endif
    { 0 }
};

#if !IN_JUL19
NCINEntry cinfx_om03_ending[] = {
    { { 6, 0.0f, 1000.0f, "Police Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 3 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_police_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Police Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 3 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_police_helicopter_tail_blade },
    { { 6, 0.0f, 1000.0f, "Hench 1 blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 0 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_hench4_fly_blade },
    { { 6, 0.0f, 1000.0f, "Hench 2 Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 1 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_hench3_fly_blade },
    { 0 }
};

NCINEntry cinfx_om03_copter_ride_02[] = {
    { { 3, 4.9f, 7.0f, "Rocket 1 smoke" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 4 },
      { { { 0.0f, 0.0f, -0.2f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om01_opening_bv_rocket_smoke,
      &cinfx_om01_opening_bv_rocket_1_smoke_settings },
    { { 3, 5.3f, 7.0f, "Rocket 2 smoke" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 3 },
      { { { 0.0f, 0.0f, -0.2f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om01_opening_bv_rocket_smoke,
      &cinfx_om01_opening_bv_rocket_2_smoke_settings },
    { { 3, 7.0f, 1000.0f, "Rocket 1 smoke" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 4 },
      { { { 0.0f, 0.0f, -0.2f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om01_opening_bv_rocket_smoke,
      &cinfx_om01_opening_bv_rocket_1_smoke_settings },
    { { 3, 7.0f, 1000.0f, "Rocket 2 smoke" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 3 },
      { { { 0.0f, 0.0f, -0.2f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_om01_opening_bv_rocket_smoke,
      &cinfx_om01_opening_bv_rocket_2_smoke_settings },
    { { 6, 0.0f, 1000.0f, "Police Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 2 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_police_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 1 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_boss_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 1 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_boss_helicopter_tail_blade },
    { { 6, 0.0f, 1000.0f, "Police Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 2 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_police_helicopter_tail_blade_2 },
    { 0 }
};

NCINEntry cinfx_om03_copter_ride_01[] = {
    { { 6, 0.0f, 1000.0f, "Police Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 1 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_police_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Helicopter Main Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 2 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_boss_helicopter_main_blade },
    { { 6, 0.0f, 1000.0f, "Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 2 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_boss_helicopter_tail_blade },
    { { 6, 0.0f, 1000.0f, "Police Helicopter Tail Blade" },
      { zCinFX_Blade_Upd, zCinFX_Blade_AR, NULL, zCinFX_Blade_Twk },
      { 1 },
      { { { 0.0f, -4.0f, 34.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &bv_police_helicopter_tail_blade_2 },
    { 0 }
};
#endif

void zCineFX_Register_SceneOM03()
{
    static NCINMap cutmap[] = {
        { "om03_opening", cinfx_om03_opening, 0 },
#if !IN_JUL19
        { "om03_ending", cinfx_om03_ending, 0 },
        { "om03_copter_ride_01", cinfx_om03_copter_ride_01, 0 },
        { "om03_copter_ride_02", cinfx_om03_copter_ride_02, 0 },
#endif
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

#if !IN_JUL19
static incrediball_params cinfx_ft03_ending_ball = {
    0, 1.3f, -0.2f, 2, { 2, 4, 0 }, 0, 0.0f, 0, 0.05f, 0.1f, 0.4f, 0.2f, 10.0f, 0.1f, 0.2f, 1.015f, 0.2f
};
#endif

zNPC::light_dust::config cinfx_ft04_ending_dust = {
    1.2f, 1.8f, 1.5f, 2.0f, 0.0f, 1.0f, 300.0f, 40.0f, 0.8f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.03f, -5.0f, 5.0f, 5.0f
};

static dust_settings cinfx_ft04_ending_dust_settings;

static dust_settings cinfx_ft03_tower_fall_dust_settings;

NCINEntry cinfx_ft03_tower_fall[] = {
    { { 8, 4.8f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 0, -1 },
      { { { -15.8f, -11.3f, 13.9f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"OM01 Bridge Explosion" },
    { { 1, 4.8f, 5.2f, "Tower Land Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0, -1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -15.8f, -20.0f, 13.9f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ni03_opening_omni_dust3,
      &cinfx_ft03_tower_fall_dust_settings },
    { 0 }
};

NCINEntry cinfx_ft04_ending[] = {
    { { 1, 0.0f, 0.6f, "Run Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0 },
      { { { 0.0f, -3.1f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ft04_ending_dust,
      &cinfx_ft04_ending_dust_settings },
#if !IN_JUL19
    { { 13, 0.0f, 1000.0f, "Incrediball Effect" },
      { zCinFX_Incrediball_Update, zCinFX_Incrediball_AR, zCinFX_Incrediball_Render, zCinFX_IB_Twk },
      { 0 },
      { 0 },
      &cinfx_ft03_ending_ball },
#endif
    { 0 }
};

void zCineFX_Register_SceneFT03()
{
    static NCINMap cutmap[] = {
        { "FT04_tower_fall", cinfx_ft03_tower_fall, 0 },
        { "FT04_ending_launch", cinfx_ft04_ending, 0 },
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

blur_settings cinfx_rs01_opening_mr_i_blur = { 0.2f, 0.2f, 0.0f, { 8, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.05f, 0.0f, 32 } };

violet_invis cinfx_rs01_opening_mr_i_violet = { 21.633f, 255.0f, 21.966f };

NCINEntry cinfx_rs01_opening_mr_i[] = {
    { { 5, 0.0f, 1000.0f, "Dash Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
      { 0 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_rs01_opening_mr_i_blur },
#if !IN_JUL19
    { { 12, 0.0f, 1000.0f, "" },
      { zCinFX_Violet_Update, zCinFX_Violet_AR, NULL, NULL },
      { 3 },
      { 0 },
      &cinfx_rs01_opening_mr_i_violet },
#endif
    { 0 }
};

void zCineFX_Register_SceneRS01()
{
    static NCINMap cutmap[] = {
        { "rs01_opening_mr_i", cinfx_rs01_opening_mr_i, 0 },
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

#if IN_JUL19
NCINEntry cinfx_rs02_opening_elastigirl[] = {
#else
NCINEntry cinfx_rs01_opening_elastigirl[] = {
#endif
    { { 5, 0.0f, 1000.0f, "Dash Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
#if IN_JUL19
      { 1 },
#else
      { 0 },
#endif
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_rs01_opening_mr_i_blur },
#if !IN_JUL19
    { { 12, 0.0f, 1000.0f, "Violet Invisibility" },
      { zCinFX_Violet_Update, zCinFX_Violet_AR, NULL, NULL },
      { 3 },
      { 0 },
      &cinfx_rs01_opening_mr_i_violet },
#endif
    { 0 }
};

void zCineFX_Register_SceneRS02()
{
    static NCINMap cutmap[] = {
#if IN_JUL19
        { "rs01_opening_elastigirl", cinfx_rs02_opening_elastigirl, 0 },
#else
        { "rs01_opening_elastigirl", cinfx_rs01_opening_elastigirl, 0 },
#endif
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

zNPC::light_dust::config cinfx_nj01_opening_dust = {
    1.0f, 4.3f, 0.1f, 1.0f, 8.0f, 12.0f, 300.0f, 10.0f, 2.5f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.1f, -5.0f, 5.0f, 4.2f
};

blur_settings cinfx_nj01_opening_blur = { 0.6f, 0.08f, 0.0f, { 8, 13.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 32 } };

#if IN_JUL19
static F32 cinfx_nj01_opening_dust_emit_remaining;
#endif

static dust_settings cinfx_nj01_opening_dust_settings;

z::smoke_trail::smoke_config cinfx_nj01_break_open_smoke = {
    -10000.0f, -0.05f, 1.0f, 1.5f, { 0.0f, 0.0f, 0.0f }, 400.0f, -2.0f, 2.0f, 0.7f, 6.0f, 0.15f
};

static F32 cinfx_nj01_break_open_smoke_emit_remaining;

static dust_settings cinfx_nj01_break_open_smoke_settings;

NCINEntry cinfx_nj01_opening[] = {
    { { 5, 0.0f, 1000.0f, "Pod Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
      { 0 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj01_opening_blur },
    { { 1, 1.5f, 1.9f, "Inpact Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj01_opening_dust,
#if IN_JUL19
      &cinfx_nj01_opening_dust_emit_remaining },
#else
      &cinfx_nj01_opening_dust_settings },
#endif
    { { 3, 9.3f, 9.5f, "Smash Open Smoke (Left)" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 0 },
      { { { 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj01_break_open_smoke,
#if IN_JUL19
      &cinfx_nj01_break_open_smoke_emit_remaining },
#else
      &cinfx_nj01_break_open_smoke_settings },
#endif
    { 0 }
};

void zCineFX_Register_SceneNJ01()
{
    static NCINMap cutmap[] = {
        { "nj01_opening", cinfx_nj01_opening, 0 },
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

zNPC::light_dust::config cinfx_nj03_opening_hard_landing_dust = {
    0.7f, 0.7f, 0.1f, 0.2f, 2.0f, 4.0f, 800.0f, 0.0f, 0.2f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.05f, -5.0f, 5.0f, 0.6f
};

zNPC::light_dust::config cinfx_nj03_opening_omni_landing_dust = {
    1.0f, 4.3f, 0.1f, 1.0f, 8.0f, 12.0f, 300.0f, 10.0f, 2.5f, 0.1f, 255, 255, 255,
#if !IN_JUL19
    1,
#endif
    0.1f, 0.1f, -5.0f, 5.0f, 4.2f
};

blur_settings cinfx_nj03_opening_blur = { 0.4f, 0.2f, 0.0f, { 8, 13.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.1f, 0.0f, 32 } };

#if IN_JUL19
static F32 cinfx_nj03_opening_hard_landing_dust_emit_remaining;
#endif

static dust_settings cinfx_nj03_opening_hard_landing_dust_settings;

#if IN_JUL19
static F32 cinfx_nj03_opening_omni_landing_emit_remaining;
#endif

static dust_settings cinfx_nj03_opening_omni_landing_dust_settings;

NCINEntry cinfx_nj03_opening[] = {
    { { 5, 0.0f, 1000.0f, "Mr I Blur" },
      { zCinFX_ModelBlur_Upd, zCinFX_ModelBlur_AR, NULL, zCinFX_ModelBlur_Twk },
      { 1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj03_opening_blur },
    { { 1, 1.35f, 1.7f, "Mr I Land" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 1, -1 },
      { { { 0.0f, -0.2f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -92.38f, -7.74f, 162.77f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj03_opening_hard_landing_dust,
#if IN_JUL19
      &cinfx_nj03_opening_hard_landing_dust_emit_remaining },
#else
      &cinfx_nj03_opening_hard_landing_dust_settings },
#endif
    { { 1, 5.05f, 5.3f, "Omni Landing Dust" },
      { zCinFX_Particle_Upd, zCinFX_LightDust_AR, NULL, zCinFX_LightDust_Twk },
      { 0, -1 },
      { { { 0.0f, -2.5f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { -82.06f, -7.35f, 185.9f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_nj03_opening_omni_landing_dust,
#if IN_JUL19
      &cinfx_nj03_opening_omni_landing_emit_remaining },
#else
      &cinfx_nj03_opening_omni_landing_dust_settings },
    { { 14, 0.0f, 10.0f, "Omnidroid Eyeball" },
      { zCinFX_Model_Upd, zCinFX_Model_AR, NULL, zCinFX_Model_Twk },
      { 0, 5 },
      { { { 0.0f, 0.0f, 0.01f }, { 1.0f, 1.0f, 1.0f } } },
      (void*)HASH_omni_eye },
#endif
    { 0 }
};

void zCineFX_Register_SceneNJ03()
{
    static NCINMap cutmap[] = {
        { "nj03_opening", cinfx_nj03_opening, 0 },
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

z::smoke_trail::smoke_config cinfx_ni01_damaged_velocipod_smoke = {
#if IN_JUL19
    -10000.0f, -0.4f, 6.0f, 2.0f, { 0.0f, 0.0f, 0.0f }, 800.0f, -2.0f, 2.0f, 0.3f, 20.0f, 0.15f
#else
    -10000.0f, -0.4f, 6.0f, 2.0f, { 0.0f, 0.0f, 0.0f }, 100.0f, -2.0f, 2.0f, 0.3f, 20.0f, 0.15f
#endif
};

static F32 cinfx_ni01_damaged_velocipod_smoke_emit_remaining;

static dust_settings cinfx_ni01_damaged_velocipod_smoke_settings;

NCINEntry cinfx_ni01_velocipodin[] = {
    { { 3, 0.0f, 1000.0f, "Smoking velocipod" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 1 },
      { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ni01_damaged_velocipod_smoke,
#if IN_JUL19
      &cinfx_ni01_damaged_velocipod_smoke_emit_remaining },
#else
      &cinfx_ni01_damaged_velocipod_smoke_settings },
#endif
    { 0 }
};

NCINEntry cinfx_ni01_velocipodout[] = {
    { { 3, 0.0f, 1000.0f, "Smoking velocipod" },
      { zCinFX_Particle_Upd, zCinFX_Smoke_AR, NULL, zCinFX_Smoke_Twk },
      { 1 },
      { { { 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      &cinfx_ni01_damaged_velocipod_smoke,
#if IN_JUL19
      &cinfx_ni01_damaged_velocipod_smoke_emit_remaining },
#else
      &cinfx_ni01_damaged_velocipod_smoke_settings },
#endif
    { { 8, 3.0f, 1000.0f, "" },
      { zCinFX_CycleOnce_Upd, zCinFX_Explosion_AR, NULL, NULL },
      { 1, -1 },
      { { { -45.0f, 0.73f, 45.75f }, { 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } },
      (void*)"Default Fire Large" },
    { 0 }
};

void zCineFX_Register_SceneNI01()
{
    static NCINMap cutmap[] = {
        { "ni01_velocipodin", cinfx_ni01_velocipodin, 0 },
        { "ni01_velocipodout", cinfx_ni01_velocipodout, 0 },
        { NULL, NULL, 0 }
    };

    zCineFXRegisterTable(cutmap);
}

