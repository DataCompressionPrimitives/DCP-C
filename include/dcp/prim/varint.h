/*!
 * @file dcp/prim/varint.h
 * @brief Base-128 variable-length integer codecs.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_BASE128_VARINT_H
#define DCP_PRIMITIVES_BASE128_VARINT_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Writes an unsigned base-128 varint.
 * @param output Destination bit output.
 * @param value Unsigned value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Base128VarintWriteUnsigned(DCP_BitOutput *output, dcpU64 value);
/**
 * @brief Reads an unsigned base-128 varint.
 * @param input Source bit input.
 * @param value Receives the decoded unsigned value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Base128VarintReadUnsigned(DCP_BitInput *input, dcpU64 *value);
/**
 * @brief Writes a signed base-128 varint.
 * @param output Destination bit output.
 * @param value Signed value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Base128VarintWriteSigned(DCP_BitOutput *output, dcpI64 value);
/**
 * @brief Reads a signed base-128 varint.
 * @param input Source bit input.
 * @param value Receives the decoded signed value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Base128VarintReadSigned(DCP_BitInput *input, dcpI64 *value);

DCP_END_EXTERN_C

#endif
