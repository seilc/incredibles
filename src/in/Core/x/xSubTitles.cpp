#include "xCommon.h"
#include "xSubTitles.h"

#include "xSubtitlesAsset.h"
#include "xstransvc.h"
#include "xFont.h"
#include "zVar.h"

#include <string.h>

#if !IN_JUL19
namespace
{
    F32 subtitleSize = 0.0f;
    F32 subtitleFontWidth = 20.0f;
    F32 subtitleFontHeight = 20.0f;

    xSubtitlesAsset* m_pCurrentAsset = NULL;
    U32 m_uLastTimeKey = 0;
} // namespace

void xSubTitlesInit()
{
    subtitleSize = 0.25f;

    switch (xSTGetLocalizationEnum()) {
    case eRegionJP:
        subtitleFontWidth = 30.0f;
        subtitleFontHeight = 30.0f;
        break;
    case eRegionKR:
        subtitleFontWidth = 25.0f;
        subtitleFontHeight = 25.0f;
        break;
    default:
        subtitleFontWidth = 20.0f;
        subtitleFontHeight = 20.0f;
        break;
    }
}
#endif

void* xSubTitlesRead(void*, U32, void* indata, U32 insize, U32* outsize)
{
    xSubtitlesAsset* pSubTitleAsset = (xSubtitlesAsset*)xMEMALLOC(insize, 0);

    memcpy(pSubTitleAsset, indata, insize);

    *outsize = insize;

    return pSubTitleAsset;
}

void xSubTitlesUnloaded(void*, U32)
{
}

bool xSubTitlesRender(U32 aid, F32 fTime)
{
#if IN_JUL19
    static xSubtitlesAsset* m_pCurrentAsset = NULL;
    static U32 m_uLastTimeKey = 0;
#endif

    if (aid == 0 || !zVarEntryCB_SubtitlesOn(NULL)) {
        return false;
    }
    if (!m_pCurrentAsset || m_pCurrentAsset->id != aid) {
        m_pCurrentAsset = (xSubtitlesAsset*)xSTFindAsset(aid);
#if !IN_JUL19
        m_uLastTimeKey = 0;
#endif
    }
    if (!m_pCurrentAsset) {
        return false;
    }

#if !IN_JUL19
    if (m_pCurrentAsset->m_uAssetNumLines == 0) {
        return false;
    }
#endif

    if (fTime >
            m_pCurrentAsset->m_paSubtitleLines[m_pCurrentAsset->m_uAssetNumLines - 1].fStopTime ||
        fTime < m_pCurrentAsset->m_paSubtitleLines[0].fStartTime) {
        return false;
    }

#if IN_JUL19
    if (m_pCurrentAsset->m_uAssetNumLines == 0) {
        return false;
    }
#endif

    U32 uSearchIndex = 0;

    if (fTime > m_pCurrentAsset->m_paSubtitleLines[m_uLastTimeKey].fStartTime) {
        uSearchIndex = m_uLastTimeKey;
    }
    while (uSearchIndex < m_pCurrentAsset->m_uAssetNumLines) {
        if (fTime >= m_pCurrentAsset->m_paSubtitleLines[uSearchIndex].fStartTime &&
            fTime < m_pCurrentAsset->m_paSubtitleLines[uSearchIndex].fStopTime) {
            m_uLastTimeKey = uSearchIndex;
        }
        else if (fTime >= m_pCurrentAsset->m_paSubtitleLines[uSearchIndex].fStopTime &&
                 fTime < m_pCurrentAsset->m_paSubtitleLines[uSearchIndex + 1].fStartTime) {
            return false;
        }

        uSearchIndex++;
    }

    char* pszDisplay =
        (char*)(m_pCurrentAsset->m_paSubtitleLines + m_pCurrentAsset->m_uAssetNumLines);

#if !IN_JUL19
    if (m_uLastTimeKey >= m_pCurrentAsset->m_uAssetNumLines)
        return false;
#endif

    pszDisplay += m_pCurrentAsset->m_paSubtitleLines[m_uLastTimeKey].uStringOffset;

#if IN_JUL19
    xColor color = { 0xB8, 0xC4, 0xC8, 0xFF };
    xColor backColor = { 0x10, 0x10, 0x10, 0xBC };

    static xtextbox m_tbSubtitles =
        xtextbox::create(xfont::create(1, NSCREENX(27.0f), NSCREENY(32.0f), 0.0f, color));

    m_tbSubtitles.set_text(pszDisplay);
    m_tbSubtitles.bounds.w = m_tbSubtitles.font.bounds(pszDisplay).w;
    m_tbSubtitles.bounds.x = 0.5f - 0.5f * m_tbSubtitles.bounds.w;
    m_tbSubtitles.bounds.expand(0.01f);
    m_tbSubtitles.bounds.h = m_tbSubtitles.yextent();
    m_tbSubtitles.bounds.y = NSCREENY(380.0f);
    m_tbSubtitles.font.clip = m_tbSubtitles.bounds;
    render_fill_rect(m_tbSubtitles.font.clip, backColor);
    m_tbSubtitles.render();
#else
    xtextbox tbSubtitles = xtextbox::create(xfont::create(0, NSCREENX(subtitleFontWidth),
                                                          NSCREENY(subtitleFontHeight), 0.0f, (xColor){ 0xB8, 0xC4, 0xC8, 0xFF }));

    tbSubtitles.set_text(pszDisplay);
    tbSubtitles.bounds.x = 0.05f;
    tbSubtitles.bounds.w = 0.9f;
    tbSubtitles.bounds.h = subtitleSize;
#if IN_OCT05
    switch (xSTGetLocalizationEnum()) {
    case eRegionKR:
        tbSubtitles.bounds.h = 1.2f * subtitleSize;
        break;
    }
#endif
    tbSubtitles.bounds.y = 1.0f - tbSubtitles.bounds.h;
    tbSubtitles.font.clip = tbSubtitles.bounds;
    tbSubtitles.render();
#endif

    return true;
}

#if !IN_JUL19
void xSubTitlesSetSize(F32 size)
{
    subtitleSize = size;
}

F32 xSubTitlesGetSize()
{
    return subtitleSize;
}
#endif
