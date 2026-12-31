#include "dcp/loss/vecq.h"

#include "lossutil.h"

static dcpSize dcpVecNearest(const double *centroids, dcpSize codebookSize, dcpSize dimension,
                             const double *vector)
{
    dcpSize bestIndex;
    double bestDistance;
    dcpSize cluster;
    dcpSize dim;
    double distance;
    double difference;

    bestIndex = 0;
    bestDistance = 0.0;
    for (dim = 0; dim < dimension; dim++)
    {
        difference = centroids[dim] - vector[dim];
        bestDistance += difference * difference;
    }
    for (cluster = 1; cluster < codebookSize; cluster++)
    {
        distance = 0.0;
        for (dim = 0; dim < dimension; dim++)
        {
            difference = centroids[cluster * dimension + dim] - vector[dim];
            distance += difference * difference;
        }
        if (distance < bestDistance)
        {
            bestDistance = distance;
            bestIndex = cluster;
        }
    }
    return bestIndex;
}

DCP_Status DCP_VectorQuantizerWrite(DCP_BitOutput *output, const double *vectors, dcpSize rows,
                                    dcpSize dimension, dcpSize codebookSize, dcpSize iterations)
{
    const DCP_Allocator *allocator;
    dcpSize actualSize;
    double *centroids;
    double *sums;
    dcpSize *counts;
    dcpSize *assignments;
    dcpSize row;
    dcpSize dim;
    dcpSize cluster;
    dcpSize iteration;
    dcpSize nearest;
    dcpSize bitsPerIndex;
    dcpSize total;
    DCP_Status status;

    if (output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (rows == 0)
    {
        status = dcpLossWriteInt32(output, 0);
        if (status == DCP_OK)
        {
            status = dcpLossWriteInt32(output, 0);
        }
        if (status == DCP_OK)
        {
            status = dcpLossWriteInt32(output, 1);
        }
        return status;
    }
    if (vectors == DCP_NULL || dimension == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (codebookSize < 1 || codebookSize > 256)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (rows > (dcpSize)0x7FFFFFFFU || dimension > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    actualSize = codebookSize < rows ? codebookSize : rows;
    if (!dcpLossSizeMul(rows, dimension, &total) || total > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (!dcpLossSizeMul(actualSize, dimension, &total) || total > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (rows > ((dcpSize)-1) / sizeof(dcpSize) || actualSize > ((dcpSize)-1) / sizeof(dcpSize))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    centroids = (double *)DCP_AllocatorAllocate(allocator, actualSize * dimension * sizeof(double));
    sums = (double *)DCP_AllocatorAllocate(allocator, actualSize * dimension * sizeof(double));
    counts = (dcpSize *)DCP_AllocatorAllocate(allocator, actualSize * sizeof(dcpSize));
    assignments = (dcpSize *)DCP_AllocatorAllocate(allocator, rows * sizeof(dcpSize));
    if (centroids == DCP_NULL || sums == DCP_NULL || counts == DCP_NULL || assignments == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, centroids);
        DCP_AllocatorDeallocate(allocator, sums);
        DCP_AllocatorDeallocate(allocator, counts);
        DCP_AllocatorDeallocate(allocator, assignments);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (cluster = 0; cluster < actualSize; cluster++)
    {
        for (dim = 0; dim < dimension; dim++)
        {
            centroids[cluster * dimension + dim] = vectors[cluster * dimension + dim];
        }
    }
    for (iteration = 0; iteration < iterations; iteration++)
    {
        for (cluster = 0; cluster < actualSize; cluster++)
        {
            counts[cluster] = 0;
            for (dim = 0; dim < dimension; dim++)
            {
                sums[cluster * dimension + dim] = 0.0;
            }
        }
        for (row = 0; row < rows; row++)
        {
            nearest = dcpVecNearest(centroids, actualSize, dimension, vectors + row * dimension);
            assignments[row] = nearest;
            counts[nearest]++;
            for (dim = 0; dim < dimension; dim++)
            {
                sums[nearest * dimension + dim] += vectors[row * dimension + dim];
            }
        }
        for (cluster = 0; cluster < actualSize; cluster++)
        {
            if (counts[cluster] > 0)
            {
                for (dim = 0; dim < dimension; dim++)
                {
                    centroids[cluster * dimension + dim] =
                        sums[cluster * dimension + dim] / (double)counts[cluster];
                }
            }
        }
    }
    for (row = 0; row < rows; row++)
    {
        assignments[row] =
            dcpVecNearest(centroids, actualSize, dimension, vectors + row * dimension);
    }
    bitsPerIndex = actualSize <= 1 ? 1 : dcpLossBitWidth((dcpU64)(actualSize - 1));
    status = dcpLossWriteInt32(output, (dcpI32)rows);
    if (status == DCP_OK)
    {
        status = dcpLossWriteInt32(output, (dcpI32)dimension);
    }
    if (status == DCP_OK)
    {
        status = dcpLossWriteInt32(output, (dcpI32)actualSize);
    }
    if (status == DCP_OK)
    {
        status = dcpLossWriteInt32(output, (dcpI32)bitsPerIndex);
    }
    if (status == DCP_OK)
    {
        for (cluster = 0; cluster < actualSize; cluster++)
        {
            for (dim = 0; dim < dimension; dim++)
            {
                status = dcpLossWriteDouble(output, centroids[cluster * dimension + dim]);
                if (status != DCP_OK)
                {
                    break;
                }
            }
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    if (status == DCP_OK)
    {
        for (row = 0; row < rows; row++)
        {
            status = dcpLossWriteUnsigned(output, (dcpU32)bitsPerIndex, (dcpU64)assignments[row]);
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

DCP_Status DCP_VectorQuantizerRead(DCP_BitInput *input, double *vectors, dcpSize capacity,
                                   dcpSize *rowsOut, dcpSize *dimensionOut)
{
    dcpI32 rawVectorCount;
    dcpI32 rawDimension;
    dcpI32 rawCodebook;
    dcpI32 rawBits;
    dcpSize vectorCount;
    dcpSize dimension;
    dcpSize codebookSize;
    dcpSize bitsPerIndex;
    dcpSize total;
    dcpSize row;
    dcpSize dim;
    dcpSize cluster;
    dcpSize clusterIndex;
    dcpU64 assignment;
    const DCP_Allocator *allocator;
    double *centroids;
    DCP_Status status;

    if (input == DCP_NULL || rowsOut == DCP_NULL || dimensionOut == DCP_NULL ||
        (vectors == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossReadInt32(input, &rawVectorCount);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadInt32(input, &rawDimension);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadInt32(input, &rawCodebook);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawVectorCount == 0 && rawDimension == 0)
    {
        *rowsOut = 0;
        *dimensionOut = 0;
        return DCP_OK;
    }
    if (rawVectorCount < 0 || rawDimension < 1 || rawCodebook < 1 || rawCodebook > 256)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = dcpLossReadInt32(input, &rawBits);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawBits < 1 || rawBits > 8)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    vectorCount = (dcpSize)rawVectorCount;
    dimension = (dcpSize)rawDimension;
    codebookSize = (dcpSize)rawCodebook;
    bitsPerIndex = (dcpSize)rawBits;
    if (!dcpLossSizeMul(vectorCount, dimension, &total))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (total > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (!dcpLossSizeMul(codebookSize, dimension, &total) || total > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    centroids =
        (double *)DCP_AllocatorAllocate(allocator, codebookSize * dimension * sizeof(double));
    if (centroids == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (cluster = 0; cluster < codebookSize; cluster++)
    {
        for (dim = 0; dim < dimension; dim++)
        {
            status = dcpLossReadDouble(input, &centroids[cluster * dimension + dim]);
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(allocator, centroids);
                return status;
            }
        }
    }
    for (row = 0; row < vectorCount; row++)
    {
        status = dcpLossReadUnsigned(input, (dcpU32)bitsPerIndex, &assignment);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, centroids);
            return status;
        }
        if (assignment >= (dcpU64)codebookSize)
        {
            DCP_AllocatorDeallocate(allocator, centroids);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        clusterIndex = (dcpSize)assignment;
        for (dim = 0; dim < dimension; dim++)
        {
            vectors[row * dimension + dim] = centroids[clusterIndex * dimension + dim];
        }
    }
    DCP_AllocatorDeallocate(allocator, centroids);
    *rowsOut = vectorCount;
    *dimensionOut = dimension;
    return DCP_OK;
}
