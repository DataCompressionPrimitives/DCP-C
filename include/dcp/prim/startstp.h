/*!
 * @file dcp/prim/startstp.h
 * @brief Start-stop variable-length integer code.
 * @ingroup dcp_prim
 */

#ifndef DCP_PRIM_STARTSTP_H
#define DCP_PRIM_STARTSTP_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Maximum number of stages supported by the start-stop code.
 */
#define DCP_STARTSTOP_MAXIMUM_STAGES ((dcpU32)32)

/**
 * @brief Reads a start-stop code value using per-stage widths.
 * @param input Source bit input.
 * @param stepBits Array of per-stage bit widths.
 * @param stageCount Number of stages.
 * @param value Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_StartStopRead(DCP_BitInput *input, const dcpU32 *stepBits, dcpU32 stageCount,
                             dcpU64 *value);
/**
 * @brief Writes a start-stop code value using per-stage widths.
 * @param output Destination bit output.
 * @param stepBits Array of per-stage bit widths.
 * @param stageCount Number of stages.
 * @param value Value to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_StartStopWrite(DCP_BitOutput *output, const dcpU32 *stepBits, dcpU32 stageCount,
                              dcpU64 value);
/**
 * @brief Returns the start-stop code size in bits.
 * @param value Value to encode.
 * @param stepBits Array of per-stage bit widths.
 * @param stageCount Number of stages.
 * @param sizeInBits Receives the size in bits.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_StartStopSize(dcpU64 value, const dcpU32 *stepBits, dcpU32 stageCount,
                             dcpU32 *sizeInBits);

DCP_END_EXTERN_C

#endif
