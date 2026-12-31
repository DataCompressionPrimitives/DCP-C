#include "dcp/codes/tans.h"

#define DCP_TANS_SYMBOLS 256U
#define DCP_TANS_SCALE_BITS 12U
#define DCP_TANS_TABLE_SIZE (1U << DCP_TANS_SCALE_BITS)
#define DCP_TANS_TABLE_MASK (DCP_TANS_TABLE_SIZE - 1U)
#define DCP_TANS_TOTAL_FREQUENCY (1U << DCP_TANS_SCALE_BITS)
#define DCP_TANS_MAX_LENGTH ((dcpSize)0x7FFFFFFF)

typedef struct DCP_TansGroup
{
    dcpU16 value;
    dcpU8 bits;
} DCP_TansGroup;

typedef struct DCP_TansTables
{
    dcpU32 frequencies[DCP_TANS_SYMBOLS];
    dcpU32 encodeOffset[DCP_TANS_SYMBOLS];
    dcpU8 symbolTable[DCP_TANS_TABLE_SIZE];
    dcpU8 decodeSymbol[DCP_TANS_TABLE_SIZE];
    dcpU8 decodeBits[DCP_TANS_TABLE_SIZE];
    dcpU16 decodeBase[DCP_TANS_TABLE_SIZE];
    dcpU16 encodeBase[DCP_TANS_TABLE_SIZE];
    dcpU8 encodeBits[DCP_TANS_TABLE_SIZE];
    dcpU16 encodeState[DCP_TANS_TABLE_SIZE];
} DCP_TansTables;

static dcpBool dcpTansModeValid(DCP_TansSpreadMode spreadMode)
{
    return (spreadMode == DCP_TANS_SPREAD_FAST || spreadMode == DCP_TANS_SPREAD_CONTIGUOUS)
               ? DCP_TRUE
               : DCP_FALSE;
}

static dcpU32 dcpTansFloorLog2(dcpU32 value)
{
    dcpU32 result;

    result = 0;
    while (value > 1)
    {
        value >>= 1;
        result++;
    }
    return result;
}

static DCP_Status dcpTansNormalize(const dcpU64 *counts, dcpSize totalCount, dcpU32 *frequencies)
{
    dcpU32 present[DCP_TANS_SYMBOLS];
    dcpU32 presentCount;
    dcpU32 symbol;
    dcpU32 sum;
    dcpU32 best;
    dcpU32 index;
    dcpU64 quotient;
    dcpI32 bestIndex;

    presentCount = 0;
    for (symbol = 0; symbol < DCP_TANS_SYMBOLS; symbol++)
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
        frequencies[present[0]] = DCP_TANS_TOTAL_FREQUENCY;
        return DCP_OK;
    }
    sum = 0;
    for (index = 0; index < presentCount; index++)
    {
        symbol = present[index];
        quotient = (counts[symbol] * (dcpU64)DCP_TANS_TOTAL_FREQUENCY) / (dcpU64)totalCount;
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
    while (sum < DCP_TANS_TOTAL_FREQUENCY)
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
    while (sum > DCP_TANS_TOTAL_FREQUENCY)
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

static DCP_Status dcpTansWriteTable(DCP_BitOutput *output, const dcpU32 *frequencies)
{
    dcpU32 presentCount;
    dcpU32 symbol;
    DCP_Status status;

    presentCount = 0;
    for (symbol = 0; symbol < DCP_TANS_SYMBOLS; symbol++)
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
    for (symbol = 0; symbol < DCP_TANS_SYMBOLS; symbol++)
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

static DCP_Status dcpTansReadTable(DCP_BitInput *input, dcpU32 *frequencies)
{
    dcpU32 presentCount;
    dcpU32 index;
    dcpU32 symbol;
    dcpU32 frequency;
    dcpU32 sum;
    dcpBool seen[DCP_TANS_SYMBOLS];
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
    if (presentCount < 1 || presentCount > DCP_TANS_SYMBOLS)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (symbol = 0; symbol < DCP_TANS_SYMBOLS; symbol++)
    {
        frequencies[symbol] = 0;
        seen[symbol] = DCP_FALSE;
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
        if (frequency < 1 || frequency > DCP_TANS_TABLE_SIZE)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        symbol = (dcpU32)symbolByte;
        if (seen[symbol])
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        seen[symbol] = DCP_TRUE;
        frequencies[symbol] = frequency;
    }
    sum = 0;
    for (symbol = 0; symbol < DCP_TANS_SYMBOLS; symbol++)
    {
        sum += frequencies[symbol];
    }
    if (sum != DCP_TANS_TABLE_SIZE)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    return DCP_OK;
}

static void dcpTansBuildSymbolTable(const DCP_TansTables *tables, DCP_TansSpreadMode spreadMode,
                                    dcpU8 *symbolTable)
{
    dcpU32 position;
    dcpU32 occurrence;
    dcpU32 symbol;
    dcpU32 step;

    position = 0;
    if (spreadMode == DCP_TANS_SPREAD_CONTIGUOUS)
    {
        for (symbol = 0; symbol < DCP_TANS_SYMBOLS; symbol++)
        {
            for (occurrence = 0; occurrence < tables->frequencies[symbol]; occurrence++)
            {
                symbolTable[position] = (dcpU8)symbol;
                position++;
            }
        }
        return;
    }
    step = (DCP_TANS_TABLE_SIZE >> 1) + (DCP_TANS_TABLE_SIZE >> 3) + 3;
    for (symbol = 0; symbol < DCP_TANS_SYMBOLS; symbol++)
    {
        for (occurrence = 0; occurrence < tables->frequencies[symbol]; occurrence++)
        {
            symbolTable[position] = (dcpU8)symbol;
            position = (position + step) & DCP_TANS_TABLE_MASK;
        }
    }
}

static DCP_Status dcpTansBuildDecodeTable(DCP_TansTables *tables)
{
    dcpU32 nextState[DCP_TANS_SYMBOLS];
    dcpU32 state;
    dcpU32 symbol;
    dcpU32 next;
    dcpU32 nbBits;
    dcpU32 base;
    dcpU32 index;

    for (index = 0; index < DCP_TANS_SYMBOLS; index++)
    {
        nextState[index] = tables->frequencies[index];
    }
    for (state = 0; state < DCP_TANS_TABLE_SIZE; state++)
    {
        symbol = (dcpU32)tables->symbolTable[state];
        next = nextState[symbol];
        nextState[symbol] = next + 1;
        if (next == 0 || next > (DCP_TANS_TABLE_SIZE * 2) - 1)
        {
            return DCP_ERROR_INTERNAL;
        }
        nbBits = DCP_TANS_SCALE_BITS - dcpTansFloorLog2(next);
        if (nbBits > DCP_TANS_SCALE_BITS)
        {
            return DCP_ERROR_INTERNAL;
        }
        base = (next << nbBits) - DCP_TANS_TABLE_SIZE;
        if (base + (1U << nbBits) > DCP_TANS_TABLE_SIZE)
        {
            return DCP_ERROR_INTERNAL;
        }
        tables->decodeSymbol[state] = (dcpU8)symbol;
        tables->decodeBits[state] = (dcpU8)nbBits;
        tables->decodeBase[state] = (dcpU16)base;
    }
    return DCP_OK;
}

static void dcpTansSortSegment(DCP_TansTables *tables, dcpU32 start, dcpU32 count)
{
    dcpU32 index;
    dcpU32 position;
    dcpU16 keyBase;
    dcpU8 keyBits;
    dcpU16 keyState;

    for (index = 1; index < count; index++)
    {
        keyBase = tables->encodeBase[start + index];
        keyBits = tables->encodeBits[start + index];
        keyState = tables->encodeState[start + index];
        position = index;
        while (position > 0 && tables->encodeBase[start + position - 1] > keyBase)
        {
            tables->encodeBase[start + position] = tables->encodeBase[start + position - 1];
            tables->encodeBits[start + position] = tables->encodeBits[start + position - 1];
            tables->encodeState[start + position] = tables->encodeState[start + position - 1];
            position--;
        }
        tables->encodeBase[start + position] = keyBase;
        tables->encodeBits[start + position] = keyBits;
        tables->encodeState[start + position] = keyState;
    }
}

static DCP_Status dcpTansBuildEncodeTable(DCP_TansTables *tables)
{
    dcpU32 nextIndex[DCP_TANS_SYMBOLS];
    dcpU32 state;
    dcpU32 symbol;
    dcpU32 offset;
    dcpU32 position;
    dcpU32 expected;
    dcpU32 index;

    offset = 0;
    for (symbol = 0; symbol < DCP_TANS_SYMBOLS; symbol++)
    {
        tables->encodeOffset[symbol] = offset;
        nextIndex[symbol] = offset;
        offset += tables->frequencies[symbol];
    }
    if (offset != DCP_TANS_TABLE_SIZE)
    {
        return DCP_ERROR_INTERNAL;
    }
    for (state = 0; state < DCP_TANS_TABLE_SIZE; state++)
    {
        symbol = (dcpU32)tables->decodeSymbol[state];
        position = nextIndex[symbol];
        if (position >= DCP_TANS_TABLE_SIZE)
        {
            return DCP_ERROR_INTERNAL;
        }
        tables->encodeBase[position] = tables->decodeBase[state];
        tables->encodeBits[position] = tables->decodeBits[state];
        tables->encodeState[position] = (dcpU16)state;
        nextIndex[symbol] = position + 1;
    }
    for (symbol = 0; symbol < DCP_TANS_SYMBOLS; symbol++)
    {
        offset = tables->encodeOffset[symbol];
        dcpTansSortSegment(tables, offset, tables->frequencies[symbol]);
        expected = 0;
        for (index = 0; index < tables->frequencies[symbol]; index++)
        {
            if ((dcpU32)tables->encodeBase[offset + index] != expected)
            {
                return DCP_ERROR_INTERNAL;
            }
            expected += ((dcpU32)1) << tables->encodeBits[offset + index];
        }
    }
    return DCP_OK;
}

static DCP_Status dcpTansFindEncodeEntry(const DCP_TansTables *tables, dcpU32 symbol, dcpU32 state,
                                         dcpU32 *entryBase, dcpU32 *entryBits, dcpU32 *entryState)
{
    dcpU32 start;
    dcpU32 count;
    dcpI32 low;
    dcpI32 high;
    dcpI32 middle;
    dcpU32 index;
    dcpU32 base;
    dcpU32 bits;

    if (symbol >= DCP_TANS_SYMBOLS || tables->frequencies[symbol] == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    count = tables->frequencies[symbol];
    start = tables->encodeOffset[symbol];
    low = 0;
    high = (dcpI32)count - 1;
    while (low <= high)
    {
        middle = (low + high) / 2;
        index = start + (dcpU32)middle;
        base = (dcpU32)tables->encodeBase[index];
        bits = (dcpU32)tables->encodeBits[index];
        if (state < base)
        {
            high = middle - 1;
        }
        else if (state >= base + (((dcpU32)1) << bits))
        {
            low = middle + 1;
        }
        else
        {
            *entryBase = base;
            *entryBits = bits;
            *entryState = (dcpU32)tables->encodeState[index];
            return DCP_OK;
        }
    }
    return DCP_ERROR_INVALID_ARGUMENT;
}

DCP_Status DCP_TansEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                               DCP_TansSpreadMode spreadMode, const DCP_Allocator *allocator)
{
    dcpU8 *buffer;
    DCP_TansGroup *groups;
    DCP_TansTables *tables;
    dcpU64 counts[DCP_TANS_SYMBOLS];
    dcpSize index;
    dcpSize groupCount;
    dcpU32 symbol;
    dcpU32 state;
    dcpU32 entryBase;
    dcpU32 entryBits;
    dcpU32 entryState;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpTansModeValid(spreadMode))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength > DCP_TANS_MAX_LENGTH)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    if (inputLength > ((dcpSize)-1) / sizeof(DCP_TansGroup))
    {
        return DCP_ERROR_OVERFLOW;
    }
    buffer = (dcpU8 *)DCP_AllocatorAllocate(allocator, inputLength);
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    groups = (DCP_TansGroup *)DCP_AllocatorAllocate(allocator, inputLength * sizeof(DCP_TansGroup));
    if (groups == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, buffer);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    tables = (DCP_TansTables *)DCP_AllocatorAllocate(allocator, sizeof(DCP_TansTables));
    if (tables == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, groups);
        DCP_AllocatorDeallocate(allocator, buffer);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_BitInputReadBytes(input, buffer, inputLength);
    if (status == DCP_OK)
    {
        for (symbol = 0; symbol < DCP_TANS_SYMBOLS; symbol++)
        {
            counts[symbol] = 0;
        }
        for (index = 0; index < inputLength; index++)
        {
            counts[(dcpU32)buffer[index]]++;
        }
        status = dcpTansNormalize(counts, inputLength, tables->frequencies);
    }
    if (status == DCP_OK)
    {
        status = dcpTansWriteTable(output, tables->frequencies);
    }
    if (status == DCP_OK)
    {
        dcpTansBuildSymbolTable(tables, spreadMode, tables->symbolTable);
        status = dcpTansBuildDecodeTable(tables);
    }
    if (status == DCP_OK)
    {
        status = dcpTansBuildEncodeTable(tables);
    }
    if (status == DCP_OK)
    {
        state = 0;
        groupCount = 0;
        index = inputLength;
        while (index > 0)
        {
            index--;
            symbol = (dcpU32)buffer[index];
            status =
                dcpTansFindEncodeEntry(tables, symbol, state, &entryBase, &entryBits, &entryState);
            if (status != DCP_OK)
            {
                break;
            }
            groups[groupCount].value = (dcpU16)(state - entryBase);
            groups[groupCount].bits = (dcpU8)entryBits;
            groupCount++;
            state = entryState;
        }
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBits64(output, DCP_TANS_SCALE_BITS, (dcpU64)state);
    }
    if (status == DCP_OK)
    {
        index = groupCount;
        while (index > 0)
        {
            index--;
            status = DCP_BitOutputWriteBits64(output, (dcpU32)groups[index].bits,
                                              (dcpU64)groups[index].value);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, tables);
    DCP_AllocatorDeallocate(allocator, groups);
    DCP_AllocatorDeallocate(allocator, buffer);
    return status;
}

DCP_Status DCP_TansEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                          DCP_TansSpreadMode spreadMode)
{
    return DCP_TansEncodeAlloc(output, input, inputLength, spreadMode, DCP_DefaultAllocator());
}

DCP_Status DCP_TansDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                               DCP_TansSpreadMode spreadMode, const DCP_Allocator *allocator)
{
    DCP_TansTables *tables;
    dcpSize index;
    dcpU32 state;
    dcpU32 bitsValue;
    dcpU32 bits;
    dcpU32 symbol;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpTansModeValid(spreadMode))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    tables = (DCP_TansTables *)DCP_AllocatorAllocate(allocator, sizeof(DCP_TansTables));
    if (tables == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = dcpTansReadTable(input, tables->frequencies);
    if (status == DCP_OK)
    {
        dcpTansBuildSymbolTable(tables, spreadMode, tables->symbolTable);
        status = dcpTansBuildDecodeTable(tables);
    }
    state = 0;
    if (status == DCP_OK)
    {
        status = DCP_BitInputReadBits(input, DCP_TANS_SCALE_BITS, &state);
    }
    if (status == DCP_OK && state >= DCP_TANS_TABLE_SIZE)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        for (index = 0; index < outputLength; index++)
        {
            symbol = (dcpU32)tables->decodeSymbol[state];
            status = DCP_BitOutputWriteByte(output, (dcpU8)symbol);
            if (status != DCP_OK)
            {
                break;
            }
            bits = (dcpU32)tables->decodeBits[state];
            status = DCP_BitInputReadBits(input, bits, &bitsValue);
            if (status != DCP_OK)
            {
                break;
            }
            state = (dcpU32)tables->decodeBase[state] + bitsValue;
            if (state >= DCP_TANS_TABLE_SIZE)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, tables);
    return status;
}

DCP_Status DCP_TansDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                          DCP_TansSpreadMode spreadMode)
{
    return DCP_TansDecodeAlloc(input, output, outputLength, spreadMode, DCP_DefaultAllocator());
}
