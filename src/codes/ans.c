#include "dcp/codes/ans.h"

#define DCP_ANS_SYMBOLS 256U
#define DCP_ANS_SCALE_BITS 12U
#define DCP_ANS_TOTAL_FREQUENCY (1U << DCP_ANS_SCALE_BITS)
#define DCP_ANS_RANS_L (((dcpU64)1) << 23)
#define DCP_ANS_MAX_LENGTH ((dcpSize)0x7FFFFFFF)

static DCP_Status dcpAnsNormalize(const dcpU64 *counts, dcpSize totalCount, dcpU32 *frequencies)
{
    dcpU32 present[DCP_ANS_SYMBOLS];
    dcpU32 presentCount;
    dcpU32 symbol;
    dcpU32 sum;
    dcpU32 best;
    dcpU32 index;
    dcpU64 quotient;
    dcpI32 bestIndex;

    presentCount = 0;
    for (symbol = 0; symbol < DCP_ANS_SYMBOLS; symbol++)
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
        frequencies[present[0]] = DCP_ANS_TOTAL_FREQUENCY;
        return DCP_OK;
    }
    sum = 0;
    for (index = 0; index < presentCount; index++)
    {
        symbol = present[index];
        quotient = (counts[symbol] * (dcpU64)DCP_ANS_TOTAL_FREQUENCY) / (dcpU64)totalCount;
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
    while (sum < DCP_ANS_TOTAL_FREQUENCY)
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
    while (sum > DCP_ANS_TOTAL_FREQUENCY)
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

static void dcpAnsBuildCumulative(const dcpU32 *frequencies, dcpU32 *cumulative)
{
    dcpU32 sum;
    dcpU32 symbol;

    sum = 0;
    for (symbol = 0; symbol < DCP_ANS_SYMBOLS; symbol++)
    {
        cumulative[symbol] = sum;
        sum += frequencies[symbol];
    }
}

static DCP_Status dcpAnsWriteTable(DCP_BitOutput *output, const dcpU32 *frequencies)
{
    dcpU32 presentCount;
    dcpU32 symbol;
    DCP_Status status;

    presentCount = 0;
    for (symbol = 0; symbol < DCP_ANS_SYMBOLS; symbol++)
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
    for (symbol = 0; symbol < DCP_ANS_SYMBOLS; symbol++)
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

static DCP_Status dcpAnsReadTable(DCP_BitInput *input, dcpU32 *frequencies, dcpU32 *cumulative)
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
    if (presentCount < 1 || presentCount > DCP_ANS_SYMBOLS)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (symbol = 0; symbol < DCP_ANS_SYMBOLS; symbol++)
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
        if (frequency < 1 || frequency > DCP_ANS_TOTAL_FREQUENCY)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        frequencies[(dcpU32)symbolByte] = frequency;
    }
    sum = 0;
    for (symbol = 0; symbol < DCP_ANS_SYMBOLS; symbol++)
    {
        cumulative[symbol] = sum;
        sum += frequencies[symbol];
    }
    if (sum != DCP_ANS_TOTAL_FREQUENCY)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    return DCP_OK;
}

DCP_Status DCP_AnsEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              const DCP_Allocator *allocator)
{
    dcpU8 *buffer;
    dcpU8 *emitted;
    dcpSize emittedLength;
    dcpSize emittedCapacity;
    dcpSize index;
    dcpU64 counts[DCP_ANS_SYMBOLS];
    dcpU32 frequencies[DCP_ANS_SYMBOLS];
    dcpU32 cumulative[DCP_ANS_SYMBOLS];
    dcpU32 symbol;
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
    if (inputLength > DCP_ANS_MAX_LENGTH)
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
    for (symbol = 0; symbol < DCP_ANS_SYMBOLS; symbol++)
    {
        counts[symbol] = 0;
    }
    for (index = 0; index < inputLength; index++)
    {
        counts[(dcpU32)buffer[index]]++;
    }
    status = dcpAnsNormalize(counts, inputLength, frequencies);
    if (status == DCP_OK)
    {
        dcpAnsBuildCumulative(frequencies, cumulative);
        status = dcpAnsWriteTable(output, frequencies);
    }
    emittedLength = 0;
    state = DCP_ANS_RANS_L;
    if (status == DCP_OK)
    {
        index = inputLength;
        while (index > 0)
        {
            index--;
            symbol = (dcpU32)buffer[index];
            frequency = (dcpU64)frequencies[symbol];
            maximumState = ((DCP_ANS_RANS_L >> DCP_ANS_SCALE_BITS) << 8) * frequency;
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
            state = ((state / frequency) << DCP_ANS_SCALE_BITS) + (state % frequency) +
                    (dcpU64)cumulative[symbol];
        }
    }
    if (status == DCP_OK)
    {
        for (byteIndex = 0; byteIndex < 4; byteIndex++)
        {
            shift = 24 - 8 * byteIndex;
            status = DCP_BitOutputWriteByte(output, (dcpU8)((state >> shift) & 0xFFU));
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

DCP_Status DCP_AnsEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    return DCP_AnsEncodeAlloc(output, input, inputLength, DCP_DefaultAllocator());
}

DCP_Status DCP_AnsDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    dcpU64 state;
    dcpU64 frequency;
    dcpU32 frequencies[DCP_ANS_SYMBOLS];
    dcpU32 cumulative[DCP_ANS_SYMBOLS];
    dcpSize index;
    dcpU32 symbol;
    dcpU32 slot;
    dcpU32 byteIter;
    dcpU8 byte;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    status = dcpAnsReadTable(input, frequencies, cumulative);
    if (status != DCP_OK)
    {
        return status;
    }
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
    if (state < DCP_ANS_RANS_L)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (index = 0; index < outputLength; index++)
    {
        slot = (dcpU32)(state & (DCP_ANS_TOTAL_FREQUENCY - 1U));
        symbol = 0;
        while (symbol < DCP_ANS_SYMBOLS && slot >= cumulative[symbol] + frequencies[symbol])
        {
            symbol++;
        }
        if (symbol >= DCP_ANS_SYMBOLS || frequencies[symbol] == 0)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)symbol);
        if (status != DCP_OK)
        {
            return status;
        }
        frequency = (dcpU64)frequencies[symbol];
        state = frequency * (state >> DCP_ANS_SCALE_BITS) + (dcpU64)(slot - cumulative[symbol]);
        while (state < DCP_ANS_RANS_L)
        {
            status = DCP_BitInputReadByte(input, &byte);
            if (status != DCP_OK)
            {
                return status;
            }
            state = (state << 8) | (dcpU64)byte;
        }
    }
    return DCP_OK;
}
