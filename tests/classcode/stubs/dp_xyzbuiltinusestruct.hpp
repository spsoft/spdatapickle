#pragma once

#include "spdatapickle/spdplib.hpp"

typedef struct tagXYZEmpty {
	int mUnused;
} XYZEmpty_t;

typedef struct tagXYZNested {
	int32_t mValue;
} XYZNested_t;

typedef struct tagXYZNode XYZNode_t;
struct tagXYZNode {
	XYZNode_t * mChildren;
	int32_t mChildCount;
};

typedef struct tagXYZContainer {
	SP_DPBuffer_t * mBuffers;
	int32_t mBufferCount;
	SP_DPInt32List_t * mLists;
	int32_t mListCount;
	XYZNested_t mSingle;
	XYZNested_t mFixed[2];
	XYZNested_t * mItems;
	int32_t mItemCount;
	XYZNested_t * mDetached;
	SP_DPRpcError_t mError;
} XYZContainer_t;

extern SP_DPMetaInfo_t * gXYZBuiltinuseMetaInfo;

class XYZBuiltinusePickle {
public:
	static int freeFields( XYZEmpty_t & structure );
	static int freeFields( XYZNested_t & structure );
	static int freeFields( XYZNode_t & structure );
	static int freeFields( XYZContainer_t & structure );
	static int deepCopy( const XYZEmpty_t * src, XYZEmpty_t * dest );
	static int deepCopy( const XYZNested_t * src, XYZNested_t * dest );
	static int deepCopy( const XYZNode_t * src, XYZNode_t * dest );
	static int deepCopy( const XYZContainer_t * src, XYZContainer_t * dest );
};
