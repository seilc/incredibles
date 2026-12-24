#include "xCommon.h"
#include "zUIText.h"

#include "containers.h"
#if IN_JUL19
#include "xDebugTweak.h"
#endif
#include "xEvent.h"
#include "xFont.h"
#include "xRegionSupport.h"
#include "xstransvc.h"
#include "xTextAsset.h"
#include "zGlobals.h"

#include <new>

namespace
{
    bool isCJK;
#if IN_JUL19
    F32 CJK_HSCALE;
    F32 CJK_VSCALE;
#else
    F32 HSCALE;
    F32 VSCALE;
#endif
} // namespace

void zUIText::DoInit()
{
    zUI::DoInit();
    if (linkCount > 0)
        link = (xLinkAsset*)(GetAsset() + 1);

    shadowColor = GetAsset()->shadowColor;
}

void zUIText::DoReset()
{
    zUI::DoReset();
    text = NULL;
    shadowColor = GetAsset()->shadowColor;
}

#if !IN_JUL19
void zUIText::setup_textbox(xtextbox& tb, const zUITextAsset* asset) const
{
    tb.line_space = 0.0f;
    tb.tab_stop = 0.0f;
    tb.left_indent = tb.right_indent = 0.0f;

    tb.font.id = asset->font;
    tb.font.width = 1.0f / SCREEN_WIDTH * asset->fontSizeW;
    tb.font.height = 1.0f / SCREEN_HEIGHT * asset->fontSizeH;
    tb.font.space = 1.0f / SCREEN_WIDTH * asset->fontSpacingX - tb.font.width;
    tb.font.color = current.color;
    tb.font.shadowColor = shadowColor;
    tb.font.shadowOffsetX = asset->shadowOffsetX;
    tb.font.shadowOffsetY = asset->shadowOffsetY;

    tb.font.clip.assign(1.0f / SCREEN_WIDTH * current.x, 1.0f / SCREEN_HEIGHT * current.y,
                        1.0f / SCREEN_WIDTH * current.width, 1.0f / SCREEN_HEIGHT * current.height);

    tb.bounds = tb.font.clip;

    tb.bounds.contract(1.0f / SCREEN_WIDTH * asset->textBoxInsetLeft,
                       1.0f / SCREEN_HEIGHT * asset->textBoxInsetTop, 1.0f / SCREEN_WIDTH * asset->textBoxInsetRight, 1.0f / SCREEN_HEIGHT * asset->textBoxInsetBottom);

    tb.flags = 0;

    switch (asset->justifyX) {
    case 0:
        tb.flags |= 0x0;
        break;
    case 2:
        tb.flags |= 0x1;
        break;
    case 1:
    default:
        tb.flags |= 0x2;
        break;
    }

    switch (asset->justifyY) {
    case 0:
        tb.flags |= 0x0;
        break;
    case 2:
        tb.flags |= 0x4;
        break;
    case 1:
    default:
        tb.flags |= 0x8;
        break;
    }
}
#endif

void zUIText::DoRender() const
{
    if (current.width < 1.0f || current.height < 1.0f)
        return;

    if (!text) {
        text = xTextFindString(GetAsset()->textID);
        if (!text)
            text = "";
    }

    if (*text == '\0')
        return;

#if IN_JUL19
    xtextbox tb;
    tb.line_space = 0.0f;
    tb.tab_stop = 0.0f;
    tb.left_indent = tb.right_indent = 0.0f;

    const zUITextAsset* asset = GetAsset();

    tb.font.id = asset->font;
    tb.font.width = 1.0f / SCREEN_WIDTH * asset->fontSizeW;
    tb.font.height = 1.0f / SCREEN_HEIGHT * asset->fontSizeH;
    tb.font.space = 1.0f / SCREEN_WIDTH * asset->fontSpacingX - tb.font.width;
    tb.font.color = current.color;
    tb.font.shadowColor = shadowColor;
    tb.font.shadowOffsetX = asset->shadowOffsetX;
    tb.font.shadowOffsetY = asset->shadowOffsetY;

    tb.font.clip.assign(1.0f / SCREEN_WIDTH * current.x, 1.0f / SCREEN_HEIGHT * current.y,
                        1.0f / SCREEN_WIDTH * current.width, 1.0f / SCREEN_HEIGHT * current.height);

    tb.bounds = tb.font.clip;

    tb.bounds.contract(1.0f / SCREEN_WIDTH * asset->textBoxInsetLeft,
                       1.0f / SCREEN_HEIGHT * asset->textBoxInsetTop, 1.0f / SCREEN_WIDTH * asset->textBoxInsetRight, 1.0f / SCREEN_HEIGHT * asset->textBoxInsetBottom);

    tb.flags = 0;

    switch (asset->justifyX) {
    case 0:
        tb.flags |= 0x0;
        break;
    case 2:
        tb.flags |= 0x1;
        break;
    case 1:
    default:
        tb.flags |= 0x2;
        break;
    }

    switch (asset->justifyY) {
    case 0:
        tb.flags |= 0x0;
        break;
    case 2:
        tb.flags |= 0x4;
        break;
    case 1:
    default:
        tb.flags |= 0x8;
        break;
    }

    if (isCJK && (asset->textFlags & 0x1)) {
        tb.font.width *= CJK_HSCALE;
        tb.font.height *= CJK_VSCALE;
        tb.font.space = 1.0f / SCREEN_WIDTH * (asset->fontSpacingX * CJK_HSCALE) - tb.font.width;
    }
#else
    const zUITextAsset* asset = GetAsset();

    xtextbox tb;
    setup_textbox(tb, asset);
#endif

    tb.set_text(text);

#if !IN_JUL19
    F32 hscale = 1.0f, vscale = 1.0f;
    if (isCJK) {
        if (asset->textFlags & 0x1) {
            hscale = HSCALE;
            vscale = VSCALE;
        }
    }
    else if (asset->textFlags & 0x2) {
        F32 oldWidth = tb.bounds.w, oldHeight = tb.bounds.h;
        tb.bounds.w = 100000000.0f;
        tb.bounds.h = 100000000.0f;
        const xtextbox::layout& layout = tb.temp_layout(true);
        F32 actualWidth = 0.0f, actualHeight = 0.0f;
        for (S32 i = 0; i < (S32)layout.lines_size(); i++) {
            const xtextbox::jot_line& line = layout.lines()[i];
            if (line.bounds.w > actualWidth)
                actualWidth = line.bounds.w;
            if (line.bounds.h > actualHeight)
                actualHeight = line.bounds.h;
        }
        tb.bounds.w = oldWidth;
        tb.bounds.h = oldHeight;

        if (actualWidth != 0.0f && actualWidth > 0.95f * tb.bounds.w)
            hscale = 0.95f * tb.bounds.w / actualWidth;
        if (actualHeight != 0.0f && actualHeight > 0.95f * tb.bounds.h)
            vscale = 0.95f * tb.bounds.h / actualHeight;
    }

    tb.font.width *= hscale;
    if (hscale < 1.0f)
        tb.font.space = 1.0f / SCREEN_WIDTH * (asset->fontSpacingX * hscale) - tb.font.width;
    tb.font.height *= vscale;

    if (vscale != 1.0f) {
        tb.bounds.y -= tb.font.height * (vscale - 1.0f) / 2.0f;
        tb.font.clip.y -= tb.font.height * (vscale - 1.0f) / 2.0f;
    }

    if (isCJK)
        tb.font.space = 0.0f;

    if (tb.font.width <= 0.0f || tb.font.height <= 0.0f)
        return;
#endif

    tb.render(false);
}

void zUIText::DoHandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventSetText:
        text = xTextFindString(toParamWidgetID);
        if (!text)
            text = "";
        break;

    default:
        zUI::DoHandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        break;
    }
}

void zUIText::DoApplyMotionFrame(const zUIMotionFrame* frame)
{
    zUI::DoApplyMotionFrame(frame);
    shadowColor.a = frame->color.a * GetAsset()->shadowColor.a / 255;
}

void zUIText_Init(xBase& data, xDynAsset& asset, size_t)
{
    zUIText_Init((zUIText*)&data, (zUITextAsset*)&asset);
}

void zUIText_Init(zUIText* text, zUITextAsset* asset)
{
    new (text) zUIText();

#if !IN_JUL19
    if (xSTGetLocalizationEnum() == eRegionKR)
        if (asset->color == 0xFFFFC55F)
#if IN_SEP12 || IN_SEP13
            asset->color = 0xFFFFFFFF;
#else
            asset->color = 0xFFDFDFDF;
#endif
#endif

    zUI_Init(text, asset);
}

void zUITextInitSystem()
{
#if IN_JUL19
    isCJK = false;
#endif
    xRegion region = xSTGetLocalizationEnum();
    switch (region) {
    case eRegionCH:
    case eRegionTW:
        isCJK = true;
#if IN_JUL19
        CJK_HSCALE = 1.2f;
        CJK_VSCALE = 1.2f;
#else
        HSCALE = 1.2f;
        VSCALE = 1.2f;
#endif
        break;

    case eRegionJP:
        isCJK = true;
#if IN_JUL19
        CJK_HSCALE = 1.1f;
        CJK_VSCALE = 1.1f;
#else
        HSCALE = 1.15f;
        VSCALE = 1.15f;
#endif
        break;

    case eRegionKR:
        isCJK = true;
#if IN_JUL19
        CJK_HSCALE = 1.2f;
        CJK_VSCALE = 1.2f;
#else
        HSCALE = 1.2f;
        VSCALE = 1.2f;
#endif
        break;

#if !IN_JUL19
    default:
        isCJK = false;
        break;
#endif
    }

#if IN_JUL19
    xTWEAK("Widgets|UI|CJK_HSCALE", &CJK_HSCALE, 0.0f, 100.0f, NULL, NULL, 0);
    xTWEAK("Widgets|UI|CJK_VSCALE", &CJK_VSCALE, 0.0f, 100.0f, NULL, NULL, 0);
#endif
}
