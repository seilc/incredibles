#ifndef ISYSTEM_H
#define ISYSTEM_H

#include "types.h"

U32 psSelectDevice();
void iSystemDemoDiskInit(U32, S32 argc, char** argv);
void iSystemDemoDiskExit();
void iSystemGetWidthHeight(U32& uWidth, U32& uHeight, bool bPALMode);
void iSystemInit(U32 options);
void iSystemInitGraphics();
void iSystemExit();
void iVSync();
U8 iGetMinute();
U8 iGetHour();
U8 iGetDay();
U8 iGetMonth();
U32 iGetCurrFormattedDate(char* str);
U32 iGetCurrFormattedTime(char* str);
void iLoadModule(const char* moduleName, const char* arguments);

#endif
