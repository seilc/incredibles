#include "xCommon.h"
#include "zHudIncredimeter.h"

#include "zScene.h"
#include "xGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zNPCTypes.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xMath.h"

namespace zHud
{
    static RwTexCoords blueMeterUpLeft;
    static RwTexCoords blueMeterDownRight;
    static RwTexCoords purpleMeterUpLeft;
    static RwTexCoords purpleMeterDownRight;

    Incredimeter::Incredimeter()
    {
        m_pImageWidget = NULL;
        m_fDamageVelocity = 0.05f;
        m_fDamageDeclineTimeCap = 5.0f;
        m_fDamagePauseTimeRemaining = 0.0f;
        m_fDamagePauseTimeTotal = 0.25f;
        m_fPowerDownVelocity = 0.01f;
        m_fPowerDownTimeCap = 1.0f;
        m_fPowerDownPauseTimeRemaining = 0.0f;
        m_fPowerDownPauseTimeTotal = 0.5f;
        m_fLineTimeRemaining = 0.0f;
        m_fLineTimeTotal = 0.15f;
        m_fTwistTimeRemaining = 0.0f;
        m_fTwistTimeTotal = 0.35f;
        m_fSparkleTimeRemaining = 0.0f;
        m_fSparkleTimeTotal = 0.6f;
        m_fSparkleScale = 0.0f;
        m_fSparkleFinalScale = 2.0f;
        m_fSparkleRotation = 0.0f;
        m_fSparkleRotInitVel = 0.0f;
        m_fSparkleRotVel = m_fSparkleRotInitVel;
        m_fSparkleRotAccel = 1.25f;
        m_fGleamTimeRemaining = 0.0f;
        m_fGleamTimeTotal = 0.4f;
        m_fGleamScale = 0.0f;
        m_fGleamFinalScale = 2.0f;
        m_fGleamRotation = 0.0f;
        m_fGleamRotInitVel = 0.0f;
        m_fGleamRotVel = m_fGleamRotInitVel;
        m_fGleamRotAccel = -0.45f;
        m_fStrobeHeight = 6.0f;
        m_fStrobeFreq = 1.0f;
        m_fSpecialStrobeHeight = 25.0f;
        m_fSpecialStrobeFreq = -10.0f;
        m_fLastHealth = -1.0f;
        m_fLastPower = -1.0f;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        m_fPowerPercent = 0.0f;
#endif
        m_bTwistOn = false;
        m_bBingOn = false;
        m_fBingAlphaInitial = 0.8f;
        m_fBingAlphaVelocity = 0.0f;
        m_fBingAlphaInitialVel = 0.02f;
        m_fBingAlphaAccel = 0.02f;
        m_fBingSpeed = 0.0f;
        m_fBingAccel = 0.1f;
        m_fBingInitialSpeed = 0.1f;
        m_fBingFinalScale = 2.5f;
        m_fLastI = 0.0f;
        m_fTheIPersistTimeTotal = 1.0f;
        m_fTheIPersistTime = 0.0f;
        m_fTheIGleamOffsetY = -20.0f;
        m_fTheIGleamVelocity = -0.5f;
        m_fTheIGleamMaxScale = 0.75f;

        for (U32 i = 0; i < NUM_INCREDIPOINTS; i++) {
            m_fIncredipointTime[i] = -999.0f;
        }

        m_fIpointTimeGrowing = 0.5f;
        m_fIpointTimeShrinking = 0.5f;
        m_fIpointMaxScale = 1.4f;
        m_fIpointMinScale = 0.1f;
        m_fIpointFinalAlpha = 0.5f;
    }

    void Incredimeter::reset()
    {
        m_pImageWidget->clear_motives();
    }

    void Incredimeter::setup()
    {
        U32 meterID = xStrHash("Incredimeter");
        RwTexCoords upperleft, lowerright;

#if !IN_JUL19 && !IN_AUG05
        full_incredimeter = xSndMgrGetSoundGroup(xStrHash("INCREDIPOWER_FULL_SGRP"));
        i_charge_up = xSndMgrGetSoundGroup(xStrHash("I_METER_UP_SGRP"));
#if !IN_AUG10
        i_charge_down = xSndMgrGetSoundGroup(xStrHash("I_METER_DOWN_SGRP"));
#endif
        i_charge_used = xSndMgrGetSoundGroup(xStrHash("I_METER_USED_SGRP"));
        i_charge_up_sound = XSNDMGR_INVALID_SND_HANDLE;
#endif

        m_pImageWidget = (xhud::image_widget*)&((xhud::widget_chunk*)zSceneFindObject(meterID))->w;
        m_pImageWidget->init_layers(22, 100, 180);

        upperleft.u = 0.0f;
        upperleft.v = 0.0f;
        lowerright.u = 0.375f;
        lowerright.v = 0.25f;

        m_pImageWidget->set_layer_uvs(0, upperleft, lowerright);
        m_pImageWidget->set_layer_type(0, xhud::image_widget::VARIABLE_TOP, xhud::image_widget::BLEND);

        m_pImageWidget->set_layer_uvs(14, upperleft, lowerright);
        m_pImageWidget->set_layer_type(14, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_value(14, 0.0f);
        m_pImageWidget->set_layer_alpha(14, 0.0f);

        for (U32 i = 16; i <= 21; i++) {
            m_pImageWidget->set_layer_uvs(i, upperleft, lowerright);
            m_pImageWidget->set_layer_type(i, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::ADDITIVE);
            m_pImageWidget->set_layer_value(i, 0.0f);
            m_pImageWidget->set_layer_alpha(i, 0.0f);
        }

        upperleft.u = 0.375f;
        upperleft.v = 0.5f;
        lowerright.u = 0.75f;
        lowerright.v = 0.75f;

        m_pImageWidget->set_layer_uvs(1, upperleft, lowerright);
        m_pImageWidget->set_layer_type(1, xhud::image_widget::COUNTER_CLOCKWISE, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_alpha(1, 0.0f);

        m_pImageWidget->set_layer_uvs(3, upperleft, lowerright);
        m_pImageWidget->set_layer_type(3, xhud::image_widget::VARIABLE_TOP, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_value(3, 1.0f);
        m_pImageWidget->set_layer_alpha(3, 0.0f);

        upperleft.u = 0.375f;
        upperleft.v = 0.0f;
        lowerright.u = 0.75f;
        lowerright.v = 0.25f;

        m_pImageWidget->set_layer_uvs(2, upperleft, lowerright);

        m_pImageWidget->set_layer_uvs(15, upperleft, lowerright);
        m_pImageWidget->set_layer_type(15, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_value(15, 0.0f);
        m_pImageWidget->set_layer_alpha(15, 0.0f);

        blueMeterUpLeft.u = 0.0f;
        blueMeterUpLeft.v = 0.25f;
        blueMeterDownRight.u = 0.375f;
        blueMeterDownRight.v = 0.5f;
        purpleMeterUpLeft.u = 0.0f;
        purpleMeterUpLeft.v = 0.5f;
        purpleMeterDownRight.u = 0.375f;
        purpleMeterDownRight.v = 0.75f;

        blueIncredipower(true);

        upperleft = blueMeterUpLeft;
        lowerright = blueMeterDownRight;

        m_pImageWidget->set_layer_uvs(6, upperleft, lowerright);
        m_pImageWidget->set_layer_type(6, xhud::image_widget::VARIABLE_TOP, xhud::image_widget::ADDITIVE);
        m_pImageWidget->set_layer_value(6, m_pImageWidget->get_layer_value(4));

        m_pImageWidget->set_layer_uvs(7, upperleft, lowerright);
        m_pImageWidget->set_layer_type(7, xhud::image_widget::STROBE_EFFECT, xhud::image_widget::ADDITIVE);
        m_pImageWidget->set_layer_value(7, m_pImageWidget->get_layer_value(4));
        m_pImageWidget->set_layer_strobe_prop(7, m_fStrobeFreq, m_fStrobeHeight, 0);

        upperleft.u = 0.0f;
        upperleft.v = 0.75f;
        lowerright.u = 0.375f;
        lowerright.v = 1.0f;

        m_pImageWidget->set_layer_uvs(8, upperleft, lowerright);
        m_pImageWidget->set_layer_type(8, xhud::image_widget::VARIABLE_TOP, xhud::image_widget::SET_DEST_ALPHA);
        m_pImageWidget->set_layer_value(8, 1.0f);

        upperleft.u = 0.75390625f;
        upperleft.v = 0.50390625f;
        lowerright.u = 0.99609375f;
        lowerright.v = 0.74609375f;

        m_pImageWidget->set_layer_uvs(9, upperleft, lowerright);
        m_pImageWidget->set_layer_type(9, xhud::image_widget::SPECIAL_STROBE, xhud::image_widget::USE_DEST_ALPHA);
        m_pImageWidget->set_layer_value(9, m_pImageWidget->get_layer_value(4));
        m_pImageWidget->set_layer_strobe_prop(9, m_fSpecialStrobeFreq, m_fSpecialStrobeHeight, -1);

        upperleft.u = 0.375f;
        upperleft.v = 0.25f;
        lowerright.u = 0.75f;
        lowerright.v = 0.5f;

        m_pImageWidget->set_layer_uvs(5, upperleft, lowerright);

        upperleft.u = 0.75f;
        upperleft.v = 0.0f;
        lowerright.u = 1.0f;
        lowerright.v = 0.25f;

        m_pImageWidget->set_layer_uvs(10, upperleft, lowerright);
        m_pImageWidget->set_layer_type(10, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_alpha(10, 0.0f);

        upperleft.u = 0.75f;
        upperleft.v = 0.25f;
        lowerright.u = 1.0f;
        lowerright.v = 0.5f;

        m_pImageWidget->set_layer_uvs(11, upperleft, lowerright);
        m_pImageWidget->set_layer_type(11, xhud::image_widget::OFFSET_CENTERPT, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_alpha(11, 0.0f);
        m_pImageWidget->set_layer_scale(11, 0.0f, 1.0f);

        upperleft.u = 0.5f;
        upperleft.v = 0.75f;
        lowerright.u = 0.75f;
        lowerright.v = 1.0f;

        m_pImageWidget->set_layer_uvs(12, upperleft, lowerright);
        m_pImageWidget->set_layer_type(12, xhud::image_widget::OFFSET_ROTATE_CCW, xhud::image_widget::ADDITIVE);
        m_pImageWidget->set_layer_offset(12, 0.0f, 0.0f);
        m_pImageWidget->set_layer_alpha(12, 0.0f);
        m_pImageWidget->set_layer_scale(12, 0.0f, 0.0f);

        upperleft.u = 0.75f;
        upperleft.v = 0.75f;
        lowerright.u = 1.0f;
        lowerright.v = 1.0f;

        m_pImageWidget->set_layer_uvs(13, upperleft, lowerright);
        m_pImageWidget->set_layer_type(13, xhud::image_widget::OFFSET_ROTATE_CCW, xhud::image_widget::ADDITIVE);
        m_pImageWidget->set_layer_offset(13, 0.0f, 0.0f);
        m_pImageWidget->set_layer_alpha(13, 0.0f);
        m_pImageWidget->set_layer_scale(13, 0.0f, 0.0f);

        m_pImageWidget->setup();
        m_pImageWidget->enable();

        reset();

        m_DotFlasher.setup(m_pImageWidget, 10, 0.5f, 0.25f, 0.25f);
        m_HealthFlasher.setup(m_pImageWidget, 3, 0.5f, 0.25f, 0.25f);
    }

    void Incredimeter::destroy()
    {
    }

    void Incredimeter::set(F32 outerScroller, F32 bgScroller, F32 iScroller, bool effects_off)
    {
        if (m_fLastHealth < 0.0f) {
            m_fLastHealth = outerScroller;
        }

        if (m_fLastPower < 0.0f) {
            // BUG: iScroller, not bgScroller
            m_fLastPower = iScroller;
        }

        if (!effects_off) {
            if (outerScroller > m_fLastHealth &&
                (outerScroller > m_fLastHealth + 0.05f || outerScroller == 1.0f)) {
                bing_on();
            }

            if (bgScroller > m_fLastPower) {
                strobe_on();
#if IN_JUL19 || IN_AUG05
                incredipoint_fire();
#else
                if (ZPLAYER->brain_id != PLAYER_TYPE_VIOLET) {
                    incredipoint_fire();
                }
#endif
            } else if (bgScroller < m_fLastPower) {
                blur_strobe_on();
            }

#if !IN_JUL19 && !IN_AUG05
#if IN_AUG10
            if (ZPLAYER->brain_id != PLAYER_TYPE_VIOLET && ZPLAYER->brain_id != PLAYER_TYPE_DASH_COSTUMED &&
                ZPLAYER->brain_id != PLAYER_TYPE_DASH_REGULAR) {
#else
            if (ZPLAYER->brain_id != PLAYER_TYPE_VIOLET && ZPLAYER->brain_id != PLAYER_TYPE_DASH_COSTUMED &&
                ZPLAYER->brain_id != PLAYER_TYPE_DASH_REGULAR && !ZPLAYER->IsInteractioning()) {
#endif
                if (iScroller > m_fLastI) {
                    if (i_charge_up_sound == XSNDMGR_INVALID_SND_HANDLE) {
                        i_charge_up_sound = xSndMgrPlay(i_charge_up, 0, NULL);
                    }
                } else if (iScroller < m_fLastI) {
                    if (i_charge_up_sound != XSNDMGR_INVALID_SND_HANDLE) {
                        xSndMgrStop(i_charge_up_sound);
                        i_charge_up_sound = XSNDMGR_INVALID_SND_HANDLE;

#if IN_AUG10
                        F32 used_vol = 0.2f + m_fLastI;
                        if (used_vol > 1.0f) {
                            used_vol = 1.0f;
                        }
                        xSndMgrPlay(i_charge_used, 0, NULL, NULL, NULL, &used_vol);
#else
                        if (m_fLastI < 0.9f) {
                            F32 used_vol = 0.2f + m_fLastI;
                            if (used_vol > 1.0f) {
                                used_vol = 1.0f;
                            }
                            xSndMgrPlay(i_charge_down, 0, NULL, NULL, NULL, &used_vol);
                        } else {
                            xSndMgrPlay(i_charge_used, 0, NULL);
                        }
#endif
                    }
                }

#if IN_AUG10
                if (bgScroller >= 0.99f && m_fLastPower < 1.0f) {
#else
                if (bgScroller >= 1.0f && m_fLastPower < 1.0f) {
#endif
                    xSndMgrPlay(full_incredimeter, xSnd_UNIQUE, NULL);
                }

#if !IN_AUG10
                m_fLastI = iScroller;
#endif
            }
#endif

            if (iScroller >= 0.99f) {
                meter_full_on();
            }
        }

        m_fLastHealth = outerScroller;
        m_fLastPower = bgScroller;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        m_fLastI = iScroller;
#endif

        if (!m_bTwistOn) {
            m_pImageWidget->set_layer_value(2, outerScroller);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            m_pImageWidget->set_layer_value(4, bgScroller);
#else
            m_fPowerPercent = bgScroller;
#endif
            m_pImageWidget->set_layer_value(6, m_pImageWidget->get_layer_value(4));
            m_pImageWidget->set_layer_value(7, m_pImageWidget->get_layer_value(4));
            m_pImageWidget->set_layer_value(5, iScroller);
        } else {
            m_pImageWidget->set_layer_minmax(2, 0.0f, 0.95f * outerScroller + 0.04f * (1.0f - outerScroller));
            m_pImageWidget->set_layer_minmax(4, 0.0f, bgScroller);
            m_pImageWidget->set_layer_minmax(5, 0.0f, iScroller);
        }

        if (m_bFullMeterOn) {
            m_pImageWidget->set_layer_value(5, 1.0f);
        }
    }

    void Incredimeter::blueIncredipower(bool bBlue)
    {
        if (bBlue) {
            m_pImageWidget->set_layer_uvs(4, blueMeterUpLeft, blueMeterDownRight);
        } else {
            m_pImageWidget->set_layer_uvs(4, purpleMeterUpLeft, purpleMeterDownRight);
        }
    }

    void Incredimeter::twist_on()
    {
        m_pImageWidget->set_layer_type(0, xhud::image_widget::HALF_CCW, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_value(0, 0.0f);

        m_pImageWidget->set_layer_type(2, xhud::image_widget::COUNTER_CLOCKWISE, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_minmax(2, 0.0f, m_pImageWidget->get_layer_value(2));
        m_pImageWidget->set_layer_value(2, 0.0f);

        m_pImageWidget->set_layer_type(4, xhud::image_widget::HALF_CCW, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_minmax(4, 0.0f, 1.0f);
        m_pImageWidget->set_layer_clamp_top(4, m_pImageWidget->get_layer_value(4));
        m_pImageWidget->set_layer_value(4, 0.0f);

        m_pImageWidget->set_layer_minmax(8, 0.0f, 0.0f);
        m_pImageWidget->set_layer_minmax(9, 0.0f, 0.0f);
        m_pImageWidget->set_layer_minmax(6, 0.0f, 0.0f);
        m_pImageWidget->set_layer_minmax(7, 0.0f, 0.0f);
        m_pImageWidget->set_layer_value(8, 0.0f);
        m_pImageWidget->set_layer_value(9, 0.0f);
        m_pImageWidget->set_layer_value(6, 0.0f);
        m_pImageWidget->set_layer_value(7, 0.0f);

        m_pImageWidget->set_layer_type(5, xhud::image_widget::HALF_CCW, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_minmax(5, 0.0f, 1.0f);
        m_pImageWidget->set_layer_clamp_top(5, m_pImageWidget->get_layer_value(5));
        m_pImageWidget->set_layer_value(5, 0.0f);

        m_pImageWidget->set_layer_alpha(11, 1.0f);
        m_pImageWidget->set_layer_scale(11, 1.0f, 0.0f);

        m_pImageWidget->set_layer_value(1, 0.0f);

        m_fLineTimeRemaining = m_fLineTimeTotal;
        m_fTwistTimeRemaining = 0.0f;
        m_fSparkleTimeRemaining = m_fSparkleTimeTotal;
        m_fGleamTimeRemaining = m_fGleamTimeTotal;
        m_bTwistOn = true;
    }

    void Incredimeter::twist_off()
    {
        m_pImageWidget->set_layer_type(0, xhud::image_widget::VARIABLE_TOP, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_value(0, 1.0f);

        m_pImageWidget->set_layer_type(2, xhud::image_widget::COUNTER_CLOCKWISE, xhud::image_widget::BLEND);
        F32 fMaxHealth = m_pImageWidget->get_layer_max(2);
        m_pImageWidget->set_layer_minmax(2, 0.0f, 1.0f);
        m_pImageWidget->set_layer_value(2, fMaxHealth);
        m_pImageWidget->set_layer_minmax(2, 0.04f, 0.95f);
        m_pImageWidget->set_layer_value(1, m_pImageWidget->get_layer_value(2));

        m_pImageWidget->set_layer_type(4, xhud::image_widget::VARIABLE_TOP, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_value(4, m_pImageWidget->get_layer_clamp_top(4));
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        m_pImageWidget->set_layer_minmax(4, 0.115f, 0.81f);
#else
        m_pImageWidget->set_layer_minmax(4, 0.1f, 0.81f);
#endif

        m_pImageWidget->set_layer_minmax(8, 0.0f, 1.0f);
        m_pImageWidget->set_layer_minmax(9, 0.0f, 1.0f);
        m_pImageWidget->set_layer_minmax(6, 0.0f, 1.0f);
        m_pImageWidget->set_layer_minmax(7, 0.0f, 1.0f);
        m_pImageWidget->set_layer_value(6, 1.0f);
        m_pImageWidget->set_layer_value(8, 1.0f);

        m_pImageWidget->set_layer_type(5, xhud::image_widget::VARIABLE_TOP, xhud::image_widget::BLEND);
        m_pImageWidget->set_layer_value(5, m_pImageWidget->get_layer_clamp_top(5));
        m_pImageWidget->set_layer_minmax(5, 0.02f, 0.58f);

        m_pImageWidget->set_layer_alpha(11, 0.0f);

        m_fLineTimeRemaining = 0.0f;
        m_fTwistTimeRemaining = 0.0f;
        m_fSparkleTimeRemaining = 0.0f;
        m_fGleamTimeRemaining = 0.0f;
        m_bTwistOn = false;
    }

    void Incredimeter::health_update()
    {
        F32 fHealthPercent = m_pImageWidget->get_layer_value(2);
        F32 fDamagePercent = m_pImageWidget->get_layer_value(1);

        if (fDamagePercent > fHealthPercent) {
            if (fHealthPercent <= 0.04f) {
                m_fDamagePauseTimeRemaining = 0.0f;
            }

            if (m_fDamagePauseTimeRemaining > 0.0f) {
                m_fDamagePauseTimeRemaining -= xglobals->update_dt;
            } else if ((fDamagePercent - fHealthPercent) / m_fDamageVelocity < m_fDamageDeclineTimeCap) {
                fDamagePercent -= m_fDamageVelocity * xglobals->update_dt;
                m_pImageWidget->set_layer_value(1, MAX(fHealthPercent, fDamagePercent));
                m_fDamagePauseTimeRemaining = 0.0f;
            } else {
                fDamagePercent -= xglobals->update_dt / m_fDamageDeclineTimeCap;
                m_pImageWidget->set_layer_value(1, MAX(fHealthPercent, fDamagePercent));
                m_fDamagePauseTimeRemaining = 0.0f;
            }
        } else {
            m_fDamagePauseTimeRemaining = m_fDamagePauseTimeTotal;
            m_pImageWidget->set_layer_value(1, fHealthPercent);
        }
    }

    void Incredimeter::power_update()
    {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        F32 fPowerPercent = m_pImageWidget->get_layer_value(4);
#else
        F32 fPowerPercent = m_fPowerPercent;
#endif
        F32 fUsedPowerPercent = m_pImageWidget->get_layer_value(9);

        if (fUsedPowerPercent > fPowerPercent) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            if (fPowerPercent <= 0.115f) {
#else
            if (fPowerPercent <= 0.1f) {
#endif
                m_fPowerDownPauseTimeRemaining = 0.0f;
            }

            if (m_fPowerDownPauseTimeRemaining > 0.0f) {
                m_fPowerDownPauseTimeRemaining -= xglobals->update_dt;
                if (m_fPowerDownPauseTimeRemaining < 0.0f) {
                    m_fPowerDownPauseTimeRemaining = 0.0f;
                }
                m_pImageWidget->set_layer_alpha(
                    8, 1.0f - m_fPowerDownPauseTimeRemaining / m_fPowerDownPauseTimeTotal);
            } else {
                m_pImageWidget->set_layer_alpha(8, 1.0f);

                if ((fUsedPowerPercent - fPowerPercent) / m_fPowerDownVelocity < m_fPowerDownTimeCap) {
                    fUsedPowerPercent -= m_fPowerDownVelocity * xglobals->update_dt;
                    fUsedPowerPercent = MAX(fPowerPercent, fUsedPowerPercent);
                    m_pImageWidget->set_layer_value(9, fUsedPowerPercent);
                    m_fPowerDownPauseTimeRemaining = 0.0f;
                } else {
                    fUsedPowerPercent -= xglobals->update_dt / m_fPowerDownTimeCap;
                    fUsedPowerPercent = MAX(fPowerPercent, fUsedPowerPercent);
                    m_pImageWidget->set_layer_value(9, fUsedPowerPercent);
                    m_fPowerDownPauseTimeRemaining = 0.0f;
                }

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
                m_pImageWidget->set_layer_value(4, fUsedPowerPercent);
#endif
            }
        } else {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            m_pImageWidget->set_layer_value(4, m_fPowerPercent);
#endif

            if (m_fPowerDownPauseTimeRemaining < m_fPowerDownPauseTimeTotal) {
                m_fPowerDownPauseTimeRemaining += xglobals->update_dt;
                if (m_fPowerDownPauseTimeRemaining > m_fPowerDownPauseTimeTotal) {
                    m_fPowerDownPauseTimeRemaining = m_fPowerDownPauseTimeTotal;
                }
                m_pImageWidget->set_layer_alpha(
                    8, 1.0f - m_fPowerDownPauseTimeRemaining / m_fPowerDownPauseTimeTotal);
            } else {
                m_fPowerDownPauseTimeRemaining = m_fPowerDownPauseTimeTotal;
                m_pImageWidget->set_layer_alpha(8, 0.0f);
            }

            m_pImageWidget->set_layer_value(9, fPowerPercent);
        }

        m_pImageWidget->set_layer_strobe(9, fUsedPowerPercent);
    }

    void Incredimeter::update(F32 dt)
    {
        health_update();
        power_update();
        m_HealthFlasher.update(dt);
        m_DotFlasher.update(dt);
        incredipoint_update();

        if (m_bTwistOn) {
            twist_update();
            if (m_fLineTimeRemaining + m_fTwistTimeRemaining + m_fSparkleTimeRemaining + m_fGleamTimeRemaining <=
                0.0001f) {
                twist_off();
            }
        }

        if (m_bBingOn) {
            bing_update();
            if (m_fBingScale > m_fBingFinalScale) {
                bing_off();
            }
        }

        if (m_bFullMeterOn) {
            meter_full_update();
        }

        if (m_pImageWidget->get_layer_value(4) >= m_pImageWidget->get_layer_max(4)) {
            F32 fStrobe = m_pImageWidget->get_layer_strobe(7);
            F32 fAlpha = 2.0f * fStrobe;
            if (fAlpha > 1.0f) {
                fAlpha = 1.0f - 2.0f * (fStrobe - 0.5f);
            }
            m_pImageWidget->set_layer_alpha(6, fAlpha);
        } else {
            m_pImageWidget->set_layer_alpha(6, 0.0f);
        }
    }

    void Incredimeter::twist_update()
    {
        if (m_fLineTimeRemaining > 0.0f) {
            m_fLineTimeRemaining -= xglobals->update_dt;
            if (m_fLineTimeRemaining <= 0.0f) {
                m_pImageWidget->set_layer_alpha(11, 0.0f);
                m_fLineTimeRemaining = 0.0f;
                m_fTwistTimeRemaining = m_fTwistTimeTotal;
            }
            m_pImageWidget->set_layer_scale(11, 1.0f, 1.0f - m_fLineTimeRemaining / m_fLineTimeTotal);
        }

        if (m_fTwistTimeRemaining > 0.0f) {
            m_fTwistTimeRemaining -= xglobals->update_dt;
            if (m_fTwistTimeRemaining <= 0.0f) {
                m_fTwistTimeRemaining = 0.0f;
            }
            F32 fTwistPercent = 1.0f - m_fTwistTimeRemaining / m_fTwistTimeTotal;
            m_pImageWidget->set_layer_value(0, fTwistPercent);
            m_pImageWidget->set_layer_value(2, fTwistPercent);
            m_pImageWidget->set_layer_value(4, fTwistPercent);
            m_pImageWidget->set_layer_value(5, fTwistPercent);
        }

        if (m_fSparkleTimeRemaining > 0.0f) {
            m_fSparkleTimeRemaining -= xglobals->update_dt;
            if (m_fSparkleTimeRemaining <= 0.0f) {
                m_fSparkleRotation = 0.0f;
                m_fSparkleRotVel = m_fSparkleRotInitVel;
                m_fSparkleTimeRemaining = 0.0f;
                m_pImageWidget->set_layer_scale(13, 0.0f, 0.0f);
                m_pImageWidget->set_layer_alpha(13, 0.0f);
            } else {
                F32 fSparklePercent = 1.0f - m_fSparkleTimeRemaining / m_fSparkleTimeTotal;
                m_pImageWidget->set_layer_alpha(13, isin(M_PI * fSparklePercent));
                F32 fScale = fSparklePercent * m_fSparkleFinalScale;
                m_pImageWidget->set_layer_scale(13, fScale, fScale);
                m_fSparkleRotVel += m_fSparkleRotAccel * xglobals->update_dt;
                m_fSparkleRotation += m_fSparkleRotVel * xglobals->update_dt;
                while (m_fSparkleRotation > 1.0f) {
                    m_fSparkleRotation -= 1.0f;
                }
                while (m_fSparkleRotation < 0.0f) {
                    m_fSparkleRotation += 1.0f;
                }
                m_pImageWidget->set_layer_value(13, m_fSparkleRotation);
            }
        }

        if (m_fGleamTimeRemaining > 0.0f) {
            m_fGleamTimeRemaining -= xglobals->update_dt;
            if (m_fGleamTimeRemaining <= 0.0f) {
                m_fGleamRotation = 0.0f;
                m_fGleamRotVel = m_fGleamRotInitVel;
                m_fGleamTimeRemaining = 0.0f;
                m_pImageWidget->set_layer_scale(12, 0.0f, 0.0f);
                m_pImageWidget->set_layer_alpha(12, 0.0f);
            } else {
                F32 fGleamPercent = 1.0f - m_fGleamTimeRemaining / m_fGleamTimeTotal;
                m_pImageWidget->set_layer_alpha(12, isin(M_PI * fGleamPercent));
                F32 fScale = fGleamPercent * m_fGleamFinalScale;
                m_pImageWidget->set_layer_scale(12, fScale, fScale);
                m_fGleamRotVel += m_fGleamRotAccel * xglobals->update_dt;
                m_fGleamRotation += m_fGleamRotVel * xglobals->update_dt;
                while (m_fGleamRotation > 1.0f) {
                    m_fGleamRotation -= 1.0f;
                }
                while (m_fGleamRotation < 0.0f) {
                    m_fGleamRotation += 1.0f;
                }
                m_pImageWidget->set_layer_value(12, m_fGleamRotation);
            }
        }
    }

    void Incredimeter::show()
    {
        m_pImageWidget->show(xhud::widget::TOP, true, true);
        twist_on();
    }

    void Incredimeter::hide()
    {
        m_pImageWidget->hide(xhud::widget::TOP, true, true);

        if (m_bTwistOn) {
            twist_off();
        }

        if (m_bBingOn) {
            bing_off();
        }
    }

    void Incredimeter::bing_on()
    {
        m_fBingAlphaVelocity = m_fBingAlphaInitialVel;

        m_pImageWidget->set_layer_alpha(14, m_fBingAlphaInitial);
        m_pImageWidget->set_layer_value(14, 1.0f);
        m_pImageWidget->set_layer_scale(14, 1.0f, 1.0f);
        m_pImageWidget->set_layer_alpha(15, m_fBingAlphaInitial);
        m_pImageWidget->set_layer_value(15, 1.0f);
        m_pImageWidget->set_layer_scale(15, 1.0f, 1.0f);

        m_fBingScale = 1.0f;
        m_fBingSpeed = m_fBingInitialSpeed;
        m_bBingOn = true;
    }

    void Incredimeter::bing_update()
    {
        m_fBingSpeed += xglobals->update_dt * m_fBingAccel;
        m_fBingScale += m_fBingSpeed;

        if (m_fBingScale > m_fBingFinalScale) {
            bing_off();
        } else {
            F32 fAlpha = m_pImageWidget->get_layer_alpha(14);
            m_fBingAlphaVelocity += m_fBingAlphaAccel;
            fAlpha -= m_fBingAlphaVelocity;
            fAlpha = CLAMP(fAlpha, 0.0f, 1.0f);

            m_pImageWidget->set_layer_alpha(14, fAlpha);
            m_pImageWidget->set_layer_scale(14, m_fBingScale, m_fBingScale);
            m_pImageWidget->set_layer_alpha(15, fAlpha);
            m_pImageWidget->set_layer_scale(15, m_fBingScale, m_fBingScale);
        }
    }

    void Incredimeter::bing_off()
    {
        m_pImageWidget->set_layer_alpha(14, 0.0f);
        m_pImageWidget->set_layer_value(14, 0.0f);
        m_pImageWidget->set_layer_alpha(15, 0.0f);
        m_pImageWidget->set_layer_value(15, 0.0f);
        m_bBingOn = false;
    }

    void Incredimeter::incredipoint_fire()
    {
        F32 fLowest = 999.0f;
        S32 iLowest = -1;

        for (U32 i = 0; i < NUM_INCREDIPOINTS; i++) {
            if (m_fIncredipointTime[i] < fLowest) {
                fLowest = m_fIncredipointTime[i];
                iLowest = i;
            }
        }

        m_fIncredipointTime[iLowest] = m_fIpointTimeGrowing;
    }

    void Incredimeter::incredipoint_update()
    {
        for (U32 i = 0; i < NUM_INCREDIPOINTS; i++) {
            if (m_fIncredipointTime[i] > 0.0f) {
                m_fIncredipointTime[i] -= xglobals->update_dt;
                if (m_fIncredipointTime[i] > 0.0f) {
                    F32 fControl = m_fIncredipointTime[i] / m_fIpointTimeGrowing;
                    m_pImageWidget->set_layer_alpha(i + 16, fControl * m_fIpointFinalAlpha);
                    F32 fScale = fControl * m_fIpointMaxScale + (1.0f - fControl);
                    m_pImageWidget->set_layer_scale(i + 16, fScale, fScale);
                }
            } else if (m_fIncredipointTime[i] > -100.0f) {
                m_fIncredipointTime[i] -= xglobals->update_dt;
                if (m_fIncredipointTime[i] < -m_fIpointTimeShrinking) {
                    m_pImageWidget->set_layer_alpha(i + 16, 0.0f);
                    m_fIncredipointTime[i] = -999.0f;
                } else {
                    m_pImageWidget->set_layer_alpha(i + 16, m_fIpointFinalAlpha);
                    F32 fControl = m_fIncredipointTime[i] / -m_fIpointTimeShrinking;
                    F32 fScale = fControl * m_fIpointMinScale + (1.0f - fControl);
                    m_pImageWidget->set_layer_scale(i + 16, fScale, fScale);
                }
            }
        }
    }

    void Incredimeter::strobe_on()
    {
        m_pImageWidget->set_layer_strobe_prop(7, m_fStrobeFreq, m_fStrobeHeight, 2);
    }

    void Incredimeter::blur_strobe_on()
    {
        m_pImageWidget->set_layer_strobe_prop(9, m_fSpecialStrobeFreq, m_fSpecialStrobeHeight, -1);
    }

    void Incredimeter::meter_full_on()
    {
        bing_on();
        m_pImageWidget->set_layer_minmax(5, 0.0f, 1.0f);
        m_pImageWidget->set_layer_alpha(5, 1.0f);
        m_pImageWidget->set_layer_offset(12, 0.0f, m_fTheIGleamOffsetY);
        m_fTheIPersistTime = m_fTheIPersistTimeTotal;
        m_bFullMeterOn = true;
    }

    void Incredimeter::meter_full_update()
    {
        m_pImageWidget->set_layer_offset(12, 0.0f, m_fTheIGleamOffsetY);

        m_fTheIPersistTime -= xglobals->update_dt;
        if (m_fTheIPersistTime < 0.0f) {
            m_fTheIPersistTime = 0.0f;
            meter_full_off();
        } else {
            F32 persistpercent = m_fTheIPersistTime / m_fTheIPersistTimeTotal;
            m_pImageWidget->set_layer_alpha(5, persistpercent);
            persistpercent = isin(M_PI * persistpercent);
            m_pImageWidget->set_layer_alpha(12, persistpercent);

            F32 fScale = persistpercent * m_fTheIGleamMaxScale;
            if (m_fTheIPersistTime > 0.5f) {
                fScale += m_fTheIPersistTime - 0.5f;
            }
            m_pImageWidget->set_layer_scale(12, fScale, fScale);

            m_fGleamRotation += m_fTheIGleamVelocity * xglobals->update_dt;
            while (m_fGleamRotation > 1.0f) {
                m_fGleamRotation -= 1.0f;
            }
            while (m_fGleamRotation < 0.0f) {
                m_fGleamRotation += 1.0f;
            }
            m_pImageWidget->set_layer_value(12, m_fGleamRotation);
        }
    }

    void Incredimeter::meter_full_off()
    {
        m_pImageWidget->set_layer_minmax(5, 0.02f, 0.58f);
        m_pImageWidget->set_layer_value(5, m_fLastI);
        m_pImageWidget->set_layer_alpha(5, 1.0f);
        m_pImageWidget->set_layer_alpha(12, 0.0f);
        m_pImageWidget->set_layer_scale(12, 0.0f, 0.0f);
        m_bFullMeterOn = false;
    }
} // namespace zHud
