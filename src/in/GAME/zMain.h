#ifndef ZMAIN_H
#define ZMAIN_H

#include "types.h"

typedef enum _tagGameVidMode
{
    eGameVidModeNTSC,
    eGameVidModePAL
} eGameVidMode; // GUESSED NAME

extern U32 FB_XRES;
extern U32 FB_YRES;
extern U32 SCENE_ID_MNU_START;
extern S32 GCN_DEMO_PARAM;
extern eGameVidMode gVidMode;
extern F32 SECS_PER_VBLANK;
extern F32 VBLANKS_PER_SEC;

#define ZPLAYER (xglobals->___player_ent_dont_use_directly) // GUESSED NAME

void zMainSetPAL();
void zMainSetNTSC();
void zMainFirstScreen(S32 mode);
void zMainMemCardSpaceQuery();
void zMainMemCardRenderText(const char* text, bool enabled);
const char* zStealthDebugGetAssertionHeader(); // UNUSED
const char* zStealthDebugGetAssertionInfo(); // UNUSED
void zMainExitScreen(); // UNUSED
void zMainShowProgressBar(S32 percentage);

inline bool zMainIsPAL() { return gVidMode == eGameVidModePAL; }

inline bool zMainIsNTSC() { return gVidMode == eGameVidModeNTSC; }

#endif
