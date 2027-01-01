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

/**
 * @brief Opaque fixed-length sparse array with a default value.
 */
typedef struct DCP_SparseArray DCP_SparseArray;

/**
 * @brief Creates a sparse array with a default value.
 * @param out Receives the created or decoded object on success.
 * @param ops Value operation callbacks.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param length Logical array length.
 * @param defaultValue Value returned for unset entries.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SparseArrayCreate(DCP_SparseArray **out, const DCP_ValueOps *ops,
                                 const DCP_Allocator *allocator, dcpU32 length,
                                 const void *defaultValue);
/**
 * @brief Destroys a sparse array.
 * @param array Array to destroy.
 */
void DCP_SparseArrayDestroy(DCP_SparseArray *array);
/**
 * @brief Returns the logical length of a sparse array.
 * @param array Array to inspect.
 * @param length Receives the logical length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SparseArrayLength(const DCP_SparseArray *array, dcpU32 *length);
/**
 * @brief Gets the value at a logical index.
 * @param array Array to query.
 * @param index Logical index.
 * @param value Receives the value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SparseArrayGet(const DCP_SparseArray *array, dcpU32 index, void *value);
/**
 * @brief Sets the value at a logical index.
 * @param array Array to modify.
 * @param index Logical index.
 * @param value Value to store.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SparseArraySet(DCP_SparseArray *array, dcpU32 index, const void *value);
/**
 * @brief Returns the number of explicitly stored entries.
 * @param array Array to inspect.
 * @param size Receives the stored entry count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SparseArraySparseSize(const DCP_SparseArray *array, dcpSize *size);
/**
 * @brief Gets the index and value of a stored entry by ordinal.
 * @param array Array to query.
 * @param ordinal Zero-based stored entry ordinal.
 * @param index Receives the logical index.
 * @param value Receives the value.
 * @param found Receives DCP_TRUE when the ordinal exists.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SparseArrayEntryAt(const DCP_SparseArray *array, dcpSize ordinal, dcpU32 *index,
                                  void *value, dcpBool *found);
/**
 * @brief Reads a sparse array from a bit input.
 * @param out Receives the created or decoded object on success.
 * @param ops Value operation callbacks.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param input Source bit input.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SparseArrayRead(DCP_SparseArray **out, const DCP_ValueOps *ops,
                               const DCP_Allocator *allocator, DCP_BitInput *input);
/**
 * @brief Writes a sparse array to a bit output.
 * @param array Array to write.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SparseArrayWrite(const DCP_SparseArray *array, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
