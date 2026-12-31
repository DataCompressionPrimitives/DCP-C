#include "dcp/codes/huffman.h"

#include "internal/prefix.h"

static DCP_Status dcpPrefixWriteTree(DCP_BitOutput *output, const DCP_PrefixNode *nodes,
                                     dcpI32 index, dcpU32 depth)
{
    DCP_Status status;

    if (depth > DCP_PREFIX_MAX_DEPTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (nodes[index].symbol >= 0)
    {
        status = DCP_BitOutputWriteBit(output, 0);
        if (status != DCP_OK)
        {
            return status;
        }
        return DCP_BitOutputWriteBits64(output, 8, (dcpU64)nodes[index].symbol);
    }
    status = DCP_BitOutputWriteBit(output, 1);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpPrefixWriteTree(output, nodes, nodes[index].left, depth + 1);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpPrefixWriteTree(output, nodes, nodes[index].right, depth + 1);
}

static DCP_Status dcpPrefixReadTree(DCP_BitInput *input, DCP_PrefixNode *nodes, dcpU32 *nodeCount,
                                    dcpI32 *outIndex, dcpU32 depth)
{
    dcpU8 bit;
    dcpU64 value;
    dcpI32 index;
    dcpI32 left;
    dcpI32 right;
    DCP_Status status;

    if (depth > DCP_PREFIX_MAX_DEPTH)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (*nodeCount >= DCP_PREFIX_MAX_NODES)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    index = (dcpI32)(*nodeCount);
    (*nodeCount)++;
    nodes[index].left = -1;
    nodes[index].right = -1;
    nodes[index].symbol = -1;
    nodes[index].minSymbol = -1;
    nodes[index].parent = -1;
    nodes[index].parentBit = 0;
    nodes[index].weight = 0;
    status = DCP_BitInputReadBit(input, &bit);
    if (status != DCP_OK)
    {
        return status;
    }
    if (bit == 0)
    {
        status = DCP_BitInputReadBits64(input, 8, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        nodes[index].symbol = (dcpI32)value;
        *outIndex = index;
        return DCP_OK;
    }
    status = dcpPrefixReadTree(input, nodes, nodeCount, &left, depth + 1);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpPrefixReadTree(input, nodes, nodeCount, &right, depth + 1);
    if (status != DCP_OK)
    {
        return status;
    }
    nodes[index].left = left;
    nodes[index].right = right;
    *outIndex = index;
    return DCP_OK;
}

DCP_Status dcpPrefixEncode(DCP_BitOutput *output, const dcpU8 *bytes, dcpSize length,
                           const DCP_PrefixNode *nodes, dcpU32 nodeCount, dcpI32 root)
{
    dcpI32 leafBySymbol[256];
    dcpU8 path[DCP_PREFIX_MAX_DEPTH + 2];
    dcpU32 pathLength;
    dcpU32 nodeIndex;
    dcpSize byteIndex;
    dcpI32 symbol;
    dcpI32 leaf;
    dcpI32 current;
    DCP_Status status;

    if (output == DCP_NULL || bytes == DCP_NULL || nodes == DCP_NULL || root < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (nodeIndex = 0; nodeIndex < 256; nodeIndex++)
    {
        leafBySymbol[nodeIndex] = -1;
    }
    for (nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++)
    {
        symbol = nodes[nodeIndex].symbol;
        if (symbol >= 0 && symbol <= 255)
        {
            leafBySymbol[symbol] = (dcpI32)nodeIndex;
        }
    }
    status = dcpPrefixWriteTree(output, nodes, root, 0);
    if (status != DCP_OK)
    {
        return status;
    }
    for (byteIndex = 0; byteIndex < length; byteIndex++)
    {
        leaf = leafBySymbol[bytes[byteIndex]];
        if (leaf < 0)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        pathLength = 0;
        current = leaf;
        while (nodes[current].parent >= 0)
        {
            if (pathLength >= DCP_PREFIX_MAX_DEPTH + 2)
            {
                return DCP_ERROR_OVERFLOW;
            }
            path[pathLength] = nodes[current].parentBit;
            pathLength++;
            current = nodes[current].parent;
        }
        while (pathLength > 0)
        {
            pathLength--;
            status = DCP_BitOutputWriteBit(output, path[pathLength]);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}

DCP_Status dcpPrefixDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length)
{
    DCP_PrefixNode nodes[DCP_PREFIX_MAX_NODES];
    dcpU32 nodeCount;
    dcpI32 root;
    dcpI32 current;
    dcpU32 depth;
    dcpU8 bit;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    nodeCount = 0;
    root = -1;
    status = dcpPrefixReadTree(input, nodes, &nodeCount, &root, 0);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < length; index++)
    {
        current = root;
        depth = 0;
        while (nodes[current].symbol < 0)
        {
            status = DCP_BitInputReadBit(input, &bit);
            if (status != DCP_OK)
            {
                return status;
            }
            if (bit != 0)
            {
                current = nodes[current].right;
            }
            else
            {
                current = nodes[current].left;
            }
            if (current < 0 || (dcpU32)current >= nodeCount)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            depth++;
            if (depth > DCP_PREFIX_MAX_DEPTH)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
        }
        status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)nodes[current].symbol);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

static dcpU32 dcpHuffmanFindBest(const dcpI32 *active, dcpU32 activeCount,
                                 const DCP_PrefixNode *nodes)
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
        if (nodes[candidate].weight < nodes[best].weight ||
            (nodes[candidate].weight == nodes[best].weight &&
             nodes[candidate].minSymbol < nodes[best].minSymbol))
        {
            bestPosition = position;
            best = candidate;
        }
    }
    return bestPosition;
}

static void dcpHuffmanBuildTree(const dcpU8 *bytes, dcpSize length, DCP_PrefixNode *nodes,
                                dcpU32 *nodeCountOut, dcpI32 *rootOut)
{
    dcpU64 frequencies[256];
    dcpI32 active[256];
    dcpU32 activeCount;
    dcpU32 nodeCount;
    dcpU32 symbol;
    dcpSize index;
    dcpI32 first;
    dcpI32 second;
    dcpI32 internal;
    dcpU32 position;

    for (symbol = 0; symbol < 256; symbol++)
    {
        frequencies[symbol] = 0;
    }
    for (index = 0; index < length; index++)
    {
        frequencies[bytes[index]]++;
    }
    activeCount = 0;
    nodeCount = 0;
    for (symbol = 0; symbol < 256; symbol++)
    {
        if (frequencies[symbol] > 0)
        {
            nodes[nodeCount].left = -1;
            nodes[nodeCount].right = -1;
            nodes[nodeCount].symbol = (dcpI32)symbol;
            nodes[nodeCount].minSymbol = (dcpI32)symbol;
            nodes[nodeCount].parent = -1;
            nodes[nodeCount].parentBit = 0;
            nodes[nodeCount].weight = frequencies[symbol];
            active[activeCount] = (dcpI32)nodeCount;
            activeCount++;
            nodeCount++;
        }
    }
    while (activeCount > 1)
    {
        position = dcpHuffmanFindBest(active, activeCount, nodes);
        first = active[position];
        active[position] = active[activeCount - 1];
        activeCount--;
        position = dcpHuffmanFindBest(active, activeCount, nodes);
        second = active[position];
        active[position] = active[activeCount - 1];
        activeCount--;
        internal = (dcpI32)nodeCount;
        nodeCount++;
        nodes[internal].left = first;
        nodes[internal].right = second;
        nodes[internal].symbol = -1;
        nodes[internal].minSymbol = nodes[first].minSymbol < nodes[second].minSymbol
                                        ? nodes[first].minSymbol
                                        : nodes[second].minSymbol;
        nodes[internal].parent = -1;
        nodes[internal].parentBit = 0;
        nodes[internal].weight = nodes[first].weight + nodes[second].weight;
        nodes[first].parent = internal;
        nodes[first].parentBit = 0;
        nodes[second].parent = internal;
        nodes[second].parentBit = 1;
        active[activeCount] = internal;
        activeCount++;
    }
    *nodeCountOut = nodeCount;
    *rootOut = active[0];
}

DCP_Status DCP_HuffmanEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                  const DCP_Allocator *allocator)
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
    dcpHuffmanBuildTree(buffer, inputLength, nodes, &nodeCount, &root);
    status = dcpPrefixEncode(output, buffer, inputLength, nodes, nodeCount, root);
    DCP_AllocatorDeallocate(allocator, buffer);
    return status;
}

DCP_Status DCP_HuffmanEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    return DCP_HuffmanEncodeAlloc(output, input, inputLength, DCP_DefaultAllocator());
}

DCP_Status DCP_HuffmanDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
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
