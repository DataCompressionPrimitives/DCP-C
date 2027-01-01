/*!
 * @file dcp/cont/sarray.h
 * @brief Sparse array representation and serialization.
 * @ingroup dcp_cont
 */

#ifndef DCP_CONT_SARRAY_H
#define DCP_CONT_SARRAY_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "vops.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_SparseArray DCP_SparseArray;

DCP_Status DCP_SparseArrayCreate(DCP_SparseArray **out, const DCP_ValueOps *ops,
                                 const DCP_Allocator *allocator, dcpU32 length,
                                 const void *defaultValue);
void DCP_SparseArrayDestroy(DCP_SparseArray *array);
DCP_Status DCP_SparseArrayLength(const DCP_SparseArray *array, dcpU32 *length);
DCP_Status DCP_SparseArrayGet(const DCP_SparseArray *array, dcpU32 index, void *value);
DCP_Status DCP_SparseArraySet(DCP_SparseArray *array, dcpU32 index, const void *value);
DCP_Status DCP_SparseArraySparseSize(const DCP_SparseArray *array, dcpSize *size);
DCP_Status DCP_SparseArrayEntryAt(const DCP_SparseArray *array, dcpSize ordinal, dcpU32 *index,
                                  void *value, dcpBool *found);
DCP_Status DCP_SparseArrayRead(DCP_SparseArray **out, const DCP_ValueOps *ops,
                               const DCP_Allocator *allocator, DCP_BitInput *input);
DCP_Status DCP_SparseArrayWrite(const DCP_SparseArray *array, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
