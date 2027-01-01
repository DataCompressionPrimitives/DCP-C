/*!
 * @file dcp/loss/diffx.h
 * @brief Differential coding helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_DIFFX_H
#define DCP_LOSS_DIFFX_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Computes first differences of a value array.
 * @param values Input values.
 * @param count Number of values.
 * @param deltas Receives the differences.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DifferentialTransform(const double *values, dcpSize count, double *deltas);
/**
 * @brief Reconstructs values from first differences.
 * @param deltas Input differences.
 * @param count Number of values.
 * @param values Receives reconstructed values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DifferentialInverse(const double *deltas, dcpSize count, double *values);
/**
 * @brief Writes values with differential coding.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DifferentialWrite(DCP_BitOutput *output, const double *values, dcpSize count);
/**
 * @brief Reads differentially coded values.
 * @param input Source bit input.
 * @param values Pointer to the value array.
 * @param capacity Capacity of the destination buffer in elements.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DifferentialRead(DCP_BitInput *input, double *values, dcpSize capacity,
                                dcpSize *count);

DCP_END_EXTERN_C

#endif
