#pragma once

#include "spdatapickle/spdplib.hpp"

typedef struct tagXYZTypes {
	char mChar;
	int16_t mInt16;
	uint16_t mUInt16;
	int32_t mInt32;
	uint32_t mUInt32;
	int64_t mInt64;
	uint64_t mUInt64;
	float mFloat;
	double mDouble;
	char mFixedChar[3];
	int16_t mFixedInt16[2];
	uint16_t mFixedUInt16[2];
	int32_t mFixedInt32[2];
	uint32_t mFixedUInt32[2];
	int64_t mFixedInt64[2];
	uint64_t mFixedUInt64[2];
	float mFixedFloat[2];
	double mFixedDouble[2];
	int32_t mImpl;
} XYZTypes_t;

extern SP_DPMetaInfo_t * gXYZTypesMetaInfo;

class XYZTypesPickle {
public:
	static int freeFields( XYZTypes_t & structure );
	static int deepCopy( const XYZTypes_t * src, XYZTypes_t * dest );
};
