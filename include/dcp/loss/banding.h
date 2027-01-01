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

DCP_Status DCP_BandingWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                            double bandWidth);
DCP_Status DCP_BandingRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count);

DCP_END_EXTERN_C

#endif
