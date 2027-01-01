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

/**
 * @brief Samples selected dimensions from row-major points.
 * @param points Row-major input points.
 * @param rows Number of points.
 * @param pointDimension Number of dimensions per point.
 * @param dimensions Selected dimension indices.
 * @param dimensionCount Number of selected dimensions.
 * @param sampled Receives the sampled points.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DimSamplerSample(const double *points, dcpSize rows, dcpSize pointDimension,
                                const dcpSize *dimensions, dcpSize dimensionCount, double *sampled);
/**
 * @brief Writes dimension-sampled points.
 * @param output Destination bit output.
 * @param points Row-major input points.
 * @param rows Number of points.
 * @param pointDimension Number of dimensions per point.
 * @param dimensions Selected dimension indices.
 * @param dimensionCount Number of selected dimensions.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DimSamplerWrite(DCP_BitOutput *output, const double *points, dcpSize rows,
                               dcpSize pointDimension, const dcpSize *dimensions,
                               dcpSize dimensionCount);
/**
 * @brief Reads dimension-sampled points.
 * @param input Source bit input.
 * @param sampled Receives sampled values.
 * @param capacity Capacity of the sampled array.
 * @param rowsOut Receives the number of rows.
 * @param columnsOut Receives the number of columns.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DimSamplerRead(DCP_BitInput *input, double *sampled, dcpSize capacity,
                              dcpSize *rowsOut, dcpSize *columnsOut);
/**
 * @brief Reads the selected dimension list.
 * @param input Source bit input.
 * @param dimensions Receives selected dimensions.
 * @param capacity Capacity of the dimensions array.
 * @param countOut Receives the number of dimensions.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DimSamplerReadDimensions(DCP_BitInput *input, dcpSize *dimensions, dcpSize capacity,
                                        dcpSize *countOut);
/**
 * @brief Flattens a row-major matrix into a contiguous array.
 * @param matrix Row-major matrix.
 * @param rows Number of rows.
 * @param columns Number of columns.
 * @param flat Receives the flattened values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DimSamplerFlatten(const double *matrix, dcpSize rows, dcpSize columns, double *flat);

DCP_END_EXTERN_C

#endif
