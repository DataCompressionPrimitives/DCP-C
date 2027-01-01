/*!
 * @file dcp/prim/elias/delta.h
 * @brief Elias delta integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_ELIAS_DELTA_H
#define DCP_PRIMITIVES_ELIAS_DELTA_H

#include "../../types.h"
#include "../../status.h"
#include "../../io/bitin.h"
#include "../../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads an Elias delta code value.
 * @param input Source bit input.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EliasDeltaRead(DCP_BitInput *input, dcpU64 *value);
/**
 * @brief Writes an Elias delta code value.
 * @param output Destination bit output.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EliasDeltaWrite(DCP_BitOutput *output, dcpU64 value);
/**
 * @brief Returns the Elias delta code size in bits.
 * @param value Value to encode.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EliasDeltaSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
