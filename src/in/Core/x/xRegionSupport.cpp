#include "xCommon.h"
#include "xRegionSupport.h"

#include <string.h>

#if IN_JUL19 || IN_AUG05 || IN_AUG10
char* apszRegionCode[eRegionCount] = {
#else
char* region_array[eRegionCount] = {
#endif
    "US",
    "BE",
    "CH",
    "CZ",
    "DE",
    "DK",
    "ES",
    "FI",
    "FR",
    "IT",
    "JP",
    "KR",
    "NL",
    "NO",
    "PL",
    "PT",
    "RU",
    "SE",
    "SK",
    "TW",
    "UK",
};

bool xRegionCodeIsValid(const char* pszRegionCode)
{
    bool bRegionOk = false;
    for (xRegion iRegion = eRegionUS; iRegion < eRegionCount; iRegion = (xRegion)(iRegion + 1)) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (stricmp(apszRegionCode[iRegion], pszRegionCode) == 0) {
#else
        if (stricmp(region_array[iRegion], pszRegionCode) == 0) {
#endif
            bRegionOk = true;
            break;
        }
    }
    return bRegionOk;
}
