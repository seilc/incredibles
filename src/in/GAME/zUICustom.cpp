#include "xCommon.h"
#include "zUICustom.h"

#include "xEvent.h"
#include "xGroup.h"
#include "zConditional.h"
#include "zScene.h"
#include "zUI.h"
#include "zUIImage.h"

class zUICustomImageSlideshow : public zUICustom
{
public:
    zUICustomImageSlideshow(zUI* ui);

    virtual void Reset();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    void SetTextureList(U32 groupID);
    void SetTextureList(xGroup* textureList);
    void UpdateTexture();

private:
    U32 m_CurrentImage;
    U32 m_NumImages;
    xGroup* m_TextureGroup;
};

class zUICustomConditionallyDisabled : public zUICustom
{
public:
    zUICustomConditionallyDisabled(zUI* ui);

    virtual void PreUpdate(F32);
    virtual bool PreAutoMenu();
    virtual bool PreRender();

private:
    zConditional* m_pCondition;
    bool m_bCondition;
};

zUICustomImageSlideshow::zUICustomImageSlideshow(zUI* ui) : zUICustom(ui), m_CurrentImage(0), m_NumImages(0), m_TextureGroup(NULL)
{
    U32 widgetID = ui->GetAsset()->customWidget;
    if (widgetID)
        SetTextureList(widgetID);
}

void zUICustomImageSlideshow::Reset()
{
    m_CurrentImage = 0;
    if (m_TextureGroup)
        UpdateTexture();
}

bool zUICustomImageSlideshow::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventUISignalUp:
        m_CurrentImage = m_CurrentImage < m_NumImages - 1 ? m_CurrentImage + 1 : 0;
        return true;

    case eEventUISignalDown:
        m_CurrentImage = m_CurrentImage ? m_CurrentImage - 1 : m_NumImages - 1;
        return true;

    case eEventUIChangeTexture:
        UpdateTexture();
        return false;

    default:
        return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
    }
}

void zUICustomImageSlideshow::SetTextureList(U32 groupID)
{
    xBase* textureGroup = zSceneFindObject(groupID);
    SetTextureList((xGroup*)textureGroup);
}

void zUICustomImageSlideshow::SetTextureList(xGroup* textureList)
{
    m_TextureGroup = textureList;
    m_CurrentImage = 0;
    m_NumImages = xGroupGetCount(m_TextureGroup);
}

void zUICustomImageSlideshow::UpdateTexture()
{
    U32 textureID = xGroupGetItem(m_TextureGroup, m_CurrentImage);

    zUIImage* image = (zUIImage*)ui;
    image->SetTexture(textureID);
}

zUICustomConditionallyDisabled::zUICustomConditionallyDisabled(zUI* ui) : zUICustom(ui), m_pCondition(NULL)
{
    xBase* pCond = zSceneFindObject(ui->asset->customWidget);
    if (pCond) {
        if (pCond && pCond->baseType == eBaseTypeCond) {
            m_pCondition = (zConditional*)pCond;
        }
    }
}

void zUICustomConditionallyDisabled::PreUpdate(F32)
{
    if (m_pCondition) {
        bool new_condition = zConditional_Evaluate(m_pCondition);
        if (m_bCondition != new_condition) {
            m_bCondition = new_condition;
            if (!m_bCondition) {
                GetUI()->AutoMenu(&zUIAsset::autoMenuUp, eEventUIAutoMenuRunUp);
            }
        }
    } else
        m_bCondition = true;
}

bool zUICustomConditionallyDisabled::PreAutoMenu()
{
    return m_bCondition;
}

bool zUICustomConditionallyDisabled::PreRender()
{
    return m_bCondition;
}
