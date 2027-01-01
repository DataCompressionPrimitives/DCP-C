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

/**
 * @brief Opaque dynamically sized homogeneous array.
 */
typedef struct DCP_Array DCP_Array;

/**
 * @brief Creates an empty homogeneous array.
 * @param out Receives the created or decoded object on success.
 * @param ops Value operation callbacks.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArrayCreate(DCP_Array **out, const DCP_ValueOps *ops,
                           const DCP_Allocator *allocator);
/**
 * @brief Destroys an array and its elements.
 * @param array Array to destroy.
 */
void DCP_ArrayDestroy(DCP_Array *array);
/**
 * @brief Returns the number of elements in an array.
 * @param array Array to inspect.
 * @param size Receives the element count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArraySize(const DCP_Array *array, dcpSize *size);
/**
 * @brief Copies the element at an index into the caller buffer.
 * @param array Array to read.
 * @param index Zero-based element index.
 * @param value Receives the element.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArrayGet(const DCP_Array *array, dcpSize index, void *value);
/**
 * @brief Appends an element to an array.
 * @param array Array to append to.
 * @param value Element to append.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArrayAdd(DCP_Array *array, const void *value);
/**
 * @brief Reads an array from a bit input.
 * @param out Receives the created or decoded object on success.
 * @param ops Value operation callbacks.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param input Source bit input.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArrayRead(DCP_Array **out, const DCP_ValueOps *ops, const DCP_Allocator *allocator,
                         DCP_BitInput *input);
/**
 * @brief Writes an array to a bit output.
 * @param array Array to write.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArrayWrite(const DCP_Array *array, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
