#include "dcp/loss/matryq.h"

#include "dcp/loss/groupq.h"
#include "lossutil.h"

struct DCP_MatryoshkaResult
{
    dcpSize layerCount;
    dcpSize *layerDimensions;
    dcpSize *layerOffsets;
    float *values;
    const DCP_Allocator *allocator;
};

DCP_Status DCP_MatryoshkaHintInit(DCP_MatryoshkaHint *hint, dcpI64 logicalUnitCount,
                                  dcpI64 maxBitsToRead, dcpI64 maxQualityLayer)
{
    if (hint == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (logicalUnitCount < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (maxBitsToRead < 0 && maxBitsToRead != DCP_MATRYOSHKA_UNBOUNDED)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (maxQualityLayer < 0 && maxQualityLayer != DCP_MATRYOSHKA_UNBOUNDED)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    hint->logicalUnitCount = logicalUnitCount;
    hint->maxBitsToRead = maxBitsToRead;
    hint->maxQualityLayer = maxQualityLayer;
    return DCP_OK;
}

DCP_Status DCP_MatryoshkaHintAllowsLayer(const DCP_MatryoshkaHint *hint, dcpSize layer,
                                         dcpBool *allowed)
{
    if (hint == DCP_NULL || allowed == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (hint->logicalUnitCount < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (hint->maxBitsToRead < 0 && hint->maxBitsToRead != DCP_MATRYOSHKA_UNBOUNDED)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (hint->maxQualityLayer < 0 && hint->maxQualityLayer != DCP_MATRYOSHKA_UNBOUNDED)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (hint->maxQualityLayer < 0 || (dcpI64)layer <= hint->maxQualityLayer)
    {
        *allowed = DCP_TRUE;
    }
    else
    {
        *allowed = DCP_FALSE;
    }
    return DCP_OK;
}

DCP_Status DCP_MatryoshkaQuantize(DCP_MatryoshkaResult **out, const float *vector, dcpSize count,
                                  const dcpSize *prefixDimensions, dcpSize prefixCount,
                                  const DCP_MatryoshkaHint *hint, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpSize layer;
    dcpSize previous;
    dcpSize allowedLayers;
    dcpSize totalValues;
    dcpSize dimension;
    dcpSize offset;
    dcpBool allowed;
    DCP_MatryoshkaResult *result;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if ((vector == DCP_NULL && count != 0) || prefixDimensions == DCP_NULL || prefixCount == 0 ||
        hint == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    previous = 0;
    allowedLayers = 0;
    for (layer = 0; layer < prefixCount; layer++)
    {
        dimension = prefixDimensions[layer];
        if (dimension <= previous || dimension > count)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        previous = dimension;
        status = DCP_MatryoshkaHintAllowsLayer(hint, layer, &allowed);
        if (status != DCP_OK)
        {
            return status;
        }
        if (allowed != DCP_FALSE)
        {
            allowedLayers++;
        }
    }
    totalValues = 0;
    for (layer = 0; layer < allowedLayers; layer++)
    {
        dimension = prefixDimensions[layer];
        if (totalValues > ((dcpSize)-1) - dimension)
        {
            return DCP_ERROR_OVERFLOW;
        }
        totalValues += dimension;
    }
    if (allowedLayers > ((dcpSize)-1) / sizeof(dcpSize) ||
        (totalValues != 0 && totalValues > ((dcpSize)-1) / sizeof(float)))
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = dcpLossAllocator(allocator);
    result = (DCP_MatryoshkaResult *)DCP_AllocatorAllocate(selected, sizeof(DCP_MatryoshkaResult));
    if (result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    result->layerCount = allowedLayers;
    result->layerDimensions = DCP_NULL;
    result->layerOffsets = DCP_NULL;
    result->values = DCP_NULL;
    result->allocator = selected;
    if (allowedLayers != 0)
    {
        result->layerDimensions =
            (dcpSize *)DCP_AllocatorAllocate(selected, allowedLayers * sizeof(dcpSize));
        result->layerOffsets =
            (dcpSize *)DCP_AllocatorAllocate(selected, allowedLayers * sizeof(dcpSize));
    }
    if (totalValues != 0)
    {
        result->values = (float *)DCP_AllocatorAllocate(selected, totalValues * sizeof(float));
    }
    if ((allowedLayers != 0 &&
         (result->layerDimensions == DCP_NULL || result->layerOffsets == DCP_NULL)) ||
        (totalValues != 0 && result->values == DCP_NULL))
    {
        DCP_MatryoshkaResultDestroy(result);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    offset = 0;
    for (layer = 0; layer < allowedLayers; layer++)
    {
        DCP_GroupWiseQuantized *quantized;
        dcpSize groupSize;
        dimension = prefixDimensions[layer];
        result->layerDimensions[layer] = dimension;
        result->layerOffsets[layer] = offset;
        groupSize = dimension < 64 ? dimension : 64;
        status = DCP_GroupWiseQuantize(&quantized, vector, dimension, groupSize,
                                       DCP_GROUP_FORMAT_INT4, 0, selected);
        if (status != DCP_OK)
        {
            DCP_MatryoshkaResultDestroy(result);
            return status;
        }
        status = DCP_GroupWiseDequantize(quantized, result->values + offset, dimension);
        DCP_GroupWiseQuantizedDestroy(quantized);
        if (status != DCP_OK)
        {
            DCP_MatryoshkaResultDestroy(result);
            return status;
        }
        offset += dimension;
    }
    *out = result;
    return DCP_OK;
}

void DCP_MatryoshkaResultDestroy(DCP_MatryoshkaResult *result)
{
    if (result == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(result->allocator, result->layerDimensions);
    DCP_AllocatorDeallocate(result->allocator, result->layerOffsets);
    DCP_AllocatorDeallocate(result->allocator, result->values);
    DCP_AllocatorDeallocate(result->allocator, result);
}

DCP_Status DCP_MatryoshkaLayerCount(const DCP_MatryoshkaResult *result, dcpSize *layerCount)
{
    if (result == DCP_NULL || layerCount == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *layerCount = result->layerCount;
    return DCP_OK;
}

DCP_Status DCP_MatryoshkaLayer(const DCP_MatryoshkaResult *result, dcpSize layer,
                               const float **values, dcpSize *count)
{
    if (result == DCP_NULL || values == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (layer >= result->layerCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *values = result->values + result->layerOffsets[layer];
    *count = result->layerDimensions[layer];
    return DCP_OK;
}

DCP_Status DCP_MatryoshkaLayerCopy(const DCP_MatryoshkaResult *result, dcpSize layer, float *values,
                                   dcpSize capacity)
{
    dcpSize index;
    const float *source;
    dcpSize count;

    if (result == DCP_NULL || layer >= result->layerCount || (values == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    count = result->layerDimensions[layer];
    if (count > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    source = result->values + result->layerOffsets[layer];
    for (index = 0; index < count; index++)
    {
        values[index] = source[index];
    }
    return DCP_OK;
}
