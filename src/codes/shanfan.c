#include "dcp/codes/shanfan.h"

#include "internal/prefix.h"

typedef struct DCP_ShannonFanoSymbol
{
    dcpI32 symbol;
    dcpU64 frequency;
} DCP_ShannonFanoSymbol;

static dcpI32 dcpShannonFanoBuildSubtree(const DCP_ShannonFanoSymbol *symbols, dcpU32 start,
                                         dcpU32 end, DCP_PrefixNode *nodes, dcpU32 *nodeCount)
{
    dcpU64 total;
    dcpU64 cumulative;
    dcpU64 difference;
    dcpU64 bestDifference;
    dcpU32 bestSplit;
    dcpU32 splitIndex;
    dcpU32 index;
    dcpI32 left;
    dcpI32 right;
    dcpI32 internal;

    if (end - start == 1)
    {
        index = *nodeCount;
        (*nodeCount)++;
        nodes[index].left = -1;
        nodes[index].right = -1;
        nodes[index].symbol = symbols[start].symbol;
        nodes[index].minSymbol = symbols[start].symbol;
        nodes[index].parent = -1;
        nodes[index].parentBit = 0;
        nodes[index].weight = symbols[start].frequency;
        return (dcpI32)index;
    }
    total = 0;
    for (index = start; index < end; index++)
    {
        total += symbols[index].frequency;
    }
    cumulative = 0;
    bestDifference = DCP_U64_MAX;
    bestSplit = start + 1;
    for (splitIndex = start + 1; splitIndex < end; splitIndex++)
    {
        cumulative += symbols[splitIndex - 1].frequency;
        if (cumulative <= total - cumulative)
        {
            difference = (total - cumulative) - cumulative;
        }
        else
        {
            difference = cumulative - (total - cumulative);
        }
        if (difference < bestDifference)
        {
            bestDifference = difference;
            bestSplit = splitIndex;
        }
    }
    left = dcpShannonFanoBuildSubtree(symbols, start, bestSplit, nodes, nodeCount);
    right = dcpShannonFanoBuildSubtree(symbols, bestSplit, end, nodes, nodeCount);
    internal = (dcpI32)(*nodeCount);
    (*nodeCount)++;
    nodes[internal].left = left;
    nodes[internal].right = right;
    nodes[internal].symbol = -1;
    nodes[internal].minSymbol = nodes[left].minSymbol < nodes[right].minSymbol
                                    ? nodes[left].minSymbol
                                    : nodes[right].minSymbol;
    nodes[internal].parent = -1;
    nodes[internal].parentBit = 0;
    nodes[internal].weight = total;
    nodes[left].parent = internal;
    nodes[left].parentBit = 0;
    nodes[right].parent = internal;
    nodes[right].parentBit = 1;
    return internal;
}

static dcpBool dcpShannonFanoComesFirst(const DCP_ShannonFanoSymbol *first,
                                        const DCP_ShannonFanoSymbol *second)
{
    if (first->frequency > second->frequency)
    {
        return DCP_TRUE;
    }
    if (first->frequency < second->frequency)
    {
        return DCP_FALSE;
    }
    return first->symbol < second->symbol ? DCP_TRUE : DCP_FALSE;
}

static void dcpShannonFanoBuildTree(const dcpU8 *bytes, dcpSize length, DCP_PrefixNode *nodes,
                                    dcpU32 *nodeCountOut, dcpI32 *rootOut)
{
    dcpU64 frequencies[256];
    DCP_ShannonFanoSymbol symbols[256];
    DCP_ShannonFanoSymbol key;
    dcpU32 symbol;
    dcpU32 count;
    dcpU32 index;
    dcpU32 position;
    dcpU32 nodeCount;
    dcpSize byteIndex;

    for (symbol = 0; symbol < 256; symbol++)
    {
        frequencies[symbol] = 0;
    }
    for (byteIndex = 0; byteIndex < length; byteIndex++)
    {
        frequencies[bytes[byteIndex]]++;
    }
    count = 0;
    for (symbol = 0; symbol < 256; symbol++)
    {
        if (frequencies[symbol] > 0)
        {
            symbols[count].symbol = (dcpI32)symbol;
            symbols[count].frequency = frequencies[symbol];
            count++;
        }
    }
    for (index = 1; index < count; index++)
    {
        key = symbols[index];
        position = index;
        while (position > 0 && dcpShannonFanoComesFirst(&key, &symbols[position - 1]))
        {
            symbols[position] = symbols[position - 1];
            position--;
        }
        symbols[position] = key;
    }
    nodeCount = 0;
    *rootOut = dcpShannonFanoBuildSubtree(symbols, 0, count, nodes, &nodeCount);
    *nodeCountOut = nodeCount;
}

DCP_Status DCP_ShannonFanoEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                      dcpSize inputLength, const DCP_Allocator *allocator)
{
    dcpU8 *buffer;
    DCP_PrefixNode nodes[DCP_PREFIX_MAX_NODES];
    dcpU32 nodeCount;
    dcpI32 root;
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
    dcpShannonFanoBuildTree(buffer, inputLength, nodes, &nodeCount, &root);
    status = dcpPrefixEncode(output, buffer, inputLength, nodes, nodeCount, root);
    DCP_AllocatorDeallocate(allocator, buffer);
    return status;
}

DCP_Status DCP_ShannonFanoEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    return DCP_ShannonFanoEncodeAlloc(output, input, inputLength, DCP_DefaultAllocator());
}

DCP_Status DCP_ShannonFanoDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    return dcpPrefixDecode(input, output, outputLength);
}
