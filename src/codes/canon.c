#include "dcp/codes/canon.h"

#define DCP_CANON_BUILD_MAX_NODES 512

static dcpBool dcpCanonLengthComesFirst(const dcpI32 *symbols, const dcpU32 *lengths, dcpU32 first,
                                        dcpU32 second)
{
    if (lengths[first] < lengths[second])
    {
        return DCP_TRUE;
    }
    if (lengths[first] > lengths[second])
    {
        return DCP_FALSE;
    }
    return symbols[first] < symbols[second] ? DCP_TRUE : DCP_FALSE;
}

static DCP_Status dcpCanonBuildFromSorted(const dcpI32 *symbols, const dcpU32 *lengths,
                                          dcpU32 count, dcpU32 maximumCodeBits,
                                          DCP_CanonicalHuffmanTable *table)
{
    dcpU64 codes[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpU64 nextCode;
    dcpU32 previousLength;
    dcpU32 maximumLength;
    dcpU32 index;
    dcpU32 length;

    (void)maximumCodeBits;
    for (index = 0; index <= DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS; index++)
    {
        table->lengthCounts[index] = 0;
        table->firstIndex[index] = 0;
        table->firstCode[index] = 0;
    }
    nextCode = 0;
    previousLength = 0;
    maximumLength = 1;
    for (index = 0; index < count; index++)
    {
        length = lengths[index];
        nextCode <<= (length - previousLength);
        codes[index] = nextCode;
        if (length < DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS && nextCode >= (((dcpU64)1) << length))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        if (table->lengthCounts[length] == 0)
        {
            table->firstCode[length] = nextCode;
            table->firstIndex[length] = index;
        }
        table->lengthCounts[length]++;
        nextCode++;
        previousLength = length;
        if (length > maximumLength)
        {
            maximumLength = length;
        }
    }
    table->symbolCount = count;
    table->maximumLength = maximumLength;
    for (index = 0; index < count; index++)
    {
        table->symbols[index] = symbols[index];
        table->lengths[index] = (dcpU8)lengths[index];
        table->codes[index] = codes[index];
    }
    return DCP_OK;
}

static DCP_Status dcpCanonSortAndBuild(const dcpI32 *symbols, const dcpU32 *lengths, dcpU32 count,
                                       dcpU32 maximumCodeBits, DCP_CanonicalHuffmanTable *table)
{
    dcpU32 order[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpI32 sortedSymbols[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpU32 sortedLengths[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpU32 index;
    dcpU32 position;
    dcpU32 key;
    dcpU32 length;

    for (index = 0; index < count; index++)
    {
        length = lengths[index];
        if (length < 1 || length > maximumCodeBits)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        order[index] = index;
    }
    for (index = 1; index < count; index++)
    {
        key = order[index];
        position = index;
        while (position > 0 && dcpCanonLengthComesFirst(symbols, lengths, key, order[position - 1]))
        {
            order[position] = order[position - 1];
            position--;
        }
        order[position] = key;
    }
    for (index = 0; index < count; index++)
    {
        sortedSymbols[index] = symbols[order[index]];
        sortedLengths[index] = lengths[order[index]];
    }
    return dcpCanonBuildFromSorted(sortedSymbols, sortedLengths, count, maximumCodeBits, table);
}

static dcpU32 dcpCanonFindBest(const dcpI32 *active, dcpU32 activeCount, const dcpU64 *weights,
                               const dcpI32 *minimumSymbols)
{
    dcpU32 bestPosition;
    dcpU32 position;
    dcpI32 candidate;
    dcpI32 best;

    bestPosition = 0;
    best = active[0];
    for (position = 1; position < activeCount; position++)
    {
        candidate = active[position];
        if (weights[candidate] < weights[best] ||
            (weights[candidate] == weights[best] &&
             minimumSymbols[candidate] < minimumSymbols[best]))
        {
            bestPosition = position;
            best = candidate;
        }
    }
    return bestPosition;
}

static void dcpCanonAssignLengths(dcpU32 node, dcpU32 depth, const dcpI32 *left,
                                  const dcpI32 *right, const dcpI32 *nodeSymbol, dcpU32 *lengths)
{
    if (nodeSymbol[node] >= 0)
    {
        lengths[node] = depth < 1 ? 1 : depth;
        return;
    }
    dcpCanonAssignLengths((dcpU32)left[node], depth + 1, left, right, nodeSymbol, lengths);
    dcpCanonAssignLengths((dcpU32)right[node], depth + 1, left, right, nodeSymbol, lengths);
}

DCP_Status DCP_CanonicalHuffmanBuild(const dcpI32 *symbols, const dcpU64 *weights, dcpU32 count,
                                     dcpU32 maximumCodeBits, DCP_CanonicalHuffmanTable *table)
{
    dcpU64 buildWeight[DCP_CANON_BUILD_MAX_NODES];
    dcpI32 buildMinimum[DCP_CANON_BUILD_MAX_NODES];
    dcpI32 buildLeft[DCP_CANON_BUILD_MAX_NODES];
    dcpI32 buildRight[DCP_CANON_BUILD_MAX_NODES];
    dcpI32 buildSymbol[DCP_CANON_BUILD_MAX_NODES];
    dcpU32 lengths[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpI32 active[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpU32 activeCount;
    dcpU32 nodeCount;
    dcpU32 index;
    dcpU32 other;
    dcpU32 position;
    dcpI32 first;
    dcpI32 second;
    dcpI32 internal;
    dcpI32 root;
    DCP_Status status;

    if (symbols == DCP_NULL || weights == DCP_NULL || table == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count == 0 || count > DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (maximumCodeBits < 1 || maximumCodeBits > DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        if (weights[index] == 0 || symbols[index] < 0)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        for (other = 0; other < index; other++)
        {
            if (symbols[other] == symbols[index])
            {
                return DCP_ERROR_INVALID_ARGUMENT;
            }
        }
        buildWeight[index] = weights[index];
        buildMinimum[index] = symbols[index];
        buildLeft[index] = -1;
        buildRight[index] = -1;
        buildSymbol[index] = symbols[index];
        active[index] = (dcpI32)index;
        lengths[index] = 0;
    }
    activeCount = count;
    nodeCount = count;
    while (activeCount > 1)
    {
        position = dcpCanonFindBest(active, activeCount, buildWeight, buildMinimum);
        first = active[position];
        active[position] = active[activeCount - 1];
        activeCount--;
        position = dcpCanonFindBest(active, activeCount, buildWeight, buildMinimum);
        second = active[position];
        active[position] = active[activeCount - 1];
        activeCount--;
        internal = (dcpI32)nodeCount;
        nodeCount++;
        buildLeft[internal] = first;
        buildRight[internal] = second;
        buildSymbol[internal] = -1;
        buildMinimum[internal] =
            buildMinimum[first] < buildMinimum[second] ? buildMinimum[first] : buildMinimum[second];
        buildWeight[internal] = buildWeight[first] + buildWeight[second];
        active[activeCount] = internal;
        activeCount++;
    }
    root = active[0];
    dcpCanonAssignLengths((dcpU32)root, 0, buildLeft, buildRight, buildSymbol, lengths);
    for (index = 0; index < count; index++)
    {
        if (lengths[index] < 1 || lengths[index] > maximumCodeBits)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    status = dcpCanonSortAndBuild(symbols, lengths, count, maximumCodeBits, table);
    return status;
}

DCP_Status DCP_CanonicalHuffmanFromLengths(const dcpI32 *symbols, const dcpU32 *lengths,
                                           dcpU32 count, DCP_CanonicalHuffmanTable *table)
{
    if (symbols == DCP_NULL || lengths == DCP_NULL || table == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count == 0 || count > DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpCanonSortAndBuild(symbols, lengths, count, DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS,
                                table);
}

dcpU32 DCP_CanonicalHuffmanSymbolCount(const DCP_CanonicalHuffmanTable *table)
{
    if (table == DCP_NULL)
    {
        return 0;
    }
    return table->symbolCount;
}

DCP_Status DCP_CanonicalHuffmanSymbolAt(const DCP_CanonicalHuffmanTable *table, dcpU32 index,
                                        dcpI32 *symbol)
{
    if (table == DCP_NULL || symbol == DCP_NULL || index >= table->symbolCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *symbol = table->symbols[index];
    return DCP_OK;
}

DCP_Status DCP_CanonicalHuffmanLengthAt(const DCP_CanonicalHuffmanTable *table, dcpU32 index,
                                        dcpU32 *length)
{
    if (table == DCP_NULL || length == DCP_NULL || index >= table->symbolCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *length = (dcpU32)table->lengths[index];
    return DCP_OK;
}

DCP_Status DCP_CanonicalHuffmanCodeLength(const DCP_CanonicalHuffmanTable *table, dcpI32 symbol,
                                          dcpU32 *length)
{
    dcpU32 index;

    if (table == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = table->symbolCount; index > 0; index--)
    {
        if (table->symbols[index - 1] == symbol)
        {
            *length = (dcpU32)table->lengths[index - 1];
            return DCP_OK;
        }
    }
    return DCP_ERROR_INVALID_ARGUMENT;
}

DCP_Status DCP_CanonicalHuffmanMaximumLength(const DCP_CanonicalHuffmanTable *table,
                                             dcpU32 *maximumLength)
{
    if (table == DCP_NULL || maximumLength == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *maximumLength = table->maximumLength;
    return DCP_OK;
}

DCP_Status DCP_CanonicalHuffmanWriteSymbol(const DCP_CanonicalHuffmanTable *table,
                                           DCP_BitOutput *output, dcpI32 symbol)
{
    dcpU32 index;

    if (table == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = table->symbolCount; index > 0; index--)
    {
        if (table->symbols[index - 1] == symbol)
        {
            return DCP_BitOutputWriteBits64(output, (dcpU32)table->lengths[index - 1],
                                            table->codes[index - 1]);
        }
    }
    return DCP_ERROR_INVALID_ARGUMENT;
}

DCP_Status DCP_CanonicalHuffmanReadSymbol(const DCP_CanonicalHuffmanTable *table,
                                          DCP_BitInput *input, dcpI32 *symbol)
{
    dcpU8 bit;
    dcpU32 length;
    dcpU32 offset;
    dcpU64 code;
    dcpU64 startCode;
    DCP_Status status;

    if (table == DCP_NULL || input == DCP_NULL || symbol == DCP_NULL || table->symbolCount == 0 ||
        table->maximumLength == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    code = 0;
    for (length = 1; length <= table->maximumLength; length++)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        code = (code << 1) | (dcpU64)bit;
        if (table->lengthCounts[length] > 0)
        {
            startCode = table->firstCode[length];
            if (code >= startCode && code - startCode < (dcpU64)table->lengthCounts[length])
            {
                offset = table->firstIndex[length] + (dcpU32)(code - startCode);
                *symbol = table->symbols[offset];
                return DCP_OK;
            }
        }
    }
    return DCP_ERROR_MALFORMED_INPUT;
}

DCP_Status DCP_CanonicalHuffmanEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                           dcpSize inputLength, const DCP_Allocator *allocator)
{
    dcpU8 *buffer;
    dcpU64 frequencies[256];
    dcpI32 symbols[256];
    dcpU64 weights[256];
    dcpU32 symbolCount;
    dcpU32 symbol;
    dcpU32 index;
    dcpSize byteIndex;
    DCP_CanonicalHuffmanTable table;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    buffer = (dcpU8 *)DCP_AllocatorAllocate(allocator, inputLength);
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_BitInputReadBytes(input, buffer, inputLength);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, buffer);
        return status;
    }
    for (symbol = 0; symbol < 256; symbol++)
    {
        frequencies[symbol] = 0;
    }
    for (byteIndex = 0; byteIndex < inputLength; byteIndex++)
    {
        frequencies[buffer[byteIndex]]++;
    }
    symbolCount = 0;
    for (symbol = 0; symbol < 256; symbol++)
    {
        if (frequencies[symbol] > 0)
        {
            symbols[symbolCount] = (dcpI32)symbol;
            weights[symbolCount] = frequencies[symbol];
            symbolCount++;
        }
    }
    status = DCP_CanonicalHuffmanBuild(symbols, weights, symbolCount,
                                       DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS, &table);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, buffer);
        return status;
    }
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)table.symbolCount);
    if (status == DCP_OK)
    {
        for (index = 0; index < table.symbolCount; index++)
        {
            status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)table.symbols[index]);
            if (status != DCP_OK)
            {
                break;
            }
            status = DCP_BitOutputWriteBits64(output, 16, (dcpU64)table.lengths[index]);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    if (status == DCP_OK)
    {
        for (byteIndex = 0; byteIndex < inputLength; byteIndex++)
        {
            status = DCP_CanonicalHuffmanWriteSymbol(&table, output, (dcpI32)buffer[byteIndex]);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, buffer);
    return status;
}

DCP_Status DCP_CanonicalHuffmanEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                      dcpSize inputLength)
{
    return DCP_CanonicalHuffmanEncodeAlloc(output, input, inputLength, DCP_DefaultAllocator());
}

DCP_Status DCP_CanonicalHuffmanDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                      dcpSize outputLength)
{
    dcpU64 symbolCountValue;
    dcpU64 value;
    dcpU32 symbolCount;
    dcpU32 index;
    dcpI32 symbols[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpU32 lengths[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpSize byteIndex;
    dcpI32 symbol;
    DCP_CanonicalHuffmanTable table;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    status = DCP_BitInputReadBits64(input, 32, &symbolCountValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (symbolCountValue < 1 || symbolCountValue > 256)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    symbolCount = (dcpU32)symbolCountValue;
    for (index = 0; index < symbolCount; index++)
    {
        status = DCP_BitInputReadBits64(input, 8, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        symbols[index] = (dcpI32)value;
        status = DCP_BitInputReadBits64(input, 16, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        lengths[index] = (dcpU32)value;
    }
    status = DCP_CanonicalHuffmanFromLengths(symbols, lengths, symbolCount, &table);
    if (status != DCP_OK)
    {
        return status == DCP_ERROR_INVALID_ARGUMENT ? DCP_ERROR_MALFORMED_INPUT : status;
    }
    for (byteIndex = 0; byteIndex < outputLength; byteIndex++)
    {
        status = DCP_CanonicalHuffmanReadSymbol(&table, input, &symbol);
        if (status != DCP_OK)
        {
            return status;
        }
        if (symbol < 0 || symbol > 255)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)(dcpU8)symbol);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
