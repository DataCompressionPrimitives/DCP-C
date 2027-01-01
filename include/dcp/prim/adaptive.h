/*!
 * @file dcp/prim/adaptive.h
 * @brief Adaptive Rice parameter selection primitive.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIMITIVES_ADAPTIVE_RICE_H
#define DCP_PRIMITIVES_ADAPTIVE_RICE_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Reads an adaptive Rice integer and updates the parameter.
 * @param input Source bit input.
 * @param parameter Current Rice parameter.
 * @param value Receives the decoded value.
 * @param nextParameter Receives the updated parameter.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AdaptiveRiceIntegerRead(DCP_BitInput *input, dcpU32 parameter, dcpU64 *value,
                                       dcpU32 *nextParameter);
/**
 * @brief Writes an adaptive Rice integer and updates the parameter.
 * @param output Destination bit output.
 * @param parameter Current Rice parameter.
 * @param value Value to encode.
 * @param nextParameter Receives the updated parameter.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AdaptiveRiceIntegerWrite(DCP_BitOutput *output, dcpU32 parameter, dcpU64 value,
                                        dcpU32 *nextParameter);
/**
 * @brief Returns the adaptive Rice code size in bits.
 * @param value Value to encode.
 * @param parameter Rice parameter.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AdaptiveRiceIntegerSize(dcpU64 value, dcpU32 parameter, dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
