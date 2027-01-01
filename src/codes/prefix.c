#include "dcp/codes/prefix.h"

dcpBool DCP_PrefixNodeIsLeaf(const DCP_PrefixCodeNode *node)
{
    if (node == DCP_NULL)
    {
        return DCP_FALSE;
    }
    return node->left < 0 && node->right < 0 ? DCP_TRUE : DCP_FALSE;
}

DCP_Status DCP_PrefixNodeLeaf(DCP_PrefixCodeNode *nodes, dcpU32 capacity, dcpU32 *nodeCount,
                              dcpI32 symbol, dcpU64 weight, dcpI32 *outIndex)
{
    dcpU32 index;

    if (nodes == DCP_NULL || nodeCount == DCP_NULL || outIndex == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (*nodeCount >= capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    index = *nodeCount;
    nodes[index].left = -1;
    nodes[index].right = -1;
    nodes[index].symbol = symbol;
    nodes[index].minSymbol = symbol;
    nodes[index].parent = -1;
    nodes[index].parentBit = 0;
    nodes[index].weight = weight;
    *outIndex = (dcpI32)index;
    (*nodeCount)++;
    return DCP_OK;
}

DCP_Status DCP_PrefixNodeInternal(DCP_PrefixCodeNode *nodes, dcpU32 capacity, dcpU32 *nodeCount,
                                  dcpI32 left, dcpI32 right, dcpI32 *outIndex)
{
    dcpU32 index;

    if (nodes == DCP_NULL || nodeCount == DCP_NULL || outIndex == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (left < 0 || right < 0 || (dcpU32)left >= *nodeCount || (dcpU32)right >= *nodeCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (*nodeCount >= capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    index = *nodeCount;
    nodes[index].left = left;
    nodes[index].right = right;
    nodes[index].symbol = -1;
    nodes[index].minSymbol = nodes[left].minSymbol < nodes[right].minSymbol
                                 ? nodes[left].minSymbol
                                 : nodes[right].minSymbol;
    nodes[index].parent = -1;
    nodes[index].parentBit = 0;
    nodes[index].weight = nodes[left].weight + nodes[right].weight;
    nodes[left].parent = (dcpI32)index;
    nodes[left].parentBit = 0;
    nodes[right].parent = (dcpI32)index;
    nodes[right].parentBit = 1;
    *outIndex = (dcpI32)index;
    (*nodeCount)++;
    return DCP_OK;
}

static DCP_Status dcpPrefixWriteTreeRec(DCP_BitOutput *output, const DCP_PrefixCodeNode *nodes,
                                        dcpU32 nodeCount, dcpI32 index, dcpU32 depth)
{
    DCP_Status status;

    if (depth > DCP_PREFIX_CODE_MAX_DEPTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (index < 0 || (dcpU32)index >= nodeCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (DCP_PrefixNodeIsLeaf(&nodes[index]))
    {
        if (nodes[index].symbol < 0 || nodes[index].symbol > 255)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        status = DCP_BitOutputWriteBit(output, 0);
        if (status != DCP_OK)
        {
            return status;
        }
        return DCP_BitOutputWriteBits64(output, 8u, (dcpU64)nodes[index].symbol);
    }
    status = DCP_BitOutputWriteBit(output, 1);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpPrefixWriteTreeRec(output, nodes, nodeCount, nodes[index].left, depth + 1u);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpPrefixWriteTreeRec(output, nodes, nodeCount, nodes[index].right, depth + 1u);
}

DCP_Status DCP_PrefixWriteTree(DCP_BitOutput *output, const DCP_PrefixCodeNode *nodes,
                               dcpU32 nodeCount, dcpI32 root)
{
    if (output == DCP_NULL || nodes == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpPrefixWriteTreeRec(output, nodes, nodeCount, root, 0);
}

static DCP_Status dcpPrefixReadTreeRec(DCP_BitInput *input, DCP_PrefixCodeNode *nodes,
                                       dcpU32 capacity, dcpU32 *nodeCount, dcpI32 *outIndex,
                                       dcpU32 depth)
{
    dcpU8 bit;
    dcpU64 value;
    dcpU32 index;
    dcpI32 left;
    dcpI32 right;
    DCP_Status status;

    if (depth > DCP_PREFIX_CODE_MAX_DEPTH)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (*nodeCount >= capacity)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    index = *nodeCount;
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
        status = DCP_BitInputReadBits64(input, 8u, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        nodes[index].symbol = (dcpI32)value;
        nodes[index].minSymbol = (dcpI32)value;
        *outIndex = (dcpI32)index;
        return DCP_OK;
    }
    status = dcpPrefixReadTreeRec(input, nodes, capacity, nodeCount, &left, depth + 1u);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpPrefixReadTreeRec(input, nodes, capacity, nodeCount, &right, depth + 1u);
    if (status != DCP_OK)
    {
        return status;
    }
    nodes[index].left = left;
    nodes[index].right = right;
    nodes[index].minSymbol = nodes[left].minSymbol < nodes[right].minSymbol
                                 ? nodes[left].minSymbol
                                 : nodes[right].minSymbol;
    nodes[index].weight = nodes[left].weight + nodes[right].weight;
    nodes[left].parent = (dcpI32)index;
    nodes[left].parentBit = 0;
    nodes[right].parent = (dcpI32)index;
    nodes[right].parentBit = 1;
    *outIndex = (dcpI32)index;
    return DCP_OK;
}

DCP_Status DCP_PrefixReadTree(DCP_BitInput *input, DCP_PrefixCodeNode *nodes, dcpU32 capacity,
                              dcpU32 *nodeCount, dcpI32 *root)
{
    if (input == DCP_NULL || nodes == DCP_NULL || nodeCount == DCP_NULL || root == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *nodeCount = 0;
    *root = -1;
    return dcpPrefixReadTreeRec(input, nodes, capacity, nodeCount, root, 0);
}

static DCP_Status dcpPrefixCollectPaths(const DCP_PrefixCodeNode *nodes, dcpU32 nodeCount,
                                        dcpI32 index, dcpU32 depth, dcpU8 *path,
                                        dcpU8 codeBits[][32], dcpI32 *codeLength)
{
    dcpSize indexIter;
    dcpU32 symbol;
    DCP_Status status;

    if (depth > DCP_PREFIX_CODE_MAX_DEPTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (index < 0 || (dcpU32)index >= nodeCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (DCP_PrefixNodeIsLeaf(&nodes[index]))
    {
        if (nodes[index].symbol < 0 || nodes[index].symbol > 255)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        symbol = (dcpU32)nodes[index].symbol;
        for (indexIter = 0; indexIter < depth; indexIter++)
        {
            codeBits[symbol][indexIter] = path[indexIter];
        }
        codeLength[symbol] = (dcpI32)depth;
        return DCP_OK;
    }
    if (depth >= DCP_PREFIX_CODE_MAX_DEPTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    path[depth] = 0;
    status = dcpPrefixCollectPaths(nodes, nodeCount, nodes[index].left, depth + 1u, path, codeBits,
                                   codeLength);
    if (status != DCP_OK)
    {
        return status;
    }
    path[depth] = 1;
    return dcpPrefixCollectPaths(nodes, nodeCount, nodes[index].right, depth + 1u, path, codeBits,
                                 codeLength);
}

DCP_Status DCP_PrefixEncodePayload(DCP_BitOutput *output, const dcpU8 *bytes, dcpSize length,
                                   const DCP_PrefixCodeNode *nodes, dcpU32 nodeCount, dcpI32 root)
{
    dcpU8 codeBits[256][32];
    dcpI32 codeLength[256];
    dcpU8 path[DCP_PREFIX_CODE_MAX_DEPTH];
    dcpU32 symbol;
    dcpU32 bitIndex;
    dcpSize index;
    dcpI32 codeSize;
    DCP_Status status;

    if (output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    if (bytes == DCP_NULL || nodes == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_PrefixWriteTree(output, nodes, nodeCount, root);
    if (status != DCP_OK)
    {
        return status;
    }
    for (symbol = 0; symbol < 256u; symbol++)
    {
        codeLength[symbol] = -1;
    }
    status = dcpPrefixCollectPaths(nodes, nodeCount, root, 0, path, codeBits, codeLength);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < length; index++)
    {
        symbol = (dcpU32)bytes[index];
        codeSize = codeLength[symbol];
        if (codeSize < 0)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        for (bitIndex = 0; bitIndex < (dcpU32)codeSize; bitIndex++)
        {
            status = DCP_BitOutputWriteBit(output, codeBits[symbol][bitIndex] & 1u);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}

DCP_Status DCP_PrefixDecodePayload(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length)
{
    DCP_PrefixCodeNode nodes[DCP_PREFIX_CODE_MAX_NODES];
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
    status = DCP_PrefixReadTree(input, nodes, (dcpU32)DCP_PREFIX_CODE_MAX_NODES, &nodeCount, &root);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < length; index++)
    {
        current = root;
        depth = 0;
        while (!DCP_PrefixNodeIsLeaf(&nodes[current]))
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
            if (depth > DCP_PREFIX_CODE_MAX_DEPTH)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
        }
        if (nodes[current].symbol < 0 || nodes[current].symbol > 255)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)nodes[current].symbol);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
