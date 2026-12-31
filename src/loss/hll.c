#include "dcp/loss/hll.h"

#include "lossutil.h"

struct DCP_HyperLogLog
{
    dcpSize precision;
    dcpSize registerCount;
    dcpU8 *registers;
    const DCP_Allocator *allocator;
};

static dcpU64 dcpHllMix64(dcpU64 value)
{
    value ^= value >> 33;
    value *= ((((dcpU64)0xFF51AFD7U) << 32) | (dcpU64)0xED558CCDU);
    value ^= value >> 33;
    value *= ((((dcpU64)0xC4CEB9FEU) << 32) | (dcpU64)0x1A85EC53U);
    value ^= value >> 33;
    return value;
}

DCP_Status DCP_HyperLogLogCreate(DCP_HyperLogLog **out, dcpSize precision,
                                 const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_HyperLogLog *sketch;
    dcpSize registerCount;
    dcpSize index;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (precision < 4 || precision > 16)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    registerCount = ((dcpSize)1) << precision;
    selected = dcpLossAllocator(allocator);
    sketch = (DCP_HyperLogLog *)DCP_AllocatorAllocate(selected, sizeof(DCP_HyperLogLog));
    if (sketch == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    sketch->registers = (dcpU8 *)DCP_AllocatorAllocate(selected, registerCount);
    if (sketch->registers == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, sketch);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < registerCount; index++)
    {
        sketch->registers[index] = 0;
    }
    sketch->precision = precision;
    sketch->registerCount = registerCount;
    sketch->allocator = selected;
    *out = sketch;
    return DCP_OK;
}

void DCP_HyperLogLogDestroy(DCP_HyperLogLog *sketch)
{
    if (sketch == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(sketch->allocator, sketch->registers);
    DCP_AllocatorDeallocate(sketch->allocator, sketch);
}

DCP_Status DCP_HyperLogLogAdd(DCP_HyperLogLog *sketch, dcpI64 value)
{
    dcpU64 hashed;
    dcpU64 remaining;
    dcpU64 temporary;
    dcpSize index;
    dcpU32 leadingZeros;
    dcpU32 registerValue;

    if (sketch == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    hashed = dcpHllMix64((dcpU64)value);
    index = (dcpSize)(hashed >> (64 - sketch->precision));
    remaining = hashed << sketch->precision;
    if (remaining == 0)
    {
        leadingZeros = (dcpU32)(64 - sketch->precision + 1);
    }
    else
    {
        temporary = remaining;
        leadingZeros = 0;
        while ((temporary & (((dcpU64)1) << 63)) == 0)
        {
            temporary <<= 1;
            leadingZeros++;
        }
        leadingZeros++;
    }
    registerValue = sketch->registers[index];
    if (leadingZeros > registerValue)
    {
        if (leadingZeros > 255U)
        {
            leadingZeros = 255U;
        }
        sketch->registers[index] = (dcpU8)leadingZeros;
    }
    return DCP_OK;
}

DCP_Status DCP_HyperLogLogEstimate(const DCP_HyperLogLog *sketch, double *estimate)
{
    double alpha;
    double sum;
    double result;
    dcpSize zeroCount;
    dcpSize index;
    dcpU32 value;
    dcpU32 shift;

    if (sketch == DCP_NULL || estimate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sketch->registerCount == 16)
    {
        alpha = 0.673;
    }
    else if (sketch->registerCount == 32)
    {
        alpha = 0.697;
    }
    else if (sketch->registerCount == 64)
    {
        alpha = 0.709;
    }
    else
    {
        alpha = 0.7213 / (1.0 + 1.079 / (double)sketch->registerCount);
    }
    sum = 0.0;
    zeroCount = 0;
    for (index = 0; index < sketch->registerCount; index++)
    {
        value = (dcpU32)sketch->registers[index];
        shift = value & 63U;
        sum += 1.0 / (double)(((dcpU64)1) << shift);
        if (value == 0)
        {
            zeroCount++;
        }
    }
    result = alpha * (double)sketch->registerCount * (double)sketch->registerCount / sum;
    if (result <= 2.5 * (double)sketch->registerCount && zeroCount > 0)
    {
        result = (double)sketch->registerCount *
                 dcpLossLog((double)sketch->registerCount / (double)zeroCount);
    }
    *estimate = result;
    return DCP_OK;
}

DCP_Status DCP_HyperLogLogWrite(const DCP_HyperLogLog *sketch, DCP_BitOutput *output)
{
    DCP_Status status;

    if (sketch == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossWriteUnsigned(output, 16U, (dcpU64)sketch->precision);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_BitOutputWriteBytes(output, sketch->registers, sketch->registerCount);
}

DCP_Status DCP_HyperLogLogRead(DCP_HyperLogLog **out, DCP_BitInput *input,
                               const DCP_Allocator *allocator)
{
    dcpU64 precision;
    DCP_HyperLogLog *sketch;
    DCP_Status status;

    if (out == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = dcpLossReadUnsigned(input, 16U, &precision);
    if (status != DCP_OK)
    {
        return status;
    }
    if (precision < 4 || precision > 16)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_HyperLogLogCreate(&sketch, (dcpSize)precision, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBytes(input, sketch->registers, sketch->registerCount);
    if (status != DCP_OK)
    {
        DCP_HyperLogLogDestroy(sketch);
        return status;
    }
    *out = sketch;
    return DCP_OK;
}

DCP_Status DCP_HyperLogLogPrecision(const DCP_HyperLogLog *sketch, dcpSize *precision)
{
    if (sketch == DCP_NULL || precision == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *precision = sketch->precision;
    return DCP_OK;
}

DCP_Status DCP_HyperLogLogRegisters(const DCP_HyperLogLog *sketch, dcpU8 *registers,
                                    dcpSize capacity, dcpSize *registerCount)
{
    dcpSize index;

    if (sketch == DCP_NULL || registerCount == DCP_NULL || (registers == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sketch->registerCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < sketch->registerCount; index++)
    {
        registers[index] = sketch->registers[index];
    }
    *registerCount = sketch->registerCount;
    return DCP_OK;
}
