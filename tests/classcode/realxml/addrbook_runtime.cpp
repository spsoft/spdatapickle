#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "dp_xyzaddrbookclass.hpp"

int main()
{
	XYZEmail email;
	email.setAddress( "real@example.com" );
	XYZEmail copy( email );
	assert( 0 == strcmp( copy.getAddress(), "real@example.com" ) );
	assert( copy.getImpl() != email.getImpl() );

	XYZContact contact;
	XYZEmail_Fake_Vector * emails = contact.getEmailList();
	assert( NULL != emails );
	assert( 0 == emails->append( &email ) );
	assert( 1 == emails->getCount() );
	assert( emails->getItem( 0 ) == emails->getItem( 0 ) );
	assert( 0 == strcmp( emails->getItem( 0 )->getAddress(), "real@example.com" ) );

	SP_DPRpcError error;
	error.setCode( 200 );
	error.setMessage( "real-builtin" );
	assert( 200 == error.getCode() );
	assert( 0 == strcmp( error.getMessage(), "real-builtin" ) );

	XYZGetContact getContact;
	getContact.getRequest()->setString( "alice" );
	getContact.getResponse()->setName( "Alice" );
	assert( 0 == strcmp( getContact.getRequest()->getString(), "alice" ) );
	assert( 0 == strcmp( getContact.getResponse()->getName(), "Alice" ) );

	printf( "REAL_XML_RUNTIME_OK\n" );
	return 0;
}
