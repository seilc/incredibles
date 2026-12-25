#ifndef RPDBGERR_H
#define RPDBGERR_H

#include "rpplugin.h"

#ifdef RWDEBUG
#define RWRETURN(_result) \
    MACRO_START           \
    {                     \
        return (_result); \
    }                     \
    MACRO_STOP

#define RWRETURNVOID() \
    MACRO_START        \
    {                  \
        return;        \
    }                  \
    MACRO_STOP

#define RWFUNCTION(_name)                           \
    static const RwChar __dbFunctionName[] = _name; \
    MACRO_START                                     \
    {                                               \
    }                                               \
    while (__dbFunctionName != __dbFunctionName)

// GUESSED NAME
#define _RWASSERT(_line, _condition, _string)                                                       \
    MACRO_START                                                                                     \
    {                                                                                               \
        if (!(_condition))                                                                          \
        {                                                                                           \
            RwDebugSendMessage_L(rwDEBUGASSERT, __dbFunctionName, _string, _line);                  \
        }                                                                                           \
    }                                                                                               \
    MACRO_STOP

#define RWASSERT(_condition) _RWASSERT(__LINE__, _condition, #_condition)
#define RWASSERT_L(_line, _condition) _RWASSERT(_line, _condition, #_condition) // GUESSED NAME

// GUESSED NAME
#define RWMESSAGE_L(_line, _args)                                                                   \
    MACRO_START                                                                                     \
    {                                                                                               \
        RwDebugSendMessage_L(rwDEBUGMESSAGE, __dbFunctionName, _rwdbsprintf _args, _line);          \
    }                                                                                               \
    MACRO_STOP

#define RWMESSAGE(_args) RWMESSAGE_L(__LINE__, _args)

// GUESSED NAME
#define _RWASSERTM(_line, _condition, _string, _args)                                               \
    MACRO_START                                                                                     \
    {                                                                                               \
        if (!(_condition))                                                                          \
        {                                                                                           \
            RwDebugSendMessage_L(rwDEBUGASSERT, __dbFunctionName, _string, _line);                  \
            RwDebugSendMessage_L(rwDEBUGMESSAGE, __dbFunctionName, _rwdbsprintf _args, _line);      \
        }                                                                                           \
    }                                                                                               \
    MACRO_STOP

#define RWASSERTM(_condition, _args) _RWASSERTM(__LINE__, _condition, #_condition, _args)
#define RWASSERTM_L(_line, _condition, _args) _RWASSERTM(_line, _condition, #_condition, _args) // GUESSED NAME

// GUESSED NAME
#define RWERROR_L(_line, _ecode)                                                                    \
    MACRO_START                                                                                     \
    {                                                                                               \
        RwError _rwErrorCode;                                                                       \
                                                                                                    \
        _rwErrorCode.pluginID = rwPLUGIN_ID;                                                        \
        _rwErrorCode.errorCode = _rwerror _ecode;                                                   \
        RwErrorSet(&_rwErrorCode);                                                                  \
        if (_rwErrorCode.errorCode & 0x80000000)                                                    \
        {                                                                                           \
            RwDebugSendMessage_L(rwDEBUGERROR, __dbFunctionName, _rwdberrcommon _ecode, _line);     \
        }                                                                                           \
        else                                                                                        \
        {                                                                                           \
            RwDebugSendMessage_L(rwDEBUGERROR, __dbFunctionName, rwPLUGIN_ERRFUNC _ecode, _line);   \
        }                                                                                           \
    }                                                                                               \
    MACRO_STOP

#else
#define RWRETURN(value) return(value)
#define RWRETURNVOID() return

#define RWFUNCTION(_name)
#define RWASSERT(_condition)
#define RWASSERT_L(_line, _condition) // GUESSED NAME
#define RWMESSAGE(_args)
#define RWMESSAGE_L(_line, _args) // GUESSED NAME
#define RWASSERTM(_condition, _args)
#define RWASSERTM_L(_line, _condition, _args) // GUESSED NAME

// GUESSED NAME
#define RWERROR_L(_line, _ecode)                    \
    MACRO_START                                     \
    {                                               \
        RwError _rwErrorCode;                       \
                                                    \
        _rwErrorCode.pluginID = rwPLUGIN_ID;        \
        _rwErrorCode.errorCode = _rwerror _ecode;   \
        RwErrorSet(&_rwErrorCode);                  \
    }                                               \
    MACRO_STOP
#endif

#define RWERROR(_ecode) RWERROR_L(__LINE__, _ecode)

#endif
