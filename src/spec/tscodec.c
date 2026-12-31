#include "dcp/spec/tscodec.h"

#include "dcp/util/zigzag.h"

#include <string.h>

#define DCP_TIMESERIES_MAX_COUNT ((dcpSize)0x7FFFFFFF)

static dcpI64 dcpTimeSub(dcpI64 left, dcpI64 right)
{
    return (dcpI64)((dcpU64)left - (dcpU64)right);
}

static dcpI64 dcpTimeAdd(dcpI64 left, dcpI64 right)
{
    return (dcpI64)((dcpU64)left + (dcpU64)right);
}

static dcpU64 dcpTimeDoubleToBits(double value)
{
    dcpU64 bits;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static double dcpTimeBitsToDouble(dcpU64 bits)
{
    double value;

    memcpy(&value, &bits, sizeof(value));
    return value;
}

static dcpU32 dcpTimeClz64(dcpU64 value)
{
    dcpU32 count;
    dcpU64 mask;

    count = 0;
    mask = (dcpU64)1 << 63;
    while (mask != 0 && (value & mask) == 0)
    {
        count++;
        mask >>= 1;
    }
    return count;
}

static dcpU32 dcpTimeCtz64(dcpU64 value)
{
    dcpU32 count;

    count = 0;
    while ((value & (dcpU64)1) == 0)
    {
        count++;
        value >>= 1;
    }
    return count;
}

static DCP_Status dcpTimeSelectAllocator(const DCP_Allocator *requested,
                                         const DCP_Allocator **selected)
{
    const DCP_Allocator *choice;

    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    choice = requested;
    if (choice == DCP_NULL)
    {
        choice = DCP_DefaultAllocator();
    }
    if (choice == DCP_NULL || choice->allocate == DCP_NULL || choice->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *selected = choice;
    return DCP_OK;
}

DCP_Status DCP_TimeSeriesDeltaOfDelta(const dcpI64 *values, dcpSize count, dcpI64 *deltaOfDelta)
{
    dcpSize index;
    dcpI64 previousValue;
    dcpI64 previousDelta;
    dcpI64 current;
    dcpI64 delta;

    if ((values == DCP_NULL && count != 0) || (deltaOfDelta == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count == 0)
    {
        return DCP_OK;
    }
    deltaOfDelta[0] = values[0];
    previousValue = values[0];
    previousDelta = 0;
    for (index = 1; index < count; index++)
    {
        current = values[index];
        delta = dcpTimeSub(current, previousValue);
        if (index == 1)
        {
            deltaOfDelta[index] = delta;
        }
        else
        {
            deltaOfDelta[index] = dcpTimeSub(delta, previousDelta);
        }
        previousDelta = delta;
        previousValue = current;
    }
    return DCP_OK;
}

DCP_Status DCP_TimeSeriesInverseDeltaOfDelta(const dcpI64 *deltaOfDelta, dcpSize count,
                                             dcpI64 *values)
{
    dcpSize index;
    dcpI64 previousValue;
    dcpI64 delta;
    dcpI64 current;

    if ((deltaOfDelta == DCP_NULL && count != 0) || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count == 0)
    {
        return DCP_OK;
    }
    previousValue = deltaOfDelta[0];
    values[0] = previousValue;
    delta = 0;
    for (index = 1; index < count; index++)
    {
        if (index == 1)
        {
            delta = deltaOfDelta[index];
        }
        else
        {
            delta = dcpTimeAdd(delta, deltaOfDelta[index]);
        }
        current = dcpTimeAdd(previousValue, delta);
        values[index] = current;
        previousValue = current;
    }
    return DCP_OK;
}

DCP_Status DCP_TimeSeriesWriteDeltaOfDelta(DCP_BitOutput *output, const dcpI64 *values,
                                           dcpSize count)
{
    dcpSize index;
    dcpI64 previousValue;
    dcpI64 previousDelta;
    dcpI64 delta;
    dcpI64 encoded;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > DCP_TIMESERIES_MAX_COUNT)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitOutputWriteBits(output, 32, (dcpU32)count);
    if (status != DCP_OK)
    {
        return status;
    }
    previousValue = 0;
    previousDelta = 0;
    for (index = 0; index < count; index++)
    {
        if (index == 0)
        {
            encoded = values[0];
            previousValue = values[0];
        }
        else
        {
            delta = dcpTimeSub(values[index], previousValue);
            if (index == 1)
            {
                encoded = delta;
            }
            else
            {
                encoded = dcpTimeSub(delta, previousDelta);
            }
            previousDelta = delta;
            previousValue = values[index];
        }
        status = DCP_BitOutputWriteBits64(output, 64, DCP_ZigZagEncode64(encoded));
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_TimeSeriesReadDeltaOfDelta(DCP_BitInput *input, const DCP_Allocator *allocator,
                                          dcpI64 **valuesOut, dcpSize *countOut)
{
    const DCP_Allocator *selected;
    dcpU32 rawCount;
    dcpSize count;
    dcpSize index;
    dcpI64 *values;
    dcpU64 rawBits;
    dcpI64 encoded;
    dcpI64 previousValue;
    dcpI64 delta;
    dcpI64 current;
    DCP_Status status;

    if (input == DCP_NULL || valuesOut == DCP_NULL || countOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *valuesOut = DCP_NULL;
    *countOut = 0;
    status = dcpTimeSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits(input, 32, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount > (dcpU32)0x7FFFFFFF)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    count = (dcpSize)rawCount;
    if (count == 0)
    {
        return DCP_OK;
    }
    if (count > ((dcpSize)-1) / sizeof(dcpI64))
    {
        return DCP_ERROR_OVERFLOW;
    }
    values = (dcpI64 *)DCP_AllocatorAllocate(selected, count * sizeof(dcpI64));
    if (values == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    previousValue = 0;
    delta = 0;
    for (index = 0; index < count; index++)
    {
        status = DCP_BitInputReadBits64(input, 64, &rawBits);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, values);
            return status;
        }
        encoded = DCP_ZigZagDecode64(rawBits);
        if (index == 0)
        {
            previousValue = encoded;
            values[0] = previousValue;
        }
        else
        {
            if (index == 1)
            {
                delta = encoded;
            }
            else
            {
                delta = dcpTimeAdd(delta, encoded);
            }
            current = dcpTimeAdd(previousValue, delta);
            values[index] = current;
            previousValue = current;
        }
    }
    *valuesOut = values;
    *countOut = count;
    return DCP_OK;
}

DCP_Status DCP_TimeSeriesWriteXorDoubles(DCP_BitOutput *output, const double *values, dcpSize count)
{
    dcpSize index;
    dcpU64 previous;
    dcpU64 bits;
    dcpU64 exclusive;
    dcpU64 payload;
    dcpU32 leading;
    dcpU32 trailing;
    dcpU32 meaningful;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > DCP_TIMESERIES_MAX_COUNT)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitOutputWriteBits(output, 32, (dcpU32)count);
    if (status != DCP_OK)
    {
        return status;
    }
    if (count == 0)
    {
        return DCP_OK;
    }
    previous = dcpTimeDoubleToBits(values[0]);
    status = DCP_BitOutputWriteBits64(output, 64, previous);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 1; index < count; index++)
    {
        bits = dcpTimeDoubleToBits(values[index]);
        exclusive = bits ^ previous;
        if (exclusive == 0)
        {
            status = DCP_BitOutputWriteBit(output, 0);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        else
        {
            status = DCP_BitOutputWriteBit(output, 1);
            if (status != DCP_OK)
            {
                return status;
            }
            leading = dcpTimeClz64(exclusive);
            trailing = dcpTimeCtz64(exclusive);
            meaningful = 64 - leading - trailing;
            status = DCP_BitOutputWriteBits(output, 6, leading);
            if (status != DCP_OK)
            {
                return status;
            }
            status = DCP_BitOutputWriteBits(output, 6, meaningful - 1);
            if (status != DCP_OK)
            {
                return status;
            }
            payload = exclusive >> trailing;
            status = DCP_BitOutputWriteBits64(output, meaningful, payload);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        previous = bits;
    }
    return DCP_OK;
}

DCP_Status DCP_TimeSeriesReadXorDoubles(DCP_BitInput *input, const DCP_Allocator *allocator,
                                        double **valuesOut, dcpSize *countOut)
{
    const DCP_Allocator *selected;
    dcpU32 rawCount;
    dcpSize count;
    dcpSize index;
    double *values;
    dcpU64 previous;
    dcpU64 bits;
    dcpU64 payload;
    dcpU64 exclusive;
    dcpU32 leading;
    dcpU32 meaningful;
    dcpU32 trailing;
    dcpU32 sixBits;
    dcpU8 flag;
    DCP_Status status;

    if (input == DCP_NULL || valuesOut == DCP_NULL || countOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *valuesOut = DCP_NULL;
    *countOut = 0;
    status = dcpTimeSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits(input, 32, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount > (dcpU32)0x7FFFFFFF)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    count = (dcpSize)rawCount;
    if (count == 0)
    {
        return DCP_OK;
    }
    if (count > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    values = (double *)DCP_AllocatorAllocate(selected, count * sizeof(double));
    if (values == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_BitInputReadBits64(input, 64, &previous);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, values);
        return status;
    }
    values[0] = dcpTimeBitsToDouble(previous);
    for (index = 1; index < count; index++)
    {
        status = DCP_BitInputReadBit(input, &flag);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, values);
            return status;
        }
        if (flag == 0)
        {
            bits = previous;
        }
        else
        {
            status = DCP_BitInputReadBits(input, 6, &sixBits);
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(selected, values);
                return status;
            }
            leading = sixBits;
            status = DCP_BitInputReadBits(input, 6, &sixBits);
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(selected, values);
                return status;
            }
            meaningful = sixBits + 1;
            if (leading + meaningful > 64)
            {
                DCP_AllocatorDeallocate(selected, values);
                return DCP_ERROR_MALFORMED_INPUT;
            }
            trailing = 64 - leading - meaningful;
            status = DCP_BitInputReadBits64(input, meaningful, &payload);
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(selected, values);
                return status;
            }
            exclusive = payload << trailing;
            bits = previous ^ exclusive;
        }
        values[index] = dcpTimeBitsToDouble(bits);
        previous = bits;
    }
    *valuesOut = values;
    *countOut = count;
    return DCP_OK;
}
