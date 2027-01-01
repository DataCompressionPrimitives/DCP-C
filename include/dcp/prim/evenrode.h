/*!
 * @file dcp/prim/evenrode.h
 * @brief Even-Rodeh variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_EVENRODE_H
#define DCP_PRIM_EVENRODE_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads an Even-Rodeh variable-length integer.
 * @param input Source bit input.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EvenRodehRead(DCP_BitInput *input, dcpU64 *value);
/**
 * @brief Writes an Even-Rodeh variable-length integer.
 * @param output Destination bit output.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EvenRodehWrite(DCP_BitOutput *output, dcpU64 value);
/**
 * @brief Returns the Even-Rodeh code size in bits.
 * @param value Value to encode.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EvenRodehSize(dcpU64 value, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
