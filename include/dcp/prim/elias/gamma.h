/*!
 * @file dcp/prim/elias/gamma.h
 * @brief Elias gamma integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_ELIAS_GAMMA_H
#define DCP_PRIMITIVES_ELIAS_GAMMA_H

#include "../../types.h"
#include "../../status.h"
#include "../../io/bitin.h"
#include "../../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads an Elias gamma code value.
 * @param input Source bit input.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EliasGammaRead(DCP_BitInput *input, dcpU64 *value);
/**
 * @brief Writes an Elias gamma code value.
 * @param output Destination bit output.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EliasGammaWrite(DCP_BitOutput *output, dcpU64 value);
/**
 * @brief Returns the Elias gamma code size in bits.
 * @param value Value to encode.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EliasGammaSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
