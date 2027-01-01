/*!
 * @file dcp/loss/eigsamp.h
 * @brief Eigenvalue sampling helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_EIGSAMP_H
#define DCP_LOSS_EIGSAMP_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_EigenSamplerSample(const double *data, dcpSize rows, dcpSize dimension,
                                  dcpSize components, double *sampled);
DCP_Status DCP_EigenSamplerWrite(DCP_BitOutput *output, const double *data, dcpSize rows,
                                 dcpSize dimension, dcpSize components);
DCP_Status DCP_EigenSamplerRead(DCP_BitInput *input, double *data, dcpSize capacity,
                                dcpSize *rowsOut, dcpSize *columnsOut);

DCP_END_EXTERN_C

#endif
