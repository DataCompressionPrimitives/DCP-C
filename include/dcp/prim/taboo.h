/*!
 * @file dcp/prim/taboo.h
 * @brief Taboo variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_TABOO_H
#define DCP_PRIM_TABOO_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads a taboo-coded integer.
 * @param input Source bit input.
 * @param tabooBits Width of the forbidden pattern.
 * @param tabooPattern Forbidden bit pattern.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TabooRead(DCP_BitInput *input, dcpU32 tabooBits, dcpU64 tabooPattern, dcpU64 *value);
/**
 * @brief Writes a taboo-coded integer avoiding the forbidden pattern.
 * @param output Destination bit output.
 * @param tabooBits Width of the forbidden pattern.
 * @param tabooPattern Forbidden bit pattern.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TabooWrite(DCP_BitOutput *output, dcpU32 tabooBits, dcpU64 tabooPattern,
                          dcpU64 value);
/**
 * @brief Returns the taboo code size in bits.
 * @param value Value to encode.
 * @param tabooBits Width of the forbidden pattern.
 * @param tabooPattern Forbidden bit pattern.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TabooSize(dcpU64 value, dcpU32 tabooBits, dcpU64 tabooPattern, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
