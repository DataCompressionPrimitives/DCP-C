/*!
 * @file dcp/prim/boldi.h
 * @brief Boldi-Vigna zeta variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_BOLDI_H
#define DCP_PRIM_BOLDI_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads a Boldi-Vigna zeta code and returns its value.
 * @param input Source bit input.
 * @param parameter Zeta parameter.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BoldiVignaRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value);
/**
 * @brief Writes a value as a Boldi-Vigna zeta code.
 * @param output Destination bit output.
 * @param parameter Zeta parameter.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BoldiVignaWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value);
/**
 * @brief Returns the encoded Boldi-Vigna code size in bits.
 * @param value Value to encode.
 * @param parameter Zeta parameter.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BoldiVignaSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
