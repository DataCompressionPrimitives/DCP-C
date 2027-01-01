/*!
 * @file dcp/prim/exp.h
 * @brief Exponential Golomb integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_EXPONENTIAL_GOLOMB_H
#define DCP_PRIMITIVES_EXPONENTIAL_GOLOMB_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads an exponential Golomb integer.
 * @param input Source bit input.
 * @param parameter Exponential Golomb parameter.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ExponentialGolombIntegerRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value);
/**
 * @brief Writes an exponential Golomb integer.
 * @param output Destination bit output.
 * @param parameter Exponential Golomb parameter.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ExponentialGolombIntegerWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value);
/**
 * @brief Returns the exponential Golomb code size in bits.
 * @param value Value to encode.
 * @param parameter Exponential Golomb parameter.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ExponentialGolombIntegerSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
