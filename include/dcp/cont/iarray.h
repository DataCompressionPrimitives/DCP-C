/*!
 * @file dcp/cont/iarray.h
 * @brief Indexed array with positional access and serialization.
 * @ingroup dcp_cont
 */

#ifndef DCP_CONT_IARRAY_H
#define DCP_CONT_IARRAY_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "vops.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_IndexedArray DCP_IndexedArray;

DCP_Status DCP_IndexedArrayCreate(DCP_IndexedArray **out, const DCP_ValueOps *ops,
                                  const DCP_Allocator *allocator);
void DCP_IndexedArrayDestroy(DCP_IndexedArray *array);
DCP_Status DCP_IndexedArrayPut(DCP_IndexedArray *array, dcpU32 index, const void *value);
DCP_Status DCP_IndexedArrayGet(const DCP_IndexedArray *array, dcpU32 index, void *value,
                               dcpBool *found);
DCP_Status DCP_IndexedArrayRemove(DCP_IndexedArray *array, dcpU32 index, dcpBool *removed);
DCP_Status DCP_IndexedArrayContainsIndex(const DCP_IndexedArray *array, dcpU32 index,
                                         dcpBool *contains);
DCP_Status DCP_IndexedArraySize(const DCP_IndexedArray *array, dcpSize *size);
DCP_Status DCP_IndexedArrayEntryAt(const DCP_IndexedArray *array, dcpSize ordinal, dcpU32 *index,
                                   void *value, dcpBool *found);
DCP_Status DCP_IndexedArrayRead(DCP_IndexedArray **out, const DCP_ValueOps *ops,
                                const DCP_Allocator *allocator, DCP_BitInput *input);
DCP_Status DCP_IndexedArrayWrite(const DCP_IndexedArray *array, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
