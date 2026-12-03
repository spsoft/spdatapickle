#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "dp_xyzaddrbookclass.hpp"
#include "dp_xyzdynamicclass.hpp"
#include "dp_xyztypesclass.hpp"

#define CHECK( condition ) do { \
	if( !( condition ) ) { \
		fprintf( stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition ); \
		return 1; \
	} \
} while( 0 )

static int testEmailLifetimeAndCopy()
{
	XYZEmail email;
	CHECK( NULL != email.getImpl() );
	char type[10] = { 'w', 'o', 'r', 'k', '\0' };
	email.setType( "more than nine bytes" );
	CHECK( 0 == strcmp( email.getType(), "more than" ) );
	email.setType( email.getType() + 5 );
	CHECK( 0 == strcmp( email.getType(), "than" ) );
	email.setType( NULL );
	CHECK( '\0' == email.getType()[0] );
	email.setType( "work" );
	CHECK( 0 == memcmp( email.getType(), type, sizeof( type ) ) );
	email.setAddress( "first@example.com" );
	email.setNickname( "first" );
	email.setAddress( email.getAddress() );
	CHECK( 0 == strcmp( email.getAddress(), "first@example.com" ) );

	XYZEmail copied( email );
	CHECK( copied.getImpl() != email.getImpl() );
	CHECK( copied.getAddress() != email.getAddress() );
	CHECK( 0 == strcmp( copied.getAddress(), email.getAddress() ) );
	CHECK( 0 == strcmp( copied.getNickname(), "first" ) );

	XYZEmail assigned;
	assigned = email;
	CHECK( assigned.getImpl() != email.getImpl() );
	CHECK( assigned.getAddress() != email.getAddress() );
	CHECK( 0 == strcmp( assigned.getAddress(), "first@example.com" ) );

	XYZEmail_t * oldImpl = assigned.getImpl();
	const char * oldAddress = assigned.getAddress();
	assigned = assigned;
	CHECK( oldImpl == assigned.getImpl() );
	CHECK( oldAddress == assigned.getAddress() );
	CHECK( 0 == strcmp( assigned.getAddress(), "first@example.com" ) );

	XYZEmail nullWrapped( NULL );
	CHECK( NULL != nullWrapped.getImpl() );
	nullWrapped.setAddress( "owned" );
	CHECK( 0 == strcmp( nullWrapped.getAddress(), "owned" ) );

	XYZEmail_t external;
	memset( &external, 0, sizeof( external ) );
	external.mAddress = strdup( "external@example.com" );
	CHECK( NULL != external.mAddress );
	{
		XYZEmail wrapper( &external );
		CHECK( wrapper.getImpl() == &external );
		CHECK( 0 == strcmp( wrapper.getAddress(), "external@example.com" ) );
	}
	CHECK( NULL != external.mAddress );
	CHECK( 0 == strcmp( external.mAddress, "external@example.com" ) );
	{
		XYZEmail wrapper( &external );
		wrapper = assigned;
		CHECK( wrapper.getImpl() != &external );
		CHECK( 0 == strcmp( wrapper.getAddress(), assigned.getAddress() ) );
	}
	CHECK( NULL != external.mAddress );
	CHECK( 0 == strcmp( external.mAddress, "external@example.com" ) );
	XYZAddrbookPickle::freeFields( external );
	CHECK( NULL == external.mAddress );
	return 0;
}

static int testContactVectorAndBuiltins()
{
	XYZContact contact;
	contact.setName( "contact" );
	XYZEmail_Fake_Vector * emails = contact.getEmailList();
	CHECK( NULL != emails );
	CHECK( emails == contact.getEmailList() );
	CHECK( 0 == emails->getCount() );
	CHECK( NULL == emails->getItem( -1 ) );
	CHECK( NULL == emails->getItem( 0 ) );

	XYZEmail first;
	first.setAddress( "one@example.com" );
	first.setNickname( "one" );
	CHECK( 0 == emails->append( &first ) );
	CHECK( 1 == emails->getCount() );
	XYZEmail * item1 = emails->getItem( 0 );
	XYZEmail * item2 = emails->getItem( 0 );
	CHECK( NULL != item1 );
	CHECK( item1 == item2 );
	CHECK( item1->getImpl() != first.getImpl() );
	CHECK( item1->getAddress() != first.getAddress() );
	CHECK( 0 == strcmp( item1->getAddress(), "one@example.com" ) );

	XYZEmail second;
	second.setAddress( "two@example.com" );
	CHECK( 0 == emails->append( &second ) );
	CHECK( 2 == emails->getCount() );
	CHECK( emails->getItem( 1 ) == emails->getItem( 1 ) );
	CHECK( 0 == strcmp( emails->getItem( 1 )->getAddress(), "two@example.com" ) );
	CHECK( NULL == emails->getItem( 2 ) );

	char bytes[4] = { 0, 1, 0, 2 };
	SP_DPBuffer_t buffer;
	memset( &buffer, 0, sizeof( buffer ) );
	buffer.mBuffer = (char *)malloc( sizeof( bytes ) );
	CHECK( NULL != buffer.mBuffer );
	memcpy( buffer.mBuffer, bytes, sizeof( bytes ) );
	buffer.mSize = sizeof( bytes );
	contact.setImage( buffer );
	CHECK( contact.getImage() != &buffer );
	CHECK( contact.getImage()->mBuffer != buffer.mBuffer );
	CHECK( 4 == contact.getImage()->mSize );
	CHECK( 0 == memcmp( contact.getImage()->mBuffer, bytes, sizeof( bytes ) ) );
	buffer.mBuffer[1] = 9;
	CHECK( 1 == contact.getImage()->mBuffer[1] );
	contact.setImage( buffer );
	CHECK( 9 == contact.getImage()->mBuffer[1] );
	contact.setImage( *contact.getImage() );
	CHECK( 9 == contact.getImage()->mBuffer[1] );

	SP_DPInt32List_t numbers;
	memset( &numbers, 0, sizeof( numbers ) );
	numbers.mCount = 3;
	numbers.mList = (int32_t *)calloc( 3, sizeof( int32_t ) );
	CHECK( NULL != numbers.mList );
	numbers.mList[0] = 8;
	numbers.mList[1] = 16;
	numbers.mList[2] = 88;
	contact.setLuckNumber( numbers );
	CHECK( contact.getLuckNumber() != &numbers );
	CHECK( contact.getLuckNumber()->mList != numbers.mList );
	CHECK( 3 == contact.getLuckNumber()->mCount );
	CHECK( 16 == contact.getLuckNumber()->mList[1] );
	numbers.mList[1] = 32;
	contact.setLuckNumber( numbers );
	CHECK( 32 == contact.getLuckNumber()->mList[1] );

	XYZPhoneNumber_Fake_Vector * phones = contact.getPhoneList();
	CHECK( phones == contact.getPhoneList() );
	XYZPhoneNumber phone;
	phone.setContent( "12345" );
	CHECK( 0 == phones->append( &phone ) );
	CHECK( 1 == phones->getCount() );
	CHECK( phones->getItem( 0 ) == phones->getItem( 0 ) );
	CHECK( 0 == strcmp( phones->getItem( 0 )->getContent(), "12345" ) );

	XYZContact copied( contact );
	CHECK( 2 == copied.getEmailList()->getCount() );
	CHECK( copied.getImpl()->mEmailList != contact.getImpl()->mEmailList );
	CHECK( 0 == strcmp( copied.getEmailList()->getItem( 0 )->getAddress(), "one@example.com" ) );
	CHECK( 0 == memcmp( copied.getImage()->mBuffer, contact.getImage()->mBuffer, 4 ) );
	CHECK( copied.getLuckNumber()->mList != contact.getLuckNumber()->mList );

	free( buffer.mBuffer );
	free( numbers.mList );
	return 0;
}

static int testStandaloneVectors()
{
	XYZEmail value;
	value.setAddress( "vector@example.com" );

	XYZEmail_t fixed[2];
	memset( fixed, 0, sizeof( fixed ) );
	XYZEmail_t * fixedPtr = fixed;
	{
		SP_DPVector<XYZEmail_t, XYZEmail> vector( &fixedPtr, NULL, 2 );
		CHECK( 0 == vector.getCount() );
		CHECK( 0 == vector.append( &value ) );
		CHECK( 0 == vector.append( &value ) );
		CHECK( -1 == vector.append( &value ) );
		vector.reserve( 20 );
		CHECK( 2 == vector.getCount() );
		CHECK( vector.getItem( 0 ) == vector.getItem( 0 ) );
		CHECK( NULL == vector.getItem( -1 ) );
		CHECK( NULL == vector.getItem( 2 ) );
	}
	for( int i = 0; i < 2; i++ ) XYZAddrbookPickle::freeFields( fixed[i] );

	XYZEmail_t * dynamic = NULL;
	{
		SP_DPVector<XYZEmail_t, XYZEmail> vector( &dynamic, NULL, 0 );
		CHECK( 0 == vector.getCount() );
		CHECK( 0 == vector.append( &value ) );
		CHECK( 1 == vector.getCount() );
		CHECK( vector.getItem( 0 ) == vector.getItem( 0 ) );
		CHECK( 0 == strcmp( vector.getItem( 0 )->getAddress(), "vector@example.com" ) );
	}
	CHECK( NULL != dynamic );
	CHECK( NULL != dynamic[0].mAddress );
	CHECK( 0 == strcmp( dynamic[0].mAddress, "vector@example.com" ) );
	XYZAddrbookPickle::freeFields( dynamic[0] );
	free( dynamic );
	return 0;
}

static int testDynamicAccessors()
{
	XYZDynamic dynamic;
	char bytes[4] = { 0, 'A', 0, 'B' };
	dynamic.setBlob( bytes, 4 );
	int32_t size = -1;
	const char * blob = dynamic.getBlob( size );
	CHECK( 4 == size && NULL != blob );
	CHECK( blob != bytes && 0 == memcmp( blob, bytes, 4 ) );
	dynamic.setBlob( blob + 1, 3 );
	CHECK( 0 == memcmp( dynamic.getBlob( size ), bytes + 1, 3 ) && size == 3 );
	dynamic.setBlob( bytes, 4 );

	int32_t numbers[3] = { 3, 6, 9 };
	dynamic.setNumbers( numbers, 3 );
	const int32_t * stored = dynamic.getNumbers( size );
	CHECK( 3 == size );
	CHECK( stored != numbers );
	CHECK( 6 == stored[1] );
	int32_t single = 42;
	dynamic.setSingle( &single );
	CHECK( NULL != dynamic.getSingle() );
	CHECK( dynamic.getSingle() != &single );
	CHECK( 42 == *dynamic.getSingle() );
	dynamic.setSingle( dynamic.getSingle() );
	CHECK( 42 == *dynamic.getSingle() );
	size_t fixedSize;
	CHECK( dynamic.setFixed( bytes, 4 ) );
	CHECK( !dynamic.setFixed( bytes, 3 ) );
	CHECK( !dynamic.setFixed( NULL, 4 ) );
	CHECK( 0 == memcmp( dynamic.getFixed( fixedSize ), bytes, 4 ) && fixedSize == 4 );

	XYZDynamic copied( dynamic );
	blob = dynamic.getBlob( size );
	CHECK( copied.getBlob( size ) != blob && size == 4 );
	CHECK( 0 == memcmp( copied.getBlob( size ), bytes, 4 ) );
	CHECK( copied.getNumbers( size ) != stored && size == 3 );
	CHECK( 9 == copied.getNumbers( size )[2] );
	XYZDynamic assigned;
	assigned = dynamic;
	CHECK( 0 == memcmp( assigned.getBlob( size ), bytes, 4 ) && size == 4 );
	CHECK( NULL != assigned.getNumbers( size ) && 3 == size );

	dynamic.setBlob( NULL, 4 );
	CHECK( NULL == dynamic.getBlob( size ) && size == 0 );
	dynamic.setBlob( bytes, 0 );
	CHECK( NULL == dynamic.getBlob( size ) && size == 0 );
	dynamic.setBlob( bytes, -1 );
	CHECK( NULL == dynamic.getBlob( size ) && size == 0 );
	dynamic.setNumbers( NULL, 2 );
	CHECK( NULL == dynamic.getNumbers( size ) && size == 0 );
	dynamic.setNumbers( numbers, -1 );
	CHECK( NULL == dynamic.getNumbers( size ) && size == 0 );
	dynamic.setSingle( NULL );
	CHECK( NULL == dynamic.getSingle() );
	char zeroes[4] = { 0, 0, 0, 0 };
	CHECK( dynamic.setFixed( zeroes, 4 ) );
	CHECK( 0 == memcmp( dynamic.getFixed( fixedSize ), zeroes, 4 ) );

	SP_DPBuffer_t buffers[2];
	memset( buffers, 0, sizeof( buffers ) );
	for( int i = 0; i < 2; i++ ) {
		buffers[i].mBuffer = (char *)malloc( 4 );
		CHECK( NULL != buffers[i].mBuffer );
		memcpy( buffers[i].mBuffer, bytes, 4 );
		buffers[i].mSize = 4;
	}
	dynamic.setBuffers( buffers );
	CHECK( dynamic.getBuffers()[0].mBuffer != buffers[0].mBuffer );
	CHECK( dynamic.getBuffers()[1].mBuffer != buffers[1].mBuffer );
	CHECK( 0 == memcmp( dynamic.getBuffers()[0].mBuffer, bytes, 4 ) );
	CHECK( 0 == memcmp( dynamic.getBuffers()[1].mBuffer, bytes, 4 ) );
	dynamic.setBuffers( NULL );
	for( int i = 0; i < 2; i++ ) {
		CHECK( NULL == dynamic.getBuffers()[i].mBuffer );
		CHECK( 0 == dynamic.getBuffers()[i].mSize );
		free( buffers[i].mBuffer );
	}
	return 0;
}

static int testScalarMatrix()
{
	XYZTypes value;
	value.setChar( 'A' );
	value.setInt16( -16 );
	value.setUInt16( 16 );
	value.setInt32( -32 );
	value.setUInt32( 32 );
	value.setInt64( -64 );
	value.setUInt64( 64 );
	value.setFloat( 1.5f );
	value.setDouble( 2.5 );
	CHECK( 'A' == value.getChar() );
	CHECK( -16 == value.getInt16() );
	CHECK( 16 == value.getUInt16() );
	CHECK( -32 == value.getInt32() );
	CHECK( 32 == value.getUInt32() );
	CHECK( -64 == value.getInt64() );
	CHECK( 64 == value.getUInt64() );
	CHECK( 1.5f == value.getFloat() );
	CHECK( 2.5 == value.getDouble() );
	value.setImplField( 73 );
	CHECK( 73 == value.getImplField() );
	CHECK( NULL != value.getImpl() );

	char fixedChar[3] = { 'a', '\0', 'z' };
	int16_t fixedInt16[2] = { -1, 1 };
	uint16_t fixedUInt16[2] = { 2, 3 };
	int32_t fixedInt32[2] = { -4, 4 };
	uint32_t fixedUInt32[2] = { 5, 6 };
	int64_t fixedInt64[2] = { -7, 7 };
	uint64_t fixedUInt64[2] = { 8, 9 };
	float fixedFloat[2] = { 1.0f, 2.0f };
	double fixedDouble[2] = { 3.0, 4.0 };
	value.setFixedChar( fixedChar );
	value.setFixedInt16( fixedInt16 );
	value.setFixedUInt16( fixedUInt16 );
	value.setFixedInt32( fixedInt32 );
	value.setFixedUInt32( fixedUInt32 );
	value.setFixedInt64( fixedInt64 );
	value.setFixedUInt64( fixedUInt64 );
	value.setFixedFloat( fixedFloat );
	value.setFixedDouble( fixedDouble );
	CHECK( 0 == strcmp( value.getFixedChar(), "a" ) && value.getFixedChar()[2] == '\0' );
	CHECK( 0 == memcmp( value.getFixedInt16(), fixedInt16, sizeof( fixedInt16 ) ) );
	CHECK( 0 == memcmp( value.getFixedUInt16(), fixedUInt16, sizeof( fixedUInt16 ) ) );
	CHECK( 0 == memcmp( value.getFixedInt32(), fixedInt32, sizeof( fixedInt32 ) ) );
	CHECK( 0 == memcmp( value.getFixedUInt32(), fixedUInt32, sizeof( fixedUInt32 ) ) );
	CHECK( 0 == memcmp( value.getFixedInt64(), fixedInt64, sizeof( fixedInt64 ) ) );
	CHECK( 0 == memcmp( value.getFixedUInt64(), fixedUInt64, sizeof( fixedUInt64 ) ) );
	CHECK( 0 == memcmp( value.getFixedFloat(), fixedFloat, sizeof( fixedFloat ) ) );
	CHECK( 0 == memcmp( value.getFixedDouble(), fixedDouble, sizeof( fixedDouble ) ) );

	XYZTypes copied( value );
	CHECK( 0 == memcmp( copied.getImpl(), value.getImpl(), sizeof( XYZTypes_t ) ) );
	value.setFixedDouble( NULL );
	double zeroes[2] = { 0, 0 };
	CHECK( 0 == memcmp( value.getFixedDouble(), zeroes, sizeof( zeroes ) ) );
	return 0;
}

static int testSelfAppend()
{
	XYZContact contact;
	XYZEmail first;
	first.setAddress( "first@example.com" );
	XYZEmail_Fake_Vector * list = contact.getEmailList();
	CHECK( 0 == list->append( &first ) );
	XYZEmail * item = list->getItem( 0 );
	CHECK( NULL != item );
	CHECK( 0 == list->append( item ) );
	CHECK( 2 == list->getCount() );
	CHECK( 0 == strcmp( list->getItem( 1 )->getAddress(), "first@example.com" ) );
	return 0;
}

static int testAliasedAssignment()
{
	XYZEmail owner;
	owner.setAddress( "shared@example.com" );
	XYZEmail alias( owner.getImpl() );
	owner = alias;
	CHECK( NULL != owner.getImpl() );
	CHECK( owner.getImpl() != alias.getImpl() );
	CHECK( 0 == strcmp( owner.getAddress(), "shared@example.com" ) );
	return 0;
}

int main()
{
	if( 0 != testEmailLifetimeAndCopy() ) return 1;
	printf( "email lifetime/copy: OK\n" );
	if( 0 != testContactVectorAndBuiltins() ) return 2;
	printf( "contact vector/builtins: OK\n" );
	if( 0 != testStandaloneVectors() ) return 3;
	printf( "standalone/fixed vectors: OK\n" );
	if( 0 != testDynamicAccessors() ) return 4;
	printf( "binary/dynamic/fixed accessors: OK\n" );
	if( 0 != testScalarMatrix() ) return 5;
	printf( "scalar/fixed matrix: OK\n" );
	if( 0 != testSelfAppend() ) return 6;
	printf( "self append: OK\n" );
	if( 0 != testAliasedAssignment() ) return 7;
	printf( "aliased assignment: OK\n" );
	printf( "ALL SMOKE TESTS PASSED\n" );
	return 0;
}
