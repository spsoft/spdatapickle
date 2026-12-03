#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct SimpleItemStruct { int value; };

class SimpleItem
{
public:
	SimpleItem() : mImpl( (SimpleItemStruct *)calloc( 1, sizeof( SimpleItemStruct ) ) ), mOwner( 1 ) {}
	SimpleItem( SimpleItemStruct * impl ) : mImpl( impl ), mOwner( NULL == impl ) {
		if( NULL == mImpl ) mImpl = (SimpleItemStruct *)calloc( 1, sizeof( SimpleItemStruct ) );
	}
	SimpleItem( const SimpleItem & other ) : mImpl( (SimpleItemStruct *)calloc( 1, sizeof( SimpleItemStruct ) ) ), mOwner( 1 ) {
		if( NULL != mImpl && NULL != other.mImpl ) *mImpl = *other.mImpl;
	}
	~SimpleItem() { if( mOwner ) free( mImpl ); }
	SimpleItem & operator=( const SimpleItem & other ) {
		if( this == &other ) return *this;
		SimpleItemStruct * copy = (SimpleItemStruct *)calloc( 1, sizeof( SimpleItemStruct ) );
		if( NULL != copy && NULL != other.mImpl ) *copy = *other.mImpl;
		if( mOwner ) free( mImpl );
		mImpl = copy;
		mOwner = 1;
		return *this;
	}
	void copyTo( SimpleItemStruct * dest ) const { if( NULL != dest && NULL != mImpl ) *dest = *mImpl; }
	int value() const { return NULL != mImpl ? mImpl->value : 0; }
	void setValue( int value ) { mImpl->value = value; }
private:
	SimpleItemStruct * mImpl;
	int mOwner;
};

static int gFailCallocAfter = -1;
static int gCallocCalls = 0;

extern "C" void * classcode_test_calloc( size_t count, size_t size );

#define private public
#define calloc classcode_test_calloc
#include "spdpvector.hpp"
#undef calloc
#undef private

extern "C" void * classcode_test_calloc( size_t count, size_t size )
{
	if( gFailCallocAfter >= 0 && gCallocCalls++ >= gFailCallocAfter ) {
		gFailCallocAfter = -1;
		return NULL;
	}
	return calloc( count, size );
}

static int gChecks = 0;
static int gFailures = 0;
#define CHECK( condition ) do { \
	++gChecks; \
	if( !( condition ) ) { \
		++gFailures; \
		fprintf( stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition ); \
	} \
} while( 0 )

static void testConstructorAndInvalidInput()
{
	SimpleItemStruct * list = NULL;
	int count = -1;
	SP_DPVector<SimpleItemStruct, SimpleItem> negative( &list, &count, 0 );
	CHECK( 0 == negative.mMaxCount );
	CHECK( -1 == negative.append( NULL ) );
	SimpleItem item;
	item.setValue( 7 );
	CHECK( -1 == negative.append( &item ) );
	CHECK( -1 == negative.getCount() );
	CHECK( NULL == negative.getItem( 0 ) );
	negative.reserve( 2 );
	CHECK( 2 == negative.mMaxCount );

	SP_DPVector<SimpleItemStruct, SimpleItem> nullList( NULL, NULL, 0 );
	nullList.reserve( 1 );
	CHECK( -1 == nullList.append( &item ) );
	nullList.mCountPtr = NULL;
	CHECK( 0 == nullList.getCount() );
	CHECK( -1 == nullList.append( &item ) );

	count = 0;
	SP_DPVector<SimpleItemStruct, SimpleItem> valid( &list, &count, 0 );
	CHECK( -1 == valid.append( NULL ) );
	valid.mListPtr = NULL;
	CHECK( -1 == valid.append( &item ) );
	valid.mListPtr = &list;
	valid.mCountPtr = NULL;
	CHECK( -1 == valid.append( &item ) );
}

static void testReserveAndCapacity()
{
	SimpleItem item;
	item.setValue( 11 );

	SimpleItemStruct * list = NULL;
	int count = 0;
	SP_DPVector<SimpleItemStruct, SimpleItem> vector( &list, &count, 0 );
	vector.reserve( 3 );
	vector.reserve( 2 );
	CHECK( 3 == vector.mMaxCount );
	CHECK( 0 == vector.append( &item ) );
	CHECK( 1 == count );
	CHECK( 11 == vector.getItem( 0 )->value() );
	free( list );
	list = NULL;

	list = (SimpleItemStruct *)calloc( 1, sizeof( SimpleItemStruct ) );
	count = 0;
	SP_DPVector<SimpleItemStruct, SimpleItem> noOldItems( &list, &count, 0 );
	noOldItems.reserve( 1 );
	CHECK( 1 == noOldItems.mMaxCount );
	free( list );
	list = NULL;

	list = (SimpleItemStruct *)calloc( 1, sizeof( SimpleItemStruct ) );
	list[0].value = 21;
	count = 1;
	SP_DPVector<SimpleItemStruct, SimpleItem> clamped( &list, &count, 0 );
	count = 3;
	clamped.reserve( 4 );
	CHECK( 4 == clamped.mMaxCount );
	CHECK( 3 == clamped.getCount() );
	CHECK( 21 == clamped.getItem( 0 )->value() );
	CHECK( NULL == clamped.getItem( 3 ) );
	count = 5;
	CHECK( NULL == clamped.getItem( 4 ) );
	free( list );
	list = NULL;
}

static void testGetItemGuards()
{
	SimpleItemStruct storage[1];
	memset( storage, 0, sizeof( storage ) );
	SimpleItemStruct * list = storage;
	int count = 1;
	SP_DPVector<SimpleItemStruct, SimpleItem> vector( &list, &count, 0 );
	vector.mListPtr = NULL;
	CHECK( NULL == vector.getItem( 0 ) );

	list = NULL;
	SP_DPVector<SimpleItemStruct, SimpleItem> nullItems( &list, &count, 0 );
	CHECK( NULL == nullItems.getItem( 0 ) );

	count = 0;
	SP_DPVector<SimpleItemStruct, SimpleItem> missingCache( &list, &count, 0 );
	missingCache.mMaxCount = 1;
	count = 1;
	CHECK( NULL == missingCache.getItem( 0 ) );
}

static void testAllocationFailures()
{
	SimpleItem item;
	item.setValue( 31 );
	SimpleItemStruct * list = NULL;
	int count = 0;

	gCallocCalls = 0;
	gFailCallocAfter = 0;
	SP_DPVector<SimpleItemStruct, SimpleItem> appendFailure( &list, &count, 0 );
	CHECK( -1 == appendFailure.append( &item ) );
	CHECK( 0 == count );
	CHECK( NULL == list );

	count = 1;
	list = (SimpleItemStruct *)calloc( 1, sizeof( SimpleItemStruct ) );
	gCallocCalls = 0;
	gFailCallocAfter = 0;
	SP_DPVector<SimpleItemStruct, SimpleItem> constructorFailure( &list, &count, 0 );
	CHECK( NULL == constructorFailure.mObjects4Delete );
	CHECK( NULL == constructorFailure.getItem( 0 ) );
	free( list );
	list = NULL;

	count = 0;
	gCallocCalls = 0;
	gFailCallocAfter = 1;
	SP_DPVector<SimpleItemStruct, SimpleItem> cacheFailure( &list, &count, 0 );
	cacheFailure.reserve( 2 );
	CHECK( 2 == cacheFailure.mMaxCount );
	CHECK( NULL == cacheFailure.mObjects4Delete );
	count = 1;
	CHECK( NULL == cacheFailure.getItem( 0 ) );
	free( list );
}

int main()
{
	testConstructorAndInvalidInput();
	testReserveAndCapacity();
	testGetItemGuards();
	testAllocationFailures();
	if( 0 != gFailures ) {
		fprintf( stderr, "vector whitebox: %d/%d checks failed\n", gFailures, gChecks );
		return 1;
	}
	printf( "vector whitebox: %d checks passed\n", gChecks );
	return 0;
}
