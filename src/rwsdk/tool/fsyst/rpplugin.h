#ifndef RPPLUGIN_H
#define RPPLUGIN_H

#include "rwcore.h"

#define rwPLUGIN_ID 0x1BE
#define rwPLUGIN_ERRFUNC _rwdb_CriterionFS

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RWDEBUG
RwChar* _rwdb_CriterionFS(RwInt32 code, ...);
#endif

#ifdef __cplusplus
}
#endif

#endif
