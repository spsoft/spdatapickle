/*
 * Copyright 2009 Stephen Liu
 * For license terms, see the file COPYING along with this library.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dp_xyzaddrbookclass.hpp"

#define CHECK( expr ) do { \
	if( !( expr ) ) { \
		fprintf( stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #expr ); \
		exit( EXIT_FAILURE ); \
	} \
} while( 0 )

static const char * const types[] = { "home", "work" };
static const char * const addresses[] = {
	"home <home@foo.bar>", "work <work@foo.bar>", "school <school@foo.bar>"
};
static const char * const phones[] = { "861012345678", "862012345678" };
static const char imageBytes[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
static const int32_t luckyNumbers[] = { 16, 8, 6, 88 };

static bool sameText( const char * actual, const char * expected )
{
	return NULL != actual && 0 == strcmp( actual, expected );
}

void printBuffer( SP_XmlStringBuffer * buffer )
{
	const char * pos = buffer->getBuffer();
	int size = buffer->getSize();
	CHECK( NULL != pos && size > 0 );

	for( int i = 0; i < size; i++ ) {
		unsigned char ch = pos[i];
		if( ! isprint( ch ) && ! isspace( ch ) ) {
			printf( "<binary buffer, size %d>\n", size );
			return;
		}
	}
	printf( "len %d\n%.*s\n\n", size, size, pos );
}

void testEmail( XYZAddrbookPickle & pickle )
{
	XYZEmail email;
	email.setType( types[1] );
	email.setAddress( "foo <foo@bar.com>" );

	SP_XmlStringBuffer buffer;
	CHECK( 0 == pickle.pickle( email.getImpl(), &buffer ) );
	printBuffer( &buffer );
}

void testPhoneNumber( XYZAddrbookPickle & pickle )
{
	XYZPhoneNumber phone;
	phone.setType( types[0] );
	phone.setPrimary( -1 );
	phone.setContent( "12345678" );

	SP_XmlStringBuffer buffer;
	CHECK( 0 == pickle.pickle( phone.getImpl(), &buffer ) );
	printBuffer( &buffer );
}

void initContact( XYZContact & contact )
{
	contact.setName( "foobar" );
	SP_DPBuffer image( contact.getImage() );
	image.setBuffer( imageBytes, sizeof( imageBytes ) );

	for( int i = 0; i < 2; i++ ) {
		XYZEmail email;
		email.setType( types[i] );
		email.setAddress( addresses[i] );
		CHECK( 0 == contact.getEmailList()->append( &email ) );

		XYZPhoneNumber phone;
		phone.setType( types[i] );
		phone.setPrimary( 0 == i ? 1 : 0 );
		phone.setContent( phones[i] );
		CHECK( 0 == contact.getPhoneList()->append( &phone ) );
	}

	SP_DPInt32List numbers( contact.getLuckNumber() );
	numbers.setList( luckyNumbers, 4 );
}

void testContact( XYZAddrbookPickle & pickle )
{
	XYZContact contact;
	initContact( contact );

	SP_XmlStringBuffer buffer;
	CHECK( 0 == pickle.pickle( contact.getImpl(), &buffer ) );
	printBuffer( &buffer );
}

void testUnpickle( XYZAddrbookPickle & pickle )
{
	XYZContact org;
	initContact( org );

	SP_XmlStringBuffer buffer;
	CHECK( 0 == pickle.pickle( org.getImpl(), &buffer ) );
	printBuffer( &buffer );

	XYZContact contact;
	int ret = pickle.unpickle( &buffer, contact.getImpl() );
	printf( "Unpickle %d\n\n", ret );
	CHECK( 0 == ret );

	CHECK( sameText( contact.getName(), "foobar" ) );
	printf( "name %s\n", contact.getName() );
	SP_DPBuffer image( contact.getImage() );
	int32_t size = 0;
	const char * data = image.getBuffer( size );
	printf( "image.size %d\n", size );
	CHECK( size == sizeof( imageBytes ) && NULL != data );
	CHECK( 0 == memcmp( data, imageBytes, sizeof( imageBytes ) ) );
	printf( "image.buffer: " );
	for( int i = 0; i < size; i++ ) printf( "%d ", data[i] );
	printf( "\n" );

	XYZEmail_Fake_Vector * emails = contact.getEmailList();
	printf( "email.count %d\n", emails->getCount() );
	CHECK( 2 == emails->getCount() );
	for( int i = 0; i < emails->getCount(); i++ ) {
		XYZEmail * email = emails->getItem( i );
		CHECK( NULL != email && sameText( email->getAddress(), addresses[i] ) );
		CHECK( sameText( email->getType(), types[i] ) );
		printf( "email#%d: %s, %s\n", i, email->getAddress(), email->getType() );
	}

	XYZPhoneNumber_Fake_Vector * phonesList = contact.getPhoneList();
	printf( "phone.count %d\n", phonesList->getCount() );
	CHECK( 2 == phonesList->getCount() );
	for( int i = 0; i < phonesList->getCount(); i++ ) {
		XYZPhoneNumber * phone = phonesList->getItem( i );
		CHECK( NULL != phone && sameText( phone->getContent(), phones[i] ) );
		CHECK( sameText( phone->getType(), types[i] ) );
		CHECK( phone->getPrimary() == ( 0 == i ? 1 : 0 ) );
		printf( "phone#%d: %s, %s, %d\n", i, phone->getContent(), phone->getType(), phone->getPrimary() );
	}

	SP_DPInt32List numbers( contact.getLuckNumber() );
	int32_t count = 0;
	const int32_t * list = numbers.getList( count );
	printf( "luck.number.count %d\n", count );
	CHECK( 4 == count && NULL != list );
	for( int i = 0; i < count; i++ ) {
		CHECK( list[i] == luckyNumbers[i] );
		printf( "number#%d: %d\n", i, list[i] );
	}
}

void testDeepCopy( XYZAddrbookPickle & pickle )
{
	XYZContact org;
	initContact( org );
	SP_XmlStringBuffer orgBuffer;
	CHECK( 0 == pickle.pickle( org.getImpl(), &orgBuffer ) );

	XYZContact contact( org );
	XYZEmail * original = org.getEmailList()->getItem( 0 );
	XYZEmail * copied = contact.getEmailList()->getItem( 0 );
	CHECK( NULL != original && NULL != copied );
	CHECK( original->getAddress() != copied->getAddress() );
	CHECK( org.getName() != contact.getName() );
	org.setName( "changed" );
	original->setAddress( "changed" );
	CHECK( sameText( contact.getName(), "foobar" ) );
	CHECK( sameText( copied->getAddress(), addresses[0] ) );

	SP_XmlStringBuffer contactBuffer;
	CHECK( 0 == pickle.pickle( contact.getImpl(), &contactBuffer ) );
	CHECK( 0 < orgBuffer.getSize() && orgBuffer.getSize() == contactBuffer.getSize() );
	CHECK( 0 == memcmp( orgBuffer.getBuffer(), contactBuffer.getBuffer(), orgBuffer.getSize() ) );
}

static void checkEmailList( XYZEmail_Fake_Vector & list, const char * const expected[], int count )
{
	printf( "count %d\n", list.getCount() );
	CHECK( count == list.getCount() );
	for( int i = 0; i < count; i++ ) {
		XYZEmail * item = list.getItem( i );
		CHECK( NULL != item && sameText( item->getAddress(), expected[i] ) );
		printf( "#%d: %s\n", i, item->getAddress() );
	}
}

void testVector()
{
	XYZContact org;
	initContact( org );
	XYZEmail_Fake_Vector & emails = *org.getEmailList();
	checkEmailList( emails, addresses, 2 );

	XYZEmail school;
	school.setAddress( addresses[2] );
	CHECK( 0 == emails.append( &school ) );
	checkEmailList( emails, addresses, 3 );

	// No generated field is a fixed Email array; only this fixture needs backing slots.
	printf( "test array\n" );
	XYZEmail_t slots[2] = {};
	XYZEmail_t * backing = slots;
	XYZEmail_Fake_Vector fixed( &backing, NULL, 2 );
	CHECK( 0 == fixed.append( emails.getItem( 0 ) ) );
	CHECK( 0 == fixed.append( emails.getItem( 1 ) ) );
	int ret = fixed.append( &school );
	printf( "#2 append %d\n", ret );
	CHECK( 0 != ret );
	checkEmailList( fixed, addresses, 2 );
	// The vector borrows the slots. Release their only owned strings via the views.
	for( int i = 0; i < fixed.getCount(); i++ ) fixed.getItem( i )->setAddress( NULL );
}

int main( int argc, char * argv[] )
{
	if( argc < 2 ) {
		printf( "Usage: %s <type>\n\n", argv[0] );
		printf( "\ttype 0 - xml, 1 - xmlrpc, 2 - json, 3 - protobuf\n\n" );
		return -1;
	}

	int type = atoi( argv[1] );
	int codec = SP_DataPickle::eXml;
	if( 1 == type ) codec = SP_DataPickle::eXmlRpc;
	if( 2 == type ) codec = SP_DataPickle::eJson;
	if( 3 == type ) codec = SP_DataPickle::eProtoBuf;
	XYZAddrbookPickle pickle( codec );

	testEmail( pickle );
	testPhoneNumber( pickle );
	testContact( pickle );
	testDeepCopy( pickle );
	testVector();
	testUnpickle( pickle );

	return 0;
}
