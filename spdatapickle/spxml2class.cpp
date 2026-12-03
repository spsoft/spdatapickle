/*
 * Copyright 2009 Stephen Liu
 * For license terms, see the file COPYING along with this library.
 */

#include <stdio.h>
#include <string.h>
#include <errno.h>

#include "spdpxml.hpp"
#include "spdpsyntax.hpp"
#include "spdpclasscode.hpp"
#include "spdpname.hpp"

#include "spjson/spjsonport.hpp"

void usage( const char * program )
{
	printf( "Usage: %s <xml file> <output dir>\n", program );
}

void printSyntaxTree( SP_DPSyntaxTree * syntaxTree )
{
	printf( "prefix = %s\n", syntaxTree->getPrefix() );
	printf( "name = %s\n", syntaxTree->getName() );

	SP_DPSyntaxStructVector * slist = syntaxTree->getStructList();
	SP_DPSyntaxStructVector::iterator sit = slist->begin();
	for( ; slist->end() != sit; ++sit ) {
		printf( "\nstruct = %s\n\n", sit->getName() );

		SP_DPSyntaxFieldVector * flist = sit->getFieldList();
		SP_DPSyntaxFieldVector::iterator fit = flist->begin();

		for( ; flist->end() != fit; ++fit ) {
			printf( "field { %s, %s, %d, \"%s\" }\n", fit->getName(), fit->getType(),
					fit->getArraySize(), fit->getReferTo() );

			printf( "\n" );
		}
	}
}

int main( int argc, char * argv[] )
{
	if( argc < 3 ) {
		usage( argv[0] );
		return -1;
	}

	const char * xmlFile = argv[1];
	const char * outputDir = argv[2];

	SP_DPSyntaxTree syntaxTree;
	if( 0 != SP_DPXmlUtils::parse( xmlFile, &syntaxTree ) ) {
		fprintf( stderr, "spxml2class: Failed to parse %s\n", xmlFile );
		return 1;
	}

	SP_DPNameRender nameRender( syntaxTree.getPrefix() );
	SP_DPClassCodeRender codeRender( &nameRender );
	if( 0 != codeRender.validate( &syntaxTree, stderr ) ) {
		fprintf( stderr, "spxml2class: Validation failed for %s\n", xmlFile );
		return 1;
	}

	char filename[ 256 ] = { 0 }, tmp[ 128 ] = { 0 };
	if( syntaxTree.isBuiltin() ) {
		snprintf( tmp, sizeof( tmp ), "spdpbuiltinclass" );
	} else {
		nameRender.getClassFileName( syntaxTree.getName(), tmp, sizeof( tmp ) );
	}

	// header file
	{
		snprintf( filename, sizeof( filename ), "%s/%s.hpp", outputDir, tmp );
		FILE * fp = fopen( filename, "w" );
		if( NULL == fp ) {
			fprintf( stderr, "spxml2class: Cannot open %s: %s\n", filename, strerror( errno ) );
			return 1;
		}
		codeRender.generateHeader( &syntaxTree, fp );
		fclose( fp );

		printf( "spxml2class: Build %s ... done\n", filename );
	}

	// cpp file
	{
		snprintf( filename, sizeof( filename ), "%s/%s.cpp", outputDir, tmp );
		FILE * fp = fopen( filename, "w" );
		if( NULL == fp ) {
			fprintf( stderr, "spxml2class: Cannot open %s: %s\n", filename, strerror( errno ) );
			return 1;
		}
		codeRender.generateCpp( &syntaxTree, fp );
		fclose( fp );

		printf( "spxml2class: Build %s ... done\n", filename );
	}

	//printSyntaxTree( &syntaxTree );

	return 0;
}

