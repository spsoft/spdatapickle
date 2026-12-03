/*
 * Copyright 2010 Stephen Liu
 * For license terms, see the file COPYING along with this library.
 */

#pragma once

#include <stdio.h>

class SP_DPSyntaxTree;
class SP_DPSyntaxStruct;
class SP_DPSyntaxField;
class SP_DPSyntaxFunction;

class SP_DPNameRender;

class SP_DPClassCodeRender
{
public:
	SP_DPClassCodeRender( SP_DPNameRender *nameRender );
	~SP_DPClassCodeRender();

	void generateHeader( SP_DPSyntaxTree * syntaxTree, FILE * writer );

	void generateCpp( SP_DPSyntaxTree * syntaxTree, FILE * writer );

	int validate( SP_DPSyntaxTree * syntaxTree, FILE * error );

private:
	void generateDecl( SP_DPSyntaxStruct * structure, FILE * writer );

	void generateFunctionDecl( SP_DPSyntaxFunction * function, FILE * writer );

	void generateAccessorDecl( SP_DPSyntaxStruct * structure,
			SP_DPSyntaxField * field, FILE * writer );

	void generateFake( SP_DPSyntaxStruct * structure, FILE * writer );

	void generateImpl( const char * pickleName, const char * metaInfoName,
			SP_DPSyntaxStruct * structure, FILE * writer );

	void generateEval( const char * pickleName,
			SP_DPSyntaxStruct * structure, FILE * writer );

	void generateAccessorImpl( const char * className, const char * metaInfoName,
			SP_DPSyntaxStruct * structure,
			SP_DPSyntaxField * field, FILE * writer );

	void generateFunctionImpl( SP_DPSyntaxFunction * function, FILE * writer );

private:
	SP_DPNameRender * mNameRender;
};
