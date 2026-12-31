#include "dcp/loss/fractal.h"

#include "lossutil.h"

DCP_Status DCP_FractalWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                            dcpSize stride)
{
    dcpSize coarseLength;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (stride < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > (dcpSize)0x7FFFFFFFU || stride > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    coarseLength = count == 0 ? 0 : ((count - 1) / stride) + 1;
    status = dcpLossWriteInt32(output, (dcpI32)count);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteInt32(output, (dcpI32)stride);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteInt32(output, (dcpI32)coarseLength);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < coarseLength; index++)
    {
        status = dcpLossWriteDouble(output, values[index * stride]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_FractalRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count)
{
    dcpI32 rawLength;
    dcpI32 rawStride;
    dcpI32 rawCoarse;
    dcpSize length;
    dcpSize stride;
    dcpSize coarseLength;
    const DCP_Allocator *allocator;
    double *coarse;
    dcpSize index;
    dcpSize coarseIndex;
    double fraction;
    DCP_Status status;

    if (input == DCP_NULL || count == DCP_NULL || (values == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossReadInt32(input, &rawLength);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadInt32(input, &rawStride);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawLength < 0 || rawStride < 1)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    length = (dcpSize)rawLength;
    stride = (dcpSize)rawStride;
    if (length > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    coarseLength = length == 0 ? 0 : ((length - 1) / stride) + 1;
    if (coarseLength > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpLossReadInt32(input, &rawCoarse);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCoarse < 0 || (dcpSize)rawCoarse != coarseLength)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    allocator = DCP_DefaultAllocator();
    coarse = DCP_NULL;
    if (coarseLength != 0)
    {
        if (coarseLength > ((dcpSize)-1) / sizeof(double))
        {
            return DCP_ERROR_OVERFLOW;
        }
        coarse = (double *)DCP_AllocatorAllocate(allocator, coarseLength * sizeof(double));
        if (coarse == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    for (index = 0; index < coarseLength; index++)
    {
        status = dcpLossReadDouble(input, &coarse[index]);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, coarse);
            return status;
        }
    }
    for (index = 0; index < length; index++)
    {
        coarseIndex = index / stride;
        if (coarseIndex + 1 >= coarseLength)
        {
            values[index] = coarse[coarseIndex];
        }
        else
        {
            fraction = (double)(index % stride) / (double)stride;
            values[index] =
                coarse[coarseIndex] + fraction * (coarse[coarseIndex + 1] - coarse[coarseIndex]);
        }
    }
    DCP_AllocatorDeallocate(allocator, coarse);
    *count = length;
    return DCP_OK;
}
