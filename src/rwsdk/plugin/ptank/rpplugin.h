#ifndef RPPLUGIN_H
#define RPPLUGIN_H

#include "rwcore.h"
#include "rpcriter.h"

#define rwPLUGIN_ID 0x12F
#define rwPLUGIN_ERRFUNC _rwdb_CriterionPTank

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RWDEBUG
RwChar* _rwdb_CriterionPTank(RwInt32 code, ...);
#endif

#ifdef __cplusplus
}
#endif

#endif
