/*
 * Copyright 2010 Stephen Liu
 * For license terms, see the file COPYING along with this library.
 */

#ifndef __spdpvector_hpp__
#define __spdpvector_hpp__

#include <stdlib.h>
#include <string.h>

template< typename ItemStructType, typename ItemClassType >
class SP_DPVector {
public:
	SP_DPVector( ItemStructType ** listPtr, int * countPtr, int arraySize )
	{
		mArraySize = arraySize;
		mFakeCount = 0;

		mListPtr = listPtr;
		mCountPtr = ( NULL != countPtr ) ? countPtr : &mFakeCount;
		mMaxCount = mArraySize > 0 ? mArraySize : *mCountPtr;
		if( mMaxCount < 0 ) mMaxCount = 0;

		mObjects4Delete = NULL;
		if( mMaxCount > 0 ) {
			mObjects4Delete = (ItemClassType**)calloc( mMaxCount, sizeof( ItemClassType * ) );
		}
	}

	~SP_DPVector()
	{
		clearObjects();

		mListPtr = NULL;
		mCountPtr = NULL;
	}

	void clearObjects()
	{
		if( NULL != mObjects4Delete ) {
			for( int i = 0; i < mMaxCount; i++ ) {
				if( NULL != mObjects4Delete[i] ) delete mObjects4Delete[i];
			}

			free( mObjects4Delete );
			mObjects4Delete = NULL;
		}
	}

	void reserve( int count )
	{
		/* Fixed arrays are owned by their containing structure and cannot grow. */
		if( mArraySize > 0 || count <= mMaxCount || NULL == mListPtr ) return;

		ItemStructType * newList = (ItemStructType*)calloc( count, sizeof( ItemStructType ) );
		if( NULL == newList ) return;

		int oldCount = *mCountPtr;
		if( oldCount < 0 ) oldCount = 0;
		if( oldCount > mMaxCount ) oldCount = mMaxCount;

		/* Item wrappers are non-owning views of the old list. */
		clearObjects();

		if( NULL != *mListPtr ) {
			if( oldCount > 0 ) {
				memcpy( newList, *mListPtr, sizeof( ItemStructType ) * oldCount );
			}
			free( *mListPtr );
		}

		*mListPtr = newList;
		mMaxCount = count;
		mObjects4Delete = (ItemClassType**)calloc( mMaxCount, sizeof( ItemClassType * ) );
	}

	int append( const ItemClassType * item )
	{
		if( NULL == item || NULL == mListPtr || NULL == mCountPtr ) return -1;

		int count = *mCountPtr;
		if( count < 0 ) return -1;
		if( mArraySize > 0 && count >= mArraySize ) return -1;

		/* Growing frees the old list and its cached non-owning wrappers.
		 * Copy first so appending an item from this same vector is safe. */
		if( mArraySize <= 0 && count >= mMaxCount ) {
			ItemClassType itemCopy( *item );
			reserve( count + 1 );
			if( count >= mMaxCount || NULL == *mListPtr ) return -1;
			itemCopy.copyTo( ( *mListPtr ) + count );
		} else {
			item->copyTo( ( *mListPtr ) + count );
		}
		( *mCountPtr )++;

		return 0;
	}

	int getCount()
	{
		return NULL != mCountPtr ? *mCountPtr : 0;
	}

	ItemClassType * getItem( int index )
	{
		if( index < 0 || index >= getCount() || index >= mMaxCount ) return NULL;
		if( NULL == mObjects4Delete ) return NULL;

		ItemClassType * ret = mObjects4Delete[ index ];
		if( NULL == ret ) {
			if( NULL == mListPtr || NULL == *mListPtr ) return NULL;
			ret = new ItemClassType( ( *mListPtr ) + index );
			mObjects4Delete[ index ] = ret;
		}

		return ret;
	}

private:
	ItemStructType ** mListPtr;
	int * mCountPtr;
	int mMaxCount, mFakeCount;
	int mArraySize;

	ItemClassType ** mObjects4Delete;
};

#endif
