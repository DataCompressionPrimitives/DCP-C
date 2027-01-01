/*!
 * @file dcp/codes/delta.h
 * @brief Delta and stream-delta coding transforms.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_DELTA_H
#define DCP_CODES_DELTA_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Converts an array of values into deltas.
 * @param values Input value array.
 * @param count Number of values.
 * @param deltas Receives the difference array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DeltaEncodeArray(const dcpI64 *values, dcpSize count, dcpI64 *deltas);
/**
 * @brief Reconstructs an array from deltas.
 * @param deltas Input difference array.
 * @param count Number of values.
 * @param values Receives the reconstructed array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DeltaDecodeArray(const dcpI64 *deltas, dcpSize count, dcpI64 *values);
/**
 * @brief Writes an array as delta-coded values of a fixed bit width.
 * @param output Destination bit output.
 * @param values Array of values to encode.
 * @param count Number of values.
 * @param deltaBits Bit width of each delta.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DeltaWrite(DCP_BitOutput *output, const dcpI64 *values, dcpSize count,
                          dcpU32 deltaBits);
/**
 * @brief Reads delta-coded values of a fixed bit width.
 * @param input Source bit input.
 * @param deltaBits Bit width of each delta.
 * @param values Receives the decoded values.
 * @param capacity Capacity of the values array.
 * @param count Receives the number of values read.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DeltaRead(DCP_BitInput *input, dcpU32 deltaBits, dcpI64 *values, dcpSize capacity,
                         dcpSize *count);

DCP_END_EXTERN_C

#endif
