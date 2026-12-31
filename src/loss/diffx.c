#include "dcp/loss/diffx.h"

#include "lossutil.h"

DCP_Status DCP_DifferentialTransform(const double *values, dcpSize count, double *deltas)
{
    dcpSize index;
    double previous;

    if ((values == DCP_NULL || deltas == DCP_NULL) && count != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    previous = 0.0;
    for (index = 0; index < count; index++)
    {
        deltas[index] = values[index] - previous;
        previous = values[index];
    }
    return DCP_OK;
}

DCP_Status DCP_DifferentialInverse(const double *deltas, dcpSize count, double *values)
{
    dcpSize index;
    double running;

    if ((deltas == DCP_NULL || values == DCP_NULL) && count != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    running = 0.0;
    for (index = 0; index < count; index++)
    {
        running += deltas[index];
        values[index] = running;
    }
    return DCP_OK;
}

DCP_Status DCP_DifferentialWrite(DCP_BitOutput *output, const double *values, dcpSize count)
{
    const DCP_Allocator *allocator;
    double *deltas;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count == 0)
    {
        return dcpLossWriteDoubles(output, DCP_NULL, 0);
    }
    if (count > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    deltas = (double *)DCP_AllocatorAllocate(allocator, count * sizeof(double));
    if (deltas == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_DifferentialTransform(values, count, deltas);
    if (status == DCP_OK)
    {
        status = dcpLossWriteDoubles(output, deltas, count);
    }
    DCP_AllocatorDeallocate(allocator, deltas);
    return status;
}

DCP_Status DCP_DifferentialRead(DCP_BitInput *input, double *values, dcpSize capacity,
                                dcpSize *count)
{
    DCP_Status status;
    dcpSize storedCount;

    if (input == DCP_NULL || count == DCP_NULL || (values == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossReadDoubles(input, values, capacity, &storedCount);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_DifferentialInverse(values, storedCount, values);
    if (status != DCP_OK)
    {
        return status;
    }
    *count = storedCount;
    return DCP_OK;
}
