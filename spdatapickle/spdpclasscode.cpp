/*
 * Copyright 2010 Stephen Liu
 * For license terms, see the file COPYING along with this library.
 */

#include "spdpclasscode.hpp"
#include "spdpname.hpp"
#include "spdpsyntax.hpp"

#include <string.h>
#include <ctype.h>

static void getClassParamName( SP_DPNameRender * nameRender,
		const char * fieldName, char * paramName, int size )
{
	static const char * keywords[] = {
		"and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break",
		"case", "catch", "char", "class", "compl", "const", "const_cast",
		"continue", "default", "delete", "do", "double", "dynamic_cast",
		"else", "enum", "explicit", "export", "extern", "false", "float",
		"for", "friend", "goto", "if", "inline", "int", "long", "mutable",
		"namespace", "new", "not", "not_eq", "operator", "or", "or_eq",
		"private", "protected", "public", "register", "reinterpret_cast",
		"return", "short", "signed", "sizeof", "static", "static_cast",
		"struct", "switch", "template", "this", "throw", "true", "try",
		"typedef", "typeid", "typename", "union", "unsigned", "using",
		"virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq",
		NULL
	};

	char rawName[128] = { 0 };
	nameRender->getParamName( fieldName, rawName, sizeof( rawName ) );
	for( int i = 0; NULL != keywords[i]; ++i ) {
		if( 0 == strcmp( rawName, keywords[i] ) ) {
			snprintf( paramName, size, "%sValue", rawName );
			return;
		}
	}
	strncpy( paramName, rawName, size - 1 );
	paramName[size - 1] = '\0';
}

static const char * getAccessorName( SP_DPSyntaxField * field )
{
	return 0 == strcmp( field->getInitalName(), "Impl" )
			? "ImplField" : field->getInitalName();
}

static void getClassOutputFileName( SP_DPNameRender * nameRender,
		SP_DPSyntaxTree * syntaxTree, char * filename, int size )
{
	if( syntaxTree->isBuiltin() ) {
		snprintf( filename, size, "spdpbuiltinclass" );
	} else {
		nameRender->getClassFileName( syntaxTree->getName(), filename, size );
	}
}

static SP_DPSyntaxStruct * findSyntaxStruct( SP_DPSyntaxTree * syntaxTree,
		const char * name )
{
	SP_DPSyntaxStructVector * slist = syntaxTree->getStructList();
	for( SP_DPSyntaxStructVector::iterator it = slist->begin();
			slist->end() != it; ++it ) {
		if( 0 == strcmp( name, it->getName() ) ) return &(*it);
	}
	return NULL;
}

static int isKnownFieldType( SP_DPNameRender * nameRender,
		SP_DPSyntaxTree * syntaxTree, const char * type )
{
	if( nameRender->isBaseType( type ) ) return 1;
	const char * rawType = '*' == type[0] ? type + 1 : type;
	return nameRender->isBuiltinType( rawType )
			|| NULL != findSyntaxStruct( syntaxTree, rawType );
}

static int isWrapperType( SP_DPNameRender * nameRender,
		SP_DPSyntaxTree * syntaxTree, const char * type )
{
	if( '*' == type[0] ) return 0;
	return nameRender->isBuiltinType( type )
			|| NULL != findSyntaxStruct( syntaxTree, type );
}

static int isIntegerCountType( SP_DPSyntaxField * field )
{
	static const char * integerTypes[] = {
		"char", "int16", "uint16", "int32", "uint32",
		"int64", "uint64", NULL
	};
	if( field->isPtr() || 0 != field->getArraySize() ) return 0;
	for( int i = 0; NULL != integerTypes[i]; ++i ) {
		if( 0 == strcmp( field->getType(), integerTypes[i] ) ) return 1;
	}
	return 0;
}

static int referenceCount( SP_DPSyntaxStruct * structure, const char * name )
{
	int count = 0;
	SP_DPSyntaxFieldVector * fields = structure->getFieldList();
	for( size_t i = 0; i < fields->size(); ++i ) {
		if( name[0] && 0 == strcmp( (*fields)[i].getReferTo(), name ) ) ++count;
	}
	return count;
}

static int isIdentifier( const char * name )
{
	if( '\0' == name[0] ) return 0;
	if( ! isalpha( (unsigned char)name[0] ) && '_' != name[0] ) return 0;
	for( int i = 1; '\0' != name[i]; ++i ) {
		if( ! isalnum( (unsigned char)name[i] ) && '_' != name[i] ) return 0;
	}
	return 1;
}

SP_DPClassCodeRender :: SP_DPClassCodeRender( SP_DPNameRender *nameRender )
{
	mNameRender = nameRender;
}

SP_DPClassCodeRender :: ~SP_DPClassCodeRender()
{
}

static int validateFunctionType( SP_DPNameRender * nameRender,
		SP_DPSyntaxTree * syntaxTree, SP_DPSyntaxFunction * function,
		const char * kind, const char * type, FILE * error )
{
	if( ! isKnownFieldType( nameRender, syntaxTree, type ) ) {
		fprintf( error, "class code validation: function '%s' %s type '%s' is unknown\n",
				function->getName(), kind, type );
		return 1;
	}
	if( ! isWrapperType( nameRender, syntaxTree, type ) ) {
		fprintf( error, "class code validation: function '%s' %s type '%s' must be a struct or builtin type\n",
				function->getName(), kind, type );
		return 1;
	}
	return 0;
}

int SP_DPClassCodeRender :: validate( SP_DPSyntaxTree * syntaxTree, FILE * error )
{
	int errors = 0;

	if( '\0' == syntaxTree->getName()[0] ) {
		fprintf( error, "class code validation: tree name is empty\n" );
		++errors;
	} else if( ! isIdentifier( syntaxTree->getName() ) ) {
		fprintf( error, "class code validation: tree name '%s' is not a valid identifier\n",
				syntaxTree->getName() );
		++errors;
	}
	if( '\0' != syntaxTree->getPrefix()[0]
			&& ! isIdentifier( syntaxTree->getPrefix() ) ) {
		fprintf( error, "class code validation: prefix '%s' is not a valid identifier\n",
				syntaxTree->getPrefix() );
		++errors;
	}

	SP_DPSyntaxStructVector * slist = syntaxTree->getStructList();
	for( size_t i = 0; i < slist->size(); ++i ) {
		SP_DPSyntaxStruct * structure = &(*slist)[i];
		const char * structName = structure->getName();
		if( '\0' == structName[0] ) {
			fprintf( error, "class code validation: struct name is empty\n" );
			++errors;
		} else if( ! isIdentifier( structName ) ) {
			fprintf( error, "class code validation: struct '%s' has an invalid identifier\n",
					structName );
			++errors;
		}

		for( size_t j = 0; j < i; ++j ) {
			SP_DPSyntaxStruct * other = &(*slist)[j];
			if( 0 == strcmp( structName, other->getName() ) ) {
				fprintf( error, "class code validation: duplicate struct '%s'\n", structName );
				++errors;
			}
			if( isIdentifier( structName ) && isIdentifier( other->getName() ) ) {
				char className[128] = { 0 }, otherClassName[128] = { 0 };
				mNameRender->getStructBaseName( structName, className, sizeof( className ) );
				mNameRender->getStructBaseName( other->getName(), otherClassName,
						sizeof( otherClassName ) );
				if( 0 == strcmp( className, otherClassName ) ) {
					fprintf( error, "class code validation: struct '%s' and '%s' generate duplicate class '%s'\n",
							other->getName(), structName, className );
					++errors;
				}
			}
		}

		SP_DPSyntaxFieldVector * flist = structure->getFieldList();
		for( size_t j = 0; j < flist->size(); ++j ) {
			SP_DPSyntaxField * field = &(*flist)[j];
			const char * fieldName = field->getName();
			if( '\0' == fieldName[0] ) {
				fprintf( error, "class code validation: struct '%s' has an empty field name\n",
						structName );
				++errors;
			} else if( ! isIdentifier( fieldName ) ) {
				fprintf( error, "class code validation: struct '%s' field '%s' has an invalid identifier\n",
						structName, fieldName );
				++errors;
			}
			if( ! isKnownFieldType( mNameRender, syntaxTree, field->getType() ) ) {
				fprintf( error, "class code validation: struct '%s' field '%s' has unknown custom type '%s'\n",
						structName, fieldName, field->getType() );
				++errors;
			}
			if( referenceCount( structure, fieldName ) > 1 ) {
				fprintf( error, "class code validation: struct '%s' count '%s' is shared by multiple referto fields\n", structName, fieldName );
				++errors;
			}
			if( field->getArraySize() < 0 ) {
				fprintf( error, "class code validation: struct '%s' field '%s' has negative arraysize %d\n",
						structName, fieldName, field->getArraySize() );
				++errors;
			}
			if( field->isPtr() && field->getArraySize() > 0 ) {
				fprintf( error, "class code validation: struct '%s' field '%s' is an unsupported pointer fixed array\n",
						structName, fieldName );
				++errors;
			}

			if( '\0' != field->getReferTo()[0] ) {
				if( ! field->isPtr() ) {
					fprintf( error, "class code validation: struct '%s' field '%s' uses referto '%s' on a non-pointer field\n",
							structName, fieldName, field->getReferTo() );
					++errors;
				}
				SP_DPSyntaxField * referTo = structure->findField( field->getReferTo() );
				if( NULL == referTo ) {
					fprintf( error, "class code validation: struct '%s' field '%s' referto '%s' does not exist\n",
							structName, fieldName, field->getReferTo() );
					++errors;
				} else if( ! mNameRender->isBaseType( field->getType() ) && 0 != strcmp( referTo->getType(), "int32" ) ) {
					fprintf( error, "class code validation: struct '%s' field '%s' requires an int32 struct list count '%s'\n",
							structName, fieldName, field->getReferTo() );
					++errors;
				} else if( ! isIntegerCountType( referTo ) ) {
					fprintf( error, "class code validation: struct '%s' field '%s' referto '%s' must be a non-pointer integer scalar\n",
							structName, fieldName, field->getReferTo() );
					++errors;
				}
			}

			for( size_t k = 0; k < j; ++k ) {
				SP_DPSyntaxField * other = &(*flist)[k];
				if( 0 == strcmp( fieldName, other->getName() ) ) {
					fprintf( error, "class code validation: struct '%s' field '%s' is duplicated\n",
							structName, fieldName );
					++errors;
				}
				const char * accessor = getAccessorName( field );
				const char * otherAccessor = getAccessorName( other );
				if( 0 == strcmp( accessor, otherAccessor ) ) {
					fprintf( error, "class code validation: struct '%s' field '%s' accessor 'get%s' conflicts with field '%s'\n",
							structName, fieldName, accessor, other->getName() );
					++errors;
				}
			}
		}
	}

	SP_DPSyntaxFunctionVector * functions = syntaxTree->getFunctionList();
	for( size_t i = 0; i < functions->size(); ++i ) {
		SP_DPSyntaxFunction * function = &(*functions)[i];
		const char * functionName = function->getName();
		if( '\0' == functionName[0] ) {
			fprintf( error, "class code validation: function name is empty\n" );
			++errors;
		} else if( ! isIdentifier( functionName ) ) {
			fprintf( error, "class code validation: function '%s' has an invalid identifier\n",
					functionName );
			++errors;
		}
		errors += validateFunctionType( mNameRender, syntaxTree, function,
				"request", function->getRequestType(), error );
		errors += validateFunctionType( mNameRender, syntaxTree, function,
				"response", function->getResponseType(), error );

		if( isIdentifier( functionName ) ) {
			char className[128] = { 0 };
			mNameRender->getStructBaseName( functionName, className, sizeof( className ) );
			for( size_t j = 0; j < slist->size(); ++j ) {
				SP_DPSyntaxStruct * structure = &(*slist)[j];
				if( ! isIdentifier( structure->getName() ) ) continue;
				char structClassName[128] = { 0 };
				mNameRender->getStructBaseName( structure->getName(), structClassName,
						sizeof( structClassName ) );
				if( 0 == strcmp( className, structClassName ) ) {
					fprintf( error, "class code validation: function '%s' generated class '%s' conflicts with struct '%s'\n",
							functionName, className, structure->getName() );
					++errors;
				}
			}
			for( size_t j = 0; j < i; ++j ) {
				SP_DPSyntaxFunction * other = &(*functions)[j];
				if( ! isIdentifier( other->getName() ) ) continue;
				char otherClassName[128] = { 0 };
				mNameRender->getStructBaseName( other->getName(), otherClassName,
						sizeof( otherClassName ) );
				if( 0 == strcmp( className, otherClassName ) ) {
					fprintf( error, "class code validation: function '%s' and '%s' generate duplicate class '%s'\n",
							other->getName(), functionName, className );
					++errors;
				}
			}
		}
	}

	return errors;
}

void SP_DPClassCodeRender :: generateHeader( SP_DPSyntaxTree * syntaxTree, FILE * writer )
{
	char filename[ 128 ] = { 0 }, structFile[ 128 ] = { 0 };
	getClassOutputFileName( mNameRender, syntaxTree, filename, sizeof( filename ) );
	if( ! syntaxTree->isBuiltin() ) {
		mNameRender->getFileName( syntaxTree->getName(), structFile, sizeof( structFile ) );
	}

	fprintf( writer, "/* %s.hpp\n", filename );
	fprintf( writer, "   Generated by spxml2class from %s\n\n", syntaxTree->getDefineFile() );
	fprintf( writer, "   !!! DO NOT EDIT !!!\n\n" );
	fprintf( writer, "*/\n\n" );

	fprintf( writer, "#pragma once\n\n" );
	fprintf( writer, "#include \"spdatapickle/spdplib.hpp\"\n" );
	if( syntaxTree->isBuiltin() ) {
		fprintf( writer, "#include \"spdatapickle/spdpbuiltin.hpp\"\n\n" );
	} else {
		fprintf( writer, "#include \"%s.hpp\"\n\n", structFile );
	}

	SP_DPSyntaxStructVector * slist = syntaxTree->getStructList();
	SP_DPSyntaxStructVector::iterator sit = slist->begin();

	/* Forward declarations make references to later structures usable. */
	for( ; slist->end() != sit; ++sit ) {
		char className[ 128 ] = { 0 };
		mNameRender->getStructBaseName( sit->getName(), className, sizeof( className ) );
		fprintf( writer, "class %s;\n", className );
	}
	fprintf( writer, "\n" );

	for( sit = slist->begin(); slist->end() != sit; ++sit ) {
		char className[ 128 ] = { 0 };
		mNameRender->getStructBaseName( sit->getName(), className, sizeof( className ) );
		fprintf( writer, "typedef SP_DPVector< %s_t, %s > %s_Fake_Vector;\n",
				className, className, className );
	}
	fprintf( writer, "\n" );

	for( sit = slist->begin(); slist->end() != sit; ++sit ) {
		generateDecl( &(*sit), writer );
	}

	SP_DPSyntaxFunctionVector * functions = syntaxTree->getFunctionList();
	for( SP_DPSyntaxFunctionVector::iterator it = functions->begin();
			functions->end() != it; ++it ) {
		generateFunctionDecl( &(*it), writer );
	}
}

void SP_DPClassCodeRender :: generateDecl( SP_DPSyntaxStruct * structure, FILE * writer )
{
	char className[ 128 ] = { 0 }, fakeName[ 128 ] = { 0 };

	mNameRender->getStructBaseName( structure->getName(), className, sizeof( className ) );
	mNameRender->getStructFakeName( structure->getName(), fakeName, sizeof( fakeName ) );

	fprintf( writer, "typedef struct tag%s %s_t;\n\n", fakeName, fakeName );

	fprintf( writer, "class %s {\n", className );
	fprintf( writer, "public:\n" );
	fprintf( writer, "\t%s();\n", className );
	fprintf( writer, "\t%s( %s_t * impl );\n", className, className );
	fprintf( writer, "\t%s( const %s & other );\n", className, className );
	fprintf( writer, "\t~%s();\n\n", className );

	fprintf( writer, "\t%s & operator=( const %s & other );\n\n", className, className );
	fprintf( writer, "\tvoid copyTo( %s_t * dest ) const;\n", className );
	fprintf( writer, "\t%s_t * getImpl() const;\n\n", className );

	SP_DPSyntaxFieldVector * flist = structure->getFieldList();
	SP_DPSyntaxFieldVector::iterator fit = flist->begin();

	for( ; flist->end() != fit; ++fit ) {
		generateAccessorDecl( structure, &(*fit), writer );
		fprintf( writer, "\n" );
	}

	fprintf( writer, "private:\n" );
	fprintf( writer, "\tvoid clearImpl();\n" );
	fprintf( writer, "\tvoid clearFake();\n\n" );
	fprintf( writer, "\t%s_t * mFake;\n", fakeName );
	fprintf( writer, "};\n\n" );
}

void SP_DPClassCodeRender :: generateFunctionDecl( SP_DPSyntaxFunction * function,
		FILE * writer )
{
	char className[128] = { 0 }, requestType[128] = { 0 }, responseType[128] = { 0 };
	mNameRender->getStructBaseName( function->getName(), className, sizeof( className ) );
	mNameRender->getStructBaseName( function->getRequestType(), requestType,
			sizeof( requestType ) );
	mNameRender->getStructBaseName( function->getResponseType(), responseType,
			sizeof( responseType ) );

	fprintf( writer, "class %s {\n", className );
	fprintf( writer, "public:\n" );
	fprintf( writer, "\t%s();\n", className );
	fprintf( writer, "\t~%s();\n\n", className );
	fprintf( writer, "\t%s * getRequest();\n", requestType );
	fprintf( writer, "\t%s * getResponse();\n\n", responseType );
	fprintf( writer, "private:\n" );
	fprintf( writer, "\t%s mRequest;\n", requestType );
	fprintf( writer, "\t%s mResponse;\n", responseType );
	fprintf( writer, "};\n\n" );
}

void SP_DPClassCodeRender :: generateAccessorDecl( SP_DPSyntaxStruct * structure,
		SP_DPSyntaxField * field, FILE * writer )
{
	if( referenceCount( structure, field->getName() ) ) return;
	char typeName[ 128 ] = { 0 }, rawTypeName[ 128 ] = { 0 };
	char structName[ 128 ] = { 0 }, paramName[ 128 ] = { 0 };
	const char * accessorName = getAccessorName( field );

	mNameRender->getTypeName( field->getType(), typeName, sizeof( typeName ) );
	mNameRender->getTypeRawName( field->getType(), rawTypeName, sizeof( rawTypeName ) );
	mNameRender->getStructBaseName( field->getType(), structName, sizeof( structName ) );
	getClassParamName( mNameRender, field->getName(), paramName, sizeof( paramName ) );

	if( mNameRender->isBaseType( field->getType() ) ) {
		if( field->isFixedBytes() ) {
			fprintf( writer, "\tbool set%s( const void * data, size_t size );\n", accessorName );
			fprintf( writer, "\tconst unsigned char * get%s( size_t & size ) const;\n", accessorName );
		} else if( field->getArraySize() > 0 ) {
			fprintf( writer, "\tvoid set%s( const %s * %s );\n",
					accessorName, typeName, paramName );
			fprintf( writer, "\t%s%s * get%s() const;\n",
					0 == strcmp( typeName, "char" ) ? "const " : "", typeName, accessorName );
		} else if( field->isPtr() ) {
			SP_DPSyntaxField * referTo = NULL;
			if( '\0' != field->getReferTo()[0] ) {
				referTo = structure->findField( field->getReferTo() );
			}

			if( NULL != referTo ) {
				char countTypeName[ 128 ] = { 0 };
				mNameRender->getTypeName( referTo->getType(), countTypeName, sizeof( countTypeName ) );
				fprintf( writer, "\tvoid set%s( const %s * data, %s len );\n",
						accessorName, rawTypeName, countTypeName );
				fprintf( writer, "\tconst %s * get%s( %s & size ) const;\n",
						rawTypeName, accessorName, countTypeName );
			} else {
				fprintf( writer, "\tvoid set%s( const %s * %s );\n",
						accessorName, rawTypeName, paramName );
				fprintf( writer, "\tconst %s * get%s() const;\n", rawTypeName, accessorName );
			}
		} else {
			fprintf( writer, "\tvoid set%s( const %s %s );\n",
					accessorName, typeName, paramName );
			fprintf( writer, "\t%s get%s() const;\n",
					typeName, accessorName );
		}
	} else if( field->isPtr() ) {
		fprintf( writer, "\t%s_Fake_Vector * get%s() const;\n",
				structName, accessorName );
	} else if( field->getArraySize() > 0 ) {
		fprintf( writer, "\tvoid set%s( const %s * %s );\n",
				accessorName, typeName, paramName );
		fprintf( writer, "\t%s * get%s() const;\n",
				typeName, accessorName );
	} else {
		fprintf( writer, "\tvoid set%s( const %s & %s );\n",
				accessorName, typeName, paramName );
		fprintf( writer, "\t%s * get%s() const;\n",
				typeName, accessorName );
	}
}

void SP_DPClassCodeRender :: generateCpp( SP_DPSyntaxTree * syntaxTree, FILE * writer )
{
	char filename[ 128 ] = { 0 }, structFile[ 128 ] = { 0 };
	getClassOutputFileName( mNameRender, syntaxTree, filename, sizeof( filename ) );
	if( ! syntaxTree->isBuiltin() ) {
		mNameRender->getFileName( syntaxTree->getName(), structFile, sizeof( structFile ) );
	}

	fprintf( writer, "/* %s.cpp\n", filename );
	fprintf( writer, "   Generated by spxml2class from %s\n\n", syntaxTree->getDefineFile() );
	fprintf( writer, "   !!! DO NOT EDIT !!!\n\n" );
	fprintf( writer, "*/\n\n" );

	fprintf( writer, "#include <stdlib.h>\n" );
	fprintf( writer, "#include <string.h>\n\n" );
	if( syntaxTree->isBuiltin() ) {
		fprintf( writer, "#include \"spdatapickle/spdpbuiltin.hpp\"\n" );
	} else {
		fprintf( writer, "#include \"%s.hpp\"\n", structFile );
	}
	fprintf( writer, "#include \"%s.hpp\"\n\n", filename );

	char pickleName[ 128 ] = { 0 }, metaInfoName[ 128 ] = { 0 };
	mNameRender->getPickleName( syntaxTree->getName(), pickleName, sizeof( pickleName ) );
	mNameRender->getMetaInfoName( syntaxTree->getName(), metaInfoName, sizeof( metaInfoName ) );

	SP_DPSyntaxStructVector * slist = syntaxTree->getStructList();
	SP_DPSyntaxStructVector::iterator sit = slist->begin();

	for( ; slist->end() != sit; ++sit ) {
		generateFake( &(*sit), writer );
		generateImpl( pickleName, metaInfoName, &(*sit), writer );
		fprintf( writer, "//============================================================\n\n" );
	}

	SP_DPSyntaxFunctionVector * functions = syntaxTree->getFunctionList();
	for( SP_DPSyntaxFunctionVector::iterator it = functions->begin();
			functions->end() != it; ++it ) {
		generateFunctionImpl( &(*it), writer );
	}
}

void SP_DPClassCodeRender :: generateFunctionImpl( SP_DPSyntaxFunction * function,
		FILE * writer )
{
	char className[128] = { 0 }, requestType[128] = { 0 }, responseType[128] = { 0 };
	mNameRender->getStructBaseName( function->getName(), className, sizeof( className ) );
	mNameRender->getStructBaseName( function->getRequestType(), requestType,
			sizeof( requestType ) );
	mNameRender->getStructBaseName( function->getResponseType(), responseType,
			sizeof( responseType ) );

	fprintf( writer, "%s :: %s()\n{\n}\n\n", className, className );
	fprintf( writer, "%s :: ~%s()\n{\n}\n\n", className, className );
	fprintf( writer, "%s * %s :: getRequest()\n", requestType, className );
	fprintf( writer, "{\n\treturn &mRequest;\n}\n\n" );
	fprintf( writer, "%s * %s :: getResponse()\n", responseType, className );
	fprintf( writer, "{\n\treturn &mResponse;\n}\n\n" );
}

void SP_DPClassCodeRender :: generateFake( SP_DPSyntaxStruct * structure, FILE * writer )
{
	char className[ 128 ] = { 0 }, fakeName[ 128 ] = { 0 };
	mNameRender->getStructBaseName( structure->getName(), className, sizeof( className ) );
	mNameRender->getStructFakeName( structure->getName(), fakeName, sizeof( fakeName ) );

	fprintf( writer, "\ntypedef struct tag%s {\n", fakeName );
	fprintf( writer, "\t%s_t * mImpl;\n", className );
	fprintf( writer, "\tbool mIsOwner;\n" );

	SP_DPSyntaxFieldVector * flist = structure->getFieldList();
	SP_DPSyntaxFieldVector::iterator fit = flist->begin();

	for( ; flist->end() != fit; ++fit ) {
		if( ! mNameRender->isBaseType( fit->getType() ) && fit->isPtr() ) {
			char typeName[ 128 ] = { 0 }, fieldName[ 128 ] = { 0 };
			mNameRender->getStructBaseName( fit->getType(), typeName, sizeof( typeName ) );
			mNameRender->getFieldName( fit->getName(), fieldName, sizeof( fieldName ) );
			fprintf( writer, "\t%s_Fake_Vector * %s;\n", typeName, fieldName );
		}
	}

	fprintf( writer, "} %s_t;\n\n", fakeName );
}

void SP_DPClassCodeRender :: generateImpl( const char * pickleName,
		const char * metaInfoName, SP_DPSyntaxStruct * structure, FILE * writer )
{
	char className[ 128 ] = { 0 }, fakeName[ 128 ] = { 0 };
	mNameRender->getStructBaseName( structure->getName(), className, sizeof( className ) );
	mNameRender->getStructFakeName( structure->getName(), fakeName, sizeof( fakeName ) );

	fprintf( writer, "%s :: %s()\n", className, className );
	fprintf( writer, "{\n" );
	fprintf( writer, "\tmFake = (%s_t*)calloc( 1, sizeof( %s_t ) );\n", fakeName, fakeName );
	fprintf( writer, "\tif( NULL == mFake ) return;\n" );
	fprintf( writer, "\tmFake->mIsOwner = true;\n" );
	fprintf( writer, "\tmFake->mImpl = (%s_t*)calloc( 1, sizeof( %s_t ) );\n", className, className );
	fprintf( writer, "}\n\n" );

	fprintf( writer, "%s :: %s( %s_t * impl )\n", className, className, className );
	fprintf( writer, "{\n" );
	fprintf( writer, "\tmFake = (%s_t*)calloc( 1, sizeof( %s_t ) );\n", fakeName, fakeName );
	fprintf( writer, "\tif( NULL == mFake ) return;\n" );
	fprintf( writer, "\tif( NULL == impl ) {\n" );
	fprintf( writer, "\t\tmFake->mIsOwner = true;\n" );
	fprintf( writer, "\t\tmFake->mImpl = (%s_t*)calloc( 1, sizeof( %s_t ) );\n", className, className );
	fprintf( writer, "\t} else {\n" );
	fprintf( writer, "\t\tmFake->mIsOwner = false;\n" );
	fprintf( writer, "\t\tmFake->mImpl = impl;\n" );
	fprintf( writer, "\t}\n" );
	fprintf( writer, "}\n\n" );

	fprintf( writer, "%s :: ~%s()\n", className, className );
	fprintf( writer, "{\n" );
	fprintf( writer, "\tif( NULL == mFake ) return;\n" );
	fprintf( writer, "\tclearFake();\n" );
	fprintf( writer, "\tif( mFake->mIsOwner ) clearImpl();\n" );
	fprintf( writer, "\tfree( mFake );\n" );
	fprintf( writer, "\tmFake = NULL;\n" );
	fprintf( writer, "}\n\n" );

	fprintf( writer, "void %s :: clearImpl()\n", className );
	fprintf( writer, "{\n" );
	fprintf( writer, "\tif( NULL == mFake || NULL == mFake->mImpl ) return;\n" );
	fprintf( writer, "\t%s::freeFields( *mFake->mImpl );\n", pickleName );
	fprintf( writer, "\tfree( mFake->mImpl );\n" );
	fprintf( writer, "\tmFake->mImpl = NULL;\n" );
	fprintf( writer, "}\n\n" );

	fprintf( writer, "void %s :: clearFake()\n", className );
	fprintf( writer, "{\n" );
	fprintf( writer, "\tif( NULL == mFake ) return;\n" );
	SP_DPSyntaxFieldVector * flist = structure->getFieldList();
	SP_DPSyntaxFieldVector::iterator fit = flist->begin();
	for( ; flist->end() != fit; ++fit ) {
		if( ! mNameRender->isBaseType( fit->getType() ) && fit->isPtr() ) {
			char fieldName[ 128 ] = { 0 };
			mNameRender->getFieldName( fit->getName(), fieldName, sizeof( fieldName ) );
			fprintf( writer, "\tif( NULL != mFake->%s ) {\n", fieldName );
			fprintf( writer, "\t\tdelete mFake->%s;\n", fieldName );
			fprintf( writer, "\t\tmFake->%s = NULL;\n", fieldName );
			fprintf( writer, "\t}\n" );
		}
	}
	fprintf( writer, "}\n\n" );

	fprintf( writer, "%s :: %s( const %s & other )\n", className, className, className );
	fprintf( writer, "{\n" );
	fprintf( writer, "\tmFake = NULL;\n" );
	fprintf( writer, "\toperator=( other );\n" );
	fprintf( writer, "}\n\n" );

	generateEval( pickleName, structure, writer );

	fprintf( writer, "void %s :: copyTo( %s_t * dest ) const\n", className, className );
	fprintf( writer, "{\n" );
	fprintf( writer, "\tif( NULL == dest || NULL == mFake || NULL == mFake->mImpl ) return;\n" );
	fprintf( writer, "\tif( dest == mFake->mImpl ) return;\n" );
	fprintf( writer, "\t%s::deepCopy( mFake->mImpl, dest );\n", pickleName );
	fprintf( writer, "}\n\n" );

	fprintf( writer, "%s_t * %s :: getImpl() const\n", className, className );
	fprintf( writer, "{\n" );
	fprintf( writer, "\treturn NULL != mFake ? mFake->mImpl : NULL;\n" );
	fprintf( writer, "}\n\n" );

	for( fit = flist->begin(); flist->end() != fit; ++fit ) {
		generateAccessorImpl( className, metaInfoName, structure, &(*fit), writer );
	}
}

void SP_DPClassCodeRender :: generateEval( const char * pickleName,
		SP_DPSyntaxStruct * structure, FILE * writer )
{
	char className[ 128 ] = { 0 }, fakeName[ 128 ] = { 0 };
	mNameRender->getStructBaseName( structure->getName(), className, sizeof( className ) );
	mNameRender->getStructFakeName( structure->getName(), fakeName, sizeof( fakeName ) );

	fprintf( writer, "%s & %s :: operator=( const %s & other )\n", className, className, className );
	fprintf( writer, "{\n" );
	fprintf( writer, "\tif( this == &other ) return *this;\n\n" );
	fprintf( writer, "\tif( NULL == mFake ) {\n" );
	fprintf( writer, "\t\tmFake = (%s_t*)calloc( 1, sizeof( %s_t ) );\n", fakeName, fakeName );
	fprintf( writer, "\t\tif( NULL == mFake ) return *this;\n" );
	fprintf( writer, "\t}\n\n" );
	fprintf( writer, "\t%s_t * newImpl = (%s_t*)calloc( 1, sizeof( %s_t ) );\n",
			className, className, className );
	fprintf( writer, "\tif( NULL == newImpl ) return *this;\n" );
	fprintf( writer, "\tif( NULL != other.mFake && NULL != other.mFake->mImpl ) {\n" );
	fprintf( writer, "\t\t%s::deepCopy( other.mFake->mImpl, newImpl );\n", pickleName );
	fprintf( writer, "\t}\n\n" );
	fprintf( writer, "\tclearFake();\n" );
	fprintf( writer, "\tif( mFake->mIsOwner ) clearImpl();\n" );
	fprintf( writer, "\tmFake->mIsOwner = true;\n" );
	fprintf( writer, "\tmFake->mImpl = newImpl;\n\n" );
	fprintf( writer, "\treturn *this;\n" );
	fprintf( writer, "}\n\n" );
}

void SP_DPClassCodeRender :: generateAccessorImpl( const char * className,
		const char * metaInfoName, SP_DPSyntaxStruct * structure,
		SP_DPSyntaxField * field, FILE * writer )
{
	if( referenceCount( structure, field->getName() ) ) return;
	char typeName[ 128 ] = { 0 }, rawTypeName[ 128 ] = { 0 }, structName[ 128 ] = { 0 };
	char fieldName[ 128 ] = { 0 }, paramName[ 128 ] = { 0 };
	const char * accessorName = getAccessorName( field );

	mNameRender->getTypeName( field->getType(), typeName, sizeof( typeName ) );
	mNameRender->getTypeRawName( field->getType(), rawTypeName, sizeof( rawTypeName ) );
	mNameRender->getStructBaseName( field->getType(), structName, sizeof( structName ) );
	mNameRender->getFieldName( field->getName(), fieldName, sizeof( fieldName ) );
	getClassParamName( mNameRender, field->getName(), paramName, sizeof( paramName ) );

	if( mNameRender->isBaseType( field->getType() ) ) {
		if( field->isFixedBytes() ) {
			fprintf( writer, "bool %s :: set%s( const void * data, size_t size )\n{\n", className, accessorName );
			fprintf( writer, "\tif( NULL == data || size != sizeof( mFake->mImpl->%s ) ) return false;\n", fieldName );
			fprintf( writer, "\tmemmove( mFake->mImpl->%s, data, size );\n\treturn true;\n}\n\n", fieldName );
			fprintf( writer, "const unsigned char * %s :: get%s( size_t & size ) const\n{\n", className, accessorName );
			fprintf( writer, "\tsize = sizeof( mFake->mImpl->%s );\n\treturn (const unsigned char *)mFake->mImpl->%s;\n}\n\n", fieldName, fieldName );
		} else if( field->getArraySize() > 0 && 0 == strcmp( typeName, "char" ) ) {
			fprintf( writer, "void %s :: set%s( const char * text )\n{\n", className, accessorName );
			fprintf( writer, "\tchar * dest = mFake->mImpl->%s;\n\tconst size_t capacity = sizeof( mFake->mImpl->%s );\n", fieldName, fieldName );
			fprintf( writer, "\tsize_t len = 0;\n\twhile( text && len < capacity - 1 && text[len] ) ++len;\n" );
			fprintf( writer, "\tif( len ) memmove( dest, text, len );\n\tmemset( dest + len, 0, capacity - len );\n}\n\n" );
			fprintf( writer, "const char * %s :: get%s() const\n{\n\treturn mFake->mImpl->%s;\n}\n\n", className, accessorName, fieldName );
		} else if( field->getArraySize() > 0 ) {
			fprintf( writer, "void %s :: set%s( const %s * %s )\n",
					className, accessorName, typeName, paramName );
			fprintf( writer, "{\n" );
			fprintf( writer, "\tif( NULL != %s ) {\n", paramName );
			fprintf( writer, "\t\tmemcpy( mFake->mImpl->%s, %s, sizeof( mFake->mImpl->%s ) );\n",
					fieldName, paramName, fieldName );
			fprintf( writer, "\t} else {\n" );
			fprintf( writer, "\t\tmemset( mFake->mImpl->%s, 0, sizeof( mFake->mImpl->%s ) );\n",
					fieldName, fieldName );
			fprintf( writer, "\t}\n" );
			fprintf( writer, "}\n\n" );

			fprintf( writer, "%s * %s :: get%s() const\n",
					typeName, className, accessorName );
			fprintf( writer, "{\n\treturn mFake->mImpl->%s;\n}\n\n", fieldName );
		} else if( field->isPtr() ) {
			SP_DPSyntaxField * referTo = NULL;
			if( '\0' != field->getReferTo()[0] ) {
				referTo = structure->findField( field->getReferTo() );
			}

			if( NULL != referTo ) {
				char countTypeName[ 128 ] = { 0 }, countFieldName[ 128 ] = { 0 };
				mNameRender->getTypeName( referTo->getType(), countTypeName, sizeof( countTypeName ) );
				mNameRender->getFieldName( referTo->getName(), countFieldName, sizeof( countFieldName ) );
				fprintf( writer, "const %s * %s :: get%s( %s & size ) const\n{\n",
						rawTypeName, className, accessorName, countTypeName );
				fprintf( writer, "\tsize = mFake->mImpl->%s;\n\treturn mFake->mImpl->%s;\n}\n\n", countFieldName, fieldName );
				fprintf( writer, "void %s :: set%s( const %s * data, %s len )\n{\n",
						className, accessorName, rawTypeName, countTypeName );
				fprintf( writer, "\t%s * newValue = NULL;\n", rawTypeName );
				fprintf( writer, "\tif( data && len > 0 ) {\n" );
				fprintf( writer, "\t\tnewValue = (%s *)calloc( (size_t)len, sizeof( %s ) );\n", rawTypeName, rawTypeName );
				fprintf( writer, "\t\tif( !newValue ) return;\n" );
				fprintf( writer, "\t\tmemcpy( newValue, data, sizeof( %s ) * (size_t)len );\n\t}\n", rawTypeName );
				fprintf( writer, "\tfree( mFake->mImpl->%s );\n", fieldName );
				fprintf( writer, "\tmFake->mImpl->%s = newValue;\n", fieldName );
				fprintf( writer, "\tmFake->mImpl->%s = newValue ? len : 0;\n}\n\n", countFieldName );
				return;
			} else if( 0 == strcmp( rawTypeName, "char" ) ) {
				fprintf( writer, "void %s :: set%s( const char * %s )\n",
						className, accessorName, paramName );
				fprintf( writer, "{\n" );
				fprintf( writer, "\tchar * newValue = NULL;\n" );
				fprintf( writer, "\tif( NULL != %s ) newValue = strdup( %s );\n", paramName, paramName );
				fprintf( writer, "\tfree( mFake->mImpl->%s );\n", fieldName );
				fprintf( writer, "\tmFake->mImpl->%s = newValue;\n", fieldName );
				fprintf( writer, "}\n\n" );
			} else {
				fprintf( writer, "void %s :: set%s( const %s * %s )\n",
						className, accessorName, rawTypeName, paramName );
				fprintf( writer, "{\n" );
				fprintf( writer, "\t%s * newValue = NULL;\n", rawTypeName );
				fprintf( writer, "\tif( NULL != %s ) {\n", paramName );
				fprintf( writer, "\t\tnewValue = (%s *)malloc( sizeof( %s ) );\n", rawTypeName, rawTypeName );
				fprintf( writer, "\t\tif( NULL != newValue ) memcpy( newValue, %s, sizeof( %s ) );\n",
						paramName, rawTypeName );
				fprintf( writer, "\t}\n" );
				fprintf( writer, "\tfree( mFake->mImpl->%s );\n", fieldName );
				fprintf( writer, "\tmFake->mImpl->%s = newValue;\n", fieldName );
				fprintf( writer, "}\n\n" );
			}

			fprintf( writer, "const %s * %s :: get%s() const\n",
					rawTypeName, className, accessorName );
			fprintf( writer, "{\n\treturn mFake->mImpl->%s;\n}\n\n", fieldName );
		} else {
			fprintf( writer, "void %s :: set%s( const %s %s )\n",
					className, accessorName, typeName, paramName );
			fprintf( writer, "{\n\tmFake->mImpl->%s = %s;\n}\n\n", fieldName, paramName );

			fprintf( writer, "%s %s :: get%s() const\n",
					typeName, className, accessorName );
			fprintf( writer, "{\n\treturn mFake->mImpl->%s;\n}\n\n", fieldName );
		}
	} else if( field->isPtr() ) {
		char countFieldName[ 128 ] = { 0 };
		if( '\0' != field->getReferTo()[0] ) {
			SP_DPSyntaxField * referTo = structure->findField( field->getReferTo() );
			if( NULL != referTo ) {
				mNameRender->getFieldName( referTo->getName(), countFieldName, sizeof( countFieldName ) );
			}
		}

		fprintf( writer, "%s_Fake_Vector * %s :: get%s() const\n",
				structName, className, accessorName );
		fprintf( writer, "{\n" );
		fprintf( writer, "\tif( NULL == mFake->%s ) {\n", fieldName );
		fprintf( writer, "\t\tmFake->%s = new %s_Fake_Vector(\n", fieldName, structName );
		if( '\0' == countFieldName[0] ) {
			fprintf( writer, "\t\t\t&( mFake->mImpl->%s ), NULL, %d );\n",
					fieldName, field->getArraySize() );
		} else {
			fprintf( writer, "\t\t\t&( mFake->mImpl->%s ), &( mFake->mImpl->%s ), %d );\n",
					fieldName, countFieldName, field->getArraySize() );
		}
		fprintf( writer, "\t}\n" );
		fprintf( writer, "\treturn mFake->%s;\n", fieldName );
		fprintf( writer, "}\n\n" );
	} else {
		char typeEnum[ 128 ] = { 0 };
		mNameRender->getTypeEnum( field->getType(), typeEnum, sizeof( typeEnum ) );

		if( field->getArraySize() > 0 ) {
			fprintf( writer, "void %s :: set%s( const %s * %s )\n",
					className, accessorName, typeName, paramName );
			fprintf( writer, "{\n" );
			fprintf( writer, "\tif( %s == mFake->mImpl->%s ) return;\n", paramName, fieldName );
			fprintf( writer, "\tSP_DPAlloc alloc( %s );\n", metaInfoName );
			fprintf( writer, "\tfor( int i = 0; i < %d; i++ ) {\n", field->getArraySize() );
			fprintf( writer, "\t\talloc.free( &( mFake->mImpl->%s[i] ), sizeof( %s ), %s );\n",
					fieldName, typeName, typeEnum );
			fprintf( writer, "\t\tif( NULL != %s ) {\n", paramName );
			fprintf( writer, "\t\t\talloc.deepCopy( %s + i, sizeof( %s ), %s,\n",
					paramName, typeName, typeEnum );
			fprintf( writer, "\t\t\t\t\t&( mFake->mImpl->%s[i] ), sizeof( %s ) );\n",
					fieldName, typeName );
			fprintf( writer, "\t\t} else {\n" );
			fprintf( writer, "\t\t\tmemset( &( mFake->mImpl->%s[i] ), 0, sizeof( %s ) );\n",
					fieldName, typeName );
			fprintf( writer, "\t\t}\n\t}\n" );
			fprintf( writer, "}\n\n" );

			fprintf( writer, "%s * %s :: get%s() const\n",
					typeName, className, accessorName );
			fprintf( writer, "{\n\treturn mFake->mImpl->%s;\n}\n\n", fieldName );
		} else {
			fprintf( writer, "void %s :: set%s( const %s & %s )\n",
					className, accessorName, typeName, paramName );
			fprintf( writer, "{\n" );
			fprintf( writer, "\tif( &%s == &( mFake->mImpl->%s ) ) return;\n", paramName, fieldName );
			fprintf( writer, "\tSP_DPAlloc alloc( %s );\n", metaInfoName );
			fprintf( writer, "\talloc.free( &( mFake->mImpl->%s ), sizeof( %s ), %s );\n",
					fieldName, typeName, typeEnum );
			fprintf( writer, "\talloc.deepCopy( &%s, sizeof( %s ), %s,\n",
					paramName, typeName, typeEnum );
			fprintf( writer, "\t\t\t&( mFake->mImpl->%s ), sizeof( %s ) );\n",
					fieldName, typeName );
			fprintf( writer, "}\n\n" );

			fprintf( writer, "%s * %s :: get%s() const\n",
					typeName, className, accessorName );
			fprintf( writer, "{\n\treturn &( mFake->mImpl->%s );\n}\n\n", fieldName );
		}
	}
}
