/*!
 * @file dcp/loss/regress.h
 * @brief Linear regression helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_REGRESS_H
#define DCP_LOSS_REGRESS_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_RegressionFitLinear(const double *values, dcpSize count, double *intercept,
                                   double *slope);
DCP_Status DCP_RegressionWrite(DCP_BitOutput *output, const double *values, dcpSize count);
DCP_Status DCP_RegressionRead(DCP_BitInput *input, double *values, dcpSize capacity,
                              dcpSize *count);

DCP_END_EXTERN_C

#endif
