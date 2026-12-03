#pragma once

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <spdpvector.hpp>

typedef struct tagSP_DPMetaInfo SP_DPMetaInfo_t;

enum {
	eTypeSP_DPChar = 301,
	eTypeSP_DPInt16,
	eTypeSP_DPUInt16,
	eTypeSP_DPInt32,
	eTypeSP_DPUInt32,
	eTypeSP_DPInt64,
	eTypeSP_DPUInt64,
	eTypeSP_DPFloat,
	eTypeSP_DPDouble,
	eTypeSP_DPString,
	eTypeSP_DPStringList,
	eTypeSP_DPBuffer,
	eTypeSP_DPInt32List,
	eTypeSP_DPUInt32List,
	eTypeSP_DPInt64List,
	eTypeSP_DPUInt64List,
	eTypeSP_DPRpcError,
	eTypeXYZPhoneNumber = 501,
	eTypeXYZEmail,
	eTypeXYZContact,
	eTypeXYZDynamic = 600,
	eTypeXYZTypes = 700,
	eTypeXYZMatrix = 800,
	eTypeXYZEmpty = 900,
	eTypeXYZNested,
	eTypeXYZNode,
	eTypeXYZContainer
};

typedef struct tagSP_DPChar { char mValue; } SP_DPChar_t;
typedef struct tagSP_DPInt16 { int16_t mValue; } SP_DPInt16_t;
typedef struct tagSP_DPUInt16 { uint16_t mValue; } SP_DPUInt16_t;
typedef struct tagSP_DPInt32 { int32_t mValue; } SP_DPInt32_t;
typedef struct tagSP_DPUInt32 { uint32_t mValue; } SP_DPUInt32_t;
typedef struct tagSP_DPInt64 { int64_t mValue; } SP_DPInt64_t;
typedef struct tagSP_DPUInt64 { uint64_t mValue; } SP_DPUInt64_t;
typedef struct tagSP_DPFloat { float mValue; } SP_DPFloat_t;
typedef struct tagSP_DPDouble { double mValue; } SP_DPDouble_t;
typedef struct tagSP_DPString { char * mString; } SP_DPString_t;
typedef struct tagSP_DPStringList {
	SP_DPString_t * mList;
	int32_t mCount;
} SP_DPStringList_t;
typedef struct tagSP_DPBuffer {
	char * mBuffer;
	int32_t mSize;
} SP_DPBuffer_t;
typedef struct tagSP_DPInt32List {
	int32_t * mList;
	int32_t mCount;
} SP_DPInt32List_t;
typedef struct tagSP_DPUInt32List {
	uint32_t * mList;
	int32_t mCount;
} SP_DPUInt32List_t;
typedef struct tagSP_DPInt64List {
	int64_t * mList;
	int32_t mCount;
} SP_DPInt64List_t;
typedef struct tagSP_DPUInt64List {
	uint64_t * mList;
	int32_t mCount;
} SP_DPUInt64List_t;
typedef struct tagSP_DPRpcError {
	int32_t mCode;
	char * mMessage;
} SP_DPRpcError_t;

class SP_DPAlloc {
public:
	SP_DPAlloc( SP_DPMetaInfo_t * metaInfo ) : mMetaInfo( metaInfo ) {}
	int free( void * structure, int size, int type );
	int deepCopy( const void * src, int srcSize, int type, void * dest, int destSize );
private:
	SP_DPMetaInfo_t * mMetaInfo;
};

#include "spdpbuiltinclass.hpp"
