#include "dcp/loss/orthblk.h"

#include "dcp/loss/scalarq.h"
#include "dcp/sig/dct.h"
#include "lossutil.h"

struct DCP_OrthBlockResult
{
    dcpSize valueCount;
    dcpSize blockSize;
    double maxAbsoluteError;
    double stepSize;
    dcpSize blockCount;
    dcpI32 *coefficients;
    const DCP_Allocator *allocator;
};

DCP_Status DCP_OrthBlockCompress(DCP_OrthBlockResult **out, const float *values, dcpSize count,
                                 dcpSize blockSize, double maxAbsoluteError,
                                 const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_OrthBlockResult *result;
    double stepSize;
    double *inputBlock;
    double *transformed;
    dcpSize blockCount;
    dcpSize coefficientCount;
    dcpSize block;
    dcpSize index;
    dcpSize source;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if ((values == DCP_NULL && count != 0) || blockSize == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!(maxAbsoluteError > 0.0) || !dcpLossDoubleIsFinite(maxAbsoluteError))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    blockCount = count == 0 ? 0 : ((count - 1) / blockSize) + 1;
    if (!dcpLossSizeMul(blockCount, blockSize, &coefficientCount))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (coefficientCount > ((dcpSize)-1) / sizeof(dcpI32) ||
        blockSize > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    stepSize = 2.0 * maxAbsoluteError / dcpLossSqrt((double)blockSize);
    if (!(stepSize > 0.0) || !dcpLossDoubleIsFinite(stepSize))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = dcpLossAllocator(allocator);
    result = (DCP_OrthBlockResult *)DCP_AllocatorAllocate(selected, sizeof(DCP_OrthBlockResult));
    if (result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    result->valueCount = count;
    result->blockSize = blockSize;
    result->maxAbsoluteError = maxAbsoluteError;
    result->stepSize = stepSize;
    result->blockCount = blockCount;
    result->coefficients = DCP_NULL;
    result->allocator = selected;
    if (coefficientCount != 0)
    {
        result->coefficients =
            (dcpI32 *)DCP_AllocatorAllocate(selected, coefficientCount * sizeof(dcpI32));
    }
    inputBlock = (double *)DCP_AllocatorAllocate(selected, blockSize * sizeof(double));
    transformed = (double *)DCP_AllocatorAllocate(selected, blockSize * sizeof(double));
    if ((coefficientCount != 0 && result->coefficients == DCP_NULL) || inputBlock == DCP_NULL ||
        transformed == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, result->coefficients);
        DCP_AllocatorDeallocate(selected, inputBlock);
        DCP_AllocatorDeallocate(selected, transformed);
        DCP_AllocatorDeallocate(selected, result);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_OK;
    for (block = 0; block < blockCount && status == DCP_OK; block++)
    {
        for (index = 0; index < blockSize; index++)
        {
            source = block * blockSize + index;
            inputBlock[index] = source < count ? (double)values[source] : 0.0;
        }
        status = DCP_DiscreteCosineTransformForward(inputBlock, transformed, blockSize);
        if (status != DCP_OK)
        {
            break;
        }
        for (index = 0; index < blockSize; index++)
        {
            status = DCP_ScalarQuantizeValue(transformed[index], stepSize,
                                             &result->coefficients[block * blockSize + index]);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    DCP_AllocatorDeallocate(selected, inputBlock);
    DCP_AllocatorDeallocate(selected, transformed);
    if (status != DCP_OK)
    {
        DCP_OrthBlockResultDestroy(result);
        return status;
    }
    *out = result;
    return DCP_OK;
}

void DCP_OrthBlockResultDestroy(DCP_OrthBlockResult *result)
{
    if (result == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(result->allocator, result->coefficients);
    DCP_AllocatorDeallocate(result->allocator, result);
}

DCP_Status DCP_OrthBlockDecompress(const DCP_OrthBlockResult *result, float *values,
                                   dcpSize capacity)
{
    const DCP_Allocator *allocator;
    double *coefficients;
    double *spatial;
    dcpSize block;
    dcpSize index;
    dcpSize destination;
    DCP_Status status;

    if (result == DCP_NULL || (values == DCP_NULL && result->valueCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->valueCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    allocator = result->allocator;
    if (result->blockSize > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    coefficients = (double *)DCP_AllocatorAllocate(allocator, result->blockSize * sizeof(double));
    spatial = (double *)DCP_AllocatorAllocate(allocator, result->blockSize * sizeof(double));
    if (coefficients == DCP_NULL || spatial == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, coefficients);
        DCP_AllocatorDeallocate(allocator, spatial);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_OK;
    for (block = 0; block < result->blockCount && status == DCP_OK; block++)
    {
        for (index = 0; index < result->blockSize; index++)
        {
            status =
                DCP_ScalarDequantizeValue(result->coefficients[block * result->blockSize + index],
                                          result->stepSize, &coefficients[index]);
            if (status != DCP_OK)
            {
                break;
            }
        }
        if (status != DCP_OK)
        {
            break;
        }
        status = DCP_DiscreteCosineTransformInverse(coefficients, spatial, result->blockSize);
        if (status != DCP_OK)
        {
            break;
        }
        for (index = 0; index < result->blockSize; index++)
        {
            destination = block * result->blockSize + index;
            if (destination < result->valueCount)
            {
                values[destination] = (float)spatial[index];
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, coefficients);
    DCP_AllocatorDeallocate(allocator, spatial);
    return status;
}

DCP_Status DCP_OrthBlockValueCount(const DCP_OrthBlockResult *result, dcpSize *valueCount)
{
    if (result == DCP_NULL || valueCount == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *valueCount = result->valueCount;
    return DCP_OK;
}

DCP_Status DCP_OrthBlockBlockSize(const DCP_OrthBlockResult *result, dcpSize *blockSize)
{
    if (result == DCP_NULL || blockSize == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *blockSize = result->blockSize;
    return DCP_OK;
}

DCP_Status DCP_OrthBlockMaxAbsoluteError(const DCP_OrthBlockResult *result, double *error)
{
    if (result == DCP_NULL || error == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *error = result->maxAbsoluteError;
    return DCP_OK;
}

DCP_Status DCP_OrthBlockStepSize(const DCP_OrthBlockResult *result, double *stepSize)
{
    if (result == DCP_NULL || stepSize == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *stepSize = result->stepSize;
    return DCP_OK;
}

DCP_Status DCP_OrthBlockBlockCount(const DCP_OrthBlockResult *result, dcpSize *blockCount)
{
    if (result == DCP_NULL || blockCount == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *blockCount = result->blockCount;
    return DCP_OK;
}

DCP_Status DCP_OrthBlockCoefficients(const DCP_OrthBlockResult *result, dcpI32 *coefficients,
                                     dcpSize capacity)
{
    dcpSize coefficientCount;
    dcpSize index;

    if (result == DCP_NULL || (coefficients == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpLossSizeMul(result->blockCount, result->blockSize, &coefficientCount))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (coefficientCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < coefficientCount; index++)
    {
        coefficients[index] = result->coefficients[index];
    }
    return DCP_OK;
}
