/*!
 * @file dcp/loss/banding.h
 * @brief Banding artifact metric.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_BANDING_H
#define DCP_LOSS_BANDING_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Writes values with banding quantization.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @param bandWidth Banding step width.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BandingWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                            double bandWidth);
/**
 * @brief Reads banding-quantized values.
 * @param input Source bit input.
 * @param values Pointer to the value array.
 * @param capacity Capacity of the destination buffer in elements.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BandingRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count);

DCP_END_EXTERN_C

#endif
