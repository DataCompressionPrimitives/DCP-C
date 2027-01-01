/*!
 * @file dcp/cont/array.h
 * @brief Dynamically sized homogeneous array with bit-stream serialization.
 * @ingroup dcp_cont
 */

#ifndef DCP_CONT_ARRAY_H
#define DCP_CONT_ARRAY_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "vops.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_Array DCP_Array;

DCP_Status DCP_ArrayCreate(DCP_Array **out, const DCP_ValueOps *ops,
                           const DCP_Allocator *allocator);
void DCP_ArrayDestroy(DCP_Array *array);
DCP_Status DCP_ArraySize(const DCP_Array *array, dcpSize *size);
DCP_Status DCP_ArrayGet(const DCP_Array *array, dcpSize index, void *value);
DCP_Status DCP_ArrayAdd(DCP_Array *array, const void *value);
DCP_Status DCP_ArrayRead(DCP_Array **out, const DCP_ValueOps *ops, const DCP_Allocator *allocator,
                         DCP_BitInput *input);
DCP_Status DCP_ArrayWrite(const DCP_Array *array, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
