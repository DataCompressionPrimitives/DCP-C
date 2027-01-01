/*!
 * @file dcp/prim/leven.h
 * @brief Levenshtein variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_LEVEN_H
#define DCP_PRIM_LEVEN_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads a Levenshtein-coded integer.
 * @param input Source bit input.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LevensteinRead(DCP_BitInput *input, dcpU64 *value);
/**
 * @brief Writes a Levenshtein-coded integer.
 * @param output Destination bit output.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LevensteinWrite(DCP_BitOutput *output, dcpU64 value);
/**
 * @brief Returns the Levenshtein code size in bits.
 * @param value Value to encode.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LevensteinSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
