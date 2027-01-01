/*!
 * @file dcp/loss/periodw.h
 * @brief Periodic weighting helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_PERIODW_H
#define DCP_LOSS_PERIODW_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_PeriodicWaveWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                                 dcpSize period);
DCP_Status DCP_PeriodicWaveRead(DCP_BitInput *input, double *values, dcpSize capacity,
                                dcpSize *count);

DCP_END_EXTERN_C

#endif
