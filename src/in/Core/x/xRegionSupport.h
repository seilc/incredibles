#ifndef XREGIONSUPPORT_H
#define XREGIONSUPPORT_H

#include <string.h>

enum xRegion
{
    eRegionUnknown = -1,
    eRegionUS = 0,
    eRegionBE,
    eRegionCH,
    eRegionCZ,
    eRegionDE,
    eRegionDK,
    eRegionES,
    eRegionFI,
    eRegionFR,
    eRegionIT,
    eRegionJP,
    eRegionKR,
    eRegionNL,
    eRegionNO,
    eRegionPL,
    eRegionPT,
    eRegionRU,
    eRegionSE,
    eRegionSK,
    eRegionTW,
    eRegionUK,
    eRegionCount,
    eRegionMaxCount = 32
};

#if IN_JUL19 || IN_AUG05 || IN_AUG10
extern char* apszRegionCode[eRegionCount];
#else
extern char* region_array[eRegionCount];
#endif

bool xRegionCodeIsValid(const char* pszRegionCode);

inline char* xRegionCode(xRegion region)
{
    if (region < eRegionUS || region >= eRegionCount) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        return apszRegionCode[eRegionUS];
#else
        return region_array[eRegionUS];
#endif
    }
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    return apszRegionCode[region];
#else
    return region_array[region];
#endif
}

inline xRegion xRegionString(const char* pszRegion)
{
    for (xRegion iRegion = eRegionUS; iRegion < eRegionCount; iRegion = (xRegion)(iRegion + 1)) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (stricmp(apszRegionCode[iRegion], pszRegion) == 0) {
#else
        if (stricmp(region_array[iRegion], pszRegion) == 0) {
#endif
            return iRegion;
        }
    }
    return eRegionUnknown;
}

#endif
