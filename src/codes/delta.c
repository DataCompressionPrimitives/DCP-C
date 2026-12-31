#include "dcp/codes/delta.h"

#include "dcp/prim/integer.h"
#include "internal/intutil.h"

static DCP_Status dcpDeltaSubtract(dcpI64 left, dcpI64 right, dcpI64 *result)
{
    if ((right > 0 && left < DCP_I64_MIN + right) || (right < 0 && left > DCP_I64_MAX + right))
    {
        return DCP_ERROR_OVERFLOW;
    }
    *result = left - right;
    return DCP_OK;
}

static DCP_Status dcpDeltaAdd(dcpI64 left, dcpI64 right, dcpI64 *result)
{
    if ((right > 0 && left > DCP_I64_MAX - right) || (right < 0 && left < DCP_I64_MIN - right))
    {
        return DCP_ERROR_OVERFLOW;
    }
    *result = left + right;
    return DCP_OK;
}

DCP_Status DCP_DeltaEncodeArray(const dcpI64 *values, dcpSize count, dcpI64 *deltas)
{
    dcpI64 previous;
    dcpI64 delta;
    dcpSize index;
    DCP_Status status;

    if ((values == DCP_NULL || deltas == DCP_NULL) && count != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    previous = 0;
    for (index = 0; index < count; index++)
    {
        status = dcpDeltaSubtract(values[index], previous, &delta);
        if (status != DCP_OK)
        {
            return status;
        }
        deltas[index] = delta;
        previous = values[index];
    }
    return DCP_OK;
}

DCP_Status DCP_DeltaDecodeArray(const dcpI64 *deltas, dcpSize count, dcpI64 *values)
{
    dcpI64 current;
    dcpI64 value;
    dcpSize index;
    DCP_Status status;

    if ((deltas == DCP_NULL || values == DCP_NULL) && count != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    current = 0;
    for (index = 0; index < count; index++)
    {
        status = dcpDeltaAdd(current, deltas[index], &value);
        if (status != DCP_OK)
        {
            return status;
        }
        current = value;
        values[index] = value;
    }
    return DCP_OK;
}

DCP_Status DCP_DeltaWrite(DCP_BitOutput *output, const dcpI64 *values, dcpSize count,
                          dcpU32 deltaBits)
{
    dcpI64 previous;
    dcpI64 delta;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0) || deltaBits < 1 || deltaBits > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)count > (dcpU64) ~(dcpU32)0)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)count);
    if (status != DCP_OK)
    {
        return status;
    }
    previous = 0;
    for (index = 0; index < count; index++)
    {
        status = dcpDeltaSubtract(values[index], previous, &delta);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_IntegerWrite(output, deltaBits, delta);
        if (status != DCP_OK)
        {
            return status;
        }
        previous = values[index];
    }
    return DCP_OK;
}

DCP_Status DCP_DeltaRead(DCP_BitInput *input, dcpU32 deltaBits, dcpI64 *values, dcpSize capacity,
                         dcpSize *count)
{
    dcpU64 encodedCount;
    dcpI64 current;
    dcpI64 delta;
    dcpI64 value;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || values == DCP_NULL || count == DCP_NULL || deltaBits < 1 ||
        deltaBits > 64)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBits64(input, 32, &encodedCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (encodedCount > (dcpU64)capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    current = 0;
    for (index = 0; index < (dcpSize)encodedCount; index++)
    {
        status = DCP_IntegerRead(input, deltaBits, &delta);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpDeltaAdd(current, delta, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        current = value;
        values[index] = value;
    }
    *count = (dcpSize)encodedCount;
    return DCP_OK;
}
