#pragma once

#include "spdatapickle/spdplib.hpp"

typedef struct tagXYZPhoneNumber {
	char mType[10];
	int32_t mPrimary;
	char * mContent;
} XYZPhoneNumber_t;

typedef struct tagXYZEmail {
	char mType[10];
	char * mAddress;
	char * mNickname;
} XYZEmail_t;

typedef struct tagXYZContact {
	char * mName;
	SP_DPBuffer_t mImage;
	XYZEmail_t * mEmailList;
	int32_t mEmailCount;
	int32_t mPhoneCount;
	XYZPhoneNumber_t * mPhoneList;
	SP_DPInt32List_t mLuckNumber;
} XYZContact_t;

extern SP_DPMetaInfo_t * gXYZAddrbookMetaInfo;

class XYZAddrbookPickle {
public:
	static int freeFields( XYZPhoneNumber_t & structure );
	static int freeFields( XYZEmail_t & structure );
	static int freeFields( XYZContact_t & structure );
	static int deepCopy( const XYZPhoneNumber_t * src, XYZPhoneNumber_t * dest );
	static int deepCopy( const XYZEmail_t * src, XYZEmail_t * dest );
	static int deepCopy( const XYZContact_t * src, XYZContact_t * dest );
};
