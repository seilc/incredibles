#ifndef RPPLUGIN_H
#define RPPLUGIN_H

#include "rwcore.h"

#define rwPLUGIN_ID 0x1B7
#define rwPLUGIN_ERRFUNC _rwdb_CriterionAnim

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RWDEBUG
RwChar* _rwdb_CriterionAnim(RwInt32 code, ...);
#endif

#ifdef __cplusplus
}
#endif

#endif
