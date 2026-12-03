/*
 * Copyright 2009 Stephen Liu
 * For license terms, see the file COPYING along with this library.
 */

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include <assert.h>

#include "spdpxml.hpp"

#include "spdpsyntax.hpp"

#include "spxml/spdomparser.hpp"
#include "spxml/spdomiterator.hpp"
#include "spxml/spxmlnode.hpp"
#include "spxml/spxmlhandle.hpp"

int SP_DPXmlUtils :: parse( const char * xmlFile, SP_DPSyntaxTree * syntaxTree )
{
	struct stat fileStat;

	if( 0 != stat( xmlFile, &fileStat ) ) {
		fprintf( stderr, "Invalid xml file: stat errno %d, %s\n", errno, strerror( errno ) );
		return -1;
	}

	FILE * fp = fopen( xmlFile, "r" );
	if( NULL == fp ) {
		fprintf( stderr, "Invalid xml file: fopen errno %d, %s\n", errno, strerror( errno ) );
		return -1;
	}

	char * fileContent = (char*)malloc( fileStat.st_size + 1 );
	memset( fileContent, 0, fileStat.st_size + 1 );
	fread( fileContent, fileStat.st_size, sizeof( char ), fp );

	fclose( fp );

	SP_XmlDomParser parser;
	parser.append( fileContent, fileStat.st_size );

	free( fileContent );

	if( NULL != parser.getError() ) {
		fprintf( stderr, "Invalid xml file: %s\n", parser.getError() );
		return -1;
	}

	if( NULL == parser.getDocument()->getRootElement() ) {
		fprintf( stderr, "Invalid xml file: empty document\n" );
		return -1;
	}

	syntaxTree->setDefineFile( xmlFile );

	SP_XmlElementNode * root = parser.getDocument()->getRootElement();

	if( 0 != strcmp( "metainfo", root->getName() ) ) {
		fprintf( stderr, "Invalid xml file: root is %s\n", root->getName() );
		return -1;
	}

	const char * prefix = root->getAttrValue( "prefix" );
	const char * name = root->getAttrValue( "service" );

	if( NULL == name ) name = root->getAttrValue( "filename" );

	if( NULL == prefix || NULL == name ) {
		fprintf( stderr, "Invalid xml file: prefix|name miss\n" );
		return -1;
	}

	syntaxTree->setPrefix( prefix );
	syntaxTree->setName( name );

	int ret = 0;

	const SP_XmlNodeList * children = root->getChildren();
	for( int i = 0; i < children->getLength(); i++ ) {
		if( SP_XmlNode::eELEMENT != children->get(i)->getType() ) continue;

		SP_DPSyntaxStruct structure;
		ret = parseStruct( children->get(i), &structure );
		if( 0 == ret ) {
			syntaxTree->getStructList()->push_back( structure );
			continue;
		}
		if( ret < 0 ) {
			fprintf( stderr, "Invalid xml file: struct element\n" );
			break;
		}

		SP_DPSyntaxFunction function;
		ret = parseFunction( children->get(i), &function );
		if( 0 == ret ) {
			syntaxTree->getFunctionList()->push_back( function );
		} else if( ret < 0 ) {
			fprintf( stderr, "Invalid xml file: function element\n" );
			break;
		} else {
			ret = 0;
		}
	}

	return ret;
}

int SP_DPXmlUtils :: parseField( SP_XmlNode * xmlNode, SP_DPSyntaxField * field )
{
	if( SP_XmlNode::eELEMENT != xmlNode->getType() ) return -1;

	SP_XmlElementNode * element = (SP_XmlElementNode*)xmlNode;

	if( 0 != strcmp( "field", element->getName() ) ) return -1;

	const char * name = element->getAttrValue( "name" );
	if( NULL == name ) return -1;

	field->setName( name );

	const char * id = element->getAttrValue( "id" );
	const char * type = element->getAttrValue( "type" );
	const char * arraySize = element->getAttrValue( "arraysize" );
	const char * referTo = element->getAttrValue( "referto" );
	const char * required = element->getAttrValue( "required" );

	if( NULL != id ) field->setId( atoi( id ) );
	if( NULL != type ) field->setType( type );
	if( NULL != arraySize ) field->setArraySize( atoi( arraySize ) );
	if( NULL != referTo ) field->setReferTo( referTo );
	if( NULL != required ) field->setRequired( atoi( required ) );

	const char * format = element->getAttrValue( "format" );
	if( NULL != format ) {
		// These sizes are stored as signed shorts in SP_DPMetaField_t.
		char * end = NULL;
		long capacity = arraySize ? strtol( arraySize, &end, 10 ) : 0;
		if( NULL == type || 0 != strcmp( type, "char" ) || capacity <= 0
				|| capacity > SHRT_MAX || *end != '\0'
				|| ( referTo && *referTo )
				|| ( 0 != strcmp( format, "text" ) && 0 != strcmp( format, "bytes" ) ) ) {
			fprintf( stderr, "Invalid format='%s' on field '%s': expected text or bytes on fixed char array\n", format, name );
			return -1;
		}
		field->setFixedBytes( 0 == strcmp( format, "bytes" ) );
	}

	return NULL != type ? 0 : -1;
}

int SP_DPXmlUtils :: parseStruct( SP_XmlNode * xmlNode, SP_DPSyntaxStruct * structure )
{
	if( SP_XmlNode::eELEMENT != xmlNode->getType() ) return -1;

	SP_XmlElementNode * element = (SP_XmlElementNode*)xmlNode;

	if( 0 != strcmp( "struct", element->getName() ) ) return 1;

	const char * name = element->getAttrValue( "name" );
	if( NULL == name ) return -1;

	structure->setName( name );

	const SP_XmlNodeList * children = element->getChildren();

	int ret = 0;

	for( int i = 0; i < children->getLength(); i++ ) {
		if( SP_XmlNode::eELEMENT != children->get(i)->getType() ) continue;

		SP_DPSyntaxField field;
		if( 0 == parseField( children->get(i), &field ) ) {
			structure->getFieldList()->push_back( field );
		} else {
			fprintf( stderr, "Invalid xml file: field element\n" );
			ret = -1;
			break;
		}
	}

	SP_DPSyntaxFieldVector * fieldList = structure->getFieldList();
	SP_DPSyntaxFieldVector::iterator fit = fieldList->begin();

	for( ; fieldList->end() != fit; ++fit ) {
		if( '\0' != *( fit->getReferTo() ) ) {
			SP_DPSyntaxFieldVector::iterator it = fieldList->begin();
			for( ; fieldList->end() != it; ++it ) {
				if( 0 == strcmp( it->getName(), fit->getReferTo() ) ) {
					it->setReferred( 1 );
					break;
				}
			}
		}
	}

	return ret;
}

int SP_DPXmlUtils :: parseFunction( SP_XmlNode * xmlNode, SP_DPSyntaxFunction * function )
{
	if( SP_XmlNode::eELEMENT != xmlNode->getType() ) return -1;

	SP_XmlElementNode * element = (SP_XmlElementNode*)xmlNode;
	if( 0 != strcmp( "function", element->getName() ) ) return 1;

	const char * name = element->getAttrValue( "name" );
	if( NULL == name || '\0' == name[0] ) {
		fprintf( stderr, "Invalid xml file: function name miss\n" );
		return -1;
	}
	function->setName( name );

	int hasRequest = 0, hasResponse = 0;
	const SP_XmlNodeList * children = element->getChildren();
	for( int i = 0; i < children->getLength(); i++ ) {
		if( SP_XmlNode::eELEMENT != children->get(i)->getType() ) continue;

		SP_XmlElementNode * child = (SP_XmlElementNode*)children->get(i);
		int isRequest = 0 == strcmp( "request", child->getName() );
		int isResponse = 0 == strcmp( "response", child->getName() );
		if( ! isRequest && ! isResponse ) {
			fprintf( stderr, "Invalid xml file: function %s child %s\n",
					name, child->getName() );
			return -1;
		}

		const char * type = child->getAttrValue( "type" );
		if( NULL == type || '\0' == type[0] ) {
			fprintf( stderr, "Invalid xml file: function %s %s type miss\n",
					name, isRequest ? "request" : "response" );
			return -1;
		}
		if( isRequest ) {
			function->setRequestType( type );
			hasRequest = 1;
		} else {
			function->setResponseType( type );
			hasResponse = 1;
		}
	}

	if( ! hasRequest || ! hasResponse ) {
		fprintf( stderr, "Invalid xml file: function %s request|response miss\n", name );
		return -1;
	}

	return 0;
}

