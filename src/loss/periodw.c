#include "dcp/loss/periodw.h"

#include "lossutil.h"

DCP_Status DCP_PeriodicWaveWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                                 dcpSize period)
{
    const DCP_Allocator *allocator;
    double *sums;
    dcpSize *counts;
    double *pattern;
    dcpSize index;
    dcpSize residue;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (period < 1 || period > 65536)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    if (period > ((dcpSize)-1) / sizeof(double) || period > ((dcpSize)-1) / sizeof(dcpSize))
    {
        return DCP_ERROR_OVERFLOW;
    }
    sums = (double *)DCP_AllocatorAllocate(allocator, period * sizeof(double));
    counts = (dcpSize *)DCP_AllocatorAllocate(allocator, period * sizeof(dcpSize));
    pattern = (double *)DCP_AllocatorAllocate(allocator, period * sizeof(double));
    if (sums == DCP_NULL || counts == DCP_NULL || pattern == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, sums);
        DCP_AllocatorDeallocate(allocator, counts);
        DCP_AllocatorDeallocate(allocator, pattern);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (residue = 0; residue < period; residue++)
    {
        sums[residue] = 0.0;
        counts[residue] = 0;
    }
    for (index = 0; index < count; index++)
    {
        residue = index % period;
        sums[residue] += values[index];
        counts[residue]++;
    }
    for (residue = 0; residue < period; residue++)
    {
        pattern[residue] = counts[residue] == 0 ? 0.0 : sums[residue] / (double)counts[residue];
    }
    status = dcpLossWriteInt32(output, (dcpI32)count);
    if (status == DCP_OK)
    {
        status = dcpLossWriteInt32(output, (dcpI32)period);
    }
    if (status == DCP_OK)
    {
        status = dcpLossWriteDoubles(output, pattern, period);
    }
    DCP_AllocatorDeallocate(allocator, sums);
    DCP_AllocatorDeallocate(allocator, counts);
    DCP_AllocatorDeallocate(allocator, pattern);
    return status;
}

DCP_Status DCP_PeriodicWaveRead(DCP_BitInput *input, double *values, dcpSize capacity,
                                dcpSize *count)
{
    dcpI32 rawLength;
    dcpI32 rawPeriod;
    dcpI32 rawPatternCount;
    dcpSize length;
    dcpSize period;
    const DCP_Allocator *allocator;
    double *pattern;
    dcpSize index;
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
    status = dcpLossReadInt32(input, &rawPeriod);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawLength < 0 || rawPeriod < 1 || rawPeriod > 65536)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    length = (dcpSize)rawLength;
    period = (dcpSize)rawPeriod;
    if (length > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    allocator = DCP_DefaultAllocator();
    if (period > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    pattern = (double *)DCP_AllocatorAllocate(allocator, period * sizeof(double));
    if (pattern == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = dcpLossReadInt32(input, &rawPatternCount);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, pattern);
        return status;
    }
    if (rawPatternCount < 0 || (dcpSize)rawPatternCount != period)
    {
        DCP_AllocatorDeallocate(allocator, pattern);
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (index = 0; index < period; index++)
    {
        status = dcpLossReadDouble(input, &pattern[index]);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, pattern);
            return status;
        }
    }
    for (index = 0; index < length; index++)
    {
        values[index] = pattern[index % period];
    }
    DCP_AllocatorDeallocate(allocator, pattern);
    *count = length;
    return DCP_OK;
}
