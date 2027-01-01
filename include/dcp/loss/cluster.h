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

DCP_Status DCP_ClusteringWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                               dcpSize clusterCount, dcpSize iterations);
DCP_Status DCP_ClusteringRead(DCP_BitInput *input, double *values, dcpSize capacity,
                              dcpSize *count);

DCP_END_EXTERN_C

#endif
