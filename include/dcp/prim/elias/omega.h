/*!
 * @file dcp/prim/elias/omega.h
 * @brief Elias omega integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_ELIAS_OMEGA_H
#define DCP_PRIMITIVES_ELIAS_OMEGA_H

#include "../../types.h"
#include "../../status.h"
#include "../../io/bitin.h"
#include "../../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads an Elias omega code value.
 * @param input Source bit input.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EliasOmegaRead(DCP_BitInput *input, dcpU64 *value);
/**
 * @brief Writes an Elias omega code value.
 * @param output Destination bit output.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EliasOmegaWrite(DCP_BitOutput *output, dcpU64 value);
/**
 * @brief Returns the Elias omega code size in bits.
 * @param value Value to encode.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EliasOmegaSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
