#include <stdio.h>
#include <stdlib.h>

#include "spdpsyntax.hpp"
#include "spdpname.hpp"
#include "spdpclasscode.hpp"

static void addField( SP_DPSyntaxStruct * s, int id, const char * name,
		const char * type, int arraySize = 0, const char * referTo = "" )
{
	SP_DPSyntaxField field;
	field.setId( id );
	field.setName( name );
	field.setType( type );
	field.setArraySize( arraySize );
	field.setReferTo( referTo );
	s->getFieldList()->push_back( field );
}

static void addAddrbookTree( SP_DPSyntaxTree * tree )
{
	tree->setPrefix( "XYZ" );
	tree->setName( "addrbook" );
	tree->setDefineFile( "addrbook.xml" );

	SP_DPSyntaxStruct phone;
	phone.setName( "PhoneNumber" );
	addField( &phone, 1, "Type", "char", 10 );
	addField( &phone, 2, "Primary", "int32" );
	addField( &phone, 3, "Content", "*char" );
	tree->getStructList()->push_back( phone );

	SP_DPSyntaxStruct email;
	email.setName( "Email" );
	addField( &email, 1, "Type", "char", 10 );
	addField( &email, 2, "Address", "*char" );
	addField( &email, 3, "Nickname", "*char" );
	tree->getStructList()->push_back( email );

	SP_DPSyntaxStruct contact;
	contact.setName( "Contact" );
	addField( &contact, 1, "Name", "*char" );
	addField( &contact, 2, "Image", "SP_DPBuffer" );
	addField( &contact, 3, "EmailList", "*Email", 0, "EmailCount" );
	addField( &contact, 4, "EmailCount", "int32" );
	addField( &contact, 5, "PhoneCount", "int32" );
	addField( &contact, 6, "PhoneList", "*PhoneNumber", 0, "PhoneCount" );
	addField( &contact, 7, "LuckNumber", "SP_DPInt32List" );
	tree->getStructList()->push_back( contact );

	SP_DPSyntaxFunction getContact;
	getContact.setName( "getContact" );
	getContact.setRequestType( "SP_DPString" );
	getContact.setResponseType( "Contact" );
	tree->getFunctionList()->push_back( getContact );
}

static void addDynamicTree( SP_DPSyntaxTree * tree )
{
	tree->setPrefix( "XYZ" );
	tree->setName( "dynamic" );
	tree->setDefineFile( "dynamic.xml" );

	SP_DPSyntaxStruct dynamic;
	dynamic.setName( "Dynamic" );
	addField( &dynamic, 1, "Blob", "*char", 0, "BlobSize" );
	addField( &dynamic, 2, "BlobSize", "int32" );
	addField( &dynamic, 3, "Numbers", "*int32", 0, "NumberCount" );
	addField( &dynamic, 4, "NumberCount", "int32" );
	addField( &dynamic, 5, "Single", "*int32" );
	addField( &dynamic, 6, "Fixed", "char", 4 );
	dynamic.findField( "Fixed" )->setFixedBytes( true );
	addField( &dynamic, 7, "Buffers", "SP_DPBuffer", 2 );
	tree->getStructList()->push_back( dynamic );
}

static void addTypesTree( SP_DPSyntaxTree * tree )
{
	tree->setPrefix( "XYZ" );
	tree->setName( "types" );
	tree->setDefineFile( "types.xml" );

	SP_DPSyntaxStruct types;
	types.setName( "Types" );
	addField( &types, 1, "Char", "char" );
	addField( &types, 2, "Int16", "int16" );
	addField( &types, 3, "UInt16", "uint16" );
	addField( &types, 4, "Int32", "int32" );
	addField( &types, 5, "UInt32", "uint32" );
	addField( &types, 6, "Int64", "int64" );
	addField( &types, 7, "UInt64", "uint64" );
	addField( &types, 8, "Float", "float" );
	addField( &types, 9, "Double", "double" );
	addField( &types, 10, "FixedChar", "char", 3 );
	addField( &types, 11, "FixedInt16", "int16", 2 );
	addField( &types, 12, "FixedUInt16", "uint16", 2 );
	addField( &types, 13, "FixedInt32", "int32", 2 );
	addField( &types, 14, "FixedUInt32", "uint32", 2 );
	addField( &types, 15, "FixedInt64", "int64", 2 );
	addField( &types, 16, "FixedUInt64", "uint64", 2 );
	addField( &types, 17, "FixedFloat", "float", 2 );
	addField( &types, 18, "FixedDouble", "double", 2 );
	addField( &types, 19, "Impl", "int32" );
	tree->getStructList()->push_back( types );
}

static void addPointerPair( SP_DPSyntaxStruct * s, int * id,
		const char * singleName, const char * listName, const char * type )
{
	char countName[128] = { 0 };
	snprintf( countName, sizeof( countName ), "%sCount", listName );
	addField( s, (*id)++, singleName, type );
	addField( s, (*id)++, listName, type, 0, countName );
	addField( s, (*id)++, countName, "int32" );
}

static void addMatrixTree( SP_DPSyntaxTree * tree )
{
	tree->setPrefix( "XYZ" );
	tree->setName( "matrix" );
	tree->setDefineFile( "matrix.xml" );

	SP_DPSyntaxStruct matrix;
	matrix.setName( "Matrix" );
	int id = 1;
	addField( &matrix, id++, "Text", "*char" );
	addField( &matrix, id++, "Blob", "*char", 0, "BlobCount" );
	addField( &matrix, id++, "BlobCount", "int32" );
	addPointerPair( &matrix, &id, "SingleInt16", "Int16List", "*int16" );
	addPointerPair( &matrix, &id, "SingleUInt16", "UInt16List", "*uint16" );
	addPointerPair( &matrix, &id, "SingleInt32", "Int32List", "*int32" );
	addPointerPair( &matrix, &id, "SingleUInt32", "UInt32List", "*uint32" );
	addPointerPair( &matrix, &id, "SingleInt64", "Int64List", "*int64" );
	addPointerPair( &matrix, &id, "SingleUInt64", "UInt64List", "*uint64" );
	addPointerPair( &matrix, &id, "SingleFloat", "FloatList", "*float" );
	addPointerPair( &matrix, &id, "SingleDouble", "DoubleList", "*double" );
	tree->getStructList()->push_back( matrix );
}

static void addBuiltinTree( SP_DPSyntaxTree * tree )
{
	tree->setPrefix( "SP_DP" );
	tree->setName( "builtin" );
	tree->setDefineFile( "builtin.xml" );

	struct BuiltinField { const char * name; const char * type; const char * referTo; };
	struct BuiltinStruct { const char * name; const BuiltinField * fields; int count; };

	static const BuiltinField scalar[] = { { "Value", "", "" } };
	static const BuiltinField stringFields[] = { { "String", "*char", "" } };
	static const BuiltinField stringList[] = {
		{ "List", "*String", "Count" }, { "Count", "int32", "" } };
	static const BuiltinField buffer[] = {
		{ "Buffer", "*char", "Size" }, { "Size", "int32", "" } };
	static const BuiltinField int32List[] = {
		{ "List", "*int32", "Count" }, { "Count", "int32", "" } };
	static const BuiltinField uint32List[] = {
		{ "List", "*uint32", "Count" }, { "Count", "int32", "" } };
	static const BuiltinField int64List[] = {
		{ "List", "*int64", "Count" }, { "Count", "int32", "" } };
	static const BuiltinField uint64List[] = {
		{ "List", "*uint64", "Count" }, { "Count", "int32", "" } };
	static const BuiltinField rpcError[] = {
		{ "code", "int32", "" }, { "message", "*char", "" } };

	static const BuiltinStruct builtins[] = {
		{ "Char", scalar, 1 }, { "Int16", scalar, 1 },
		{ "UInt16", scalar, 1 }, { "Int32", scalar, 1 },
		{ "UInt32", scalar, 1 }, { "Int64", scalar, 1 },
		{ "UInt64", scalar, 1 }, { "Float", scalar, 1 },
		{ "Double", scalar, 1 }, { "String", stringFields, 1 },
		{ "StringList", stringList, 2 }, { "Buffer", buffer, 2 },
		{ "Int32List", int32List, 2 }, { "UInt32List", uint32List, 2 },
		{ "Int64List", int64List, 2 }, { "UInt64List", uint64List, 2 },
		{ "RpcError", rpcError, 2 }
	};
	static const char * scalarTypes[] = {
		"char", "int16", "uint16", "int32", "uint32",
		"int64", "uint64", "float", "double" };

	for( int i = 0; i < 17; ++i ) {
		SP_DPSyntaxStruct s;
		s.setName( builtins[i].name );
		for( int j = 0; j < builtins[i].count; ++j ) {
			const char * type = builtins[i].fields[j].type;
			if( 0 == builtins[i].fields[j].type[0] ) type = scalarTypes[i];
			addField( &s, j + 1, builtins[i].fields[j].name, type, 0,
					builtins[i].fields[j].referTo );
		}
		tree->getStructList()->push_back( s );
	}
}

static void addBuiltinUseTree( SP_DPSyntaxTree * tree )
{
	tree->setPrefix( "XYZ" );
	tree->setName( "builtinuse" );
	tree->setDefineFile( "builtinuse.xml" );

	SP_DPSyntaxStruct empty;
	empty.setName( "Empty" );
	tree->getStructList()->push_back( empty );

	SP_DPSyntaxStruct nested;
	nested.setName( "Nested" );
	addField( &nested, 1, "Value", "int32" );
	tree->getStructList()->push_back( nested );

	SP_DPSyntaxStruct node;
	node.setName( "Node" );
	addField( &node, 1, "Children", "*Node", 0, "ChildCount" );
	addField( &node, 2, "ChildCount", "int32" );
	tree->getStructList()->push_back( node );

	SP_DPSyntaxStruct use;
	use.setName( "Container" );
	addField( &use, 1, "Buffers", "*SP_DPBuffer", 0, "BufferCount" );
	addField( &use, 2, "BufferCount", "int32" );
	addField( &use, 3, "Lists", "*SP_DPInt32List", 0, "ListCount" );
	addField( &use, 4, "ListCount", "int32" );
	addField( &use, 5, "Single", "Nested" );
	addField( &use, 6, "Fixed", "Nested", 2 );
	addField( &use, 7, "Items", "*Nested", 0, "ItemCount" );
	addField( &use, 8, "ItemCount", "int32" );
	addField( &use, 9, "Detached", "*Nested" );
	addField( &use, 10, "Error", "SP_DPRpcError" );
	tree->getStructList()->push_back( use );
}

static int generate( SP_DPSyntaxTree * tree, const char * outDir )
{
	SP_DPNameRender names( tree->getPrefix() );
	SP_DPClassCodeRender render( &names );
	if( 0 != render.validate( tree, stderr ) ) return 1;
	char base[128] = { 0 };
	char path[256] = { 0 };
	if( tree->isBuiltin() ) {
		snprintf( base, sizeof( base ), "spdpbuiltinclass" );
	} else {
		names.getClassFileName( tree->getName(), base, sizeof( base ) );
	}

	snprintf( path, sizeof( path ), "%s/%s.hpp", outDir, base );
	FILE * hpp = fopen( path, "w" );
	if( NULL == hpp ) return 1;
	render.generateHeader( tree, hpp );
	fclose( hpp );

	snprintf( path, sizeof( path ), "%s/%s.cpp", outDir, base );
	FILE * cpp = fopen( path, "w" );
	if( NULL == cpp ) return 1;
	render.generateCpp( tree, cpp );
	fclose( cpp );
	return 0;
}

int main( int argc, char ** argv )
{
	if( argc != 2 ) return 2;
	SP_DPSyntaxTree addrbook;
	addAddrbookTree( &addrbook );
	if( 0 != generate( &addrbook, argv[1] ) ) return 3;

	SP_DPSyntaxTree dynamic;
	addDynamicTree( &dynamic );
	if( 0 != generate( &dynamic, argv[1] ) ) return 4;

	SP_DPSyntaxTree types;
	addTypesTree( &types );
	if( 0 != generate( &types, argv[1] ) ) return 5;

	SP_DPSyntaxTree matrix;
	addMatrixTree( &matrix );
	if( 0 != generate( &matrix, argv[1] ) ) return 6;

	SP_DPSyntaxTree builtins;
	addBuiltinTree( &builtins );
	if( 0 != generate( &builtins, argv[1] ) ) return 7;

	SP_DPSyntaxTree builtinUse;
	addBuiltinUseTree( &builtinUse );
	if( 0 != generate( &builtinUse, argv[1] ) ) return 8;

	return 0;
}
