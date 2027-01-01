/*!
 * @file dcp/prim/golomb.h
 * @brief Golomb integer code with configurable divisor.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_GOLOMB_H
#define DCP_PRIMITIVES_GOLOMB_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads a Golomb-coded integer.
 * @param input Source bit input.
 * @param parameter Golomb divisor parameter.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GolombIntegerRead(DCP_BitInput *input, dcpU64 parameter, dcpU64 *value);
/**
 * @brief Writes a Golomb-coded integer.
 * @param output Destination bit output.
 * @param parameter Golomb divisor parameter.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GolombIntegerWrite(DCP_BitOutput *output, dcpU64 parameter, dcpU64 value);
/**
 * @brief Returns the Golomb code size in bits.
 * @param value Value to encode.
 * @param parameter Golomb divisor parameter.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GolombIntegerSize(dcpU64 value, dcpU64 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
