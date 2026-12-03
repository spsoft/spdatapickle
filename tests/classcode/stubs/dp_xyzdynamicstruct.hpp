#pragma once

#include "spdatapickle/spdplib.hpp"

typedef struct tagXYZDynamic {
	char * mBlob;
	int32_t mBlobSize;
	int32_t * mNumbers;
	int32_t mNumberCount;
	int32_t * mSingle;
	char mFixed[4];
	SP_DPBuffer_t mBuffers[2];
} XYZDynamic_t;

extern SP_DPMetaInfo_t * gXYZDynamicMetaInfo;

class XYZDynamicPickle {
public:
	static int freeFields( XYZDynamic_t & structure );
	static int deepCopy( const XYZDynamic_t * src, XYZDynamic_t * dest );
};
