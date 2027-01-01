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

/**
 * @brief Opaque sparse array with positional integer keys.
 */
typedef struct DCP_IndexedArray DCP_IndexedArray;

/**
 * @brief Creates an empty indexed array.
 * @param out Receives the created or decoded object on success.
 * @param ops Value operation callbacks.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IndexedArrayCreate(DCP_IndexedArray **out, const DCP_ValueOps *ops,
                                  const DCP_Allocator *allocator);
/**
 * @brief Destroys an indexed array.
 * @param array Array to destroy.
 */
void DCP_IndexedArrayDestroy(DCP_IndexedArray *array);
/**
 * @brief Stores a value at an index.
 * @param array Array to modify.
 * @param index Integer index.
 * @param value Value to store.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IndexedArrayPut(DCP_IndexedArray *array, dcpU32 index, const void *value);
/**
 * @brief Gets the value stored at an index.
 * @param array Array to query.
 * @param index Integer index.
 * @param value Receives the value.
 * @param found Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IndexedArrayGet(const DCP_IndexedArray *array, dcpU32 index, void *value,
                               dcpBool *found);
/**
 * @brief Removes the value stored at an index.
 * @param array Array to modify.
 * @param index Integer index.
 * @param removed Receives DCP_TRUE when removed.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IndexedArrayRemove(DCP_IndexedArray *array, dcpU32 index, dcpBool *removed);
/**
 * @brief Checks whether an index is present.
 * @param array Array to query.
 * @param index Integer index to test.
 * @param contains Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IndexedArrayContainsIndex(const DCP_IndexedArray *array, dcpU32 index,
                                         dcpBool *contains);
/**
 * @brief Returns the number of entries in an indexed array.
 * @param array Array to inspect.
 * @param size Receives the entry count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IndexedArraySize(const DCP_IndexedArray *array, dcpSize *size);
/**
 * @brief Gets the index and value of an entry by ordinal.
 * @param array Array to query.
 * @param ordinal Zero-based entry ordinal.
 * @param index Receives the integer index.
 * @param value Receives the value.
 * @param found Receives DCP_TRUE when the ordinal exists.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IndexedArrayEntryAt(const DCP_IndexedArray *array, dcpSize ordinal, dcpU32 *index,
                                   void *value, dcpBool *found);
/**
 * @brief Reads an indexed array from a bit input.
 * @param out Receives the created or decoded object on success.
 * @param ops Value operation callbacks.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param input Source bit input.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IndexedArrayRead(DCP_IndexedArray **out, const DCP_ValueOps *ops,
                                const DCP_Allocator *allocator, DCP_BitInput *input);
/**
 * @brief Writes an indexed array to a bit output.
 * @param array Array to write.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IndexedArrayWrite(const DCP_IndexedArray *array, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
