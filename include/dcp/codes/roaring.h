/*!
 * @file dcp/codes/roaring.h
 * @brief Roaring bitmap container.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_ROARING_H
#define DCP_CODES_ROARING_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque compressed roaring bitmap of unsigned integers.
 */
typedef struct DCP_RoaringBitmap DCP_RoaringBitmap;

/**
 * @brief Creates an empty roaring bitmap.
 * @param out Receives the new bitmap.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapCreate(DCP_RoaringBitmap **out, const DCP_Allocator *allocator);
/**
 * @brief Destroys a roaring bitmap.
 * @param bitmap Bitmap to destroy.
 */
void DCP_RoaringBitmapDestroy(DCP_RoaringBitmap *bitmap);
/**
 * @brief Adds an unsigned integer to a roaring bitmap.
 * @param bitmap Bitmap to modify.
 * @param value Value to add.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapAdd(DCP_RoaringBitmap *bitmap, dcpU32 value);
/**
 * @brief Removes an unsigned integer from a roaring bitmap.
 * @param bitmap Bitmap to modify.
 * @param value Value to remove.
 * @param removed Receives DCP_TRUE when the value was present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapRemove(DCP_RoaringBitmap *bitmap, dcpU32 value, dcpBool *removed);
/**
 * @brief Checks whether a roaring bitmap contains a value.
 * @param bitmap Bitmap to query.
 * @param value Value to search for.
 * @param contains Receives DCP_TRUE when the item is present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapContains(const DCP_RoaringBitmap *bitmap, dcpU32 value,
                                     dcpBool *contains);
/**
 * @brief Returns the number of elements in a roaring bitmap.
 * @param bitmap Bitmap to query.
 * @param cardinality Receives the element count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapCardinality(const DCP_RoaringBitmap *bitmap, dcpU64 *cardinality);
/**
 * @brief Returns whether a roaring bitmap has no elements.
 * @param bitmap Bitmap to query.
 * @return DCP_TRUE when the bitmap has no elements.
 */
dcpBool DCP_RoaringBitmapIsEmpty(const DCP_RoaringBitmap *bitmap);
/**
 * @brief Removes all elements from a roaring bitmap.
 * @param bitmap Bitmap to clear.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapClear(DCP_RoaringBitmap *bitmap);
/**
 * @brief Copies the sorted elements of a roaring bitmap into an array.
 * @param bitmap Bitmap to query.
 * @param values Receives sorted values.
 * @param capacity Capacity of the values array.
 * @param count Receives the number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapToArray(const DCP_RoaringBitmap *bitmap, dcpU32 *values,
                                    dcpSize capacity, dcpSize *count);
/**
 * @brief Unions another roaring bitmap into this bitmap.
 * @param bitmap Destination bitmap.
 * @param other Bitmap to union into bitmap.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapOr(DCP_RoaringBitmap *bitmap, const DCP_RoaringBitmap *other);
/**
 * @brief Intersects this roaring bitmap with another.
 * @param bitmap Destination bitmap.
 * @param other Bitmap to intersect with.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapAnd(DCP_RoaringBitmap *bitmap, const DCP_RoaringBitmap *other);
/**
 * @brief Applies symmetric difference with another roaring bitmap.
 * @param bitmap Destination bitmap.
 * @param other Bitmap to XOR with.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapXor(DCP_RoaringBitmap *bitmap, const DCP_RoaringBitmap *other);
/**
 * @brief Writes a roaring bitmap to a bit output.
 * @param output Destination bit output.
 * @param bitmap Bitmap to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapWrite(DCP_BitOutput *output, const DCP_RoaringBitmap *bitmap);
/**
 * @brief Reads a roaring bitmap from a bit input.
 * @param out Receives the new bitmap.
 * @param input Source bit input.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RoaringBitmapRead(DCP_RoaringBitmap **out, DCP_BitInput *input,
                                 const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
