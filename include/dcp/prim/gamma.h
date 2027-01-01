/*!
 * @file dcp/prim/gamma.h
 * @brief Gamma/Golomb integer code variant.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_GAMMA_GOLOMB_H
#define DCP_PRIMITIVES_GAMMA_GOLOMB_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads a gamma-Golomb integer.
 * @param input Source bit input.
 * @param parameter Gamma-Golomb parameter.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GammaGolombIntegerRead(DCP_BitInput *input, dcpU64 parameter, dcpU64 *value);
/**
 * @brief Writes a gamma-Golomb integer.
 * @param output Destination bit output.
 * @param parameter Gamma-Golomb parameter.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GammaGolombIntegerWrite(DCP_BitOutput *output, dcpU64 parameter, dcpU64 value);
/**
 * @brief Returns the gamma-Golomb code size in bits.
 * @param value Value to encode.
 * @param parameter Gamma-Golomb parameter.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GammaGolombIntegerSize(dcpU64 value, dcpU64 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
