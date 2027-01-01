/*!
 * @file dcp/codes/alp.h
 * @brief Adaptive Lossless floating-Point (ALP) encoder.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_ALP_H
#define DCP_CODES_ALP_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes double values with Adaptive Lossless floating-Point coding.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AlpWriteDoubles(DCP_BitOutput *output, const double *values, dcpSize count);
/**
 * @brief Decodes ALP-coded double values.
 * @param input Source bit input.
 * @param values Receives decoded doubles.
 * @param capacity Capacity of the values array.
 * @param count Receives the number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AlpReadDoubles(DCP_BitInput *input, double *values, dcpSize capacity,
                              dcpSize *count);
/**
 * @brief Encodes float values with Adaptive Lossless floating-Point coding.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AlpWriteFloats(DCP_BitOutput *output, const float *values, dcpSize count);
/**
 * @brief Decodes ALP-coded float values.
 * @param input Source bit input.
 * @param values Receives decoded floats.
 * @param capacity Capacity of the values array.
 * @param count Receives the number of values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AlpReadFloats(DCP_BitInput *input, float *values, dcpSize capacity, dcpSize *count);

DCP_END_EXTERN_C

#endif
