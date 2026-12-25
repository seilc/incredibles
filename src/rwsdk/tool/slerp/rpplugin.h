#ifndef RPPLUGIN_H
#define RPPLUGIN_H

#include "rwcore.h"

#define rwPLUGIN_ID 0x183
#define rwPLUGIN_ERRFUNC _rwdb_CriterionSlerp

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RWDEBUG
RwChar* _rwdb_CriterionSlerp(RwInt32 code, ...);
#endif

#ifdef __cplusplus
}
#endif

#endif
