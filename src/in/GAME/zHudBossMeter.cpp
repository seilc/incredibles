#include "xCommon.h"
#include "zHudBossMeter.h"

#include "zScene.h"
#include "xGlobals.h"
#include "xString.h"
#include "xstransvc.h"
#include "xHudAsset.h"

namespace zHud
{
    BossMeter::BossMeter()
        : hud_element(), m_pHealthMeter(NULL), m_pStageMeter(NULL),
#if IN_JUL19
          m_fHealthCurrent(1.0f),
#else
          m_fHealthCurrent(0.0f),
#endif
          m_fDamageVelocity(0.01f), m_fDamageDeclineTimeCap(1.0f), m_fDamagePauseTimeRemaining(0.0f),
          m_fDamagePauseTimeTotal(0.2f), m_fAppearTime(0.0f), m_fAppearAlphaValue(0.0f),
          m_fAppearAlphaTimeLength(0.6f), m_fAppearStaticValue(0.0f), m_fAppearStaticTimeStart(0.05f),
          m_fAppearStaticTimeLength(0.75f),
#if IN_JUL19
          m_fDamageBlinkOnTime(0.01f), m_fDamageBlinkOffTime(0.01f),
#else
          m_fDamageBlinkOnTime(0.25f), m_fDamageBlinkFadeTime(0.25f), m_fDamageBlinkOffTime(0.3f),
#endif
          m_fDamageBlinkTime(0.0f), m_nDamageBlinkCount(0), m_StageLevelCount(0), m_StagesCompleted(0)
    {
    }

    void BossMeter::reset()
    {
        m_pHealthMeter->clear_motives();
        m_pStageMeter->clear_motives();
    }

    void BossMeter::setup()
    {
        U32 hitMeterID = xStrHash("BossHealth");
        U32 stageMeterID = xStrHash("BossStage");

        m_pHealthMeter = (xhud::image_widget*)&((xhud::widget_chunk*)zSceneFindObject(hitMeterID))->w;
        m_pStageMeter = (xhud::image_widget*)&((xhud::widget_chunk*)zSceneFindObject(stageMeterID))->w;

        F32 numberX = SCREEN_WIDTH * (m_pStageMeter->start_rc.loc.x - m_pHealthMeter->start_rc.loc.x) +
                      m_pHealthMeter->start_rc.loc.x * FB_XRES;
        F32 numberY = SCREEN_HEIGHT * (m_pStageMeter->start_rc.loc.y - m_pHealthMeter->start_rc.loc.y) +
                      m_pHealthMeter->start_rc.loc.y * FB_YRES;

        m_pStageMeter->rc.loc.x = numberX / FB_XRES;
        m_pStageMeter->rc.loc.y = numberY / FB_YRES;
        m_pStageMeter->start_rc.loc.x = numberX / FB_XRES;
        m_pStageMeter->start_rc.loc.y = numberY / FB_YRES;

#if IN_JUL19
        stage_on_up_left.u = 0.578125f;
        stage_on_up_left.v = 0.5234375f;
        stage_on_low_right.u = 0.6796875f;
        stage_on_low_right.v = 0.7265625f;
        stage_off_up_left.u = 0.578125f;
        stage_off_up_left.v = 0.78125f;
        stage_off_low_right.u = 0.6796875f;
        stage_off_low_right.v = 0.984375f;
#endif

        RwTexCoords upperleft, lowerright;

        m_pHealthMeter->init_layers(HEALTH_NUM_LAYERS, 24, 36);

        upperleft.u = 1.0f / 128.0f;
        upperleft.v = 0.25f;
        lowerright.u = 0.75f;
        lowerright.v = 0.5f;

        m_pHealthMeter->set_layer_uvs(HEALTH_BASE, upperleft, lowerright);
        m_pHealthMeter->set_layer_type(HEALTH_BASE, xhud::image_widget::TOPLEFT, xhud::image_widget::BLEND);
        m_pHealthMeter->set_layer_value(HEALTH_BASE, 1.0f);
        m_pHealthMeter->set_layer_alpha(HEALTH_BASE, 1.0f);

        upperleft.u = 1.0f / 128.0f;
        upperleft.v = 0.75f;
        lowerright.u = 0.75f;
        lowerright.v = 1.0f;

        m_pHealthMeter->set_layer_uvs(HEALTH_DAMAGEHEALTH, upperleft, lowerright);
        m_pHealthMeter->set_layer_type(HEALTH_DAMAGEHEALTH, xhud::image_widget::VARIABLE_RIGHT,
                                       xhud::image_widget::BLEND);
        m_pHealthMeter->set_layer_value(HEALTH_DAMAGEHEALTH, 1.0f);
        m_pHealthMeter->set_layer_alpha(HEALTH_DAMAGEHEALTH, 1.0f);

        upperleft.u = 1.0f / 128.0f;
        upperleft.v = 0.5f;
        lowerright.u = 0.75f;
        lowerright.v = 0.75f;

        m_pHealthMeter->set_layer_uvs(HEALTH_HEALTH, upperleft, lowerright);
        m_pHealthMeter->set_layer_type(HEALTH_HEALTH, xhud::image_widget::VARIABLE_RIGHT, xhud::image_widget::BLEND);
        m_pHealthMeter->set_layer_value(HEALTH_HEALTH, 1.0f);
        m_pHealthMeter->set_layer_alpha(HEALTH_HEALTH, 1.0f);
#if IN_JUL19
        m_pHealthMeter->set_layer_minmax(HEALTH_HEALTH, 0.05f, 0.95f);
#else
        m_pHealthMeter->set_layer_minmax(HEALTH_HEALTH, 0.15f, 0.87f);
#endif

        upperleft.u = 1.0f / 128.0f;
        upperleft.v = 0.0f;
        lowerright.u = 0.75f;
        lowerright.v = 0.25f;

        m_pHealthMeter->set_layer_uvs(HEALTH_OUTLINE, upperleft, lowerright);
        m_pHealthMeter->set_layer_type(HEALTH_OUTLINE, xhud::image_widget::TOPLEFT, xhud::image_widget::BLEND);
        m_pHealthMeter->set_layer_value(HEALTH_OUTLINE, 1.0f);
        m_pHealthMeter->set_layer_alpha(HEALTH_OUTLINE, 1.0f);

        upperleft.u = 1.0f / 128.0f;
        upperleft.v = 0.75f;
        lowerright.u = 0.75f;
        lowerright.v = 1.0f;

        m_pHealthMeter->set_layer_uvs(HEALTH_STATIC_DEST, upperleft, lowerright);
        m_pHealthMeter->set_layer_type(HEALTH_STATIC_DEST, xhud::image_widget::TOPLEFT,
                                       xhud::image_widget::SET_DEST_ALPHA);
        m_pHealthMeter->set_layer_value(HEALTH_STATIC_DEST, 1.0f);
        m_pHealthMeter->set_layer_alpha(HEALTH_STATIC_DEST, 0.0f);

        upperleft.u = 1.0f;
        upperleft.v = 0.0f;
        lowerright.u = 0.75f;
        lowerright.v = 1.0f;

        m_pHealthMeter->set_layer_uvs(HEALTH_STATIC, upperleft, lowerright);
        m_pHealthMeter->set_layer_type(HEALTH_STATIC, xhud::image_widget::RANDOM_V,
                                       xhud::image_widget::USE_DEST_ALPHA);
        m_pHealthMeter->set_layer_value(HEALTH_STATIC, 1.0f);
        m_pHealthMeter->set_layer_alpha(HEALTH_STATIC, 0.0f);

#if IN_JUL19
        m_pStageMeter->init_layers(STAGE_NUM_LAYERS, 56, 84);

        upperleft.u = 1.0f / 256.0f;
        upperleft.v = 1.0f / 128.0f;
        lowerright.u = 0.25f;
        lowerright.v = 0.5f;

        m_pStageMeter->set_layer_uvs(STAGE_BASE, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_BASE, xhud::image_widget::TOPLEFT, xhud::image_widget::BLEND);
        m_pStageMeter->set_layer_value(STAGE_BASE, 1.0f);
        m_pStageMeter->set_layer_alpha(STAGE_BASE, 1.0f);

        upperleft.u = 0.25390625f;
        upperleft.v = 1.0f / 128.0f;
        lowerright.u = 0.5f;
        lowerright.v = 0.5f;

        m_pStageMeter->set_layer_uvs(STAGE_DAMAGE, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_DAMAGE, xhud::image_widget::TOPLEFT, xhud::image_widget::ADDITIVE);
        m_pStageMeter->set_layer_value(STAGE_DAMAGE, 0.0f);
        m_pStageMeter->set_layer_alpha(STAGE_DAMAGE, 0.0f);

        upperleft.u = 1.0f / 256.0f;
        upperleft.v = 0.5f;
        lowerright.u = 0.25f;
        lowerright.v = 1.0f;

        m_pStageMeter->set_layer_uvs(STAGE_OUTLINE, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_OUTLINE, xhud::image_widget::TOPLEFT, xhud::image_widget::BLEND);
        m_pStageMeter->set_layer_value(STAGE_OUTLINE, 1.0f);
        m_pStageMeter->set_layer_alpha(STAGE_OUTLINE, 1.0f);

        upperleft.u = 0.3046875f;
        upperleft.v = 0.6015625f;
        lowerright.u = 0.44140625f;
        lowerright.v = 0.8828125f;

        m_pStageMeter->set_layer_uvs(STAGE_BG, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_BG, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
        m_pStageMeter->set_layer_value(STAGE_BG, 1.0f);
        m_pStageMeter->set_layer_alpha(STAGE_BG, 1.0f);
        m_pStageMeter->set_layer_scale(STAGE_BG, 1.5f, 1.44f);

        upperleft.u = 0.5f;
        upperleft.v = 0.0f;
        lowerright.u = 0.75f;
        lowerright.v = 0.5f;

        m_pStageMeter->set_layer_uvs(STAGE_CURRENT, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_CURRENT, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
        m_pStageMeter->set_layer_value(STAGE_CURRENT, 1.0f);
        m_pStageMeter->set_layer_alpha(STAGE_CURRENT, 1.0f);
        m_pStageMeter->set_layer_scale(STAGE_CURRENT, 0.4f, 0.4f);

        upperleft.u = 1.0f / 256.0f;
        upperleft.v = 1.0f / 128.0f;
        lowerright.u = 0.25f;
        lowerright.v = 0.5f;

        m_pStageMeter->set_layer_uvs(STAGE_STATIC_DEST, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_STATIC_DEST, xhud::image_widget::TOPLEFT,
                                      xhud::image_widget::SET_DEST_ALPHA);
        m_pStageMeter->set_layer_value(STAGE_STATIC_DEST, 1.0f);
        m_pStageMeter->set_layer_alpha(STAGE_STATIC_DEST, 0.0f);

        upperleft.u = 1.0f;
        upperleft.v = 0.0f;
        lowerright.u = 0.75f;
        lowerright.v = 1.0f;

        m_pStageMeter->set_layer_uvs(STAGE_STATIC, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_STATIC, xhud::image_widget::RANDOM_V, xhud::image_widget::USE_DEST_ALPHA);
        m_pStageMeter->set_layer_value(STAGE_STATIC, 1.0f);
        m_pStageMeter->set_layer_alpha(STAGE_STATIC, 0.0f);
#else
        m_pStageMeter->init_layers(STAGE_NUM_LAYERS, 36, 66);

        bool bOmnidroidLevel =
            xStristr(xSTAssetName(((const xhud::image_asset*)m_pStageMeter->a)->image), "OMNI") != NULL;
        bool bBombVoyageLevel =
            xStristr(xSTAssetName(((const xhud::image_asset*)m_pStageMeter->a)->image), "BV") != NULL;

        if (!bOmnidroidLevel) {
            stage_on_up_left.u = 0.58203125f;
            stage_on_up_left.v = 0.515625f;
            stage_on_low_right.u = 0.6796875f;
            stage_on_low_right.v = 0.734375f;
            stage_off_up_left.u = 0.58203125f;
            stage_off_up_left.v = 0.7734375f;
            stage_off_low_right.u = 0.6796875f;
            stage_off_low_right.v = 0.9921875f;
        } else {
            stage_on_up_left.u = 0.69921875f;
            stage_on_up_left.v = 0.515625f;
            stage_on_low_right.u = 0.796875f;
            stage_on_low_right.v = 0.734375f;
            stage_off_up_left.u = 0.69921875f;
            stage_off_up_left.v = 0.7734375f;
            stage_off_low_right.u = 0.796875f;
            stage_off_low_right.v = 0.9921875f;
        }

        if (!bOmnidroidLevel) {
            upperleft.u = 1.0f / 256.0f;
            upperleft.v = 1.0f / 128.0f;
            lowerright.u = 0.25f;
            lowerright.v = 0.5f;
        } else {
            upperleft.u = 1.0f / 256.0f;
            upperleft.v = 1.0f / 128.0f;
            lowerright.u = 0.3984375f;
            lowerright.v = 0.5f;
        }

        m_pStageMeter->set_layer_uvs(STAGE_STATIC_DEST, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_STATIC_DEST, xhud::image_widget::TOPLEFT,
                                      xhud::image_widget::SET_DEST_ALPHA);
        m_pStageMeter->set_layer_value(STAGE_STATIC_DEST, 1.0f);
        m_pStageMeter->set_layer_alpha(STAGE_STATIC_DEST, 0.0f);

        if (bBombVoyageLevel) {
            upperleft.u = 1.0f / 256.0f;
            upperleft.v = 1.0f / 128.0f;
            lowerright.u = 1.0f / 256.0f;
            lowerright.v = 1.0f / 128.0f;

            m_pStageMeter->set_layer_value(STAGE_BASE, 0.0f);
            m_pStageMeter->set_layer_alpha(STAGE_BASE, 0.0f);
        } else {
            m_pStageMeter->set_layer_value(STAGE_BASE, 1.0f);
            m_pStageMeter->set_layer_alpha(STAGE_BASE, 1.0f);
        }

        m_pStageMeter->set_layer_uvs(STAGE_BASE, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_BASE, xhud::image_widget::TOPLEFT, xhud::image_widget::BLEND);

        if (!bOmnidroidLevel) {
            upperleft.u = 0.25f;
            upperleft.v = 1.0f / 128.0f;
            lowerright.u = 0.5f;
            lowerright.v = 0.5f;
        } else {
            upperleft.u = 0.41015625f;
            upperleft.v = 1.0f / 128.0f;
            lowerright.u = 0.80859375f;
            lowerright.v = 0.5f;
        }

        m_pStageMeter->set_layer_uvs(STAGE_DAMAGE, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_DAMAGE, xhud::image_widget::TOPLEFT, xhud::image_widget::BLEND);
        m_pStageMeter->set_layer_value(STAGE_DAMAGE, 0.0f);
        m_pStageMeter->set_layer_alpha(STAGE_DAMAGE, 0.0f);

        if (!bOmnidroidLevel) {
            if (!bBombVoyageLevel) {
                upperleft.u = 0.5f;
                upperleft.v = 0.5f;
                lowerright.u = 0.5f;
                lowerright.v = 0.5f;

                m_pStageMeter->set_layer_uvs(STAGE_PIE, upperleft, lowerright);
                m_pStageMeter->set_layer_type(STAGE_PIE, xhud::image_widget::OFFSET_PIE, xhud::image_widget::BLEND);
                m_pStageMeter->set_layer_value(STAGE_PIE, 0.0f);
                m_pStageMeter->set_layer_alpha(STAGE_PIE, 0.0f);
            } else {
                upperleft.u = 1.0f / 256.0f;
                upperleft.v = 1.0f / 128.0f;
                lowerright.u = 0.25f;
                lowerright.v = 0.5f;

                m_pStageMeter->set_layer_uvs(STAGE_PIE, upperleft, lowerright);
                m_pStageMeter->set_layer_type(STAGE_PIE, xhud::image_widget::OFFSET_PIE, xhud::image_widget::BLEND);
                m_pStageMeter->set_layer_value(STAGE_PIE, 1.0f);
                m_pStageMeter->set_layer_alpha(STAGE_PIE, 1.0f);
                m_pStageMeter->set_layer_offset(STAGE_PIE, 0.0f, 0.0f);
            }
        } else {
            upperleft.u = 0.67578125f;
            upperleft.v = 0.5703125f;
            lowerright.u = 0.80859375f;
            lowerright.v = 0.8359375f;

            m_pStageMeter->set_layer_uvs(STAGE_PIE, upperleft, lowerright);
            m_pStageMeter->set_layer_type(STAGE_PIE, xhud::image_widget::OFFSET_PIE, xhud::image_widget::BLEND);
            m_pStageMeter->set_layer_value(STAGE_PIE, 1.0f);
            m_pStageMeter->set_layer_alpha(STAGE_PIE, 1.0f);
            m_pStageMeter->set_layer_offset(STAGE_PIE, -1.0f, -4.0f);
        }

        if (!bOmnidroidLevel) {
            upperleft.u = 0.5f;
            upperleft.v = 0.5f;
            lowerright.u = 0.5f;
            lowerright.v = 0.5f;
        } else {
            upperleft.u = 0.5390625f;
            upperleft.v = 0.5703125f;
            lowerright.u = 0.671875f;
            lowerright.v = 0.8359375f;
        }

        m_pStageMeter->set_layer_uvs(STAGE_PIE_CENTER, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_PIE_CENTER, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
        m_pStageMeter->set_layer_value(STAGE_PIE_CENTER, 1.0f);
        m_pStageMeter->set_layer_alpha(STAGE_PIE_CENTER, 1.0f);
        m_pStageMeter->set_layer_offset(STAGE_PIE_CENTER, -1.0f, -4.0f);

        if (!bOmnidroidLevel) {
            upperleft.u = 1.0f / 256.0f;
            upperleft.v = 0.5f;
            lowerright.u = 0.25f;
            lowerright.v = 1.0f;
        } else {
            upperleft.u = 1.0f / 256.0f;
            upperleft.v = 0.5f;
            lowerright.u = 0.3984375f;
            lowerright.v = 1.0f;
        }

        m_pStageMeter->set_layer_uvs(STAGE_OUTLINE, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_OUTLINE, xhud::image_widget::TOPLEFT, xhud::image_widget::BLEND);
        m_pStageMeter->set_layer_value(STAGE_OUTLINE, 1.0f);
        m_pStageMeter->set_layer_alpha(STAGE_OUTLINE, 1.0f);

        if (!bOmnidroidLevel) {
            upperleft.u = 1.0f;
            upperleft.v = 0.0f;
            lowerright.u = 0.75390625f;
            lowerright.v = 1.0f;
        } else {
            upperleft.u = 1.0f;
            upperleft.v = 0.0f;
            lowerright.u = 0.82421875f;
            lowerright.v = 1.0f;
        }

        m_pStageMeter->set_layer_uvs(STAGE_STATIC, upperleft, lowerright);
        m_pStageMeter->set_layer_type(STAGE_STATIC, xhud::image_widget::RANDOM_V, xhud::image_widget::USE_DEST_ALPHA);
        m_pStageMeter->set_layer_value(STAGE_STATIC, 1.0f);
        m_pStageMeter->set_layer_alpha(STAGE_STATIC, 0.0f);
#endif

        m_pHealthMeter->setup();
        m_pStageMeter->setup();

        reset();
        set_stage_count(0);
        set_stage_completed(0);
    }

    void BossMeter::destroy()
    {
    }

    void BossMeter::update(F32 dt)
    {
        F32 fHealthPercent = m_pHealthMeter->get_layer_value(HEALTH_HEALTH);
        F32 fDamagePercent = m_pHealthMeter->get_layer_value(HEALTH_DAMAGEHEALTH);

        if (fDamagePercent > fHealthPercent) {
#if IN_JUL19
            if (fHealthPercent <= 0.05f) {
#else
            if (fHealthPercent <= 0.15f) {
#endif
                m_fDamagePauseTimeRemaining = 0.0f;
            }

            if (m_fDamagePauseTimeRemaining > 0.0f) {
                m_fDamagePauseTimeRemaining -= dt;
            } else if ((fDamagePercent - fHealthPercent) / m_fDamageVelocity < m_fDamageDeclineTimeCap) {
                fDamagePercent -= m_fDamageVelocity * dt;
                m_pHealthMeter->set_layer_value(HEALTH_DAMAGEHEALTH, MAX(fHealthPercent, fDamagePercent));
                m_fDamagePauseTimeRemaining = 0.0f;
            } else {
                fDamagePercent -= dt / m_fDamageDeclineTimeCap;
                m_pHealthMeter->set_layer_value(HEALTH_DAMAGEHEALTH, MAX(fHealthPercent, fDamagePercent));
                m_fDamagePauseTimeRemaining = 0.0f;
            }
        } else {
            m_fDamagePauseTimeRemaining = m_fDamagePauseTimeTotal;
            m_pHealthMeter->set_layer_value(HEALTH_DAMAGEHEALTH, fHealthPercent);
        }

        if (m_bAppearModeOn) {
            appear_update();
        }

        damaged_update();
    }

    void BossMeter::show()
    {
        m_pHealthMeter->show(xhud::widget::RIGHT, true, true);
        m_pStageMeter->show(xhud::widget::RIGHT, true, true);
        appear_on();
    }

    void BossMeter::hide()
    {
        m_pHealthMeter->hide(xhud::widget::RIGHT, true, true);
        m_pStageMeter->hide(xhud::widget::RIGHT, true, true);
        appear_off();
    }

    void BossMeter::enable(bool bEnable)
    {
        if (bEnable) {
#if IN_JUL19
            m_pHealthMeter->enable();
#else
            if (m_fHealthCurrent > 0.0f) {
                m_pHealthMeter->enable();
            }
#endif

            m_pStageMeter->enable();
            show();
        } else {
            m_pHealthMeter->disable();
            m_pStageMeter->disable();
            hide();
        }
    }

    void BossMeter::set_stage_count(U8 StageCount)
    {
        if (StageCount) {
            enable(true);
        } else {
            enable(false);
        }

        m_StageLevelCount = StageCount;

#if IN_JUL19
        eBossStageMeterLayer eLayer = STAGE_1;

        switch (StageCount) {
        case 0:
            break;
        case 1:
            for (; eLayer < STAGE_1 + StageCount; eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
                m_pStageMeter->set_layer_uvs(eLayer, stage_off_up_left, stage_off_low_right);
                m_pStageMeter->set_layer_type(eLayer, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
                m_pStageMeter->set_layer_value(eLayer, 1.0f);
                m_pStageMeter->set_layer_alpha(eLayer, 1.0f);
                m_pStageMeter->set_layer_scale(eLayer, 1.0f, 1.0f);
            }

            m_pStageMeter->set_layer_offset(STAGE_1, 0.0f, 0.0f);
            break;
        case 2:
        case 3:
            for (; eLayer < STAGE_1 + StageCount; eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
                m_pStageMeter->set_layer_uvs(eLayer, stage_off_up_left, stage_off_low_right);
                m_pStageMeter->set_layer_type(eLayer, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
                m_pStageMeter->set_layer_value(eLayer, 1.0f);
                m_pStageMeter->set_layer_alpha(eLayer, 1.0f);
                m_pStageMeter->set_layer_scale(eLayer, 0.75f, 0.75f);
            }

            m_pStageMeter->set_layer_offset(STAGE_1, -10.0f, 7.0f);
            m_pStageMeter->set_layer_offset(STAGE_2, 10.0f, 7.0f);
            m_pStageMeter->set_layer_offset(STAGE_3, 0.0f, -9.0f);
            break;
        case 4:
        case 5:
            for (; eLayer < STAGE_1 + StageCount; eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
                m_pStageMeter->set_layer_uvs(eLayer, stage_off_up_left, stage_off_low_right);
                m_pStageMeter->set_layer_type(eLayer, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
                m_pStageMeter->set_layer_value(eLayer, 1.0f);
                m_pStageMeter->set_layer_alpha(eLayer, 1.0f);
                m_pStageMeter->set_layer_scale(eLayer, 0.6f, 0.6f);
            }

            m_pStageMeter->set_layer_offset(STAGE_1, -12.0f, -7.0f);
            m_pStageMeter->set_layer_offset(STAGE_2, 12.0f, -7.0f);
            m_pStageMeter->set_layer_offset(STAGE_3, 12.0f, 7.0f);
            m_pStageMeter->set_layer_offset(STAGE_4, -12.0f, 7.0f);
            m_pStageMeter->set_layer_offset(STAGE_5, 0.0f, 0.0f);
            break;
        case 6:
        case 7:
        default:
            for (; eLayer < STAGE_1 + StageCount; eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
                m_pStageMeter->set_layer_uvs(eLayer, stage_off_up_left, stage_off_low_right);
                m_pStageMeter->set_layer_type(eLayer, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
                m_pStageMeter->set_layer_value(eLayer, 1.0f);
                m_pStageMeter->set_layer_alpha(eLayer, 1.0f);
                m_pStageMeter->set_layer_scale(eLayer, 0.5f, 0.5f);
            }

            m_pStageMeter->set_layer_offset(STAGE_1, 0.0f, -13.0f);
            m_pStageMeter->set_layer_offset(STAGE_2, 12.0f, -5.0f);
            m_pStageMeter->set_layer_offset(STAGE_3, 12.0f, 7.0f);
            m_pStageMeter->set_layer_offset(STAGE_4, 0.0f, 13.0f);
            m_pStageMeter->set_layer_offset(STAGE_5, -12.0f, 7.0f);
            m_pStageMeter->set_layer_offset(STAGE_6, -12.0f, -5.0f);
            m_pStageMeter->set_layer_offset(STAGE_7, 0.0f, 0.0f);
            break;
        }

        RwTexCoords zero;

        for (; eLayer < STAGE_CURRENT; eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
            zero.u = 0.0f;
            zero.v = 0.0f;
            m_pStageMeter->set_layer_uvs(eLayer, zero, zero);
        }
#else
        m_pStageMeter->set_layer_value(STAGE_PIE, 1.0f);
#endif
    }

    void BossMeter::set_stage_completed(U8 LastCompletedStage)
    {
        m_StagesCompleted = LastCompletedStage;

#if IN_JUL19
        eBossStageMeterLayer eLayer;

        for (eLayer = STAGE_1; eLayer < STAGE_1 + LastCompletedStage; eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
            m_pStageMeter->set_layer_uvs(eLayer, stage_on_up_left, stage_on_low_right);
        }

        F32 fOffsetX, fOffsetY;
        m_pStageMeter->get_layer_offset(eLayer, fOffsetX, fOffsetY);
        m_pStageMeter->set_layer_offset(STAGE_CURRENT, fOffsetX, fOffsetY);

        for (; eLayer < STAGE_CURRENT; eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
            m_pStageMeter->set_layer_uvs(eLayer, stage_off_up_left, stage_off_low_right);
        }
#else
        F32 fPercent = 1.0f - (F32)m_StagesCompleted / m_StageLevelCount;
        m_pStageMeter->set_layer_value(STAGE_PIE, CLAMP(fPercent, 0.0f, 1.0f));
#endif
    }

    void BossMeter::set_health(F32 HealthPercent)
    {
        if (HealthPercent <= 0.0f) {
            m_pHealthMeter->disable();
        } else {
            m_pHealthMeter->enable();
            m_pHealthMeter->set_layer_value(HEALTH_HEALTH, HealthPercent);

            if (m_fHealthCurrent > HealthPercent) {
                damaged_on();
            }

            m_fHealthCurrent = HealthPercent;
        }
    }

    void BossMeter::appear_on()
    {
        m_pStageMeter->set_layer_alpha(STAGE_STATIC, 1.0f);
        m_pHealthMeter->set_layer_alpha(HEALTH_STATIC, 1.0f);
        m_fAppearTime = 0.0f;
        m_pStageMeter->set_layers_to_render(STAGE_NUM_LAYERS);
        m_pHealthMeter->set_layers_to_render(HEALTH_NUM_LAYERS);
        m_bAppearModeOn = 1;
    }

    void BossMeter::appear_update()
    {
        m_fAppearTime += xglobals->update_dt;

        F32 fStopTime = m_fAppearStaticTimeStart + m_fAppearStaticTimeLength;

        if (m_fAppearTime > fStopTime) {
            appear_off();
        } else {
            F32 fAlpha = 1.0f;

            if (m_fAppearTime < m_fAppearAlphaTimeLength) {
                fAlpha = m_fAppearTime / m_fAppearAlphaTimeLength;
            }

            fAlpha *= fAlpha;

            for (eBossHealthMeterLayer eLayer = HEALTH_BASE; eLayer <= HEALTH_OUTLINE;
                 eLayer = (eBossHealthMeterLayer)(eLayer + 1)) {
                m_pHealthMeter->set_layer_alpha(eLayer, fAlpha);
            }

#if IN_JUL19
            for (eBossStageMeterLayer eLayer = STAGE_BASE; eLayer <= STAGE_CURRENT;
                 eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
#else
            for (eBossStageMeterLayer eLayer = STAGE_BASE; eLayer < STAGE_DAMAGE;
                 eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
#endif
                m_pStageMeter->set_layer_alpha(eLayer, fAlpha);
            }

            F32 fStatic = 1.0f - m_fAppearTime / fStopTime;
            fStatic *= fStatic;

            m_pHealthMeter->set_layer_alpha(HEALTH_STATIC_DEST, fStatic);
            m_pStageMeter->set_layer_alpha(STAGE_STATIC_DEST, fStatic);
            m_pStageMeter->set_layer_alpha(STAGE_STATIC, fStatic);
            m_pHealthMeter->set_layer_alpha(HEALTH_STATIC, fStatic);
        }
    }

    void BossMeter::appear_off()
    {
        m_pStageMeter->set_layer_alpha(STAGE_STATIC_DEST, 0.0f);
        m_pHealthMeter->set_layer_alpha(HEALTH_STATIC_DEST, 0.0f);
        m_pStageMeter->set_layer_alpha(STAGE_STATIC, 0.0f);
        m_pHealthMeter->set_layer_alpha(HEALTH_STATIC, 0.0f);

        for (eBossHealthMeterLayer eLayer = HEALTH_BASE; eLayer <= HEALTH_OUTLINE;
             eLayer = (eBossHealthMeterLayer)(eLayer + 1)) {
            m_pHealthMeter->set_layer_alpha(eLayer, 1.0f);
        }

#if IN_JUL19
        for (eBossStageMeterLayer eLayer = STAGE_BASE; eLayer <= STAGE_CURRENT;
             eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
#else
        for (eBossStageMeterLayer eLayer = STAGE_BASE; eLayer < STAGE_DAMAGE;
             eLayer = (eBossStageMeterLayer)(eLayer + 1)) {
#endif
            m_pStageMeter->set_layer_alpha(eLayer, 1.0f);
        }

        m_pStageMeter->set_layers_to_render(STAGE_STATIC_DEST);
        m_pHealthMeter->set_layers_to_render(HEALTH_STATIC_DEST);
        m_bAppearModeOn = 0;
    }

    void BossMeter::damaged_on()
    {
#if IN_JUL19
        m_nDamageBlinkCount = 3;
#else
        m_nDamageBlinkCount = 2;
#endif
        m_fDamageBlinkTime = m_fDamageBlinkOnTime;
    }

    void BossMeter::damaged_update()
    {
        if (m_nDamageBlinkCount > 0) {
#if IN_JUL19
            if (m_fDamageBlinkTime > 0.0f) {
                m_fDamageBlinkTime -= xglobals->update_dt;

                if (m_fDamageBlinkTime < 0.0f) {
                    m_nDamageBlinkCount--;
                    m_fDamageBlinkTime = -m_fDamageBlinkOffTime;
                    m_pStageMeter->set_layer_value(STAGE_DAMAGE, 0.0f);
                    m_pStageMeter->set_layer_alpha(STAGE_DAMAGE, 0.0f);
                } else {
                    m_pStageMeter->set_layer_value(STAGE_DAMAGE, 1.0f);
                    m_pStageMeter->set_layer_alpha(STAGE_DAMAGE, 1.0f);
                }
            } else {
                m_fDamageBlinkTime += xglobals->update_dt;

                if (m_fDamageBlinkTime > 0.0f) {
                    m_fDamageBlinkTime = m_fDamageBlinkOnTime;
                }
            }
#else
            m_fDamageBlinkTime -= xglobals->update_dt;

            if (m_fDamageBlinkTime > 0.0f) {
                m_pStageMeter->set_layer_value(STAGE_DAMAGE, 1.0f);
                m_pStageMeter->set_layer_alpha(STAGE_DAMAGE, 1.0f);
            } else if (m_fDamageBlinkTime >= -m_fDamageBlinkFadeTime) {
                F32 fAlpha = 1.0f - m_fDamageBlinkTime / -m_fDamageBlinkFadeTime;
                fAlpha = CLAMP(fAlpha, 0.0f, 1.0f);

                m_pStageMeter->set_layer_value(STAGE_DAMAGE, fAlpha);
                m_pStageMeter->set_layer_alpha(STAGE_DAMAGE, fAlpha);
            } else {
                m_pStageMeter->set_layer_value(STAGE_DAMAGE, 0.0f);
                m_pStageMeter->set_layer_alpha(STAGE_DAMAGE, 0.0f);

                if (m_fDamageBlinkTime < -m_fDamageBlinkOffTime) {
                    m_nDamageBlinkCount--;
                    m_fDamageBlinkTime = m_fDamageBlinkOnTime;
                }
            }
#endif
        }
    }
} // namespace zHud
