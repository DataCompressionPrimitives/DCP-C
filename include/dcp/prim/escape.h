/*!
 * @file dcp/prim/escape.h
 * @brief Escape-coded integer primitive.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_ESCAPE_H
#define DCP_PRIM_ESCAPE_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads an escape-coded integer using block widths.
 * @param input Source bit input.
 * @param blockBits Array of per-block bit widths.
 * @param blockCount Number of blocks.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EscapeRead(DCP_BitInput *input, const dcpU32 *blockBits, dcpU32 blockCount,
                          dcpU64 *value);
/**
 * @brief Writes an escape-coded integer using block widths.
 * @param output Destination bit output.
 * @param blockBits Array of per-block bit widths.
 * @param blockCount Number of blocks.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EscapeWrite(DCP_BitOutput *output, const dcpU32 *blockBits, dcpU32 blockCount,
                           dcpU64 value);
/**
 * @brief Returns the escape-coded integer size in bits.
 * @param value Value to encode.
 * @param blockBits Array of per-block bit widths.
 * @param blockCount Number of blocks.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EscapeSize(dcpU64 value, const dcpU32 *blockBits, dcpU32 blockCount,
                          dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
