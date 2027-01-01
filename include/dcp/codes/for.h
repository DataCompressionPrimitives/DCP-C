/*!
 * @file dcp/codes/for.h
 * @brief Frame-of-Reference integer packing.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_FOR_H
#define DCP_CODES_FOR_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Writes 32-bit integers with frame-of-reference packing.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @param blockSize Frame-of-reference block size.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ForWriteInts(DCP_BitOutput *output, const dcpI32 *values, dcpSize count,
                            dcpI32 blockSize);
/**
 * @brief Reads frame-of-reference packed 32-bit integers.
 * @param input Source bit input.
 * @param values Receives decoded integers.
 * @param capacity Capacity of the values array.
 * @param count Receives the number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ForReadInts(DCP_BitInput *input, dcpI32 *values, dcpSize capacity, dcpSize *count);
/**
 * @brief Writes 64-bit integers with frame-of-reference packing.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @param blockSize Frame-of-reference block size.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ForWriteLongs(DCP_BitOutput *output, const dcpI64 *values, dcpSize count,
                             dcpI32 blockSize);
/**
 * @brief Reads frame-of-reference packed 64-bit integers.
 * @param input Source bit input.
 * @param values Receives decoded integers.
 * @param capacity Capacity of the values array.
 * @param count Receives the number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ForReadLongs(DCP_BitInput *input, dcpI64 *values, dcpSize capacity, dcpSize *count);

DCP_END_EXTERN_C

#endif
