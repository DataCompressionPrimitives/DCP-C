#include "dcp/gfx/mmindex.h"

#include <float.h>

#include "../internal/dcpmath.h"

struct DCP_MotionMatchingIndex
{
    const DCP_Allocator *allocator;
    float *features;
    dcpSize rowCount;
    dcpSize dimensions;
};

static dcpBool dcpMmFinite(float value)
{
    return (value >= -FLT_MAX && value <= FLT_MAX) ? DCP_TRUE : DCP_FALSE;
}

static double dcpMmDistance(const float *a, const float *b, dcpSize dimensions)
{
    double squared;
    double difference;
    dcpSize index;

    squared = 0.0;
    for (index = 0; index < dimensions; index++)
    {
        difference = (double)a[index] - (double)b[index];
        squared += difference * difference;
    }
    return dcpMathSqrt(squared);
}

DCP_Status DCP_MotionMatchingIndexCreate(const float *const *features, dcpSize rowCount,
                                         dcpSize dimensions, const DCP_Allocator *allocator,
                                         DCP_MotionMatchingIndex **out)
{
    const DCP_Allocator *selected;
    DCP_MotionMatchingIndex *index;
    dcpSize total;
    dcpSize row;
    dcpSize column;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (features == DCP_NULL || rowCount == 0 || dimensions == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (rowCount > ((dcpSize)-1) / dimensions ||
        rowCount * dimensions > ((dcpSize)-1) / sizeof(float))
    {
        return DCP_ERROR_OVERFLOW;
    }
    total = rowCount * dimensions;
    for (row = 0; row < rowCount; row++)
    {
        if (features[row] == DCP_NULL)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        for (column = 0; column < dimensions; column++)
        {
            if (!dcpMmFinite(features[row][column]))
            {
                return DCP_ERROR_INVALID_ARGUMENT;
            }
        }
    }
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    index = (DCP_MotionMatchingIndex *)DCP_AllocatorAllocate(
        selected, (dcpSize)sizeof(DCP_MotionMatchingIndex));
    if (index == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    index->features = (float *)DCP_AllocatorAllocate(selected, total * sizeof(float));
    if (index->features == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, index);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    index->allocator = selected;
    index->rowCount = rowCount;
    index->dimensions = dimensions;
    for (row = 0; row < rowCount; row++)
    {
        for (column = 0; column < dimensions; column++)
        {
            index->features[row * dimensions + column] = features[row][column];
        }
    }
    *out = index;
    return DCP_OK;
}

DCP_Status DCP_MotionMatchingIndexDestroy(DCP_MotionMatchingIndex *index)
{
    if (index == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_AllocatorDeallocate(index->allocator, index->features);
    DCP_AllocatorDeallocate(index->allocator, index);
    return DCP_OK;
}

dcpSize DCP_MotionMatchingIndexSize(const DCP_MotionMatchingIndex *index)
{
    return index != DCP_NULL ? index->rowCount : 0;
}

dcpSize DCP_MotionMatchingIndexDimensions(const DCP_MotionMatchingIndex *index)
{
    return index != DCP_NULL ? index->dimensions : 0;
}

DCP_Status DCP_MotionMatchingIndexFindNearest(const DCP_MotionMatchingIndex *index,
                                              const float *query, dcpSize queryLength,
                                              dcpSize *bestIndex, double *bestDistance)
{
    dcpSize column;
    dcpSize row;
    dcpSize best;
    double bestValue;
    double candidate;

    if (index == DCP_NULL || query == DCP_NULL || bestIndex == DCP_NULL || bestDistance == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (queryLength != index->dimensions)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (column = 0; column < index->dimensions; column++)
    {
        if (!dcpMmFinite(query[column]))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    best = 0;
    bestValue = dcpMmDistance(index->features, query, index->dimensions);
    for (row = 1; row < index->rowCount; row++)
    {
        candidate =
            dcpMmDistance(index->features + row * index->dimensions, query, index->dimensions);
        if (candidate < bestValue)
        {
            bestValue = candidate;
            best = row;
        }
    }
    *bestIndex = best;
    *bestDistance = bestValue;
    return DCP_OK;
}
