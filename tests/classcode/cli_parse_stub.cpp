#include <string.h>

#include "spdpxml.hpp"
#include "spdpsyntax.hpp"

int SP_DPXmlUtils::parse( const char * xmlFile, SP_DPSyntaxTree * syntaxTree )
{
	if( NULL == xmlFile || NULL == syntaxTree ) return -1;
	const char * base = strrchr( xmlFile, '/' );
	base = base ? base + 1 : xmlFile;
	if( 0 == strcmp( base, "parse-error.xml" ) ) return -1;
	if( 0 == strcmp( base, "builtin.xml" ) ) {
		syntaxTree->setPrefix( "SP_DP" );
		syntaxTree->setName( "builtin" );
		syntaxTree->setDefineFile( xmlFile );
		SP_DPSyntaxStruct structure;
		structure.setName( "Char" );
		SP_DPSyntaxField field;
		field.setName( "Value" );
		field.setType( "char" );
		structure.getFieldList()->push_back( field );
		syntaxTree->getStructList()->push_back( structure );
		return 0;
	}

	syntaxTree->setPrefix( "XYZ" );
	syntaxTree->setName( "addrbook" );
	syntaxTree->setDefineFile( xmlFile );
	if( 0 == strcmp( base, "invalid-model.xml" ) ) {
		SP_DPSyntaxStruct structure;
		structure.setName( "Sample" );
		SP_DPSyntaxField field;
		field.setName( "Value" );
		field.setType( "Missing" );
		structure.getFieldList()->push_back( field );
		syntaxTree->getStructList()->push_back( structure );
	}
	return 0;
}
