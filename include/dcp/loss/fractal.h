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

DCP_Status DCP_FractalWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                            dcpSize stride);
DCP_Status DCP_FractalRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count);

DCP_END_EXTERN_C

#endif
