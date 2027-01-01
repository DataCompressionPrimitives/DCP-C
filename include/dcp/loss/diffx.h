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

DCP_Status DCP_DifferentialTransform(const double *values, dcpSize count, double *deltas);
DCP_Status DCP_DifferentialInverse(const double *deltas, dcpSize count, double *values);
DCP_Status DCP_DifferentialWrite(DCP_BitOutput *output, const double *values, dcpSize count);
DCP_Status DCP_DifferentialRead(DCP_BitInput *input, double *values, dcpSize capacity,
                                dcpSize *count);

DCP_END_EXTERN_C

#endif
