#ifndef RPPLUGIN_H
#define RPPLUGIN_H

#include "rwcore.h"

#define rwPLUGIN_ID 0x11E
#define rwPLUGIN_ERRFUNC _rwdb_CriterionHANIM

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RWDEBUG
RwChar* _rwdb_CriterionHANIM(RwInt32 code, ...);
#endif

#ifdef __cplusplus
}
#endif

#endif
