#include "dp_xyzaddrbookstruct.hpp"
#include "dp_xyzdynamicstruct.hpp"
#include "dp_xyztypesstruct.hpp"

SP_DPMetaInfo_t * gXYZAddrbookMetaInfo = NULL;
SP_DPMetaInfo_t * gXYZDynamicMetaInfo = NULL;
SP_DPMetaInfo_t * gXYZTypesMetaInfo = NULL;

static void freeBuffer( SP_DPBuffer_t & value )
{
	free( value.mBuffer );
	memset( &value, 0, sizeof( value ) );
}

static int copyBuffer( const SP_DPBuffer_t * src, SP_DPBuffer_t * dest )
{
	memset( dest, 0, sizeof( *dest ) );
	if( NULL != src->mBuffer && src->mSize > 0 ) {
		dest->mBuffer = (char *)malloc( (size_t)src->mSize );
		if( NULL == dest->mBuffer ) return -1;
		memcpy( dest->mBuffer, src->mBuffer, (size_t)src->mSize );
		dest->mSize = src->mSize;
	}
	return 0;
}

static void freeInt32List( SP_DPInt32List_t & value )
{
	free( value.mList );
	memset( &value, 0, sizeof( value ) );
}

static int copyInt32List( const SP_DPInt32List_t * src, SP_DPInt32List_t * dest )
{
	memset( dest, 0, sizeof( *dest ) );
	if( NULL != src->mList && src->mCount > 0 ) {
		dest->mList = (int32_t *)calloc( (size_t)src->mCount, sizeof( int32_t ) );
		if( NULL == dest->mList ) return -1;
		memcpy( dest->mList, src->mList, sizeof( int32_t ) * (size_t)src->mCount );
		dest->mCount = src->mCount;
	}
	return 0;
}

static void freePhone( XYZPhoneNumber_t & value )
{
	free( value.mContent );
	memset( &value, 0, sizeof( value ) );
}

static int copyPhone( const XYZPhoneNumber_t * src, XYZPhoneNumber_t * dest )
{
	memset( dest, 0, sizeof( *dest ) );
	memcpy( dest->mType, src->mType, sizeof( dest->mType ) );
	dest->mPrimary = src->mPrimary;
	if( NULL != src->mContent ) {
		dest->mContent = strdup( src->mContent );
		if( NULL == dest->mContent ) return -1;
	}
	return 0;
}

static void freeEmail( XYZEmail_t & value )
{
	free( value.mAddress );
	free( value.mNickname );
	memset( &value, 0, sizeof( value ) );
}

static int copyEmail( const XYZEmail_t * src, XYZEmail_t * dest )
{
	memset( dest, 0, sizeof( *dest ) );
	memcpy( dest->mType, src->mType, sizeof( dest->mType ) );
	if( NULL != src->mAddress ) {
		dest->mAddress = strdup( src->mAddress );
		if( NULL == dest->mAddress ) return -1;
	}
	if( NULL != src->mNickname ) {
		dest->mNickname = strdup( src->mNickname );
		if( NULL == dest->mNickname ) return -1;
	}
	return 0;
}

static void freeContact( XYZContact_t & value )
{
	free( value.mName );
	freeBuffer( value.mImage );
	if( NULL != value.mEmailList ) {
		for( int i = 0; i < value.mEmailCount; i++ ) freeEmail( value.mEmailList[i] );
		free( value.mEmailList );
	}
	if( NULL != value.mPhoneList ) {
		for( int i = 0; i < value.mPhoneCount; i++ ) freePhone( value.mPhoneList[i] );
		free( value.mPhoneList );
	}
	freeInt32List( value.mLuckNumber );
	memset( &value, 0, sizeof( value ) );
}

static int copyContact( const XYZContact_t * src, XYZContact_t * dest )
{
	memset( dest, 0, sizeof( *dest ) );
	if( NULL != src->mName ) {
		dest->mName = strdup( src->mName );
		if( NULL == dest->mName ) return -1;
	}
	if( 0 != copyBuffer( &src->mImage, &dest->mImage ) ) return -1;

	if( NULL != src->mEmailList && src->mEmailCount > 0 ) {
		dest->mEmailList = (XYZEmail_t *)calloc( (size_t)src->mEmailCount, sizeof( XYZEmail_t ) );
		if( NULL == dest->mEmailList ) return -1;
		dest->mEmailCount = src->mEmailCount;
		for( int i = 0; i < src->mEmailCount; i++ ) {
			if( 0 != copyEmail( src->mEmailList + i, dest->mEmailList + i ) ) return -1;
		}
	}

	if( NULL != src->mPhoneList && src->mPhoneCount > 0 ) {
		dest->mPhoneList = (XYZPhoneNumber_t *)calloc( (size_t)src->mPhoneCount, sizeof( XYZPhoneNumber_t ) );
		if( NULL == dest->mPhoneList ) return -1;
		dest->mPhoneCount = src->mPhoneCount;
		for( int i = 0; i < src->mPhoneCount; i++ ) {
			if( 0 != copyPhone( src->mPhoneList + i, dest->mPhoneList + i ) ) return -1;
		}
	}
	return copyInt32List( &src->mLuckNumber, &dest->mLuckNumber );
}

static void freeDynamic( XYZDynamic_t & value )
{
	free( value.mBlob );
	free( value.mNumbers );
	free( value.mSingle );
	for( int i = 0; i < 2; i++ ) freeBuffer( value.mBuffers[i] );
	memset( &value, 0, sizeof( value ) );
}

static int copyDynamic( const XYZDynamic_t * src, XYZDynamic_t * dest )
{
	memset( dest, 0, sizeof( *dest ) );
	if( NULL != src->mBlob && src->mBlobSize > 0 ) {
		dest->mBlob = (char *)malloc( (size_t)src->mBlobSize );
		if( NULL == dest->mBlob ) return -1;
		memcpy( dest->mBlob, src->mBlob, (size_t)src->mBlobSize );
		dest->mBlobSize = src->mBlobSize;
	}
	if( NULL != src->mNumbers && src->mNumberCount > 0 ) {
		dest->mNumbers = (int32_t *)calloc( (size_t)src->mNumberCount, sizeof( int32_t ) );
		if( NULL == dest->mNumbers ) return -1;
		memcpy( dest->mNumbers, src->mNumbers, sizeof( int32_t ) * (size_t)src->mNumberCount );
		dest->mNumberCount = src->mNumberCount;
	}
	if( NULL != src->mSingle ) {
		dest->mSingle = (int32_t *)malloc( sizeof( int32_t ) );
		if( NULL == dest->mSingle ) return -1;
		*dest->mSingle = *src->mSingle;
	}
	memcpy( dest->mFixed, src->mFixed, sizeof( dest->mFixed ) );
	for( int i = 0; i < 2; i++ ) {
		if( 0 != copyBuffer( src->mBuffers + i, dest->mBuffers + i ) ) return -1;
	}
	return 0;
}

int SP_DPAlloc::free( void * structure, int size, int type )
{
	(void)size;
	(void)mMetaInfo;
	if( NULL == structure ) return -1;
	switch( type ) {
		case eTypeSP_DPBuffer: freeBuffer( *(SP_DPBuffer_t *)structure ); return 0;
		case eTypeSP_DPInt32List: freeInt32List( *(SP_DPInt32List_t *)structure ); return 0;
		case eTypeXYZPhoneNumber: freePhone( *(XYZPhoneNumber_t *)structure ); return 0;
		case eTypeXYZEmail: freeEmail( *(XYZEmail_t *)structure ); return 0;
		case eTypeXYZContact: freeContact( *(XYZContact_t *)structure ); return 0;
		case eTypeXYZDynamic: freeDynamic( *(XYZDynamic_t *)structure ); return 0;
		default: return -1;
	}
}

int SP_DPAlloc::deepCopy( const void * src, int srcSize, int type, void * dest, int destSize )
{
	(void)srcSize;
	(void)destSize;
	if( NULL == src || NULL == dest ) return -1;
	switch( type ) {
		case eTypeSP_DPBuffer: return copyBuffer( (const SP_DPBuffer_t *)src, (SP_DPBuffer_t *)dest );
		case eTypeSP_DPInt32List: return copyInt32List( (const SP_DPInt32List_t *)src, (SP_DPInt32List_t *)dest );
		case eTypeXYZPhoneNumber: return copyPhone( (const XYZPhoneNumber_t *)src, (XYZPhoneNumber_t *)dest );
		case eTypeXYZEmail: return copyEmail( (const XYZEmail_t *)src, (XYZEmail_t *)dest );
		case eTypeXYZContact: return copyContact( (const XYZContact_t *)src, (XYZContact_t *)dest );
		case eTypeXYZDynamic: return copyDynamic( (const XYZDynamic_t *)src, (XYZDynamic_t *)dest );
		default: return -1;
	}
}

int XYZAddrbookPickle::freeFields( XYZPhoneNumber_t & structure ) { freePhone( structure ); return 0; }
int XYZAddrbookPickle::freeFields( XYZEmail_t & structure ) { freeEmail( structure ); return 0; }
int XYZAddrbookPickle::freeFields( XYZContact_t & structure ) { freeContact( structure ); return 0; }
int XYZAddrbookPickle::deepCopy( const XYZPhoneNumber_t * src, XYZPhoneNumber_t * dest ) { return copyPhone( src, dest ); }
int XYZAddrbookPickle::deepCopy( const XYZEmail_t * src, XYZEmail_t * dest ) { return copyEmail( src, dest ); }
int XYZAddrbookPickle::deepCopy( const XYZContact_t * src, XYZContact_t * dest ) { return copyContact( src, dest ); }
int XYZDynamicPickle::freeFields( XYZDynamic_t & structure ) { freeDynamic( structure ); return 0; }
int XYZDynamicPickle::deepCopy( const XYZDynamic_t * src, XYZDynamic_t * dest ) { return copyDynamic( src, dest ); }

int XYZTypesPickle::freeFields( XYZTypes_t & structure )
{
	memset( &structure, 0, sizeof( structure ) );
	return 0;
}

int XYZTypesPickle::deepCopy( const XYZTypes_t * src, XYZTypes_t * dest )
{
	if( NULL == src || NULL == dest ) return -1;
	memcpy( dest, src, sizeof( *dest ) );
	return 0;
}

/* Link-only builtin pickle boundary. The runtime tests do not invoke builtin
 * wrapper copying; production uses SP_DPBuiltinPickle from spdpbuiltin.cpp. */
#define CLASSCODE_DEFINE_BUILTIN_PICKLE( T ) \
	int SP_DPBuiltinPickle::freeFields( T & structure ) \
	{ (void)structure; return 0; } \
	int SP_DPBuiltinPickle::deepCopy( const T * src, T * dest ) \
	{ (void)src; (void)dest; return 0; }

CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPChar_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPInt16_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPUInt16_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPInt32_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPUInt32_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPInt64_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPUInt64_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPFloat_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPDouble_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPString_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPStringList_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPBuffer_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPInt32List_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPUInt32List_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPInt64List_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPUInt64List_t )
CLASSCODE_DEFINE_BUILTIN_PICKLE( SP_DPRpcError_t )

#undef CLASSCODE_DEFINE_BUILTIN_PICKLE
