#include "dcp/loss/banding.h"

#include "lossutil.h"

DCP_Status DCP_BandingWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                            double bandWidth)
{
    double origin;
    dcpSize index;
    dcpI64 rounded;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!(bandWidth > 0.0) || !dcpLossDoubleIsFinite(bandWidth))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    origin = 0.0;
    if (count > 0)
    {
        origin = values[0];
        for (index = 0; index < count; index++)
        {
            if (values[index] < origin)
            {
                origin = values[index];
            }
        }
    }
    status = dcpLossWriteInt32(output, (dcpI32)count);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteDouble(output, origin);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteDouble(output, bandWidth);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < count; index++)
    {
        rounded = dcpLossRoundI64((values[index] - origin) / bandWidth);
        if (rounded < (dcpI64)-2147483647 || rounded > (dcpI64)2147483647)
        {
            return DCP_ERROR_OVERFLOW;
        }
        status = dcpLossWriteInt32(output, (dcpI32)rounded);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_BandingRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count)
{
    dcpI32 rawCount;
    double origin;
    double bandWidth;
    dcpSize storedCount;
    dcpSize index;
    dcpI32 band;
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
    status = dcpLossReadDouble(input, &origin);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadDouble(input, &bandWidth);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount < 0 || !(bandWidth > 0.0))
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
        status = dcpLossReadInt32(input, &band);
        if (status != DCP_OK)
        {
            return status;
        }
        values[index] = origin + ((double)band + 0.5) * bandWidth;
    }
    *count = storedCount;
    return DCP_OK;
}
