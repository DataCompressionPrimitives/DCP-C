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

/**
 * @brief Samples principal components from data.
 * @param data Pointer to the input data.
 * @param rows Number of rows in the matrix.
 * @param dimension Vector or matrix dimension.
 * @param components Components.
 * @param sampled Receives the sampled values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EigenSamplerSample(const double *data, dcpSize rows, dcpSize dimension,
                                  dcpSize components, double *sampled);
/**
 * @brief Writes eigen-sampled data.
 * @param output Destination bit output.
 * @param data Pointer to the input data.
 * @param rows Number of rows in the matrix.
 * @param dimension Vector or matrix dimension.
 * @param components Components.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EigenSamplerWrite(DCP_BitOutput *output, const double *data, dcpSize rows,
                                 dcpSize dimension, dcpSize components);
/**
 * @brief Reads eigen-sampled data.
 * @param input Source bit input.
 * @param data Pointer to the input data.
 * @param capacity Capacity of the destination buffer in elements.
 * @param rowsOut Rows out.
 * @param columnsOut Columns out.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EigenSamplerRead(DCP_BitInput *input, double *data, dcpSize capacity,
                                dcpSize *rowsOut, dcpSize *columnsOut);

DCP_END_EXTERN_C

#endif
