#define main spxml2class_entry_for_coverage
#include "../../spdatapickle/spxml2class.cpp"
#undef main

int main()
{
	SP_DPSyntaxTree tree;
	tree.setPrefix( "XYZ" );
	tree.setName( "print" );
	SP_DPSyntaxStruct sample;
	sample.setName( "Sample" );
	SP_DPSyntaxField field;
	field.setName( "Value" );
	field.setType( "int32" );
	field.setArraySize( 0 );
	field.setReferTo( "Count" );
	sample.getFieldList()->push_back( field );
	tree.getStructList()->push_back( sample );
	printSyntaxTree( &tree );
	usage( "spxml2class-test" );
	return 0;
}
