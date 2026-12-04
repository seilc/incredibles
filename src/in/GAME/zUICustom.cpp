#include "xCommon.h"
#include "zUICustom.h"

#include "xEvent.h"
#include "zConditional.h"
#include "zScene.h"
#include "zUI.h"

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
