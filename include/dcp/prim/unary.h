/*!
 * @file dcp/prim/unary.h
 * @brief Unary integer code primitive.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_UNARY_INTEGER_H
#define DCP_PRIMITIVES_UNARY_INTEGER_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Upper bound used to reject runaway unary codes.
 */
#define DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE ((dcpU32)1048576)

/**
 * @brief Reads a unary-coded integer.
 * @param input Source bit input.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_UnaryIntegerRead(DCP_BitInput *input, dcpU32 *value);
/**
 * @brief Writes a unary-coded integer.
 * @param output Destination bit output.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_UnaryIntegerWrite(DCP_BitOutput *output, dcpU32 value);
/**
 * @brief Returns the unary code size in bits.
 * @param value Value to encode.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_UnaryIntegerSize(dcpU32 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
