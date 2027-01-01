/*!
 * @file dcp/prim/comma.h
 * @brief Comma-free variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_COMMA_H
#define DCP_PRIM_COMMA_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads a comma-free code value.
 * @param input Source bit input.
 * @param chunkSizeInBits Bit width of each chunk.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CommaRead(DCP_BitInput *input, dcpU32 chunkSizeInBits, dcpU64 *value);
/**
 * @brief Writes a comma-free code value.
 * @param output Destination bit output.
 * @param chunkSizeInBits Bit width of each chunk.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CommaWrite(DCP_BitOutput *output, dcpU32 chunkSizeInBits, dcpU64 value);
/**
 * @brief Returns the encoded comma-free code size in bits.
 * @param value Value to encode.
 * @param chunkSizeInBits Bit width of each chunk.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CommaSize(dcpU64 value, dcpU32 chunkSizeInBits, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
