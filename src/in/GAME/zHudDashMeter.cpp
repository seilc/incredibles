#include "xCommon.h"
#include "zHudDashMeter.h"

#include "zGame.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zNPCTypes.h"
#include "xTextAsset.h"

namespace zHud
{
#if !IN_JUL19
    DashMeter* DashMeter::pDashMeter;
#endif

    DashMeter::DashMeter()
        : hud_element(), m_pImageWidget(NULL)
#if !IN_JUL19
          , m_start_scale(1.0f), m_final_scale(2.0f), m_delta_scale(1.0f), m_start_alpha(255.0f), m_end_alpha(20.0f),
          m_countdown_red_on_time(1.0f), m_countdown_red_fade_time(0.2f), m_countdown_red_total_time(0.075f)
#endif
    {
#if !IN_JUL19
        m_countdown_red_color = g_RED;
        m_mission_text_start_time = 0.3f;
        m_mission_text_stop_time = 5.0f + m_mission_text_start_time;
        m_flashing_red = 1;
        m_flashing = false;
        m_countdown_flash_start_time = 1.0f;
        m_countdown_flash_stop_time = 2.5f;
        m_countdown_on_time = 0.5f;
        m_countdown_fade_time = 0.5f;
        m_countdown_total_time = 0.0f;
        m_countdown_color = g_CLEAR;
#if !IN_AUG05 && !IN_AUG10
        m_last_time = 0.0f;
#endif
#endif

        m_IconPos[PROGRESS].fMin = 0.0f;
        m_IconPos[PROGRESS].fCur = 0.0f;
        m_IconPos[PROGRESS].fMax = 1.0f;
        m_IconPos[DASH].fMin = 140.0f;
        m_IconPos[DASH].fCur = 0.0f;
        m_IconPos[DASH].fMax = -140.0f;
#if IN_JUL19
        m_IconPos[VELOCIPOD].fMin = 140.0f;
        m_IconPos[VELOCIPOD].fCur = 0.0f;
        m_IconPos[VELOCIPOD].fMax = -140.0f;
        m_IconPos[BUS].fMin = 148.0f;
        m_IconPos[BUS].fCur = 0.0f;
        m_IconPos[BUS].fMax = -148.0f;
#endif
        m_IconPos[STARTFINISH].fMin = 130.0f;
        m_IconPos[STARTFINISH].fCur = 0.0f;
        m_IconPos[STARTFINISH].fMax = -130.0f;
        m_IconPos[CHECKPOINT_NEXT].fMin = 144.0f;
        m_IconPos[CHECKPOINT_NEXT].fCur = 0.0f;
        m_IconPos[CHECKPOINT_NEXT].fMax = -144.0f;
#if !IN_JUL19
        m_IconPos[CHECKPOINT_PREV].fMin = 144.0f;
        m_IconPos[CHECKPOINT_PREV].fCur = 0.0f;
        m_IconPos[CHECKPOINT_PREV].fMax = -144.0f;

        pDashMeter = this;
#endif
    }

    void DashMeter::reset()
    {
        m_pImageWidget->clear_motives();
#if !IN_JUL19
        m_pCountDownWidget->clear_motives();
#endif
    }

    void DashMeter::setup()
    {
        m_SpeedMeterText = xTextFindString("DASH_HUD_SPEEDMETER");

#if IN_JUL19
        U32 meterID = xStrHash("DashMeter"), countdownTimerID = xStrHash("countdown_timer"),
            levelpercentID = xStrHash("LEVELPERCENT"), speedmeterID = xStrHash("SPEEDMETER");
#else
        U32 meterID = xStrHash("DashMeter"), countdownTimerID = xStrHash("countdown_timer"),
            levelpercentID = xStrHash("LEVELPERCENT"), speedmeterID = xStrHash("SPEEDMETER"),
            checkpointID = xStrHash("CHECKPOINT"), missionTextID = xStrHash("MISSIONTEXT");
#endif
        RwTexCoords upperleft, lowerright;

        m_pCountDownWidget = (xhud::text_widget*)&((xhud::widget_chunk*)zSceneFindObject(countdownTimerID))->w;
        m_pSpeedMeterWidget = (xhud::text_widget*)&((xhud::widget_chunk*)zSceneFindObject(speedmeterID))->w;
        m_pLevelPercentWidget = (xhud::text_widget*)&((xhud::widget_chunk*)zSceneFindObject(levelpercentID))->w;
#if !IN_JUL19
        m_pCheckPointWidget = (xhud::text_widget*)&((xhud::widget_chunk*)zSceneFindObject(checkpointID))->w;
        m_pMissionTextWidget = (xhud::text_widget*)&((xhud::widget_chunk*)zSceneFindObject(missionTextID))->w;
#endif
        m_pImageWidget = (xhud::image_widget*)&((xhud::widget_chunk*)zSceneFindObject(meterID))->w;

#if IN_JUL19
        m_pImageWidget->init_layers(NUM_LAYERS, 28, 42);
#else
        m_pImageWidget->init_layers(NUM_LAYERS, 24, 36);
#endif

        upperleft.u = 0.0f;
        upperleft.v = 0.0f;
        lowerright.u = upperleft.u + 0.25f;
        lowerright.v = upperleft.v + 1.0f;

        m_pImageWidget->set_layer_uvs(BASEBACKGROUND, upperleft, lowerright);
        m_pImageWidget->set_layer_type(BASEBACKGROUND, xhud::image_widget::VARIABLE_TOP,
                                       xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_value(BASEBACKGROUND, 1.0f);

        upperleft.u = 0.25f;
        upperleft.v = 0.0f;
        lowerright.u = 0.5f;
        lowerright.v = 1.0f;

        m_pImageWidget->set_layer_uvs(PROGRESS, upperleft, lowerright);
        m_pImageWidget->set_layer_type(PROGRESS, xhud::image_widget::VARIABLE_TOP, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_value(PROGRESS, 0.0f);

#if IN_JUL19
        upperleft.u = 0.75f;
        upperleft.v = 0.0f;
        lowerright.u = 1.0f;
        lowerright.v = 0.25f;

        m_pImageWidget->set_layer_uvs(VELOCIPOD, upperleft, lowerright);
        m_pImageWidget->set_layer_type(VELOCIPOD, xhud::image_widget::OFFSET_CENTERPT,
                                       xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_offset(VELOCIPOD, 0.0f, 0.0f);
        m_pImageWidget->set_layer_value(VELOCIPOD, 0.0f);

        upperleft.u = 0.75f;
        upperleft.v = 0.25f;
        lowerright.u = 1.0f;
        lowerright.v = 0.5f;

        m_pImageWidget->set_layer_uvs(BUS, upperleft, lowerright);
        m_pImageWidget->set_layer_type(BUS, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_offset(BUS, 0.0f, 0.0f);
        m_pImageWidget->set_layer_value(BUS, 0.0f);
#endif

        upperleft.u = 0.5f;
        upperleft.v = 0.5f;
        lowerright.u = 0.75f;
        lowerright.v = 0.75f;

        m_pImageWidget->set_layer_uvs(STARTFINISH, upperleft, lowerright);
        m_pImageWidget->set_layer_type(STARTFINISH, xhud::image_widget::OFFSET_CENTERPT,
                                       xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_offset(STARTFINISH, 0.0f, 0.0f);
        m_pImageWidget->set_layer_alpha(STARTFINISH, 0.0f);

        upperleft.u = 0.5f;
        upperleft.v = 0.25f;
        lowerright.u = 0.75f;
        lowerright.v = 0.5f;

        m_pImageWidget->set_layer_uvs(CHECKPOINT_NEXT, upperleft, lowerright);
        m_pImageWidget->set_layer_type(CHECKPOINT_NEXT, xhud::image_widget::OFFSET_CENTERPT,
                                       xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_offset(CHECKPOINT_NEXT, 0.0f, 0.0f);

#if IN_JUL19
        upperleft.u = 0.5f;
        upperleft.v = 0.0f;
        lowerright.u = 0.75f;
        lowerright.v = 0.25f;
#else
        m_pImageWidget->set_layer_uvs(CHECKPOINT_PREV, upperleft, lowerright);
        m_pImageWidget->set_layer_type(CHECKPOINT_PREV, xhud::image_widget::OFFSET_CENTERPT,
                                       xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_offset(CHECKPOINT_PREV, 0.0f, 0.0f);

        if (ZPLAYER->brain_id == PLAYER_TYPE_DASH_REGULAR) {
            upperleft.u = 0.75f;
            upperleft.v = 0.0f;
            lowerright.u = 1.0f;
            lowerright.v = 0.25f;
        } else {
            upperleft.u = 0.5f;
            upperleft.v = 0.0f;
            lowerright.u = 0.75f;
            lowerright.v = 0.25f;
        }
#endif

        m_pImageWidget->set_layer_uvs(DASH, upperleft, lowerright);
        m_pImageWidget->set_layer_type(DASH, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_offset(DASH, 0.0f, 0.0f);

        m_pCountDownWidget->setup();
        m_pSpeedMeterWidget->setup();
        m_pLevelPercentWidget->setup();
        m_pImageWidget->setup();
#if !IN_JUL19
        m_pCheckPointWidget->setup();
        m_pMissionTextWidget->setup();
#endif

        m_pCountDownWidget->set_text("00:00:00");
#if IN_JUL19
        m_pSpeedMeterWidget->set_text(m_SpeedMeterText);
#else
        setSpeed(0);
#endif
        m_pLevelPercentWidget->set_text("0%");

#if IN_JUL19
        F32 fX = SCREEN_WIDTH * (m_pLevelPercentWidget->start_rc.loc.x - m_pImageWidget->start_rc.loc.x) +
                 m_pImageWidget->start_rc.loc.x * FB_XRES;
        F32 fY = SCREEN_HEIGHT * (m_pLevelPercentWidget->start_rc.loc.y - m_pImageWidget->start_rc.loc.y) +
                 m_pImageWidget->start_rc.loc.y * FB_YRES;

        m_pLevelPercentWidget->rc.loc.x = fX / FB_XRES;
        m_pLevelPercentWidget->rc.loc.y = fY / FB_YRES;
        m_pLevelPercentWidget->start_rc.loc.x = fX / FB_XRES;
        m_pLevelPercentWidget->start_rc.loc.y = fY / FB_YRES;
#endif

        m_pCountDownWidget->enable();
        m_pSpeedMeterWidget->enable();
        m_pLevelPercentWidget->enable();
        m_pImageWidget->enable();
#if !IN_JUL19
        m_pCheckPointWidget->disable();
        m_pMissionTextWidget->disable();
#endif

        reset();
    }

#if !IN_JUL19
    void DashMeter::setCheckpoint()
    {
        m_pCheckPointWidget->clear_motives();
        m_pCheckPointWidget->enable();
        m_pCheckPointWidget->add_motive(xhud::motive(NULL, m_delta_scale, m_start_scale, m_final_scale,
                                                     m_start_alpha, m_end_alpha, xhud::scale_text_motive_update,
                                                     xhud::scale_text_motive_reset));
    }

#if IN_AUG05 || IN_AUG10
    inline void DashMeter::setCountdownFlashing(bool bOn)
    {
        if (m_flashing != bOn) {
            m_pCountDownWidget->clear_motives();

            if (bOn) {
                m_pCountDownWidget->add_motive(xhud::motive(&m_pCountDownWidget->tb.font.color, m_countdown_on_time,
                                                            m_countdown_total_time, m_countdown_fade_time,
                                                            m_countdown_color, m_pCountDownWidget->tb.font.color,
                                                            xhud::blink_text_motive_update,
                                                            xhud::blink_text_motive_reset));
            }
            m_flashing = bOn;
        }
    }

    void DashMeter::setCountdownFlashingRed(bool bOn)
    {
        if (m_flashing_red != bOn) {
            m_pCountDownWidget->clear_motives();

            if (bOn) {
                m_pCountDownWidget->add_motive(xhud::motive(&m_pCountDownWidget->tb.font.color, m_countdown_red_on_time,
                                                            m_countdown_red_total_time, m_countdown_red_fade_time,
                                                            m_countdown_red_color, m_pCountDownWidget->tb.font.color,
                                                            xhud::blink_text_motive_update,
                                                            xhud::blink_text_motive_reset));
            }
            m_flashing_red = bOn;
        }
    }
#else
    void DashMeter::setCountdownFlashing(F32 fTime)
    {
        m_pCountDownWidget->clear_motives();
        m_pCountDownWidget->add_motive(xhud::motive(fTime, m_countdown_on_time, m_countdown_fade_time,
                                                    m_countdown_total_time, m_countdown_color,
                                                    m_pCountDownWidget->tb.font.color, false,
                                                    xhud::blink_text_motive_update, xhud::blink_text_motive_reset));
    }

    void DashMeter::setCountdownFlashingRed(F32 fTime)
    {
        m_pCountDownWidget->clear_motives();
        m_pCountDownWidget->add_motive(xhud::motive(fTime, m_countdown_red_on_time, m_countdown_red_fade_time,
                                                    m_countdown_red_total_time, m_countdown_red_color,
                                                    m_pCountDownWidget->tb.font.color, true,
                                                    xhud::blink_text_motive_update, xhud::blink_text_motive_reset));
    }
#endif
#endif

    void DashMeter::destroy()
    {
    }

    void DashMeter::update(F32)
    {
#if !IN_JUL19
        if (zGameIsPaused()) {
            return;
        }
#endif

        m_pImageWidget->set_layer_value(PROGRESS, m_IconPos[PROGRESS].fCur);
        m_pImageWidget->set_layer_offset(DASH, 0.0f, m_IconPos[DASH].fCur);
#if IN_JUL19
        m_pImageWidget->set_layer_offset(VELOCIPOD, 0.0f, m_IconPos[VELOCIPOD].fCur);
        m_pImageWidget->set_layer_offset(BUS, 0.0f, m_IconPos[BUS].fCur);
#endif
        m_pImageWidget->set_layer_offset(STARTFINISH, 0.0f, m_IconPos[STARTFINISH].fCur);
        m_pImageWidget->set_layer_offset(CHECKPOINT_NEXT, 0.0f, m_IconPos[CHECKPOINT_NEXT].fCur);
#if !IN_JUL19
        m_pImageWidget->set_layer_offset(CHECKPOINT_PREV, 0.0f, m_IconPos[CHECKPOINT_PREV].fCur);

#if IN_AUG05 || IN_AUG10
        setCountdownFlashing(globals.player.ControlOnTime > m_countdown_flash_start_time &&
                             globals.player.ControlOnTime < m_countdown_flash_stop_time);

        if (globals.player.ControlOnTime > m_mission_text_start_time &&
            globals.player.ControlOnTime < m_mission_text_stop_time) {
            m_pMissionTextWidget->enable();
        } else {
            m_pMissionTextWidget->disable();
        }
#else
        if (m_last_time < m_countdown_flash_start_time &&
            globals.player.ControlOnTime > m_countdown_flash_start_time) {
            setCountdownFlashing(m_countdown_flash_stop_time);
        }

        m_last_time = globals.player.ControlOnTime;

        if (globals.player.ControlOnTime > m_mission_text_start_time &&
            globals.player.ControlOnTime < m_mission_text_stop_time) {
            if (m_flashing_red) {
                m_flashing = true;
                m_flashing_red--;
            }
        } else {
            m_flashing = false;
        }

        if (m_flashing) {
            m_pMissionTextWidget->enable();
        } else {
            m_pMissionTextWidget->disable();
        }
#endif
#endif
    }

    void DashMeter::show()
    {
        m_pImageWidget->show(xhud::widget::RIGHT, true, false);
        m_pCountDownWidget->enable();
        m_pSpeedMeterWidget->enable();
        m_pLevelPercentWidget->enable();
    }

    void DashMeter::hide()
    {
        m_pImageWidget->hide(xhud::widget::RIGHT, true, false);
        m_pImageWidget->update(0.0f);
        m_pCountDownWidget->disable();
        m_pSpeedMeterWidget->disable();
        m_pLevelPercentWidget->disable();
#if !IN_JUL19
        m_pMissionTextWidget->disable();
        m_pCheckPointWidget->clear_motives();
        m_pCheckPointWidget->disable();
#endif
    }

    void DashMeter::setOffset(eDashMeterLayer eIcon, F32 fOffset)
    {
        if (fOffset >= 0.0f) {
            fOffset = CLAMP(fOffset, 0.0f, 1.0f);
            m_IconPos[eIcon].fCur = fOffset * (m_IconPos[eIcon].fMax - m_IconPos[eIcon].fMin) + m_IconPos[eIcon].fMin;
            m_pImageWidget->set_layer_alpha(eIcon, 1.0f);
        } else {
            m_pImageWidget->set_layer_alpha(eIcon, 0.0f);
        }
    }

    void DashMeter::setSpeed(U32 uSpeed)
    {
#if IN_JUL19
        char buffer[12];

        sprintf(buffer, m_SpeedMeterText, uSpeed);
        m_pSpeedMeterWidget->set_text(buffer);
#else
        char buffer0[12], buffer1[12];

        sprintf(buffer0, "%d\n", uSpeed);
        sprintf(buffer1, m_SpeedMeterText, buffer0);
        m_pSpeedMeterWidget->set_text(buffer1);
#endif
    }

    void DashMeter::setPercentText(U32 uPercent)
    {
        char buffer[12];

        sprintf(buffer, "%d%%", MIN(uPercent, 100));
        m_pLevelPercentWidget->set_text(buffer);
    }

    void DashMeter::setTimeRemaining(U32 uHour, U32 uMin, U32 uSec)
    {
        char buffer[16];

        uHour = MIN(uHour, 99);
        uMin = MIN(uMin, 99);
        uSec = MIN(uSec, 99);
        sprintf(buffer, "%02d:%02d:%02d", uHour, uMin, uSec);
        m_pCountDownWidget->set_text(buffer);
    }
} // namespace zHud
