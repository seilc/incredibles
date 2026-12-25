#ifndef RPPLUGIN_H
#define RPPLUGIN_H

#include "rwcore.h"
#include "rpcriter.h"

#define rwPLUGIN_ID 0x11F
#define rwPLUGIN_ERRFUNC _rwdb_CriterionUserData

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RWDEBUG
RwChar* _rwdb_CriterionUserData(RwInt32 code, ...);
#endif

#ifdef __cplusplus
}
#endif

#endif
