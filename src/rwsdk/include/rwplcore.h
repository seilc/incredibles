#ifndef RWPLCORE_H
#define RWPLCORE_H

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#if PS2
#include <eetypes.h>
#endif
#include <math.h>

typedef long RwFixed;
typedef int RwInt32;
typedef unsigned int RwUInt32;
typedef short RwInt16;
typedef unsigned short RwUInt16;
typedef unsigned char RwUInt8;
typedef signed char RwInt8;
typedef char RwChar;
typedef float RwReal;
typedef RwInt32 RwBool;
#if PS2
typedef long RwInt64;
typedef unsigned long RwUInt64;
typedef long128 RwInt128;
typedef u_long128 RwUInt128;
#elif GAMECUBE
typedef long long RwInt64;
typedef unsigned long long RwUInt64;
#endif

#define RWFORCEENUMSIZEINT ((RwInt32)((~((RwUInt32)0)) >> 1))

#ifndef FALSE
#define FALSE 0
#endif
#ifndef TRUE
#define TRUE !FALSE
#endif

#define MACRO_START do
#define MACRO_STOP while (0)

typedef struct RwChunkHeaderInfo RwChunkHeaderInfo;
typedef struct RwDevice RwDevice;
typedef struct RwEngineOpenParams RwEngineOpenParams;
typedef struct RwError RwError;
typedef struct RwFreeList RwFreeList;
typedef struct RwGlobals RwGlobals;
typedef struct RwLLLink RwLLLink;
typedef struct RwLine RwLine;
typedef struct RwLinkList RwLinkList;
typedef struct RwMatrixTolerance RwMatrixTolerance;
typedef struct RwMemory RwMemory;
typedef struct RwMemoryFunctions RwMemoryFunctions;
typedef struct RwMetrics RwMetrics;
typedef struct RwModuleInfo RwModuleInfo;
typedef struct RwObject RwObject;
typedef struct RwPlane RwPlane;
typedef struct RwPluginRegEntry RwPluginRegEntry;
typedef struct RwPluginRegistry RwPluginRegistry;
typedef struct RwRGBA RwRGBA;
typedef struct RwRGBAReal RwRGBAReal;
typedef struct RwRect RwRect;
typedef struct RwResEntry RwResEntry;
typedef struct RwSingleList RwSingleList;
typedef struct RwSLLink RwSLLink;
typedef struct RwSphere RwSphere;
typedef union RwSplitBits RwSplitBits;
typedef struct RwStream RwStream;
typedef struct RwStreamCustom RwStreamCustom;
typedef union RwStreamFile RwStreamFile;
typedef struct RwStreamMemory RwStreamMemory;
typedef union RwStreamUnion RwStreamUnion;
typedef struct RwStringFunctions RwStringFunctions;
typedef struct RwSurfaceProperties RwSurfaceProperties;
typedef struct RwTexCoords RwTexCoords;
typedef struct RwV2d RwV2d;
typedef struct RwV3d RwV3d;
typedef struct RwVideoMode RwVideoMode;
typedef union _rwIEEEFloatShapeType _rwIEEEFloatShapeType;
#if PS2
typedef struct RwSky2DVertex RwSky2DVertex;
typedef union RwSky2DVertexAlignmentOverlay RwSky2DVertexAlignmentOverlay;
typedef struct RwSky2DVertexFields RwSky2DVertexFields;
#elif GAMECUBE
typedef struct rwGameCube2DVertex rwGameCube2DVertex;
#endif
typedef struct rxReq rxReq;

#if PS2
#define rwMATRIXALIGNMENT 16
#define rwFRAMEALIGNMENT 16
#elif GAMECUBE
#define rwMATRIXALIGNMENT sizeof(RwUInt32)
#define rwFRAMEALIGNMENT sizeof(RwUInt32)
#endif

#define RWALIGN(type, x) type __attribute__ ((aligned(x)))

typedef struct RwMatrixTag RWALIGN(RwMatrix, rwMATRIXALIGNMENT);
#if PS2
typedef RwSky2DVertex RwIm2DVertex;
#elif GAMECUBE
typedef rwGameCube2DVertex RwIm2DVertex;
#endif
typedef RwUInt16 RxVertexIndex;
typedef RxVertexIndex RwImVertexIndex;

enum RwMemoryHintDuration
{
    rwMEMHINTDUR_NADURATION = 0x0,
    rwMEMHINTDUR_FUNCTION = 0x10000,
    rwMEMHINTDUR_FRAME = 0x20000,
    rwMEMHINTDUR_EVENT = 0x30000,
    rwMEMHINTDUR_GLOBAL = 0x40000,
    rwMEMHINTDUR_MASK = 0xFF0000,
    rwMEMHINTDURFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwMemoryHintDuration RwMemoryHintDuration;

enum RwMatrixType
{
    rwMATRIXTYPENORMAL = 0x1,
    rwMATRIXTYPEORTHOGONAL = 0x2,
    rwMATRIXTYPEORTHONORMAL = 0x3,
    rwMATRIXTYPEMASK = 0x3,
    rwMATRIXTYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwMatrixType RwMatrixType;

enum RwMatrixFlag
{
    rwMATRIXINTERNALIDENTITY = 0x20000,
    rwMATRIXFLAGFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwMatrixFlag RwMatrixFlag;

enum RwEngineInitFlag
{
    rwENGINEINITFREELISTS,
    rwENGINEINITNOFREELISTS,
    rwENGINEINITFLAGFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwEngineInitFlag RwEngineInitFlag;

#define MAKECHUNKID(vendorID, chunkID) (((vendorID & 0xFFFFFF) << 8) | (chunkID & 0xFF))

enum RwPluginVendor
{
    rwVENDORID_CORE = 0x0,
    rwVENDORID_CRITERIONTK = 0x1,
    rwVENDORID_REDLINERACER = 0x2,
    rwVENDORID_CSLRD = 0x3,
    rwVENDORID_CRITERIONINT = 0x4,
    rwVENDORID_CRITERIONWORLD = 0x5,
    rwVENDORID_BETA = 0x6,
    rwVENDORID_CRITERIONRM = 0x7,
    rwVENDORID_CRITERIONRWA = 0x8,
    rwVENDORID_CRITERIONRWP = 0x9,
    rwPLUGINVENDORFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwPluginVendor RwPluginVendor;

enum RwCorePluginID
{
    rwID_NAOBJECT = 0x0,
    rwID_STRUCT = 0x1,
    rwID_STRING = 0x2,
    rwID_EXTENSION = 0x3,
    rwID_CAMERA = 0x5,
    rwID_TEXTURE = 0x6,
    rwID_MATERIAL = 0x7,
    rwID_MATLIST = 0x8,
    rwID_ATOMICSECT = 0x9,
    rwID_PLANESECT = 0xA,
    rwID_WORLD = 0xB,
    rwID_SPLINE = 0xC,
    rwID_MATRIX = 0xD,
    rwID_FRAMELIST = 0xE,
    rwID_GEOMETRY = 0xF,
    rwID_CLUMP = 0x10,
    rwID_LIGHT = 0x12,
    rwID_UNICODESTRING = 0x13,
    rwID_ATOMIC = 0x14,
    rwID_TEXTURENATIVE = 0x15,
    rwID_TEXDICTIONARY = 0x16,
    rwID_ANIMDATABASE = 0x17,
    rwID_IMAGE = 0x18,
    rwID_SKINANIMATION = 0x19,
    rwID_GEOMETRYLIST = 0x1A,
    rwID_ANIMANIMATION = 0x1B,
    rwID_HANIMANIMATION = 0x1B,
    rwID_TEAM = 0x1C,
    rwID_CROWD = 0x1D,
    rwID_DMORPHANIMATION = 0x1E,
    rwID_RIGHTTORENDER = 0x1F,
    rwID_MTEFFECTNATIVE = 0x20,
    rwID_MTEFFECTDICT = 0x21,
    rwID_TEAMDICTIONARY = 0x22,
    rwID_PITEXDICTIONARY = 0x23,
    rwID_TOC = 0x24,
    rwID_PRTSTDGLOBALDATA = 0x25,
    rwID_ALTPIPE = 0x26,
    rwID_PIPEDS = 0x27,
    rwID_PATCHMESH = 0x28,
    rwID_CHUNKGROUPSTART = 0x29,
    rwID_CHUNKGROUPEND = 0x2A,
    rwID_UVANIMDICT = 0x2B,
    rwID_COLLTREE = 0x2C,
    rwID_ENVIRONMENT = 0x2D,
    rwID_COREPLUGINIDMAX = 0x2E,
    rwCOREPLUGINIDFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwCorePluginID RwCorePluginID;

union RwSplitBits
{
    RwReal nReal;
    volatile RwInt32 nInt;
    volatile RwUInt32 nUInt;
};

struct RwV2d
{
    RwReal x;
    RwReal y;
};

struct RwV3d
{
    RwReal x;
    RwReal y;
    RwReal z;
};

struct RwRect
{
    RwInt32 x;
    RwInt32 y;
    RwInt32 w;
    RwInt32 h;
};

struct RwSphere
{
    RwV3d center;
    RwReal radius;
};

struct RwLine
{
    RwV3d start;
    RwV3d end;
};

enum RwTextureCoordinateIndex
{
    rwNARWTEXTURECOORDINATEINDEX,
    rwTEXTURECOORDINATEINDEX0,
    rwTEXTURECOORDINATEINDEX1,
    rwTEXTURECOORDINATEINDEX2,
    rwTEXTURECOORDINATEINDEX3,
    rwTEXTURECOORDINATEINDEX4,
    rwTEXTURECOORDINATEINDEX5,
    rwTEXTURECOORDINATEINDEX6,
    rwTEXTURECOORDINATEINDEX7,
    rwTEXTURECOORDINATEINDEXFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwTextureCoordinateIndex RwTextureCoordinateIndex;

struct RwTexCoords
{
    RwReal u;
    RwReal v;
};

struct RwLLLink
{
    RwLLLink* next;
    RwLLLink* prev;
};

struct RwLinkList
{
    RwLLLink link;
};

struct RwSLLink
{
    RwSLLink* next;
};

struct RwSingleList
{
    RwSLLink link;
};

struct RwSurfaceProperties
{
    RwReal ambient;
    RwReal specular;
    RwReal diffuse;
};

struct RwPlane
{
    RwV3d normal;
    RwReal distance;
};

struct RwMemoryFunctions
{
    void* (*rwmalloc)(unsigned long, RwUInt32);
    void (*rwfree)(void*);
    void* (*rwrealloc)(void*, unsigned long, RwUInt32);
    void* (*rwcalloc)(unsigned long, unsigned long, RwUInt32);
};

enum RwStreamType
{
    rwNASTREAM,
    rwSTREAMFILE,
    rwSTREAMFILENAME,
    rwSTREAMMEMORY,
    rwSTREAMCUSTOM,
    rwSTREAMTYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwStreamType RwStreamType;

enum RwStreamAccessType
{
    rwNASTREAMACCESS,
    rwSTREAMREAD,
    rwSTREAMWRITE,
    rwSTREAMAPPEND,
    rwSTREAMACCESSTYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwStreamAccessType RwStreamAccessType;

struct RwStreamMemory
{
    RwUInt32 position;
    RwUInt32 nSize;
    RwUInt8* memBlock;
};

union RwStreamFile
{
    void* fpFile;
    void* constfpFile;
};

struct RwStreamCustom
{
    RwInt32 (*sfnclose)(void*);
    RwUInt32 (*sfnread)(void*, void*, RwUInt32);
    RwInt32 (*sfnwrite)(void*, void*, RwUInt32);
    RwInt32 (*sfnskip)(void*, RwUInt32);
    void* data;
};

union RwStreamUnion
{
    RwStreamMemory memory;
    RwStreamFile file;
    RwStreamCustom custom;
};

struct RwStream
{
    RwStreamType type;
    RwStreamAccessType accessType;
    RwInt32 position;
    RwStreamUnion Type;
    RwBool rwOwned;
};

struct RwMemory
{
    RwUInt8* start;
    RwUInt32 length;
};

struct RwChunkHeaderInfo
{
    RwUInt32 type;
    RwUInt32 length;
    RwUInt32 version;
    RwUInt32 buildNum;
    RwBool isComplex;
};

enum RwOpCombineType
{
    rwCOMBINEREPLACE,
    rwCOMBINEPRECONCAT,
    rwCOMBINEPOSTCONCAT,
    rwOPCOMBINETYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwOpCombineType RwOpCombineType;

struct RwMatrixTag
{
    RwV3d right;
    RwUInt32 flags;
    RwV3d up;
    RwUInt32 pad1;
    RwV3d at;
    RwUInt32 pad2;
    RwV3d pos;
    RwUInt32 pad3;
};

struct RwMatrixTolerance
{
    RwReal Normal;
    RwReal Orthogonal;
    RwReal Identity;
};

union _rwIEEEFloatShapeType
{
    float value;
    unsigned int word;
};

struct RwRGBAReal
{
    RwReal red;
    RwReal green;
    RwReal blue;
    RwReal alpha;
};

struct RwRGBA
{
    RwUInt8 red;
    RwUInt8 green;
    RwUInt8 blue;
    RwUInt8 alpha;
};

enum RwDebugType
{
    rwNADEBUGTYPE,
    rwDEBUGASSERT,
    rwDEBUGERROR,
    rwDEBUGMESSAGE,
    rwDEBUGTRACE,
    rwDEBUGTYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwDebugType RwDebugType;

#if PS2
struct RwSky2DVertexFields
{
    RwV3d scrVertex;
    RwReal camVertex_z;
    RwReal u;
    RwReal v;
    RwReal recipZ;
    RwReal pad1;
    RwRGBAReal color;
    RwV3d objNormal;
    RwReal pad2;
};

union RwSky2DVertexAlignmentOverlay
{
    RwSky2DVertexFields els;
    u_long128 qWords[4];
};

struct RwSky2DVertex
{
    RwSky2DVertexAlignmentOverlay u;
};
#elif GAMECUBE
struct rwGameCube2DVertex
{
    RwReal x;
    RwReal y;
    RwReal z;
    RwUInt8 r;
    RwUInt8 g;
    RwUInt8 b;
    RwUInt8 a;
    RwReal u;
    RwReal v;
};
#endif

enum RwRenderState
{
    rwRENDERSTATENARENDERSTATE,
    rwRENDERSTATETEXTURERASTER,
    rwRENDERSTATETEXTUREADDRESS,
    rwRENDERSTATETEXTUREADDRESSU,
    rwRENDERSTATETEXTUREADDRESSV,
    rwRENDERSTATETEXTUREPERSPECTIVE,
    rwRENDERSTATEZTESTENABLE,
    rwRENDERSTATESHADEMODE,
    rwRENDERSTATEZWRITEENABLE,
    rwRENDERSTATETEXTUREFILTER,
    rwRENDERSTATESRCBLEND,
    rwRENDERSTATEDESTBLEND,
    rwRENDERSTATEVERTEXALPHAENABLE,
    rwRENDERSTATEBORDERCOLOR,
    rwRENDERSTATEFOGENABLE,
    rwRENDERSTATEFOGCOLOR,
    rwRENDERSTATEFOGTYPE,
    rwRENDERSTATEFOGDENSITY,
    rwRENDERSTATECULLMODE = 20,
    rwRENDERSTATESTENCILENABLE,
    rwRENDERSTATESTENCILFAIL,
    rwRENDERSTATESTENCILZFAIL,
    rwRENDERSTATESTENCILPASS,
    rwRENDERSTATESTENCILFUNCTION,
    rwRENDERSTATESTENCILFUNCTIONREF,
    rwRENDERSTATESTENCILFUNCTIONMASK,
    rwRENDERSTATESTENCILFUNCTIONWRITEMASK,
    rwRENDERSTATEALPHATESTFUNCTION,
    rwRENDERSTATEALPHATESTFUNCTIONREF,
    rwRENDERSTATEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwRenderState RwRenderState;

enum RwShadeMode
{
    rwSHADEMODENASHADEMODE,
    rwSHADEMODEFLAT,
    rwSHADEMODEGOURAUD,
    rwSHADEMODEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwShadeMode RwShadeMode;

enum RwTextureFilterMode
{
    rwFILTERNAFILTERMODE,
    rwFILTERNEAREST,
    rwFILTERLINEAR,
    rwFILTERMIPNEAREST,
    rwFILTERMIPLINEAR,
    rwFILTERLINEARMIPNEAREST,
    rwFILTERLINEARMIPLINEAR,
    rwTEXTUREFILTERMODEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwTextureFilterMode RwTextureFilterMode;

enum RwFogType
{
    rwFOGTYPENAFOGTYPE,
    rwFOGTYPELINEAR,
    rwFOGTYPEEXPONENTIAL,
    rwFOGTYPEEXPONENTIAL2,
    rwFOGTYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwFogType RwFogType;

enum RwBlendFunction
{
    rwBLENDNABLEND,
    rwBLENDZERO,
    rwBLENDONE,
    rwBLENDSRCCOLOR,
    rwBLENDINVSRCCOLOR,
    rwBLENDSRCALPHA,
    rwBLENDINVSRCALPHA,
    rwBLENDDESTALPHA,
    rwBLENDINVDESTALPHA,
    rwBLENDDESTCOLOR,
    rwBLENDINVDESTCOLOR,
    rwBLENDSRCALPHASAT,
    rwBLENDFUNCTIONFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwBlendFunction RwBlendFunction;

enum RwTextureAddressMode
{
    rwTEXTUREADDRESSNATEXTUREADDRESS,
    rwTEXTUREADDRESSWRAP,
    rwTEXTUREADDRESSMIRROR,
    rwTEXTUREADDRESSCLAMP,
    rwTEXTUREADDRESSBORDER,
    rwTEXTUREADDRESSMODEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwTextureAddressMode RwTextureAddressMode;

enum RwAlphaTestFunction
{
    rwALPHATESTFUNCTIONNAALPHATESTFUNCTION,
    rwALPHATESTFUNCTIONNEVER,
    rwALPHATESTFUNCTIONLESS,
    rwALPHATESTFUNCTIONEQUAL,
    rwALPHATESTFUNCTIONLESSEQUAL,
    rwALPHATESTFUNCTIONGREATER,
    rwALPHATESTFUNCTIONNOTEQUAL,
    rwALPHATESTFUNCTIONGREATEREQUAL,
    rwALPHATESTFUNCTIONALWAYS,
    rwALPHATESTFUNCTIONFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwAlphaTestFunction RwAlphaTestFunction;

enum RwCullMode
{
    rwCULLMODENACULLMODE,
    rwCULLMODECULLNONE,
    rwCULLMODECULLBACK,
    rwCULLMODECULLFRONT,
    rwCULLMODEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwCullMode RwCullMode;

enum RwPrimitiveType
{
    rwPRIMTYPENAPRIMTYPE,
    rwPRIMTYPELINELIST,
    rwPRIMTYPEPOLYLINE,
    rwPRIMTYPETRILIST,
    rwPRIMTYPETRISTRIP,
    rwPRIMTYPETRIFAN,
    rwPRIMTYPEPOINTLIST,
    rwPRIMITIVETYPEFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwPrimitiveType RwPrimitiveType;

struct RwEngineOpenParams
{
    void* displayID;
};

typedef RwBool (*RwSystemFunc)(RwInt32 nOption, void* pOut, void* pInOut, RwInt32 nIn);
typedef RwBool (*RwRenderStateSetFunction)(RwRenderState nState, void* pParam);
typedef RwBool (*RwRenderStateGetFunction)(RwRenderState nState, void* pParam);
typedef RwBool (*RwIm2DRenderLineFunction)(RwIm2DVertex* vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2);
typedef RwBool (*RwIm2DRenderTriangleFunction)(RwIm2DVertex* vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2, RwInt32 vert3);
typedef RwBool (*RwIm2DRenderPrimitiveFunction)(RwPrimitiveType primType, RwIm2DVertex* vertices, RwInt32 numVertices);
typedef RwBool (*RwIm2DRenderIndexedPrimitiveFunction)(RwPrimitiveType primType, RwIm2DVertex* vertices, RwInt32 numVertices, RwImVertexIndex* indices, RwInt32 numIndices);
typedef RwBool (*RwIm3DRenderLineFunction)(RwInt32 vert1, RwInt32 vert2);
typedef RwBool (*RwIm3DRenderTriangleFunction)(RwInt32 vert1, RwInt32 vert2, RwInt32 vert3);
typedef RwBool (*RwIm3DRenderPrimitiveFunction)(RwPrimitiveType primType);
typedef RwBool (*RwIm3DRenderIndexedPrimitiveFunction)(RwPrimitiveType primtype, RwImVertexIndex* indices, RwInt32 numIndices);

struct RwDevice
{
    RwReal gammaCorrection;
    RwSystemFunc fpSystem;
    RwReal zBufferNear;
    RwReal zBufferFar;
    RwRenderStateSetFunction fpRenderStateSet;
    RwRenderStateGetFunction fpRenderStateGet;
    RwIm2DRenderLineFunction fpIm2DRenderLine;
    RwIm2DRenderTriangleFunction fpIm2DRenderTriangle;
    RwIm2DRenderPrimitiveFunction fpIm2DRenderPrimitive;
    RwIm2DRenderIndexedPrimitiveFunction fpIm2DRenderIndexedPrimitive;
    RwIm3DRenderLineFunction fpIm3DRenderLine;
    RwIm3DRenderTriangleFunction fpIm3DRenderTriangle;
    RwIm3DRenderPrimitiveFunction fpIm3DRenderPrimitive;
    RwIm3DRenderIndexedPrimitiveFunction fpIm3DRenderIndexedPrimitive;
};

enum RwVideoModeFlag
{
    rwVIDEOMODEEXCLUSIVE = 0x1,
    rwVIDEOMODEINTERLACE = 0x2,
    rwVIDEOMODEFFINTERLACE = 0x4,
    rwVIDEOMODE_PS2_FSAASHRINKBLIT = 0x100,
    rwVIDEOMODE_PS2_FSAAREADCIRCUIT = 0x200,
    rwVIDEOMODE_XBOX_WIDESCREEN = 0x100,
    rwVIDEOMODE_XBOX_PROGRESSIVE = 0x200,
    rwVIDEOMODE_XBOX_FIELD = 0x400,
    rwVIDEOMODE_XBOX_10X11PIXELASPECT = 0x800,
    rwVIDEOMODEFLAGFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwVideoModeFlag RwVideoModeFlag;

struct RwVideoMode
{
    RwInt32 width;
    RwInt32 height;
    RwInt32 depth;
    RwVideoModeFlag flags;
    RwInt32 refRate;
    RwInt32 format;
};

struct RwError
{
    RwInt32 pluginID;
    RwInt32 errorCode;
};

typedef int (*vecSprintfFunc)(RwChar* buffer, const RwChar* format, ...);
typedef int (*vecVsprintfFunc)(RwChar* buffer, const RwChar* format, va_list argptr);
typedef RwChar* (*vecStrcpyFunc)(RwChar* dest, const RwChar* srce);
typedef RwChar* (*vecStrncpyFunc)(RwChar* dest, const RwChar* srce, size_t size);
typedef RwChar* (*vecStrcatFunc)(RwChar* dest, const RwChar* srce);
typedef RwChar* (*vecStrncatFunc)(RwChar* dest, const RwChar* srce, size_t size);
typedef RwChar* (*vecStrrchrFunc)(const RwChar* string, int findThis);
typedef RwChar* (*vecStrchrFunc)(const RwChar* string, int findThis);
typedef RwChar* (*vecStrstrFunc)(const RwChar* string, const RwChar* findThis);
typedef int (*vecStrcmpFunc)(const RwChar* string1, const RwChar* string2);
typedef int (*vecStrncmpFunc)(const RwChar* string1, const RwChar* string2, size_t max_size);
typedef int (*vecStricmpFunc)(const RwChar* string1, const RwChar* string2);
typedef size_t (*vecStrlenFunc)(const RwChar* string);
typedef RwChar* (*vecStruprFunc)(RwChar* string);
typedef RwChar* (*vecStrlwrFunc)(RwChar* string);
typedef RwChar* (*vecStrtokFunc)(RwChar* string, const RwChar* delimit);
typedef int (*vecSscanfFunc)(const RwChar* buffer, const RwChar* format, ...);

struct RwStringFunctions
{
    vecSprintfFunc vecSprintf;
    vecVsprintfFunc vecVsprintf;
    vecStrcpyFunc vecStrcpy;
    vecStrncpyFunc vecStrncpy;
    vecStrcatFunc vecStrcat;
    vecStrncatFunc vecStrncat;
    vecStrrchrFunc vecStrrchr;
    vecStrchrFunc vecStrchr;
    vecStrstrFunc vecStrstr;
    vecStrcmpFunc vecStrcmp;
    vecStrncmpFunc vecStrncmp;
    vecStricmpFunc vecStricmp;
    vecStrlenFunc vecStrlen;
    vecStruprFunc vecStrupr;
    vecStrlwrFunc vecStrlwr;
    vecStrtokFunc vecStrtok;
    vecSscanfFunc vecSscanf;
};

enum RwEngineStatus
{
    rwENGINESTATUSIDLE,
    rwENGINESTATUSINITED,
    rwENGINESTATUSOPENED,
    rwENGINESTATUSSTARTED,
    rwENGINESTATUSFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwEngineStatus RwEngineStatus;

typedef void (*RwDebugHandler)(RwDebugType type, const RwChar* string);
typedef RwBool (*RwStandardFunc)(void* pOut, void* pInOut, RwInt32 nI);
typedef void* (*RwMemoryAllocFn)(RwFreeList* fl, RwUInt32 hint);
typedef RwFreeList* (*RwMemoryFreeFn)(RwFreeList* fl, void* pData);

struct RwGlobals
{
#ifdef RWDEBUG
    RwDebugHandler debugFunction;
    RwInt32 debugStackDepth;
    RwBool debugTrace;
#endif
    void* curCamera;
    void* curWorld;
    RwUInt16 renderFrame;
    RwUInt16 lightFrame;
    RwUInt16 pad[2];
    RwDevice dOpenDevice;
    RwStandardFunc stdFunc[29];
    RwLinkList dirtyFrameList;
    RwStringFunctions stringFuncs;
    RwMemoryFunctions memoryFuncs;
#ifdef RWDEBUG
    RwBool freeListExtraDebug;
#endif
    RwMemoryAllocFn memoryAlloc;
    RwMemoryFreeFn memoryFree;
    RwMetrics* metrics;
    RwEngineStatus engineStatus;
    RwUInt32 resArenaInitSize;
};

typedef void (*RwResEntryDestroyNotify)(RwResEntry* resEntry);

struct RwResEntry
{
    RwLLLink link;
    RwInt32 size;
    void* owner;
    RwResEntry** ownerRef;
    RwResEntryDestroyNotify destroyNotify;
};

enum RwPlatformID
{
    rwID_PCD3D7 = 1,
    rwID_PCOGL,
    rwID_MAC,
    rwID_PS2,
    rwID_XBOX,
    rwID_GAMECUBE,
    rwID_SOFTRAS,
    rwID_PCD3D8,
    rwID_PCD3D9,
    rwPLATFROMIDFORCEENUMSIZEINT = RWFORCEENUMSIZEINT,
};
typedef enum RwPlatformID RwPlatformID;

struct RwObject
{
    RwUInt8 type;
    RwUInt8 subType;
    RwUInt8 flags;
    RwUInt8 privateFlags;
    void* parent;
};

enum RwErrorCodeCommon
{
    E_RW_NOERROR = (int)0x80000000,
    E_RW_BADENGINESTATE,
    E_RW_BADOPEN,
    E_RW_BADPARAM,
    E_RW_BADVERSION,
    E_RW_DEBUGSTACK,
    E_RW_DEFAULTPIPELINECREATION,
    E_RW_FRAMENOMATRIX,
    E_RW_INVIMAGEDEPTH,
    E_RW_INVIMAGEFORMAT,
    E_RW_INVIMAGEMASK,
    E_RW_INVIMAGESIZE,
    E_RW_INVRASTERDEPTH,
    E_RW_INVRASTERFORMAT,
    E_RW_INVRASTERLOCKREQ,
    E_RW_INVRASTERMIPLEVEL,
    E_RW_INVRASTERSIZE,
    E_RW_INVRASTERUNLOCKREQ,
    E_RW_NOFRAME,
    E_RW_NOMEM,
    E_RW_NOMIPMAPGENERATIONCALLBACK,
    E_RW_NOTSSEENABLEDCPU,
    E_RW_NULLP,
    E_RW_PLUGININIT,
    E_RW_PLUGINNOTINIT,
    E_RW_RANGE,
    E_RW_READ,
    E_RW_REDUNDANT_FUNCTION,
    E_RW_WRITE,
    E_RX_MESHES_RANGES_OVERLAP,
    E_RW_STRING_TRUNCATION,
    E_RW_LASTERROR = RWFORCEENUMSIZEINT,
};
typedef enum RwErrorCodeCommon RwErrorCodeCommon;

struct RwModuleInfo
{
    RwInt32 globalsOffset;
    RwInt32 numInstances;
};

typedef void (*RwFreeListCallBack)(void* pMem, void* pData);

struct RwFreeList
{
    RwUInt32 entrySize;
#ifdef RWDEBUG
    RwUInt32 nonAlignedEntrySize;
#endif
    RwUInt32 entriesPerBlock;
    RwUInt32 heapSize;
    RwUInt32 alignment;
    RwLinkList blockList;
    RwUInt32 flags;
    RwLLLink link;
#ifdef RWDEBUG
    const RwChar* fileCreate;
    RwUInt32 lineCreate;
#endif
};

typedef void* (*RwPluginObjectConstructor)(void* object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef void* (*RwPluginObjectDestructor)(void* object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef void* (*RwPluginObjectCopy)(void* dstObject, const void* srcObject, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef RwStream* (*RwPluginDataChunkReadCallBack)(RwStream* stream, RwInt32 binaryLength, void* object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef RwStream* (*RwPluginDataChunkWriteCallBack)(RwStream* stream, RwInt32 binaryLength, const void* object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef RwInt32 (*RwPluginDataChunkGetSizeCallBack)(const void* object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef RwBool (*RwPluginDataChunkAlwaysCallBack)(void* object, RwInt32 offsetInObject, RwInt32 sizeInObject);
typedef RwBool (*RwPluginDataChunkRightsCallBack)(void* object, RwInt32 offsetInObject, RwInt32 sizeInObject, RwUInt32 extraData);
typedef void* (*RwPluginErrorStrCallBack)(void* object);

struct RwPluginRegEntry
{
    RwInt32 offset;
    RwInt32 size;
    RwUInt32 pluginID;
    RwPluginDataChunkReadCallBack readCB;
    RwPluginDataChunkWriteCallBack writeCB;
    RwPluginDataChunkGetSizeCallBack getSizeCB;
    RwPluginDataChunkAlwaysCallBack alwaysCB;
    RwPluginDataChunkRightsCallBack rightsCB;
    RwPluginObjectConstructor constructCB;
    RwPluginObjectDestructor destructCB;
    RwPluginObjectCopy copyCB;
    RwPluginErrorStrCallBack errStrCB;
    RwPluginRegEntry* nextRegEntry;
    RwPluginRegEntry* prevRegEntry;
    RwPluginRegistry* parentRegistry;
};

struct RwPluginRegistry
{
    RwInt32 sizeOfStruct;
    RwInt32 origSizeOfStruct;
    RwInt32 maxSizeOfStruct;
    RwInt32 staticAlloc;
    RwPluginRegEntry* firstRegEntry;
    RwPluginRegEntry* lastRegEntry;
};

#ifdef RWDEBUG
// GUESSED NAME
#define RwMalloc_L(size, hint, line) \
    (_rwMemoryLastAllocFile = __FILE__, _rwMemoryLastAllocLine = line, (RWSRCGLOBAL(memoryFuncs).rwmalloc)((size), (hint)))
#define RwMalloc(size, hint) \
    (_rwMemoryLastAllocFile = __FILE__, _rwMemoryLastAllocLine = __LINE__, (RWSRCGLOBAL(memoryFuncs).rwmalloc)((size), (hint)))
#else
#define RwMalloc_L(size, hint, line) ((RWSRCGLOBAL(memoryFuncs).rwmalloc)((size), (hint))) // GUESSED NAME
#define RwMalloc(size, hint) ((RWSRCGLOBAL(memoryFuncs).rwmalloc)((size), (hint)))
#endif
#define RwFree(p) ((RWSRCGLOBAL(memoryFuncs).rwfree)((p)))

#define _RWSTRING(x) x
#define RWSTRING(x) _RWSTRING(x)

#ifdef RWDEBUG
#define RwDebugSendMessage(type, funcName, message) \
    _rwDebugSendMessage(type, RWSTRING(__FILE__), __LINE__, funcName, message)
// GUESSED NAME
#define RwDebugSendMessage_L(type, funcName, message, line) \
    _rwDebugSendMessage(type, RWSTRING(__FILE__), line, funcName, message)
#else
#define RwDebugSetHandler(handler)
#define RwDebugSendMessage(type, funcName, message)
#define RwDebugSendMessage_L(type, funcName, message, line) // GUESSED NAME
#endif

#define GETCOORD(vect,y) (*(RwReal *)(((RwUInt8 *)(&((vect).x)))+(RwInt32)(y)))
#define SETCOORD(vect,y,value) (((*(RwReal *)(((RwUInt8 *)(&((vect).x)))+(RwInt32)(y))))=(value))
#define rwPI ((RwReal)(3.1415926535f))
#define rwPIOVER2 (rwPI / (RwReal)(2.0f))
#define RwInt32FromRealMacro(x) ((RwInt32)(x))
#define RWRGBALONG(r,g,b,a) ((RwUInt32) (((a) << 24) | ((r) << 16) | ((g) << 8) | (b)))

#if PS2
#define RwIm2DVertexSetIntRGBA(vert, red_, green_, blue_, alpha_) \
    MACRO_START                                                   \
    {                                                             \
        ((vert)->u.els.color.red = (RwReal)(red_));               \
        ((vert)->u.els.color.green = (RwReal)(green_));           \
        ((vert)->u.els.color.blue = (RwReal)(blue_));             \
        ((vert)->u.els.color.alpha = (RwReal)(alpha_));           \
    }                                                             \
    MACRO_STOP

#define RwIm2DVertexSetScreenX(vert, scrnx) ((vert)->u.els.scrVertex.x = (scrnx))
#define RwIm2DVertexSetScreenY(vert, scrny) ((vert)->u.els.scrVertex.y = (scrny))
#define RwIm2DVertexSetScreenZ(vert, scrnz) ((vert)->u.els.scrVertex.z = (scrnz))
#define RwIm2DVertexSetCameraZ(vert, camz) ((vert)->u.els.camVertex_z = (camz))
#define RwIm2DVertexSetRecipCameraZ(vert, recipz) ((vert)->u.els.recipZ = (recipz))
#define RwIm2DVertexSetU(vert, texU, recipz) ((vert)->u.els.u = (texU))
#define RwIm2DVertexSetV(vert, texV, recipz) ((vert)->u.els.v = (texV))
#elif GAMECUBE
#define RwIm2DVertexSetIntRGBA(vert, red, green, blue, alpha)  \
    MACRO_START                                                \
    {                                                          \
        ((vert)->r = (red));                                   \
        ((vert)->g = (green));                                 \
        ((vert)->b = (blue));                                  \
        ((vert)->a = (alpha));                                 \
    }                                                          \
    MACRO_STOP

#define RwIm2DVertexSetScreenX(vert, scrnx) ((vert)->x = (scrnx))
#define RwIm2DVertexSetScreenY(vert, scrny) ((vert)->y = (scrny))
#define RwIm2DVertexSetScreenZ(vert, scrnz) ((vert)->z = (scrnz))
#define RwIm2DVertexSetCameraZ(vert, camz)
#define RwIm2DVertexSetRecipCameraZ(vert, recipz)
#define RwIm2DVertexSetU(vert, texU, recipz) ((vert)->u = (texU))
#define RwIm2DVertexSetV(vert, texV, recipz) ((vert)->v = (texV))
#endif
#define RwRealMax2(a,b) ((RwReal)( ((a) >= (b)) ? (a) : (b)))
#define RwRealMin2(a,b) ((RwReal)( ((a) <= (b)) ? (a) : (b)))
#define RWSRCGLOBAL(variable) (((RwGlobals *)RwEngineInstance)->variable)
#define RwRenderStateGetMacro(_state, _value) (RWSRCGLOBAL(dOpenDevice).fpRenderStateGet(_state, _value))
#define RwRenderStateSetMacro(_state, _value) (RWSRCGLOBAL(dOpenDevice).fpRenderStateSet(_state, _value))

#define RwV2dAssignMacro(_target, _source) ( *(_target) = *(_source) )

#define RwV3dAddMacro(o, a, b)            \
    MACRO_START                           \
    {                                     \
        (o)->x = (((a)->x) + ( (b)->x));  \
        (o)->y = (((a)->y) + ( (b)->y));  \
        (o)->z = (((a)->z) + ( (b)->z));  \
    }                                     \
    MACRO_STOP

#define RwV3dCrossProductMacro(o, a, b)                                    \
    MACRO_START                                                            \
    {                                                                      \
        (o)->x = (( (((a)->y) * ( (b)->z))) - ( (((a)->z) * ( (b)->y))));  \
        (o)->y = (( (((a)->z) * ( (b)->x))) - ( (((a)->x) * ( (b)->z))));  \
        (o)->z = (( (((a)->x) * ( (b)->y))) - ( (((a)->y) * ( (b)->x))));  \
    }                                                                      \
    MACRO_STOP

#define RwV3dDotProductMacro(a, b) \
    ((((( (((a)->x) * ((b)->x))) + ( (((a)->y) * ((b)->y))))) + ( (((a)->z) * ((b)->z)))))

#define RwV3dNegateMacro(o, a)  \
    MACRO_START                 \
    {                           \
        (o)->x = -(a)->x;       \
        (o)->y = -(a)->y;       \
        (o)->z = -(a)->z;       \
    }                           \
    MACRO_STOP

#define RwV3dSubMacro(o, a, b)            \
    MACRO_START                           \
    {                                     \
        (o)->x = (((a)->x) - ( (b)->x));  \
        (o)->y = (((a)->y) - ( (b)->y));  \
        (o)->z = (((a)->z) - ( (b)->z));  \
    }                                     \
    MACRO_STOP

#define rwInvSqrtMacro(_recip, _input) ( *(_recip) = _rwInvSqrt(_input) )
#define rwSqrtMacro(_root, _input) ( *(_root) = _rwSqrt(_input) )
#define rwSqrt(_result, _x) rwSqrtMacro(_result, _x)
#define rwLIBRARYBASEVERSION 0x35000
#define rwLIBRARYCURRENTRWVERSION 3
#define rwLIBRARYCURRENTMAJORREVISION 7
#define rwLIBRARYCURRENTMINORREVISION 0
#define rwLIBRARYCURRENTBINARYREVISION 2

#define rwLIBRARYCURRENTVERSION \
    ((rwLIBRARYCURRENTRWVERSION << 16) | (rwLIBRARYCURRENTMAJORREVISION << 12) | (rwLIBRARYCURRENTMINORREVISION << 8) | (rwLIBRARYCURRENTBINARYREVISION))

#define RWBUILDNUMBER 10

#define rwCHUNKHEADERSIZE (sizeof(RwUInt32)*3)
#define RwStreamWriteChunkHeader(stream, type, size) \
    _rwStreamWriteVersionedChunkHeader(stream, type, size, rwLIBRARYCURRENTVERSION, RWBUILDNUMBER)

#define RwFreeListAlloc(_f, _h) RWSRCGLOBAL(memoryAlloc)((_f), (_h))
#define RwFreeListFree(_f, _p) RWSRCGLOBAL(memoryFree)(_f, _p)

#define rwMAXTEXTURECOORDS 8
#define rwSECTORATOMIC -1
#define rwSECTORBUILD -2

#define rwLinkListEmpty(list) (((list)->link.next) == (&(list)->link))
#define rwLLLinkAttached(linkvar) ((linkvar)->next)
#define rwLLLinkGetData(linkvar,type,entry) ((type *)(((RwUInt8 *)(linkvar))-offsetof(type,entry)))
#define rwLLLinkGetNext(linkvar) ((linkvar)->next)
#define rwLLLinkInitialize(linkvar) ( (linkvar)->prev = (RwLLLink *)NULL, (linkvar)->next = (RwLLLink *)NULL )

#define rwLinkListAddLLLink(list, linkvar) \
    ( (linkvar)->next = (list)->link.next, (linkvar)->prev = (&(list)->link), ((list)->link.next)->prev = (linkvar), (list)->link.next = (linkvar) )

#define rwLinkListGetFirstLLLink(list) ((list)->link.next)
#define rwLinkListGetLastLLLink(list) ((list)->link.prev)
#define rwLinkListGetTerminator(list) (&((list)->link))

#define rwLinkListInitialize(list) \
    ( (list)->link.next = ((RwLLLink *)(list)), (list)->link.prev = ((RwLLLink *)(list)) )

#define rwLinkListRemoveLLLink(linkvar) \
    ( ((linkvar)->prev)->next = (linkvar)->next, ((linkvar)->next)->prev = (linkvar)->prev )

#define rwSingleListInitialize(list) (list)->link.next= NULL;

#define rwSingleListAddSLLink(list,linkvar) \
    ( (linkvar)->next = (list)->link.next, (list)->link.next = (linkvar) )

#define rwSingleListGetFirstSLLink(list) ((list)->link.next)
#define rwSingleListGetTerminator(list) (NULL)

#define rwsprintf RWSRCGLOBAL(stringFuncs).vecSprintf
#define rwstrcmp RWSRCGLOBAL(stringFuncs).vecStrcmp
#define rwstrcpy RWSRCGLOBAL(stringFuncs).vecStrcpy
#define rwstricmp RWSRCGLOBAL(stringFuncs).vecStricmp
#define rwstrlen RWSRCGLOBAL(stringFuncs).vecStrlen

// GUESSED NAME
#define rwstrdup_L(_result, _string, _line)                                                                                    \
    MACRO_START                                                                                                                \
    {                                                                                                                          \
        _result = ((RwChar*)NULL);                                                                                             \
        if (((RwChar*)NULL) != (_string))                                                                                      \
        {                                                                                                                      \
            _result = (RwChar*)RwMalloc_L((rwstrlen(_string) + 1) * sizeof(RwChar), rwID_STRING | rwMEMHINTDUR_EVENT, _line);  \
            if (((RwChar*)NULL) != (_result))                                                                                  \
            {                                                                                                                  \
                rwstrcpy(_result, _string);                                                                                    \
            }                                                                                                                  \
        }                                                                                                                      \
    }                                                                                                                          \
    MACRO_STOP

#define rwstrdup(_result, _string) rwstrdup_L(_result, _string, __LINE__)

#define RwObjectGetType(o) (((const RwObject *)(o))->type)
#define RwIm2DGetFarScreenZMacro() (RWSRCGLOBAL(dOpenDevice).zBufferFar)
#define RwIm2DGetNearScreenZMacro() (RWSRCGLOBAL(dOpenDevice).zBufferNear)

#define RwIm2DRenderIndexedPrimitiveMacro(_primType, _vertices, _numVertices, _indices, _numIndices) \
    (RWSRCGLOBAL(dOpenDevice).fpIm2DRenderIndexedPrimitive(_primType, _vertices, _numVertices, _indices, _numIndices))

#define RwIm2DRenderPrimitiveMacro(_primType, _vertices, _numVertices) \
    (RWSRCGLOBAL(dOpenDevice).fpIm2DRenderPrimitive(_primType, _vertices, _numVertices))

#define RwMatrixCopyMacro(_target, _source) ( *(_target) = *(_source) )
#define rwMatrixSetFlags(m, flagsbit) ((m)->flags = (flagsbit))
#define rwMatrixGetFlags(m) ((m)->flags)

#define RwMatrixSetIdentityMacro(m)                                                                         \
    MACRO_START                                                                                             \
    {                                                                                                       \
        (m)->right.x = (m)->up.y = (m)->at.z = (RwReal)((1.0));                                             \
        (m)->right.y = (m)->right.z = (m)->up.x = (RwReal)((0.0));                                          \
        (m)->up.z = (m)->at.x = (m)->at.y = (RwReal)((0.0));                                                \
        (m)->pos.x = (m)->pos.y = (m)->pos.z = (RwReal)((0.0));                                             \
        rwMatrixSetFlags((m), rwMatrixGetFlags(m) | (rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL));  \
    }                                                                                                       \
    MACRO_STOP

#define RwV3dAssignMacro(_target, _source) ( *(_target) = *(_source) )

#define RwV3dScaleMacro(o, a, s)       \
    MACRO_START                        \
    {                                  \
        (o)->x = (((a)->x) * ( (s)));  \
        (o)->y = (((a)->y) * ( (s)));  \
        (o)->z = (((a)->z) * ( (s)));  \
    }                                  \
    MACRO_STOP

#define RWASSERTISTYPE(_f, _t) RWASSERT((((const RwObject *)(_f))->type)==(_t))
#define RWASSERTISTYPE_L(_line, _f, _t) RWASSERT_L(_line, (((const RwObject *)(_f))->type)==(_t)) // GUESSED NAME
#define RWPLUGINOFFSET(_type, _base, _offset) ((_type *)((RwUInt8 *)(_base) + (_offset)))
#define rwObjectGetSubType(o) (((const RwObject *)(o))->subType)
#define rwObjectGetFlags(o) (((const RwObject *)(o))->flags)
#define rwObjectGetParent(object) (((const RwObject *)(object))->parent)
#define rwObjectSetFlags(o, f) (((RwObject *)(o))->flags) = (RwUInt8)(f)
#define rwObjectSetParent(c,p) (((RwObject *)(c))->parent) = (void *)(p)
#define rwObjectGetPrivateFlags(c) (((const RwObject *)(c))->privateFlags)
#define rwObjectSetPrivateFlags(c,f) (((RwObject *)(c))->privateFlags) = (RwUInt8)(f)
#define rwObjectTestPrivateFlags(c,flag) ((((const RwObject *)(c))->privateFlags) & (RwUInt8)(flag))
#define rwObjectTestFlags(o, f) ((((const RwObject *)(o))->flags) & (RwUInt8)(f))

#define rwObjectInitialize(o, t, s)                 \
    MACRO_START                                     \
    {                                               \
        ((RwObject *)(o))->type = (RwUInt8)(t);     \
        ((RwObject *)(o))->subType = (RwUInt8)(s);  \
        ((RwObject *)(o))->flags = 0;               \
        ((RwObject *)(o))->privateFlags = 0;        \
        ((RwObject *)(o))->parent = NULL;           \
    }                                               \
    MACRO_STOP

#define RwRGBAAssign(_target, _source) ( *(_target) = *(_source) )
#define RwSphereAssign(_target, _source) ( *(_target) = *(_source) )
#define _RW_S2 ( (float) 8.3333337680e-03 )
#define _RW_S3 ( (float)-1.9841270114e-04 )
#define _RW_S4 ( (float) 2.7557314297e-06 )
#define _RW_S5 ( (float)-2.5050759689e-08 )
#define _RW_S6 ( (float) 1.5896910177e-10 )
#define _RW_S1 ( (float)-1.6666667163e-01 )

#define RwSinMinusPiToPiMacro(result, x)                                                       \
    do                                                                                         \
    {                                                                                          \
        const float z = x * x;                                                                 \
        const float v = z * x;                                                                 \
        const float r = ( _RW_S2 + z * (_RW_S3 + z * (_RW_S4 + z * (_RW_S5 + z * _RW_S6))) );  \
        result = x + v * (_RW_S1 + z * r);                                                     \
    }                                                                                          \
    while(0)

#define _RW_one ( (float) 1.0000000000e+00 )
#define _RW_pS0 ( (float) 1.6666667163e-01 )
#define _RW_pS1 ( (float)-3.2556581497e-01 )
#define _RW_pS2 ( (float) 2.0121252537e-01 )
#define _RW_pS3 ( (float)-4.0055535734e-02 )
#define _RW_pS4 ( (float) 7.9153501429e-04 )
#define _RW_pS5 ( (float) 3.4793309169e-05 )
#define _RW_pi ( (float) 3.1415925026e+00 )
#define _RW_pio2_hi ( (float) 1.5707962513e+00 )
#define _RW_pio2_lo ( (float) 7.5497894159e-08 )
#define _RW_qS1 ( (float)-2.4033949375e+00 )
#define _RW_qS2 ( (float) 2.0209457874e+00 )
#define _RW_qS3 ( (float)-6.8828397989e-01 )
#define _RW_qS4 ( (float) 7.7038154006e-02 )

#define _RW_GET_FLOAT_WORD(i,d)      \
    do                               \
    {                                \
        _rwIEEEFloatShapeType gf_u;  \
        gf_u.value = (d);            \
        (i) = gf_u.word;             \
    }                                \
    while (0)

#define _RW_SET_FLOAT_WORD(d,i)      \
    do                               \
    {                                \
        _rwIEEEFloatShapeType sf_u;  \
        sf_u.word = (i);             \
        (d) = sf_u.value;            \
    }                                \
    while (0)

#define RwIEEEACosfMacro(result, x)                                                                               \
    do                                                                                                            \
    {                                                                                                             \
        float z, p, q, r, w, s, c, df;                                                                            \
        int hx, ix;                                                                                               \
                                                                                                                  \
        _RW_GET_FLOAT_WORD(hx, x);                                                                                \
        ix = hx & 0x7fffffff;                                                                                     \
        if (ix >= 0x3f800000)                                                                                     \
        {                                                                                                         \
            if (hx > 0)                                                                                           \
            {                                                                                                     \
                result = (0.0);                                                                                   \
            }                                                                                                     \
            else                                                                                                  \
            {                                                                                                     \
                result = (_RW_pi + (float) 2.0 * _RW_pio2_lo);                                                    \
            }                                                                                                     \
        }                                                                                                         \
        else if (ix < 0x3f000000)                                                                                 \
        {                                                                                                         \
            if (ix <= 0x23000000)                                                                                 \
            {                                                                                                     \
                result = (_RW_pio2_hi + _RW_pio2_lo);                                                             \
            }                                                                                                     \
            else                                                                                                  \
            {                                                                                                     \
                z = x * x;                                                                                        \
                p = z * (_RW_pS0 + z * (_RW_pS1 + z * (_RW_pS2 + z * (_RW_pS3 + z * (_RW_pS4 + z * _RW_pS5)))));  \
                q = _RW_one + z * (_RW_qS1 + z * (_RW_qS2 + z * (_RW_qS3 + z * _RW_qS4)));                        \
                r = p / q;                                                                                        \
                result = (_RW_pio2_hi - (x - (_RW_pio2_lo - x * r)));                                             \
            }                                                                                                     \
        }                                                                                                         \
        else if (hx < 0)                                                                                          \
        {                                                                                                         \
            z = (_RW_one + x) * (float) 0.5;                                                                      \
            p = z * (_RW_pS0 + z * (_RW_pS1 + z * (_RW_pS2 + z * (_RW_pS3 + z * (_RW_pS4 + z * _RW_pS5)))));      \
            q = _RW_one + z * (_RW_qS1 + z * (_RW_qS2 + z * (_RW_qS3 + z * _RW_qS4)));                            \
            rwSqrtMacro(&s, z);                                                                                   \
            r = p / q;                                                                                            \
            w = r * s - _RW_pio2_lo;                                                                              \
            result = (_RW_pi - (float) 2.0 * (s + w));                                                            \
        }                                                                                                         \
        else                                                                                                      \
        {                                                                                                         \
            int idf;                                                                                              \
                                                                                                                  \
            z = (_RW_one - x) * (float) 0.5;                                                                      \
            rwSqrtMacro(&s, z);                                                                                   \
            df = s;                                                                                               \
            _RW_GET_FLOAT_WORD(idf, df);                                                                          \
            _RW_SET_FLOAT_WORD(df, idf & 0xfffff000);                                                             \
            c = (z - df * df) / (s + df);                                                                         \
            p = z * (_RW_pS0 + z * (_RW_pS1 + z * (_RW_pS2 + z * (_RW_pS3 + z * (_RW_pS4 + z * _RW_pS5)))));      \
            q = _RW_one + z * (_RW_qS1 + z * (_RW_qS2 + z * (_RW_qS3 + z * _RW_qS4)));                            \
            r = p / q;                                                                                            \
            w = r * s + c;                                                                                        \
            result = ((float) 2.0 * (df + w));                                                                    \
        }                                                                                                         \
    }                                                                                                             \
    while (0)

#ifdef RW_USE_SPF
#define RwATan2(_x, _y) atan2f(_x, _y)
#define RwCos(_x) cosf(_x)
#define RwExp(_x) expf(_x)
#define RwLog(_x) logf(_x)
#define RwSin(_x) sinf(_x)
#else
#define RwATan2(_x, _y) atan2(_x, _y)
#define RwCos(_x) cos(_x)
#define RwExp(_x) exp(_x)
#define RwLog(_x) log(_x)
#define RwSin(_x) sin(_x)
#endif

#define RwV3dIncrementScaledMacro(o, a, s)  \
    MACRO_START                             \
    {                                       \
        (o)->x += (((a)->x) * ( (s)));      \
        (o)->y += (((a)->y) * ( (s)));      \
        (o)->z += (((a)->z) * ( (s)));      \
    }                                       \
    MACRO_STOP

#ifdef __cplusplus
extern "C" {
#endif

#if PS2
#define RWGLOBALSIZE (16 * 1024)
extern RwUInt32 ourGlobals[RWGLOBALSIZE / sizeof(RwUInt32)];
#define RwEngineInstance ourGlobals
#else
extern void* RwEngineInstance;
#endif
#ifdef RWDEBUG
extern const RwChar* _rwMemoryLastAllocFile;
extern RwUInt32 _rwMemoryLastAllocLine;
RwDebugHandler RwDebugSetHandler(RwDebugHandler handler);
void _rwDebugSendMessage(RwDebugType type, const RwChar* fileName, const RwInt32 line, const RwChar* funcName, const RwChar* message);
RwChar* _rwdberrcommon(RwInt32 code, ...);
RwChar* _rwdbsprintf(const RwChar* format, ...);
#endif

RwBool RwEngineClose(void);
RwInt32 RwEngineGetCurrentVideoMode(void);
RwBool RwEngineGetMatrixTolerances(RwMatrixTolerance* const tolerance);
RwVideoMode* RwEngineGetVideoModeInfo(RwVideoMode* modeinfo, RwInt32 modeIndex);
RwBool RwEngineInit(const RwMemoryFunctions* memFuncs, RwUInt32 initFlags, RwUInt32 resArenaSize);
RwBool RwEngineOpen(RwEngineOpenParams* initParams);
RwInt32 RwEngineRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor initCB, RwPluginObjectDestructor termCB);
RwBool RwEngineStart(void);
RwBool RwEngineStop(void);
RwBool RwEngineTerm(void);
RwError* RwErrorGet(RwError* code);
RwError* RwErrorSet(RwError* code);
RwFreeList* RwFreeListCreateAndPreallocateSpace(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment, RwInt32 numBlocksToPreallocate, RwFreeList* inPlaceSpaceForFreeListStruct, RwUInt32 hint);
RwBool RwFreeListDestroy(RwFreeList* freeList);
RwFreeList* RwFreeListForAllUsed(RwFreeList* freeList, RwFreeListCallBack fpCallBack, void* pData);
RwMatrix* RwMatrixCreate(void);
RwBool RwMatrixDestroy(RwMatrix* mpMat);
RwMatrix* RwMatrixInvert(RwMatrix* dst, const RwMatrix* src);
RwMatrix* RwMatrixMultiply(RwMatrix* dst, const RwMatrix* src1, const RwMatrix* src2);
RwMatrix* RwMatrixOptimize(RwMatrix* matrix, const RwMatrixTolerance* tolerance);
RwMatrix* RwMatrixOrthoNormalize(RwMatrix* dst, const RwMatrix* src);
const RwMatrix* RwMatrixQueryRotate(const RwMatrix* matrix, RwV3d* unitAxis, RwReal* angle, RwV3d* center);
RwMatrix* RwMatrixRotate(RwMatrix* matrix, const RwV3d* axis, RwReal angle, RwOpCombineType combineOp);
RwMatrix* RwMatrixScale(RwMatrix* matrix, const RwV3d* scale, RwOpCombineType combineOp);
RwMatrix* RwMatrixTransform(RwMatrix* matrix, const RwMatrix* transform, RwOpCombineType combineOp);
RwMatrix* RwMatrixTranslate(RwMatrix* matrix, const RwV3d* translation, RwOpCombineType combineOp);
RwMatrix* RwMatrixUpdate(RwMatrix* matrix);
void* RwMemLittleEndian32(void* mem, RwUInt32 size);
void* RwMemNative32(void* mem, RwUInt32 size);
RwResEntry* RwResourcesAllocateResEntry(void* owner, RwResEntry** ownerRef, RwInt32 size, RwResEntryDestroyNotify destroyNotify);
RwBool RwResourcesFreeResEntry(RwResEntry* entry);
RwInt32 RwResourcesGetArenaSize(void);
RwBool RwResourcesSetArenaSize(RwUInt32 size);
RwBool RwStreamClose(RwStream* stream, void* pData);
RwBool RwStreamFindChunk(RwStream* stream, RwUInt32 type, RwUInt32* lengthOut, RwUInt32* versionOut);
RwStream* RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, const void* pData);
RwUInt32 RwStreamRead(RwStream* stream, void* buffer, RwUInt32 length);
RwStream* RwStreamReadChunkHeaderInfo(RwStream* stream, RwChunkHeaderInfo* chunkHeaderInfo);
RwStream* RwStreamReadInt16(RwStream* stream, RwInt16* ints, RwUInt32 numBytes);
RwStream* RwStreamReadInt32(RwStream* stream, RwInt32* ints, RwUInt32 numBytes);
RwStream* RwStreamReadReal(RwStream* stream, RwReal* reals, RwUInt32 numBytes);
RwStream* RwStreamSkip(RwStream* stream, RwUInt32 offset);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer, RwUInt32 length);
RwStream* RwStreamWriteInt32(RwStream* stream, const RwInt32* ints, RwUInt32 numBytes);
RwStream* RwStreamWriteReal(RwStream* stream, const RwReal* reals, RwUInt32 numBytes);
RwReal RwV3dLength(const RwV3d* in);
RwReal RwV3dNormalize(RwV3d* out, const RwV3d* in);
RwV3d* RwV3dTransformPoint(RwV3d* pointOut, const RwV3d* pointIn, const RwMatrix* matrix);
RwV3d* RwV3dTransformPoints(RwV3d* pointsOut, const RwV3d* pointsIn, RwInt32 numPoints, const RwMatrix* matrix);
RwReal _rwInvSqrt(const RwReal num);
RwReal _rwMatrixDeterminant(const RwMatrix* matrix);
RwReal _rwMatrixNormalError(const RwMatrix* matrix);
RwReal _rwMatrixOrthogonalError(const RwMatrix* matrix);
RwInt32 _rwPluginRegistryAddPlgnStrmRightsCB(RwPluginRegistry* reg, RwUInt32 pluginID, RwPluginDataChunkRightsCallBack rightsCB);
RwInt32 _rwPluginRegistryAddPlgnStrmlwysCB(RwPluginRegistry* reg, RwUInt32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB);
RwInt32 _rwPluginRegistryAddPlugin(RwPluginRegistry* reg, RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB, RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32 _rwPluginRegistryAddPluginStream(RwPluginRegistry* reg, RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB, RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB);
const RwPluginRegistry* _rwPluginRegistryDeInitObject(const RwPluginRegistry* reg, void* object);
RwInt32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry* reg, RwUInt32 pluginID);
RwInt32 _rwPluginRegistryGetSize(const RwPluginRegistry* reg, const void* object);
const RwPluginRegistry* _rwPluginRegistryInitObject(const RwPluginRegistry* reg, void* object);
const RwPluginRegistry* _rwPluginRegistryInvokeRights(const RwPluginRegistry* reg, RwUInt32 id, void* obj, RwUInt32 extraData);
const RwPluginRegistry* _rwPluginRegistryReadDataChunks(const RwPluginRegistry* reg, RwStream* stream, void* object);
RwBool _rwPluginRegistryValidateObject(const RwPluginRegistry* reg, const void* object);
const RwPluginRegistry* _rwPluginRegistryWriteDataChunks(const RwPluginRegistry* reg, RwStream* stream, const void* object);
RwReal _rwSqrt(const RwReal num);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream, RwInt32 type, RwInt32 size, RwUInt32 version, RwUInt32 buildNum);
RwInt32 _rwerror(RwInt32 code, ...);

#if (defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
RwReal RwIm2DGetFarScreenZ(void);
RwReal RwIm2DGetNearScreenZ(void);
RwBool RwIm2DRenderIndexedPrimitive(RwPrimitiveType primType, RwIm2DVertex* vertices, RwInt32 numVertices, RwImVertexIndex* indices, RwInt32 numIndices);
RwBool RwIm2DRenderPrimitive(RwPrimitiveType primType, RwIm2DVertex* vertices, RwInt32 numVertices);
void RwMatrixCopy(RwMatrix* dst, const RwMatrix* src);
RwV3d* RwMatrixGetAt(RwMatrix* matrix);
RwV3d* RwMatrixGetPos(RwMatrix* matrix);
RwV3d* RwMatrixGetRight(RwMatrix* matrix);
RwV3d* RwMatrixGetUp(RwMatrix* matrix);
void RwMatrixSetIdentity(RwMatrix* matrix);
RwBool RwRenderStateGet(RwRenderState state, void* value);
RwBool RwRenderStateSet(RwRenderState state, void* value);
void RwV2dAssign(RwV2d* out, const RwV2d* ina);
void RwV3dAdd(RwV3d* out, const RwV3d* ina, const RwV3d* inb);
void RwV3dAssign(RwV3d* target, const RwV3d* source);
void RwV3dCrossProduct(RwV3d* out, const RwV3d* ina, const RwV3d* inb);
RwReal RwV3dDotProduct(const RwV3d* ina, const RwV3d* inb);
void RwV3dIncrementScaled(RwV3d* out, const RwV3d* in, RwReal scalar);
void RwV3dNegate(RwV3d* out, const RwV3d* in);
void RwV3dScale(RwV3d* out, const RwV3d* in, RwReal scalar);
void RwV3dSub(RwV3d* out, const RwV3d* ina, const RwV3d* inb);
#endif

#ifdef __cplusplus
}
#endif

#if !(defined(RWDEBUG) || defined(RWSUPPRESSINLINE))
#define RwIm2DGetFarScreenZ() RwIm2DGetFarScreenZMacro()
#define RwIm2DGetNearScreenZ() RwIm2DGetNearScreenZMacro()

#define RwIm2DRenderIndexedPrimitive(_primType, _vertices, _numVertices, _indices, _numIndices) \
    RwIm2DRenderIndexedPrimitiveMacro(_primType, _vertices, _numVertices, _indices, _numIndices)

#define RwIm2DRenderPrimitive(_primType, _vertices, _numVertices) \
    RwIm2DRenderPrimitiveMacro(_primType, _vertices, _numVertices)

#define RwMatrixCopy(dst, src) RwMatrixCopyMacro(dst, src)
#define RwMatrixGetAt(m) (&(m)->at)
#define RwMatrixGetRight(m) (&(m)->right)
#define RwMatrixGetUp(m) (&(m)->up)
#define RwMatrixGetPos(m) (&(m)->pos)
#define RwMatrixSetIdentity(m) RwMatrixSetIdentityMacro(m)
#define RwRenderStateGet(_state, _value) RwRenderStateGetMacro(_state, _value)
#define RwRenderStateSet(_state, _value) RwRenderStateSetMacro(_state, _value)
#define RwV2dAssign(o, a) RwV2dAssignMacro(o, a)
#define RwV3dAdd(o, a, b) RwV3dAddMacro(o, a, b)
#define RwV3dAssign(o, a) RwV3dAssignMacro(o, a)
#define RwV3dCrossProduct(o, a, b) RwV3dCrossProductMacro(o, a, b)
#define RwV3dDotProduct(a, b) RwV3dDotProductMacro(a, b)
#define RwV3dIncrementScaled(o, a, s) RwV3dIncrementScaledMacro(o, a, s)
#define RwV3dNegate(o, a) RwV3dNegateMacro(o, a)
#define RwV3dScale(o, a, s) RwV3dScaleMacro(o, a, s)
#define RwV3dSub(o, a, b) RwV3dSubMacro(o, a, b)
#endif

#endif
