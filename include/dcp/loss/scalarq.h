/*!
 * @file dcp/loss/scalarq.h
 * @brief Scalar quantization and bit-stream coding.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_SCALARQ_H
#define DCP_LOSS_SCALARQ_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Quantizes one value to an integer.
 * @param value Value to process.
 * @param stepSize Quantization step size.
 * @param quantized Receives the quantized integer.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ScalarQuantizeValue(double value, double stepSize, dcpI32 *quantized);
/**
 * @brief Dequantizes one integer to a value.
 * @param quantized Quantized integer.
 * @param stepSize Quantization step size.
 * @param value Receives the dequantized value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ScalarDequantizeValue(dcpI32 quantized, double stepSize, double *value);
/**
 * @brief Quantizes an array of values.
 * @param values Input values.
 * @param count Number of values.
 * @param stepSize Quantization step size.
 * @param quantized Receives quantized integers.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ScalarQuantize(const double *values, dcpSize count, double stepSize,
                              dcpI32 *quantized);
/**
 * @brief Dequantizes an array of integers.
 * @param quantized Quantized integers.
 * @param count Number of values.
 * @param stepSize Quantization step size.
 * @param values Receives dequantized values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ScalarDequantize(const dcpI32 *quantized, dcpSize count, double stepSize,
                                double *values);
/**
 * @brief Dequantizes an array of 8-bit codes.
 * @param quantized 8-bit quantization codes.
 * @param count Number of codes.
 * @param stepSize Quantization step size.
 * @param values Receives dequantized values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ScalarDequantizeBytes(const dcpI8 *quantized, dcpSize count, double stepSize,
                                     double *values);
/**
 * @brief Writes values with scalar quantization.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @param stepSize Quantization step size.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ScalarWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                           double stepSize);
/**
 * @brief Reads scalar-quantized values.
 * @param input Source bit input.
 * @param values Pointer to the value array.
 * @param capacity Capacity of the destination buffer in elements.
 * @param count Number of elements to process.
 * @param stepSizeOut Receives the step size used to encode the values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ScalarRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count,
                          double *stepSizeOut);

DCP_END_EXTERN_C

#endif
