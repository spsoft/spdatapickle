#include <assert.h>
#include <stdio.h>
#include <string>
#include <string.h>
#include "dp_xyzspecialclass.hpp"

int main( int argc, char ** argv )
{
	const SP_DPMetaInfo_t * model = gXYZSpecialMetaInfo;
	const SP_DPMetaInfo_t * builtin = gSP_DPBuiltinMetaInfo;
	assert( builtin->mStructCount > 0 );
	assert( model->mStructCount == 1 + builtin->mStructCount );
	assert( model->mStructList[0].mId == eTypeXYZHolder );
	for( int i = 0; i < builtin->mStructCount; ++i ) {
		const SP_DPMetaStruct_t & entry = model->mStructList[1 + i];
		assert( entry.mId == builtin->mStructList[i].mId );
		assert( entry.mFieldList == builtin->mStructList[i].mFieldList );
	}
	if( argc == 2 ) assert( 0 == strcmp( model->mStructList[model->mStructCount - 1].mName, argv[1] ) );

	XYZHolder holder;
	holder.setImplField( 42 );
	assert( 42 == holder.getImplField() );
	SP_DPRpcError_t error;
	memset( &error, 0, sizeof( error ) );
	error.mCode = 500;
	error.mMessage = strdup( "special" );
	holder.setError( error );
	assert( 500 == holder.getError()->mCode );
	assert( 0 == strcmp( holder.getError()->mMessage, "special" ) );

	const unsigned char token[] = { 0, 0xff, 0, 'A', 0xfe };
	const char payload[] = { 0, 'x', 0 };
	const int32_t numbers[] = { 81, 0, 23 };
	holder.setCount( 12 );
	holder.setLabel( "123456" );
	assert( 0 == strcmp( holder.getLabel(), "1234" ) );
	holder.setLabel( holder.getLabel() + 1 );
	assert( holder.setToken( token, sizeof( token ) ) );
	assert( ! holder.setToken( NULL, sizeof( token ) ) );
	assert( ! holder.setToken( token, sizeof( token ) - 1 ) );
	holder.setPayload( payload, sizeof( payload ) );
	holder.setNumbers( numbers, 3 );
	assert( sizeof( holder.getImpl()->mToken ) == sizeof( token ) );
	assert( holder.getImpl()->mLength == 3 && holder.getImpl()->mNumberCount == 3 );
	XYZHolder copy( holder );
	size_t len;
	assert( 0 == memcmp( copy.getToken( len ), token, sizeof( token ) ) && len == sizeof( token ) );
	for( int format = SP_DataPickle::eXml; format <= SP_DataPickle::eProtoBuf; ++format ) {
		XYZSpecialPickle pickle( format );
		SP_XmlStringBuffer wire;
		assert( 0 == pickle.pickle( copy.getImpl(), &wire ) );
		XYZHolder decoded;
		assert( 0 == pickle.unpickle( &wire, decoded.getImpl() ) );
		assert( 0 == strcmp( decoded.getLabel(), "234" ) && decoded.getCount() == 12 );
		assert( 0 == memcmp( decoded.getToken( len ), token, sizeof( token ) ) && len == sizeof( token ) );
		int32_t count;
		assert( 0 == memcmp( decoded.getPayload( count ), payload, sizeof( payload ) ) && count == 3 );
		assert( 0 == memcmp( decoded.getNumbers( count ), numbers, sizeof( numbers ) ) && count == 3 );

		// Check the representation, not just symmetry of our encoder/decoder.
		std::string damaged( wire.getBuffer(), wire.getSize() );
		if( format == SP_DataPickle::eProtoBuf ) {
			std::string field( "\x22\x05", 2 ); // field 4, wire type 2, five bytes
			field.append( (const char*)token, sizeof( token ) );
			size_t pos = damaged.find( field );
			assert( pos != std::string::npos );
			damaged[pos+1] = 4;
			damaged.erase( pos + 2 + 4, 1 );
		} else {
			size_t pos = damaged.find( "AP8AQf4=" );
			assert( pos != std::string::npos );
			damaged.replace( pos, 8, "AA==" );
		}
		SP_XmlStringBuffer bad;
		bad.append( damaged.data(), damaged.size() );
		XYZHolder rejected;
		assert( rejected.setToken( token, sizeof( token ) ) );
		assert( 0 != pickle.unpickle( &bad, rejected.getImpl() ) );
		assert( 0 == memcmp( rejected.getToken( len ), token, sizeof( token ) ) );

		XYZHolder empty( copy );
		empty.setLabel( NULL );
		SP_XmlStringBuffer emptyWire;
		assert( 0 == pickle.pickle( empty.getImpl(), &emptyWire ) );
		XYZHolder readEmpty;
		assert( 0 == pickle.unpickle( &emptyWire, readEmpty.getImpl() ) );
		assert( !*readEmpty.getLabel() );
	}
	XYZGetHolder call;
	call.getRequest()->setString( "request" );
	call.getResponse()->setImplField( 43 );
	assert( 0 == strcmp( call.getRequest()->getString(), "request" ) );
	assert( 43 == call.getResponse()->getImplField() );
	free( error.mMessage );
	printf( "REAL_XML_SPECIAL_RUNTIME_OK\n" );
	return 0;
}
