/*!
 * @file dcp/loss/dimsamp.h
 * @brief Dimensionality sampling helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_DIMSAMP_H
#define DCP_LOSS_DIMSAMP_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_DimSamplerSample(const double *points, dcpSize rows, dcpSize pointDimension,
                                const dcpSize *dimensions, dcpSize dimensionCount, double *sampled);
DCP_Status DCP_DimSamplerWrite(DCP_BitOutput *output, const double *points, dcpSize rows,
                               dcpSize pointDimension, const dcpSize *dimensions,
                               dcpSize dimensionCount);
DCP_Status DCP_DimSamplerRead(DCP_BitInput *input, double *sampled, dcpSize capacity,
                              dcpSize *rowsOut, dcpSize *columnsOut);
DCP_Status DCP_DimSamplerReadDimensions(DCP_BitInput *input, dcpSize *dimensions, dcpSize capacity,
                                        dcpSize *countOut);
DCP_Status DCP_DimSamplerFlatten(const double *matrix, dcpSize rows, dcpSize columns, double *flat);

DCP_END_EXTERN_C

#endif
