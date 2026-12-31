#include "dcp/loss/cluster.h"

#include "lossutil.h"

static dcpSize dcpClusterNearest(const double *centroids, dcpSize clusterCount, double value)
{
    dcpSize bestIndex;
    double bestDistance;
    dcpSize index;
    double distance;

    bestIndex = 0;
    bestDistance = dcpLossAbsDouble(value - centroids[0]);
    for (index = 1; index < clusterCount; index++)
    {
        distance = dcpLossAbsDouble(value - centroids[index]);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            bestIndex = index;
        }
    }
    return bestIndex;
}

DCP_Status DCP_ClusteringWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                               dcpSize clusterCount, dcpSize iterations)
{
    double minimum;
    double maximum;
    dcpSize actualClusters;
    dcpSize bitsPerCluster;
    const DCP_Allocator *allocator;
    double *centroids;
    double *sums;
    dcpSize *counts;
    dcpSize *assignments;
    dcpSize index;
    dcpSize cluster;
    dcpSize iteration;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (clusterCount < 1 || clusterCount > 256)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    minimum = 0.0;
    maximum = 0.0;
    if (count > 0)
    {
        minimum = values[0];
        maximum = values[0];
        for (index = 0; index < count; index++)
        {
            if (values[index] < minimum)
            {
                minimum = values[index];
            }
            if (values[index] > maximum)
            {
                maximum = values[index];
            }
        }
    }
    actualClusters = clusterCount < count ? clusterCount : count;
    if (actualClusters < 1)
    {
        actualClusters = 1;
    }
    bitsPerCluster = actualClusters <= 1 ? 1 : dcpLossBitWidth((dcpU64)(actualClusters - 1));
    allocator = DCP_DefaultAllocator();
    if (count > ((dcpSize)-1) / sizeof(dcpSize) || actualClusters > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    centroids = (double *)DCP_AllocatorAllocate(allocator, actualClusters * sizeof(double));
    sums = (double *)DCP_AllocatorAllocate(allocator, actualClusters * sizeof(double));
    counts = (dcpSize *)DCP_AllocatorAllocate(allocator, actualClusters * sizeof(dcpSize));
    assignments = DCP_NULL;
    if (count != 0)
    {
        assignments = (dcpSize *)DCP_AllocatorAllocate(allocator, count * sizeof(dcpSize));
    }
    if (centroids == DCP_NULL || sums == DCP_NULL || counts == DCP_NULL ||
        (count != 0 && assignments == DCP_NULL))
    {
        DCP_AllocatorDeallocate(allocator, centroids);
        DCP_AllocatorDeallocate(allocator, sums);
        DCP_AllocatorDeallocate(allocator, counts);
        DCP_AllocatorDeallocate(allocator, assignments);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < actualClusters; index++)
    {
        if (actualClusters == 1)
        {
            centroids[index] = (minimum + maximum) / 2.0;
        }
        else
        {
            centroids[index] =
                minimum + ((maximum - minimum) * (double)index) / (double)(actualClusters - 1);
        }
    }
    for (index = 0; index < count; index++)
    {
        assignments[index] = 0;
    }
    for (iteration = 0; iteration < iterations; iteration++)
    {
        for (cluster = 0; cluster < actualClusters; cluster++)
        {
            sums[cluster] = 0.0;
            counts[cluster] = 0;
        }
        for (index = 0; index < count; index++)
        {
            cluster = dcpClusterNearest(centroids, actualClusters, values[index]);
            assignments[index] = cluster;
            sums[cluster] += values[index];
            counts[cluster]++;
        }
        for (cluster = 0; cluster < actualClusters; cluster++)
        {
            if (counts[cluster] > 0)
            {
                centroids[cluster] = sums[cluster] / (double)counts[cluster];
            }
        }
    }
    for (index = 0; index < count; index++)
    {
        assignments[index] = dcpClusterNearest(centroids, actualClusters, values[index]);
    }
    status = dcpLossWriteInt32(output, (dcpI32)count);
    if (status == DCP_OK)
    {
        status = dcpLossWriteInt32(output, (dcpI32)actualClusters);
    }
    if (status == DCP_OK)
    {
        status = dcpLossWriteInt32(output, (dcpI32)bitsPerCluster);
    }
    if (status == DCP_OK)
    {
        for (cluster = 0; cluster < actualClusters; cluster++)
        {
            status = dcpLossWriteDouble(output, centroids[cluster]);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    if (status == DCP_OK)
    {
        for (index = 0; index < count; index++)
        {
            status =
                dcpLossWriteUnsigned(output, (dcpU32)bitsPerCluster, (dcpU64)assignments[index]);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, centroids);
    DCP_AllocatorDeallocate(allocator, sums);
    DCP_AllocatorDeallocate(allocator, counts);
    DCP_AllocatorDeallocate(allocator, assignments);
    return status;
}

DCP_Status DCP_ClusteringRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count)
{
    dcpI32 rawCount;
    dcpI32 rawClusters;
    dcpI32 rawBits;
    dcpSize storedCount;
    dcpSize clusterCount;
    dcpSize bitsPerCluster;
    const DCP_Allocator *allocator;
    double *centroids;
    dcpSize index;
    dcpSize cluster;
    dcpU64 assignment;
    DCP_Status status;

    if (input == DCP_NULL || count == DCP_NULL || (values == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossReadInt32(input, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadInt32(input, &rawClusters);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadInt32(input, &rawBits);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount < 0 || rawClusters < 1 || rawClusters > 256 || rawBits < 1 || rawBits > 8)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    storedCount = (dcpSize)rawCount;
    clusterCount = (dcpSize)rawClusters;
    bitsPerCluster = (dcpSize)rawBits;
    if (storedCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    allocator = DCP_DefaultAllocator();
    centroids = (double *)DCP_AllocatorAllocate(allocator, clusterCount * sizeof(double));
    if (centroids == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (cluster = 0; cluster < clusterCount; cluster++)
    {
        status = dcpLossReadDouble(input, &centroids[cluster]);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, centroids);
            return status;
        }
    }
    for (index = 0; index < storedCount; index++)
    {
        status = dcpLossReadUnsigned(input, (dcpU32)bitsPerCluster, &assignment);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, centroids);
            return status;
        }
        if (assignment >= (dcpU64)clusterCount)
        {
            DCP_AllocatorDeallocate(allocator, centroids);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        values[index] = centroids[(dcpSize)assignment];
    }
    DCP_AllocatorDeallocate(allocator, centroids);
    *count = storedCount;
    return DCP_OK;
}
