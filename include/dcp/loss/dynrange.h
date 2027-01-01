/*!
 * @file dcp/loss/dynrange.h
 * @brief Dynamic range analysis and scaling.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_DYNRANGE_H
#define DCP_LOSS_DYNRANGE_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Writes values using dynamic range quantization.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @param bits Number of bits per quantized value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DynamicRangeWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                                 dcpU32 bits);
/**
 * @brief Reads dynamic-range quantized values.
 * @param input Source bit input.
 * @param values Pointer to the value array.
 * @param capacity Capacity of the destination buffer in elements.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DynamicRangeRead(DCP_BitInput *input, double *values, dcpSize capacity,
                                dcpSize *count);

DCP_END_EXTERN_C

#endif
