/*!
 * @file dcp/codes/bss.h
 * @brief Byte Stream Split floating-point transform.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_BSS_H
#define DCP_CODES_BSS_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Writes raw float bit patterns using byte stream split.
 * @param output Destination bit output.
 * @param rawBits Raw 32-bit float bit patterns.
 * @param count Number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ByteStreamSplitWriteFloats(DCP_BitOutput *output, const dcpU32 *rawBits,
                                          dcpSize count);
/**
 * @brief Reads byte-stream-split float bit patterns.
 * @param input Source bit input.
 * @param rawBits Receives raw 32-bit bit patterns.
 * @param capacity Capacity of the rawBits array.
 * @param count Receives the number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ByteStreamSplitReadFloats(DCP_BitInput *input, dcpU32 *rawBits, dcpSize capacity,
                                         dcpSize *count);
/**
 * @brief Writes raw double bit patterns using byte stream split.
 * @param output Destination bit output.
 * @param rawBits Raw 64-bit double bit patterns.
 * @param count Number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ByteStreamSplitWriteDoubles(DCP_BitOutput *output, const dcpU64 *rawBits,
                                           dcpSize count);
/**
 * @brief Reads byte-stream-split double bit patterns.
 * @param input Source bit input.
 * @param rawBits Receives raw 64-bit bit patterns.
 * @param capacity Capacity of the rawBits array.
 * @param count Receives the number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ByteStreamSplitReadDoubles(DCP_BitInput *input, dcpU64 *rawBits, dcpSize capacity,
                                          dcpSize *count);

DCP_END_EXTERN_C

#endif
