/*!
 * @file dcp/loss/cluster.h
 * @brief Clustering and codebook helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_CLUSTER_H
#define DCP_LOSS_CLUSTER_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Writes values using k-means clustering quantization.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @param clusterCount Number of clusters.
 * @param iterations Number of k-means iterations.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ClusteringWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                               dcpSize clusterCount, dcpSize iterations);
/**
 * @brief Reads clustering-quantized values.
 * @param input Source bit input.
 * @param values Pointer to the value array.
 * @param capacity Capacity of the destination buffer in elements.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ClusteringRead(DCP_BitInput *input, double *values, dcpSize capacity,
                              dcpSize *count);

DCP_END_EXTERN_C

#endif
