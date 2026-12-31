#include "dcp/loss/exprng.h"

#include "lossutil.h"

DCP_Status DCP_ExponentialRangeWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                                     dcpU32 bits)
{
    double minimumLog;
    double maximumLog;
    double range;
    double levels;
    double logarithm;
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
    minimumLog = 0.0;
    maximumLog = 0.0;
    if (count > 0)
    {
        if (!(values[0] > 0.0) || !dcpLossDoubleIsFinite(values[0]))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        minimumLog = dcpLossLog(values[0]);
        maximumLog = minimumLog;
        for (index = 1; index < count; index++)
        {
            if (!(values[index] > 0.0) || !dcpLossDoubleIsFinite(values[index]))
            {
                return DCP_ERROR_INVALID_ARGUMENT;
            }
            logarithm = dcpLossLog(values[index]);
            if (logarithm < minimumLog)
            {
                minimumLog = logarithm;
            }
            if (logarithm > maximumLog)
            {
                maximumLog = logarithm;
            }
        }
    }
    levels = (double)(((((dcpU64)1) << bits) - (dcpU64)1));
    range = maximumLog - minimumLog;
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
    status = dcpLossWriteDouble(output, minimumLog);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteDouble(output, maximumLog);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < count; index++)
    {
        logarithm = dcpLossLog(values[index]);
        if (range == 0.0)
        {
            rounded = 0;
        }
        else
        {
            rounded = dcpLossRoundI64(((logarithm - minimumLog) / range) * levels);
        }
        if (rounded < 0)
        {
            rounded = 0;
        }
        if ((double)rounded > levels)
        {
            rounded = (dcpI64)levels;
        }
        status = dcpLossWriteUnsigned(output, bits, (dcpU64)rounded);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_ExponentialRangeRead(DCP_BitInput *input, double *values, dcpSize capacity,
                                    dcpSize *count)
{
    dcpI32 rawCount;
    dcpI32 rawBits;
    double minimumLog;
    double maximumLog;
    double levels;
    double logarithm;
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
    status = dcpLossReadDouble(input, &minimumLog);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadDouble(input, &maximumLog);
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
            logarithm = minimumLog;
        }
        else
        {
            logarithm = minimumLog + ((double)quantized / levels) * (maximumLog - minimumLog);
        }
        values[index] = dcpLossExp(logarithm);
    }
    *count = storedCount;
    return DCP_OK;
}
