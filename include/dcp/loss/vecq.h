/*!
 * @file dcp/loss/vecq.h
 * @brief Vector quantization helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_VECQ_H
#define DCP_LOSS_VECQ_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_VectorQuantizerWrite(DCP_BitOutput *output, const double *vectors, dcpSize rows,
                                    dcpSize dimension, dcpSize codebookSize, dcpSize iterations);
DCP_Status DCP_VectorQuantizerRead(DCP_BitInput *input, double *vectors, dcpSize capacity,
                                   dcpSize *rowsOut, dcpSize *dimensionOut);

DCP_END_EXTERN_C

#endif
