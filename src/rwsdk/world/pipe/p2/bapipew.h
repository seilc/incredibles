#ifndef BAPIPEW_H
#define BAPIPEW_H

#include "rpworld.h"

#ifdef __cplusplus
extern "C" {
#endif

void _rpWorldPipelineClose(void);
RwBool _rpWorldPipelineOpen(void);
RwBool _rxWorldDevicePluginAttach(void);

#ifdef __cplusplus
}
#endif

#endif
