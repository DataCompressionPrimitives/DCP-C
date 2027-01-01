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

typedef struct DCP_RoaringBitmap DCP_RoaringBitmap;

DCP_Status DCP_RoaringBitmapCreate(DCP_RoaringBitmap **out, const DCP_Allocator *allocator);
void DCP_RoaringBitmapDestroy(DCP_RoaringBitmap *bitmap);
DCP_Status DCP_RoaringBitmapAdd(DCP_RoaringBitmap *bitmap, dcpU32 value);
DCP_Status DCP_RoaringBitmapRemove(DCP_RoaringBitmap *bitmap, dcpU32 value, dcpBool *removed);
DCP_Status DCP_RoaringBitmapContains(const DCP_RoaringBitmap *bitmap, dcpU32 value,
                                     dcpBool *contains);
DCP_Status DCP_RoaringBitmapCardinality(const DCP_RoaringBitmap *bitmap, dcpU64 *cardinality);
dcpBool DCP_RoaringBitmapIsEmpty(const DCP_RoaringBitmap *bitmap);
DCP_Status DCP_RoaringBitmapClear(DCP_RoaringBitmap *bitmap);
DCP_Status DCP_RoaringBitmapToArray(const DCP_RoaringBitmap *bitmap, dcpU32 *values,
                                    dcpSize capacity, dcpSize *count);
DCP_Status DCP_RoaringBitmapOr(DCP_RoaringBitmap *bitmap, const DCP_RoaringBitmap *other);
DCP_Status DCP_RoaringBitmapAnd(DCP_RoaringBitmap *bitmap, const DCP_RoaringBitmap *other);
DCP_Status DCP_RoaringBitmapXor(DCP_RoaringBitmap *bitmap, const DCP_RoaringBitmap *other);
DCP_Status DCP_RoaringBitmapWrite(DCP_BitOutput *output, const DCP_RoaringBitmap *bitmap);
DCP_Status DCP_RoaringBitmapRead(DCP_RoaringBitmap **out, DCP_BitInput *input,
                                 const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
