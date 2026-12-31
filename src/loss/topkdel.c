#include "dcp/loss/topkdel.h"

#include "lossutil.h"

struct DCP_TopKSparseResult
{
    dcpSize length;
    dcpSize topK;
    dcpSize *indices;
    float *values;
    float *residual;
    const DCP_Allocator *allocator;
};

DCP_Status DCP_TopKSparseEncode(DCP_TopKSparseResult **out, const float *gradient, dcpSize count,
                                dcpSize topK, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_TopKSparseResult *result;
    dcpU8 *selectedFlags;
    dcpSize index;
    dcpSize slot;
    dcpSize best;
    float bestAbs;
    float magnitude;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if ((gradient == DCP_NULL && count != 0) || topK > count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((count != 0 && count > ((dcpSize)-1) / sizeof(float)) ||
        (topK != 0 && topK > ((dcpSize)-1) / sizeof(float)) ||
        (topK != 0 && topK > ((dcpSize)-1) / sizeof(dcpSize)))
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = dcpLossAllocator(allocator);
    result = (DCP_TopKSparseResult *)DCP_AllocatorAllocate(selected, sizeof(DCP_TopKSparseResult));
    if (result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    result->length = count;
    result->topK = topK;
    result->indices = DCP_NULL;
    result->values = DCP_NULL;
    result->residual = DCP_NULL;
    result->allocator = selected;
    if (topK != 0)
    {
        result->indices = (dcpSize *)DCP_AllocatorAllocate(selected, topK * sizeof(dcpSize));
        result->values = (float *)DCP_AllocatorAllocate(selected, topK * sizeof(float));
    }
    if (count != 0)
    {
        result->residual = (float *)DCP_AllocatorAllocate(selected, count * sizeof(float));
    }
    selectedFlags = DCP_NULL;
    if (count != 0)
    {
        selectedFlags = (dcpU8 *)DCP_AllocatorAllocate(selected, count * sizeof(dcpU8));
    }
    if ((topK != 0 && (result->indices == DCP_NULL || result->values == DCP_NULL)) ||
        (count != 0 && (result->residual == DCP_NULL || selectedFlags == DCP_NULL)))
    {
        DCP_AllocatorDeallocate(selected, result->indices);
        DCP_AllocatorDeallocate(selected, result->values);
        DCP_AllocatorDeallocate(selected, result->residual);
        DCP_AllocatorDeallocate(selected, selectedFlags);
        DCP_AllocatorDeallocate(selected, result);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < count; index++)
    {
        result->residual[index] = gradient[index];
        selectedFlags[index] = 0;
    }
    for (slot = 0; slot < topK; slot++)
    {
        best = (dcpSize)-1;
        bestAbs = 0.0f;
        for (index = 0; index < count; index++)
        {
            if (selectedFlags[index] != 0)
            {
                continue;
            }
            magnitude = dcpLossAbsFloat(gradient[index]);
            if (best == (dcpSize)-1 || magnitude > bestAbs)
            {
                bestAbs = magnitude;
                best = index;
            }
        }
        if (best == (dcpSize)-1)
        {
            DCP_AllocatorDeallocate(selected, selectedFlags);
            DCP_TopKSparseDestroy(result);
            return DCP_ERROR_INTERNAL;
        }
        selectedFlags[best] = 1;
        result->indices[slot] = best;
        result->values[slot] = gradient[best];
        result->residual[best] = 0.0f;
    }
    DCP_AllocatorDeallocate(selected, selectedFlags);
    *out = result;
    return DCP_OK;
}

void DCP_TopKSparseDestroy(DCP_TopKSparseResult *result)
{
    if (result == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(result->allocator, result->indices);
    DCP_AllocatorDeallocate(result->allocator, result->values);
    DCP_AllocatorDeallocate(result->allocator, result->residual);
    DCP_AllocatorDeallocate(result->allocator, result);
}

DCP_Status DCP_TopKSparseDecode(const DCP_TopKSparseResult *result, float *dense, dcpSize capacity)
{
    dcpSize index;
    dcpSize slot;

    if (result == DCP_NULL || (dense == DCP_NULL && result->length != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->length > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < result->length; index++)
    {
        dense[index] = 0.0f;
    }
    for (slot = 0; slot < result->topK; slot++)
    {
        dense[result->indices[slot]] = result->values[slot];
    }
    return DCP_OK;
}

DCP_Status DCP_TopKSparseLength(const DCP_TopKSparseResult *result, dcpSize *length)
{
    if (result == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *length = result->length;
    return DCP_OK;
}

DCP_Status DCP_TopKSparseTopK(const DCP_TopKSparseResult *result, dcpSize *topK)
{
    if (result == DCP_NULL || topK == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *topK = result->topK;
    return DCP_OK;
}

DCP_Status DCP_TopKSparseIndices(const DCP_TopKSparseResult *result, dcpSize *indices,
                                 dcpSize capacity)
{
    dcpSize index;

    if (result == DCP_NULL || (indices == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->topK > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < result->topK; index++)
    {
        indices[index] = result->indices[index];
    }
    return DCP_OK;
}

DCP_Status DCP_TopKSparseValues(const DCP_TopKSparseResult *result, float *values, dcpSize capacity)
{
    dcpSize index;

    if (result == DCP_NULL || (values == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->topK > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < result->topK; index++)
    {
        values[index] = result->values[index];
    }
    return DCP_OK;
}

DCP_Status DCP_TopKSparseResidual(const DCP_TopKSparseResult *result, float *residual,
                                  dcpSize capacity)
{
    dcpSize index;

    if (result == DCP_NULL || (residual == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->length > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < result->length; index++)
    {
        residual[index] = result->residual[index];
    }
    return DCP_OK;
}
