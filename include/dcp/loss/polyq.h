/*!
 * @file dcp/loss/polyq.h
 * @brief Polynomial quantization helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_POLYQ_H
#define DCP_LOSS_POLYQ_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_PolynomialFit(const double *values, dcpSize count, dcpU32 degree,
                             double *coefficients, dcpSize capacity);
DCP_Status DCP_PolynomialEvaluate(const double *coefficients, dcpSize coefficientCount,
                                  dcpSize count, double *values);
DCP_Status DCP_PolynomialWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                               dcpU32 degree);
DCP_Status DCP_PolynomialRead(DCP_BitInput *input, double *values, dcpSize capacity,
                              dcpSize *count);

DCP_END_EXTERN_C

#endif
