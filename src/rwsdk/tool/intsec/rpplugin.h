#ifndef RPPLUGIN_H
#define RPPLUGIN_H

#include "rwcore.h"

#define rwPLUGIN_ID 0x19A
#define rwPLUGIN_ERRFUNC _rwdb_CriterionIntsec

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RWDEBUG
RwChar* _rwdb_CriterionIntsec(RwInt32 code, ...);
#endif

#ifdef __cplusplus
}
#endif

#endif
