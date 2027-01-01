/*!
 * @file dcp/prim/integer.h
 * @brief Fixed-width signed integer primitive.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_INTEGER_H
#define DCP_PRIMITIVES_INTEGER_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads a fixed-width signed integer.
 * @param input Source bit input.
 * @param sizeInBits Width of the integer in bits.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IntegerRead(DCP_BitInput *input, dcpU32 sizeInBits, dcpI64 *value);
/**
 * @brief Writes a fixed-width signed integer.
 * @param output Destination bit output.
 * @param sizeInBits Width of the integer in bits.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_IntegerWrite(DCP_BitOutput *output, dcpU32 sizeInBits, dcpI64 value);

DCP_END_EXTERN_C

#endif
