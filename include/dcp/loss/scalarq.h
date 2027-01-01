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

DCP_Status DCP_ScalarQuantizeValue(double value, double stepSize, dcpI32 *quantized);
DCP_Status DCP_ScalarDequantizeValue(dcpI32 quantized, double stepSize, double *value);
DCP_Status DCP_ScalarQuantize(const double *values, dcpSize count, double stepSize,
                              dcpI32 *quantized);
DCP_Status DCP_ScalarDequantize(const dcpI32 *quantized, dcpSize count, double stepSize,
                                double *values);
DCP_Status DCP_ScalarDequantizeBytes(const dcpI8 *quantized, dcpSize count, double stepSize,
                                     double *values);
DCP_Status DCP_ScalarWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                           double stepSize);
DCP_Status DCP_ScalarRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count,
                          double *stepSizeOut);

DCP_END_EXTERN_C

#endif
