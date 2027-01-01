/*!
 * @file dcp/loss/periodw.h
 * @brief Periodic weighting helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_PERIODW_H
#define DCP_LOSS_PERIODW_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Writes values using periodic wave quantization.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @param period Period length in samples.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PeriodicWaveWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                                 dcpSize period);
/**
 * @brief Reads periodic-wave quantized values.
 * @param input Source bit input.
 * @param values Pointer to the value array.
 * @param capacity Capacity of the destination buffer in elements.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PeriodicWaveRead(DCP_BitInput *input, double *values, dcpSize capacity,
                                dcpSize *count);

DCP_END_EXTERN_C

#endif
