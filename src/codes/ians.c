#include "dcp/codes/ians.h"

#define DCP_IANS_SYMBOLS 256U
#define DCP_IANS_SCALE_BITS 12U
#define DCP_IANS_TOTAL_FREQUENCY (1U << DCP_IANS_SCALE_BITS)
#define DCP_IANS_RANS_L (((dcpU64)1) << 23)
#define DCP_IANS_MAX_LENGTH ((dcpSize)0x7FFFFFFF)

static DCP_Status dcpIansNormalize(const dcpU64 *counts, dcpSize totalCount, dcpU32 *frequencies)
{
    dcpU32 present[DCP_IANS_SYMBOLS];
    dcpU32 presentCount;
    dcpU32 symbol;
    dcpU32 sum;
    dcpU32 best;
    dcpU32 index;
    dcpU64 quotient;
    dcpI32 bestIndex;

    presentCount = 0;
    for (symbol = 0; symbol < DCP_IANS_SYMBOLS; symbol++)
    {
        frequencies[symbol] = 0;
        if (counts[symbol] > 0)
        {
            present[presentCount] = symbol;
            presentCount++;
        }
    }
    if (presentCount == 1)
    {
        frequencies[present[0]] = DCP_IANS_TOTAL_FREQUENCY;
        return DCP_OK;
    }
    sum = 0;
    for (index = 0; index < presentCount; index++)
    {
        symbol = present[index];
        quotient = (counts[symbol] * (dcpU64)DCP_IANS_TOTAL_FREQUENCY) / (dcpU64)totalCount;
        if (quotient < 1)
        {
            frequencies[symbol] = 1;
        }
        else
        {
            frequencies[symbol] = (dcpU32)quotient;
        }
        sum += frequencies[symbol];
    }
    while (sum < DCP_IANS_TOTAL_FREQUENCY)
    {
        best = present[0];
        for (index = 1; index < presentCount; index++)
        {
            symbol = present[index];
            if (counts[symbol] > counts[best] || (counts[symbol] == counts[best] && symbol < best))
            {
                best = symbol;
            }
        }
        frequencies[best]++;
        sum++;
    }
    while (sum > DCP_IANS_TOTAL_FREQUENCY)
    {
        bestIndex = -1;
        for (index = 0; index < presentCount; index++)
        {
            symbol = present[index];
            if (frequencies[symbol] > 1 &&
                (bestIndex < 0 || frequencies[symbol] > frequencies[(dcpU32)bestIndex] ||
                 (frequencies[symbol] == frequencies[(dcpU32)bestIndex] &&
                  symbol < (dcpU32)bestIndex)))
            {
                bestIndex = (dcpI32)symbol;
            }
        }
        if (bestIndex < 0)
        {
            return DCP_ERROR_INTERNAL;
        }
        frequencies[(dcpU32)bestIndex]--;
        sum--;
    }
    return DCP_OK;
}

static void dcpIansBuildCumulative(const dcpU32 *frequencies, dcpU32 *cumulative)
{
    dcpU32 sum;
    dcpU32 symbol;

    sum = 0;
    for (symbol = 0; symbol < DCP_IANS_SYMBOLS; symbol++)
    {
        cumulative[symbol] = sum;
        sum += frequencies[symbol];
    }
}

static DCP_Status dcpIansWriteTable(DCP_BitOutput *output, const dcpU32 *frequencies)
{
    dcpU32 presentCount;
    dcpU32 symbol;
    DCP_Status status;

    presentCount = 0;
    for (symbol = 0; symbol < DCP_IANS_SYMBOLS; symbol++)
    {
        if (frequencies[symbol] > 0)
        {
            presentCount++;
        }
    }
    status = DCP_BitOutputWriteByte(output, (dcpU8)((presentCount >> 8) & 0xFFU));
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteByte(output, (dcpU8)(presentCount & 0xFFU));
    if (status != DCP_OK)
    {
        return status;
    }
    for (symbol = 0; symbol < DCP_IANS_SYMBOLS; symbol++)
    {
        if (frequencies[symbol] > 0)
        {
            status = DCP_BitOutputWriteByte(output, (dcpU8)symbol);
            if (status != DCP_OK)
            {
                return status;
            }
            status = DCP_BitOutputWriteByte(output, (dcpU8)((frequencies[symbol] >> 8) & 0xFFU));
            if (status != DCP_OK)
            {
                return status;
            }
            status = DCP_BitOutputWriteByte(output, (dcpU8)(frequencies[symbol] & 0xFFU));
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}

static DCP_Status dcpIansReadTable(DCP_BitInput *input, dcpU32 *frequencies, dcpU32 *cumulative)
{
    dcpU32 presentCount;
    dcpU32 index;
    dcpU32 symbol;
    dcpU32 frequency;
    dcpU32 sum;
    dcpU8 high;
    dcpU8 low;
    dcpU8 symbolByte;
    DCP_Status status;

    status = DCP_BitInputReadByte(input, &high);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadByte(input, &low);
    if (status != DCP_OK)
    {
        return status;
    }
    presentCount = ((dcpU32)high << 8) | (dcpU32)low;
    if (presentCount < 1 || presentCount > DCP_IANS_SYMBOLS)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (symbol = 0; symbol < DCP_IANS_SYMBOLS; symbol++)
    {
        frequencies[symbol] = 0;
    }
    for (index = 0; index < presentCount; index++)
    {
        status = DCP_BitInputReadByte(input, &symbolByte);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitInputReadByte(input, &high);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitInputReadByte(input, &low);
        if (status != DCP_OK)
        {
            return status;
        }
        frequency = ((dcpU32)high << 8) | (dcpU32)low;
        if (frequency < 1 || frequency > DCP_IANS_TOTAL_FREQUENCY)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        frequencies[(dcpU32)symbolByte] = frequency;
    }
    sum = 0;
    for (symbol = 0; symbol < DCP_IANS_SYMBOLS; symbol++)
    {
        cumulative[symbol] = sum;
        sum += frequencies[symbol];
    }
    if (sum != DCP_IANS_TOTAL_FREQUENCY)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    return DCP_OK;
}

DCP_Status DCP_InterleavedAnsEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                         dcpSize inputLength, dcpU32 lanes,
                                         const DCP_Allocator *allocator)
{
    dcpU8 *buffer;
    dcpU8 *emitted;
    dcpSize emittedLength;
    dcpSize emittedCapacity;
    dcpSize index;
    dcpU64 counts[DCP_IANS_SYMBOLS];
    dcpU32 frequencies[DCP_IANS_SYMBOLS];
    dcpU32 cumulative[DCP_IANS_SYMBOLS];
    dcpU64 states[DCP_INTERLEAVED_ANS_MAX_LANES];
    dcpU32 symbol;
    dcpU32 lane;
    dcpU32 byteIndex;
    dcpU32 shift;
    dcpU64 state;
    dcpU64 maximumState;
    dcpU64 frequency;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (lanes < 1 || lanes > DCP_INTERLEAVED_ANS_MAX_LANES)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength > DCP_IANS_MAX_LENGTH)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    emittedCapacity = inputLength * 2;
    buffer = (dcpU8 *)DCP_AllocatorAllocate(allocator, inputLength);
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    emitted = (dcpU8 *)DCP_AllocatorAllocate(allocator, emittedCapacity);
    if (emitted == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, buffer);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_BitInputReadBytes(input, buffer, inputLength);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, emitted);
        DCP_AllocatorDeallocate(allocator, buffer);
        return status;
    }
    for (symbol = 0; symbol < DCP_IANS_SYMBOLS; symbol++)
    {
        counts[symbol] = 0;
    }
    for (index = 0; index < inputLength; index++)
    {
        counts[(dcpU32)buffer[index]]++;
    }
    status = dcpIansNormalize(counts, inputLength, frequencies);
    if (status == DCP_OK)
    {
        dcpIansBuildCumulative(frequencies, cumulative);
        status = dcpIansWriteTable(output, frequencies);
    }
    for (lane = 0; lane < lanes; lane++)
    {
        states[lane] = DCP_IANS_RANS_L;
    }
    emittedLength = 0;
    if (status == DCP_OK)
    {
        index = inputLength;
        while (index > 0)
        {
            index--;
            lane = (dcpU32)(index % (dcpSize)lanes);
            symbol = (dcpU32)buffer[index];
            frequency = (dcpU64)frequencies[symbol];
            maximumState = ((DCP_IANS_RANS_L >> DCP_IANS_SCALE_BITS) << 8) * frequency;
            state = states[lane];
            while (state >= maximumState)
            {
                if (emittedLength >= emittedCapacity)
                {
                    status = DCP_ERROR_INTERNAL;
                    break;
                }
                emitted[emittedLength] = (dcpU8)(state & 0xFFU);
                emittedLength++;
                state >>= 8;
            }
            if (status != DCP_OK)
            {
                break;
            }
            state = ((state / frequency) << DCP_IANS_SCALE_BITS) + (state % frequency) +
                    (dcpU64)cumulative[symbol];
            states[lane] = state;
        }
    }
    if (status == DCP_OK)
    {
        for (lane = 0; lane < lanes; lane++)
        {
            state = states[lane];
            for (byteIndex = 0; byteIndex < 4; byteIndex++)
            {
                shift = 24 - 8 * byteIndex;
                status = DCP_BitOutputWriteByte(output, (dcpU8)((state >> shift) & 0xFFU));
                if (status != DCP_OK)
                {
                    break;
                }
            }
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    if (status == DCP_OK)
    {
        index = emittedLength;
        while (index > 0)
        {
            index--;
            status = DCP_BitOutputWriteByte(output, emitted[index]);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, emitted);
    DCP_AllocatorDeallocate(allocator, buffer);
    return status;
}

DCP_Status DCP_InterleavedAnsEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                    dcpU32 lanes)
{
    return DCP_InterleavedAnsEncodeAlloc(output, input, inputLength, lanes, DCP_DefaultAllocator());
}

DCP_Status DCP_InterleavedAnsDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                    dcpSize outputLength, dcpU32 lanes)
{
    dcpU64 states[DCP_INTERLEAVED_ANS_MAX_LANES];
    dcpU64 state;
    dcpU64 frequency;
    dcpU32 frequencies[DCP_IANS_SYMBOLS];
    dcpU32 cumulative[DCP_IANS_SYMBOLS];
    dcpSize index;
    dcpU32 lane;
    dcpU32 symbol;
    dcpU32 slot;
    dcpU32 byteIter;
    dcpU8 byte;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (lanes < 1 || lanes > DCP_INTERLEAVED_ANS_MAX_LANES)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    status = dcpIansReadTable(input, frequencies, cumulative);
    if (status != DCP_OK)
    {
        return status;
    }
    for (lane = 0; lane < lanes; lane++)
    {
        state = 0;
        for (byteIter = 0; byteIter < 4; byteIter++)
        {
            status = DCP_BitInputReadByte(input, &byte);
            if (status != DCP_OK)
            {
                return status;
            }
            state = (state << 8) | (dcpU64)byte;
        }
        if (state < DCP_IANS_RANS_L)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        states[lane] = state;
    }
    for (index = 0; index < outputLength; index++)
    {
        lane = (dcpU32)(index % (dcpSize)lanes);
        state = states[lane];
        slot = (dcpU32)(state & (DCP_IANS_TOTAL_FREQUENCY - 1U));
        symbol = 0;
        while (symbol < DCP_IANS_SYMBOLS && slot >= cumulative[symbol] + frequencies[symbol])
        {
            symbol++;
        }
        if (symbol >= DCP_IANS_SYMBOLS || frequencies[symbol] == 0)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)symbol);
        if (status != DCP_OK)
        {
            return status;
        }
        frequency = (dcpU64)frequencies[symbol];
        state = frequency * (state >> DCP_IANS_SCALE_BITS) + (dcpU64)(slot - cumulative[symbol]);
        while (state < DCP_IANS_RANS_L)
        {
            status = DCP_BitInputReadByte(input, &byte);
            if (status != DCP_OK)
            {
                return status;
            }
            state = (state << 8) | (dcpU64)byte;
        }
        states[lane] = state;
    }
    return DCP_OK;
}
