#include "dcp/codes/tunstall.h"

#define DCP_TUNSTALL_MAX_CODE_BITS 16
#define DCP_TUNSTALL_MAX_TREE_DEPTH 1024
#define DCP_TUNSTALL_PADDING_SYMBOL 0

typedef struct DCP_TunstallBuildNode
{
    dcpI32 symbol;
    dcpI32 firstChild;
    double probability;
    dcpU64 sequence;
    dcpU32 codeIndex;
} DCP_TunstallBuildNode;

typedef struct DCP_TunstallDecodeNode
{
    dcpI32 symbol;
    dcpI32 firstChild;
    dcpI32 parent;
    dcpI32 edgeSymbol;
} DCP_TunstallDecodeNode;

static dcpBool dcpTunstallComesBefore(const DCP_TunstallBuildNode *nodes, dcpI32 first,
                                      dcpI32 second)
{
    if (nodes[first].probability > nodes[second].probability)
    {
        return DCP_TRUE;
    }
    if (nodes[first].probability < nodes[second].probability)
    {
        return DCP_FALSE;
    }
    return nodes[first].sequence < nodes[second].sequence ? DCP_TRUE : DCP_FALSE;
}

static void dcpTunstallHeapPush(const DCP_TunstallBuildNode *nodes, dcpI32 *heap, dcpU32 *heapSize,
                                dcpI32 node)
{
    dcpU32 position;
    dcpU32 parent;
    dcpI32 temp;

    heap[*heapSize] = node;
    position = *heapSize;
    (*heapSize)++;
    while (position > 0)
    {
        parent = (position - 1) / 2;
        if (!dcpTunstallComesBefore(nodes, heap[position], heap[parent]))
        {
            break;
        }
        temp = heap[position];
        heap[position] = heap[parent];
        heap[parent] = temp;
        position = parent;
    }
}

static dcpI32 dcpTunstallHeapPop(const DCP_TunstallBuildNode *nodes, dcpI32 *heap, dcpU32 *heapSize)
{
    dcpU32 position;
    dcpI32 root;
    dcpU32 left;
    dcpU32 right;
    dcpU32 best;
    dcpI32 temp;

    root = heap[0];
    (*heapSize)--;
    if (*heapSize == 0)
    {
        return root;
    }
    heap[0] = heap[*heapSize];
    position = 0;
    for (;;)
    {
        left = position * 2 + 1;
        right = left + 1;
        best = position;
        if (left < *heapSize && dcpTunstallComesBefore(nodes, heap[left], heap[best]))
        {
            best = left;
        }
        if (right < *heapSize && dcpTunstallComesBefore(nodes, heap[right], heap[best]))
        {
            best = right;
        }
        if (best == position)
        {
            break;
        }
        temp = heap[position];
        heap[position] = heap[best];
        heap[best] = temp;
        position = best;
    }
    return root;
}

static DCP_Status dcpTunstallWriteTree(DCP_BitOutput *output, const DCP_TunstallBuildNode *nodes,
                                       const dcpI32 *children, dcpU32 alphabetSize,
                                       dcpI32 nodeIndex, dcpU32 depth)
{
    dcpU32 index;
    DCP_Status status;

    if (depth > DCP_TUNSTALL_MAX_TREE_DEPTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (nodes[nodeIndex].firstChild < 0)
    {
        if (nodes[nodeIndex].symbol < 0 || nodes[nodeIndex].symbol > 255)
        {
            return DCP_ERROR_INTERNAL;
        }
        status = DCP_BitOutputWriteBit(output, 0);
        if (status != DCP_OK)
        {
            return status;
        }
        return DCP_BitOutputWriteBits64(output, 8, (dcpU64)nodes[nodeIndex].symbol);
    }
    status = DCP_BitOutputWriteBit(output, 1);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < alphabetSize; index++)
    {
        status =
            dcpTunstallWriteTree(output, nodes, children, alphabetSize,
                                 children[nodes[nodeIndex].firstChild + (dcpI32)index], depth + 1);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

static void dcpTunstallFreeBuild(const DCP_Allocator *allocator, DCP_TunstallBuildNode *nodes,
                                 dcpI32 *children, dcpI32 *heap, dcpU8 *buffer)
{
    if (nodes != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, nodes);
    }
    if (children != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, children);
    }
    if (heap != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, heap);
    }
    if (buffer != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, buffer);
    }
}

DCP_Status DCP_TunstallEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                   dcpU32 codeBits, const DCP_Allocator *allocator)
{
    dcpU8 *buffer;
    dcpU64 frequencies[256];
    dcpU32 alphabet[256];
    double symbolProbabilities[256];
    dcpU32 alphabetSize;
    dcpU32 symbol;
    dcpU32 maximumLeaves;
    dcpSize nodeCapacity;
    dcpSize childCapacity;
    dcpSize heapCapacity;
    DCP_TunstallBuildNode *nodes;
    dcpI32 *children;
    dcpI32 *heap;
    dcpU64 totalFrequency;
    dcpU64 sequenceCounter;
    dcpU32 nodeCount;
    dcpU32 childCount;
    dcpU32 heapSize;
    dcpU32 leafCount;
    dcpU32 leafCodeCount;
    dcpU32 index;
    dcpU32 stackSize;
    dcpU32 current;
    dcpU32 childStart;
    dcpU32 paddingIndex;
    dcpU32 symbolIndex;
    dcpSize byteIndex;
    dcpI32 best;
    dcpI32 childIndex;
    dcpI32 nodeIndex;
    double baseProbability;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (codeBits < 1 || codeBits > DCP_TUNSTALL_MAX_CODE_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    nodes = DCP_NULL;
    children = DCP_NULL;
    heap = DCP_NULL;
    buffer = (dcpU8 *)DCP_AllocatorAllocate(allocator, inputLength);
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_BitInputReadBytes(input, buffer, inputLength);
    if (status != DCP_OK)
    {
        dcpTunstallFreeBuild(allocator, nodes, children, heap, buffer);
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
    if (frequencies[DCP_TUNSTALL_PADDING_SYMBOL] == 0)
    {
        frequencies[DCP_TUNSTALL_PADDING_SYMBOL] = 1;
    }
    alphabetSize = 0;
    totalFrequency = 0;
    for (symbol = 0; symbol < 256; symbol++)
    {
        if (frequencies[symbol] > 0)
        {
            alphabet[alphabetSize] = symbol;
            alphabetSize++;
            totalFrequency += frequencies[symbol];
        }
    }
    maximumLeaves = ((dcpU32)1) << codeBits;
    if (alphabetSize > maximumLeaves)
    {
        dcpTunstallFreeBuild(allocator, nodes, children, heap, buffer);
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < alphabetSize; index++)
    {
        symbolProbabilities[index] = (double)frequencies[alphabet[index]] / (double)totalFrequency;
    }
    nodeCapacity = (dcpSize)maximumLeaves * 2;
    childCapacity = (dcpSize)maximumLeaves * 2;
    heapCapacity = (dcpSize)maximumLeaves;
    nodes = (DCP_TunstallBuildNode *)DCP_AllocatorAllocate(
        allocator, nodeCapacity * sizeof(DCP_TunstallBuildNode));
    children = (dcpI32 *)DCP_AllocatorAllocate(allocator, childCapacity * sizeof(dcpI32));
    heap = (dcpI32 *)DCP_AllocatorAllocate(allocator, heapCapacity * sizeof(dcpI32));
    if (nodes == DCP_NULL || children == DCP_NULL || heap == DCP_NULL)
    {
        dcpTunstallFreeBuild(allocator, nodes, children, heap, buffer);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    sequenceCounter = 0;
    heapSize = 0;
    nodeCount = 1;
    childCount = 0;
    for (index = 0; index < alphabetSize; index++)
    {
        nodeIndex = (dcpI32)nodeCount;
        nodeCount++;
        nodes[nodeIndex].symbol = (dcpI32)alphabet[index];
        nodes[nodeIndex].firstChild = -1;
        nodes[nodeIndex].probability = symbolProbabilities[index];
        nodes[nodeIndex].sequence = sequenceCounter;
        nodes[nodeIndex].codeIndex = 0;
        sequenceCounter++;
        children[childCount] = nodeIndex;
        childCount++;
        dcpTunstallHeapPush(nodes, heap, &heapSize, nodeIndex);
    }
    nodes[0].symbol = -1;
    nodes[0].firstChild = 0;
    nodes[0].probability = 1.0;
    nodes[0].sequence = sequenceCounter;
    nodes[0].codeIndex = 0;
    sequenceCounter++;
    leafCount = alphabetSize;
    while (alphabetSize > 1 && heapSize > 0)
    {
        best = heap[0];
        if (nodes[best].probability <= 0.0)
        {
            break;
        }
        if (leafCount + (alphabetSize - 1) > maximumLeaves)
        {
            break;
        }
        best = dcpTunstallHeapPop(nodes, heap, &heapSize);
        childStart = childCount;
        baseProbability = nodes[best].probability;
        for (index = 0; index < alphabetSize; index++)
        {
            if (nodeCount >= nodeCapacity || childCount >= childCapacity ||
                heapSize >= heapCapacity)
            {
                dcpTunstallFreeBuild(allocator, nodes, children, heap, buffer);
                return DCP_ERROR_INTERNAL;
            }
            childIndex = (dcpI32)nodeCount;
            nodeCount++;
            nodes[childIndex].symbol = (dcpI32)alphabet[index];
            nodes[childIndex].firstChild = -1;
            nodes[childIndex].probability = baseProbability * symbolProbabilities[index];
            nodes[childIndex].sequence = sequenceCounter;
            nodes[childIndex].codeIndex = 0;
            sequenceCounter++;
            children[childCount] = childIndex;
            childCount++;
            dcpTunstallHeapPush(nodes, heap, &heapSize, childIndex);
        }
        nodes[best].firstChild = (dcpI32)childStart;
        nodes[best].symbol = -1;
        leafCount += alphabetSize - 1;
    }
    stackSize = 0;
    heap[stackSize] = 0;
    stackSize++;
    leafCodeCount = 0;
    while (stackSize > 0)
    {
        stackSize--;
        nodeIndex = heap[stackSize];
        if (nodes[nodeIndex].firstChild < 0)
        {
            nodes[nodeIndex].codeIndex = leafCodeCount;
            leafCodeCount++;
        }
        else
        {
            for (index = alphabetSize; index > 0; index--)
            {
                if (stackSize >= heapCapacity)
                {
                    dcpTunstallFreeBuild(allocator, nodes, children, heap, buffer);
                    return DCP_ERROR_INTERNAL;
                }
                heap[stackSize] = children[nodes[nodeIndex].firstChild + (dcpI32)(index - 1)];
                stackSize++;
            }
        }
    }
    paddingIndex = alphabetSize;
    for (index = 0; index < alphabetSize; index++)
    {
        if (alphabet[index] == DCP_TUNSTALL_PADDING_SYMBOL)
        {
            paddingIndex = index;
            break;
        }
    }
    if (paddingIndex >= alphabetSize)
    {
        dcpTunstallFreeBuild(allocator, nodes, children, heap, buffer);
        return DCP_ERROR_INTERNAL;
    }
    status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)codeBits);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBits64(output, 16, (dcpU64)alphabetSize);
    }
    if (status == DCP_OK)
    {
        for (index = 0; index < alphabetSize; index++)
        {
            status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)alphabet[index]);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    if (status == DCP_OK)
    {
        status = dcpTunstallWriteTree(output, nodes, children, alphabetSize, 0, 0);
    }
    current = 0;
    if (status == DCP_OK)
    {
        for (byteIndex = 0; byteIndex < inputLength; byteIndex++)
        {
            symbol = (dcpU32)buffer[byteIndex];
            symbolIndex = alphabetSize;
            for (index = 0; index < alphabetSize; index++)
            {
                if (alphabet[index] == symbol)
                {
                    symbolIndex = index;
                    break;
                }
            }
            if (symbolIndex >= alphabetSize || nodes[current].firstChild < 0)
            {
                status = DCP_ERROR_INTERNAL;
                break;
            }
            current = (dcpU32)children[nodes[current].firstChild + (dcpI32)symbolIndex];
            if (nodes[current].firstChild < 0)
            {
                status =
                    DCP_BitOutputWriteBits64(output, codeBits, (dcpU64)nodes[current].codeIndex);
                if (status != DCP_OK)
                {
                    break;
                }
                current = 0;
            }
        }
    }
    if (status == DCP_OK && current != 0)
    {
        while (nodes[current].firstChild >= 0)
        {
            current = (dcpU32)children[nodes[current].firstChild + (dcpI32)paddingIndex];
        }
        status = DCP_BitOutputWriteBits64(output, codeBits, (dcpU64)nodes[current].codeIndex);
    }
    dcpTunstallFreeBuild(allocator, nodes, children, heap, buffer);
    return status;
}

DCP_Status DCP_TunstallEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              dcpU32 codeBits)
{
    return DCP_TunstallEncodeAlloc(output, input, inputLength, codeBits, DCP_DefaultAllocator());
}

static DCP_Status dcpTunstallReadTree(DCP_BitInput *input, const dcpU8 *alphabet,
                                      dcpU32 alphabetSize, dcpU32 maxLeaves,
                                      DCP_TunstallDecodeNode *nodes, dcpU32 nodeCapacity,
                                      dcpU32 *nodeCount, dcpI32 *children, dcpU32 childCapacity,
                                      dcpU32 *childCount, dcpU32 *leafCount, dcpU32 depth,
                                      dcpI32 *outIndex)
{
    dcpU8 bit;
    dcpU64 value;
    dcpI32 index;
    dcpI32 firstChild;
    dcpI32 child;
    dcpU32 childPosition;
    DCP_Status status;

    if (depth > DCP_TUNSTALL_MAX_TREE_DEPTH)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (*nodeCount >= nodeCapacity)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    index = (dcpI32)(*nodeCount);
    (*nodeCount)++;
    nodes[index].symbol = -1;
    nodes[index].firstChild = -1;
    nodes[index].parent = -1;
    nodes[index].edgeSymbol = -1;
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
        (*leafCount)++;
        if (*leafCount > maxLeaves)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        *outIndex = index;
        return DCP_OK;
    }
    if (*childCount + alphabetSize > childCapacity)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    firstChild = (dcpI32)(*childCount);
    *childCount += alphabetSize;
    nodes[index].firstChild = firstChild;
    for (childPosition = 0; childPosition < alphabetSize; childPosition++)
    {
        status = dcpTunstallReadTree(input, alphabet, alphabetSize, maxLeaves, nodes, nodeCapacity,
                                     nodeCount, children, childCapacity, childCount, leafCount,
                                     depth + 1, &child);
        if (status != DCP_OK)
        {
            return status;
        }
        children[firstChild + (dcpI32)childPosition] = child;
        nodes[child].parent = index;
        nodes[child].edgeSymbol = (dcpI32)alphabet[childPosition];
    }
    *outIndex = index;
    return DCP_OK;
}

static void dcpTunstallFreeDecode(const DCP_Allocator *allocator, DCP_TunstallDecodeNode *nodes,
                                  dcpI32 *children, dcpI32 *stack, dcpI32 *leafByCode)
{
    if (nodes != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, nodes);
    }
    if (children != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, children);
    }
    if (stack != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, stack);
    }
    if (leafByCode != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, leafByCode);
    }
}

DCP_Status DCP_TunstallDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                                   const DCP_Allocator *allocator)
{
    dcpU64 value;
    dcpU32 streamCodeBits;
    dcpU32 alphabetSize;
    dcpU32 maxLeaves;
    dcpU8 alphabet[256];
    dcpU32 index;
    dcpU32 nodeCapacity;
    dcpU32 childCapacity;
    DCP_TunstallDecodeNode *nodes;
    dcpI32 *children;
    dcpI32 *stack;
    dcpI32 *leafByCode;
    dcpU32 nodeCount;
    dcpU32 childCount;
    dcpU32 leafCount;
    dcpU32 stackSize;
    dcpU32 leafCodeCount;
    dcpU32 current;
    dcpU32 phraseLength;
    dcpU32 depth;
    dcpU32 codeBits;
    dcpI32 root;
    dcpI32 nodeIndex;
    dcpI64 codeIndex;
    dcpSize decodedCount;
    dcpU8 phrase[DCP_TUNSTALL_MAX_TREE_DEPTH + 2];
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    status = DCP_BitInputReadBits64(input, 8, &value);
    if (status != DCP_OK)
    {
        return status;
    }
    if (value < 1 || value > DCP_TUNSTALL_MAX_CODE_BITS)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    streamCodeBits = (dcpU32)value;
    status = DCP_BitInputReadBits64(input, 16, &value);
    if (status != DCP_OK)
    {
        return status;
    }
    if (value < 1 || value > 256)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    alphabetSize = (dcpU32)value;
    for (index = 0; index < alphabetSize; index++)
    {
        status = DCP_BitInputReadBits64(input, 8, &value);
        if (status != DCP_OK)
        {
            return status;
        }
        alphabet[index] = (dcpU8)value;
    }
    maxLeaves = ((dcpU32)1) << streamCodeBits;
    nodeCapacity = maxLeaves * 2 + DCP_TUNSTALL_MAX_TREE_DEPTH + 2;
    childCapacity = nodeCapacity;
    nodes = DCP_NULL;
    children = DCP_NULL;
    stack = DCP_NULL;
    leafByCode = DCP_NULL;
    nodes = (DCP_TunstallDecodeNode *)DCP_AllocatorAllocate(
        allocator, (dcpSize)nodeCapacity * sizeof(DCP_TunstallDecodeNode));
    children = (dcpI32 *)DCP_AllocatorAllocate(allocator, (dcpSize)childCapacity * sizeof(dcpI32));
    stack = (dcpI32 *)DCP_AllocatorAllocate(allocator, (dcpSize)maxLeaves * sizeof(dcpI32));
    leafByCode = (dcpI32 *)DCP_AllocatorAllocate(allocator, (dcpSize)maxLeaves * sizeof(dcpI32));
    if (nodes == DCP_NULL || children == DCP_NULL || stack == DCP_NULL || leafByCode == DCP_NULL)
    {
        dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    nodeCount = 0;
    childCount = 0;
    leafCount = 0;
    root = -1;
    status =
        dcpTunstallReadTree(input, alphabet, alphabetSize, maxLeaves, nodes, nodeCapacity,
                            &nodeCount, children, childCapacity, &childCount, &leafCount, 0, &root);
    if (status != DCP_OK)
    {
        dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
        return status;
    }
    stackSize = 0;
    stack[stackSize] = root;
    stackSize++;
    leafCodeCount = 0;
    while (stackSize > 0)
    {
        stackSize--;
        nodeIndex = stack[stackSize];
        if (nodes[nodeIndex].firstChild < 0)
        {
            if (leafCodeCount >= maxLeaves)
            {
                dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
                return DCP_ERROR_MALFORMED_INPUT;
            }
            leafByCode[leafCodeCount] = nodeIndex;
            leafCodeCount++;
        }
        else
        {
            for (index = alphabetSize; index > 0; index--)
            {
                if (stackSize >= maxLeaves)
                {
                    dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
                    return DCP_ERROR_MALFORMED_INPUT;
                }
                stack[stackSize] = children[nodes[nodeIndex].firstChild + (dcpI32)(index - 1)];
                stackSize++;
            }
        }
    }
    if (leafCodeCount != leafCount || leafCodeCount > maxLeaves)
    {
        dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
        return DCP_ERROR_MALFORMED_INPUT;
    }
    decodedCount = 0;
    codeBits = streamCodeBits;
    while (decodedCount < outputLength)
    {
        status = DCP_BitInputReadBits64(input, codeBits, &value);
        if (status != DCP_OK)
        {
            dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
            return status;
        }
        codeIndex = (dcpI64)value;
        if (codeIndex < 0 || (dcpU32)codeIndex >= leafCodeCount)
        {
            dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        nodeIndex = leafByCode[(dcpU32)codeIndex];
        phraseLength = 0;
        current = (dcpU32)nodeIndex;
        while (nodes[current].parent >= 0)
        {
            if (phraseLength >= DCP_TUNSTALL_MAX_TREE_DEPTH + 1)
            {
                dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
                return DCP_ERROR_MALFORMED_INPUT;
            }
            phrase[phraseLength] = (dcpU8)nodes[current].edgeSymbol;
            phraseLength++;
            current = (dcpU32)nodes[current].parent;
        }
        if (phraseLength == 0)
        {
            dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        for (depth = phraseLength; depth > 0; depth--)
        {
            if (decodedCount >= outputLength)
            {
                break;
            }
            status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)phrase[depth - 1]);
            if (status != DCP_OK)
            {
                dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
                return status;
            }
            decodedCount++;
        }
    }
    dcpTunstallFreeDecode(allocator, nodes, children, stack, leafByCode);
    return DCP_OK;
}

DCP_Status DCP_TunstallDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    return DCP_TunstallDecodeAlloc(input, output, outputLength, DCP_DefaultAllocator());
}
