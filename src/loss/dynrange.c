#include "dcp/loss/dynrange.h"

#include "lossutil.h"

DCP_Status DCP_DynamicRangeWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                                 dcpU32 bits)
{
    double minimum;
    double maximum;
    double range;
    double levels;
    dcpU64 quantized;
    dcpI64 rounded;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (bits < 1U || bits > 32U)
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
            if (!dcpLossDoubleIsFinite(values[index]))
            {
                return DCP_ERROR_INVALID_ARGUMENT;
            }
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
    levels = (double)(((((dcpU64)1) << bits) - (dcpU64)1));
    range = maximum - minimum;
    status = dcpLossWriteInt32(output, (dcpI32)count);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteInt32(output, (dcpI32)bits);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteDouble(output, minimum);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteDouble(output, maximum);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < count; index++)
    {
        if (range == 0.0)
        {
            rounded = 0;
        }
        else
        {
            rounded = dcpLossRoundI64(((values[index] - minimum) / range) * levels);
        }
        if (rounded < 0)
        {
            rounded = 0;
        }
        if ((double)rounded > levels)
        {
            rounded = (dcpI64)levels;
        }
        quantized = (dcpU64)rounded;
        status = dcpLossWriteUnsigned(output, bits, quantized);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_DynamicRangeRead(DCP_BitInput *input, double *values, dcpSize capacity,
                                dcpSize *count)
{
    dcpI32 rawCount;
    dcpI32 rawBits;
    double minimum;
    double maximum;
    double levels;
    dcpSize storedCount;
    dcpSize index;
    dcpU64 quantized;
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
    status = dcpLossReadInt32(input, &rawBits);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount < 0 || rawBits < 1 || rawBits > 32)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = dcpLossReadDouble(input, &minimum);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadDouble(input, &maximum);
    if (status != DCP_OK)
    {
        return status;
    }
    storedCount = (dcpSize)rawCount;
    if (storedCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    levels = (double)(((((dcpU64)1) << (dcpU32)rawBits) - (dcpU64)1));
    for (index = 0; index < storedCount; index++)
    {
        status = dcpLossReadUnsigned(input, (dcpU32)rawBits, &quantized);
        if (status != DCP_OK)
        {
            return status;
        }
        if (levels == 0.0)
        {
            values[index] = minimum;
        }
        else
        {
            values[index] = minimum + ((double)quantized / levels) * (maximum - minimum);
        }
    }
    *count = storedCount;
    return DCP_OK;
}
