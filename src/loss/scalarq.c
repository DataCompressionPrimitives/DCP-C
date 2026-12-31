#include "dcp/loss/scalarq.h"

#include "lossutil.h"

static dcpBool dcpScalarValidStep(double stepSize)
{
    return (stepSize > 0.0 && dcpLossDoubleIsFinite(stepSize)) ? DCP_TRUE : DCP_FALSE;
}

DCP_Status DCP_ScalarQuantizeValue(double value, double stepSize, dcpI32 *quantized)
{
    dcpI64 rounded;

    if (quantized == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpScalarValidStep(stepSize) || !dcpLossDoubleIsFinite(value))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    rounded = dcpLossRoundI64(value / stepSize);
    if (rounded < ((dcpI64)(-2147483647) - (dcpI64)1) || rounded > (dcpI64)2147483647)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *quantized = (dcpI32)rounded;
    return DCP_OK;
}

DCP_Status DCP_ScalarDequantizeValue(dcpI32 quantized, double stepSize, double *value)
{
    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpScalarValidStep(stepSize))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *value = (double)quantized * stepSize;
    return DCP_OK;
}

DCP_Status DCP_ScalarQuantize(const double *values, dcpSize count, double stepSize,
                              dcpI32 *quantized)
{
    dcpSize index;
    DCP_Status status;

    if ((values == DCP_NULL || quantized == DCP_NULL) && count != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpScalarValidStep(stepSize))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        status = DCP_ScalarQuantizeValue(values[index], stepSize, &quantized[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_ScalarDequantize(const dcpI32 *quantized, dcpSize count, double stepSize,
                                double *values)
{
    dcpSize index;

    if ((quantized == DCP_NULL || values == DCP_NULL) && count != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpScalarValidStep(stepSize))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        values[index] = (double)quantized[index] * stepSize;
    }
    return DCP_OK;
}

DCP_Status DCP_ScalarDequantizeBytes(const dcpI8 *quantized, dcpSize count, double stepSize,
                                     double *values)
{
    dcpSize index;

    if ((quantized == DCP_NULL || values == DCP_NULL) && count != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpScalarValidStep(stepSize))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        values[index] = (double)quantized[index] * stepSize;
    }
    return DCP_OK;
}

DCP_Status DCP_ScalarWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                           double stepSize)
{
    const DCP_Allocator *allocator;
    dcpI32 *quantized;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpScalarValidStep(stepSize))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (count > ((dcpSize)-1) / sizeof(dcpI32))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    quantized = DCP_NULL;
    if (count != 0)
    {
        quantized = (dcpI32 *)DCP_AllocatorAllocate(allocator, count * sizeof(dcpI32));
        if (quantized == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    status = DCP_ScalarQuantize(values, count, stepSize, quantized);
    if (status == DCP_OK)
    {
        status = dcpLossWriteInt32(output, (dcpI32)count);
    }
    if (status == DCP_OK)
    {
        status = dcpLossWriteDouble(output, stepSize);
    }
    if (status == DCP_OK)
    {
        for (index = 0; index < count; index++)
        {
            status = dcpLossWriteInt32(output, quantized[index]);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    if (quantized != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, quantized);
    }
    return status;
}

DCP_Status DCP_ScalarRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count,
                          double *stepSizeOut)
{
    dcpI32 rawCount;
    dcpSize storedCount;
    dcpSize index;
    double stepSize;
    dcpI32 quantized;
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
    status = dcpLossReadDouble(input, &stepSize);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount < 0 || !(stepSize > 0.0))
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    storedCount = (dcpSize)rawCount;
    if (storedCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < storedCount; index++)
    {
        status = dcpLossReadInt32(input, &quantized);
        if (status != DCP_OK)
        {
            return status;
        }
        values[index] = (double)quantized * stepSize;
    }
    if (stepSizeOut != DCP_NULL)
    {
        *stepSizeOut = stepSize;
    }
    *count = storedCount;
    return DCP_OK;
}
