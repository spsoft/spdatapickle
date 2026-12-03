#pragma once

#include "spdatapickle/spdplib.hpp"

#define XYZ_MATRIX_POINTER_FIELDS( type, suffix ) \
	type * mSingle##suffix; \
	type * m##suffix##List; \
	int32_t m##suffix##List##Count;

typedef struct tagXYZMatrix {
	char * mText;
	char * mBlob;
	int32_t mBlobCount;
	XYZ_MATRIX_POINTER_FIELDS( int16_t, Int16 )
	XYZ_MATRIX_POINTER_FIELDS( uint16_t, UInt16 )
	XYZ_MATRIX_POINTER_FIELDS( int32_t, Int32 )
	XYZ_MATRIX_POINTER_FIELDS( uint32_t, UInt32 )
	XYZ_MATRIX_POINTER_FIELDS( int64_t, Int64 )
	XYZ_MATRIX_POINTER_FIELDS( uint64_t, UInt64 )
	XYZ_MATRIX_POINTER_FIELDS( float, Float )
	XYZ_MATRIX_POINTER_FIELDS( double, Double )
} XYZMatrix_t;

extern SP_DPMetaInfo_t * gXYZMatrixMetaInfo;

class XYZMatrixPickle {
public:
	static int freeFields( XYZMatrix_t & structure );
	static int deepCopy( const XYZMatrix_t * src, XYZMatrix_t * dest );
};
