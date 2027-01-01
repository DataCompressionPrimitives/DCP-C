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

/**
 * @brief Writes vectors using vector quantization.
 * @param output Destination bit output.
 * @param vectors Input row-major vectors.
 * @param rows Number of vectors.
 * @param dimension Vector dimension.
 * @param codebookSize Codebook size.
 * @param iterations Number of k-means iterations.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_VectorQuantizerWrite(DCP_BitOutput *output, const double *vectors, dcpSize rows,
                                    dcpSize dimension, dcpSize codebookSize, dcpSize iterations);
/**
 * @brief Reads vector-quantized vectors.
 * @param input Source bit input.
 * @param vectors Receives decoded vectors.
 * @param capacity Capacity of the vectors array.
 * @param rowsOut Receives the number of rows.
 * @param dimensionOut Receives the vector dimension.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_VectorQuantizerRead(DCP_BitInput *input, double *vectors, dcpSize capacity,
                                   dcpSize *rowsOut, dcpSize *dimensionOut);

DCP_END_EXTERN_C

#endif
