/*!
 * @file dcp/loss/fractal.h
 * @brief Fractal dimension and coding helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_FRACTAL_H
#define DCP_LOSS_FRACTAL_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Writes values using fractal stride coding.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @param stride Stride between values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FractalWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                            dcpSize stride);
/**
 * @brief Reads fractal-coded values.
 * @param input Source bit input.
 * @param values Pointer to the value array.
 * @param capacity Capacity of the destination buffer in elements.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FractalRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count);

DCP_END_EXTERN_C

#endif
