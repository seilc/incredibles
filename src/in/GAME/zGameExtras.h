#ifndef ZGAMEEXTRAS_H
#define ZGAMEEXTRAS_H

#include "types.h"

struct xSerial;

void zGameExtras_SceneInit();
void zGameExtras_SceneReset();
void zGameExtras_SceneExit();
void zGameExtras_SceneUpdate(F32 dt);
void zGameExtras_NewGameReset();
void zGameExtras_Save(xSerial* xser);
void zGameExtras_Load(xSerial* xser);
void zGameCheatsUpdate(F32 dt);

#endif
