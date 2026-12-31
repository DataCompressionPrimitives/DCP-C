#include "dcp/codes/graph.h"

#include "dcp/codes/chain.h"

#include <string.h>

#define DCP_GRAPH_MAX_NODES 1024
#define DCP_GRAPH_NO_NODE ((dcpU32) ~(dcpU32)0)

typedef struct dcpGraphOwnedNode
{
    char *id;
    dcpSize idLength;
    DCP_Transform transform;
} dcpGraphOwnedNode;

typedef struct dcpGraphDecodedId
{
    char *id;
    dcpSize length;
} dcpGraphDecodedId;

struct DCP_TransformGraphCodec
{
    const DCP_Allocator *allocator;
    DCP_Codec terminal;
    dcpGraphOwnedNode *nodes;
    dcpSize nodeCount;
};

static DCP_Status dcpGraphSelectAllocator(const DCP_Allocator *requested,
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

static void dcpGraphFreeOwnedNodes(const DCP_Allocator *allocator, dcpGraphOwnedNode *nodes,
                                   dcpSize count)
{
    dcpSize index;

    if (nodes == DCP_NULL)
    {
        return;
    }
    for (index = 0; index < count; index++)
    {
        if (nodes[index].id != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, nodes[index].id);
        }
    }
    DCP_AllocatorDeallocate(allocator, nodes);
}

static DCP_Status dcpGraphWriteU16(DCP_BitOutput *output, dcpU32 value)
{
    DCP_Status status;

    status = DCP_BitOutputWriteByte(output, (dcpU8)((value >> 8) & 0xFFU));
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_BitOutputWriteByte(output, (dcpU8)(value & 0xFFU));
}

static DCP_Status dcpGraphReadU16(DCP_BitInput *input, dcpU32 *value)
{
    dcpU8 highByte;
    dcpU8 lowByte;
    DCP_Status status;

    if (input == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadByte(input, &highByte);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadByte(input, &lowByte);
    if (status != DCP_OK)
    {
        return status;
    }
    *value = ((dcpU32)highByte << 8) | (dcpU32)lowByte;
    return DCP_OK;
}

DCP_Status DCP_TransformGraphCodecCreate(DCP_TransformGraphCodec **out, const DCP_Codec *terminal,
                                         const DCP_GraphNode *nodes, dcpSize nodeCount,
                                         const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_TransformGraphCodec *codec;
    dcpGraphOwnedNode *ownedNodes;
    dcpSize index;
    dcpSize other;
    dcpSize idLength;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = DCP_CodecValidate(terminal);
    if (status != DCP_OK)
    {
        return status;
    }
    if (nodeCount > (dcpSize)DCP_GRAPH_MAX_NODES)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (nodeCount != 0 && nodes == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < nodeCount; index++)
    {
        if (nodes[index].id == DCP_NULL || nodes[index].id[0] == '\0')
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        idLength = strlen(nodes[index].id);
        if (idLength > (dcpSize)0xFFFFU)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        status = DCP_TransformValidate(&nodes[index].transform);
        if (status != DCP_OK)
        {
            return status;
        }
        for (other = 0; other < index; other++)
        {
            if (strcmp(nodes[other].id, nodes[index].id) == 0)
            {
                return DCP_ERROR_INVALID_ARGUMENT;
            }
        }
    }
    status = dcpGraphSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    codec =
        (DCP_TransformGraphCodec *)DCP_AllocatorAllocate(selected, sizeof(DCP_TransformGraphCodec));
    if (codec == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    codec->allocator = selected;
    codec->terminal = *terminal;
    codec->nodes = DCP_NULL;
    codec->nodeCount = nodeCount;
    if (nodeCount != 0)
    {
        if (nodeCount > ((dcpSize)-1) / sizeof(dcpGraphOwnedNode))
        {
            DCP_AllocatorDeallocate(selected, codec);
            return DCP_ERROR_OVERFLOW;
        }
        ownedNodes = (dcpGraphOwnedNode *)DCP_AllocatorAllocate(
            selected, nodeCount * sizeof(dcpGraphOwnedNode));
        if (ownedNodes == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, codec);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (index = 0; index < nodeCount; index++)
        {
            ownedNodes[index].id = DCP_NULL;
            ownedNodes[index].idLength = 0;
        }
        codec->nodes = ownedNodes;
        for (index = 0; index < nodeCount; index++)
        {
            idLength = strlen(nodes[index].id);
            ownedNodes[index].id = (char *)DCP_AllocatorAllocate(selected, idLength + 1);
            if (ownedNodes[index].id == DCP_NULL)
            {
                dcpGraphFreeOwnedNodes(selected, ownedNodes, nodeCount);
                DCP_AllocatorDeallocate(selected, codec);
                return DCP_ERROR_OUT_OF_MEMORY;
            }
            memcpy(ownedNodes[index].id, nodes[index].id, idLength + 1);
            ownedNodes[index].idLength = idLength;
            ownedNodes[index].transform = nodes[index].transform;
        }
    }
    *out = codec;
    return DCP_OK;
}

void DCP_TransformGraphCodecDestroy(DCP_TransformGraphCodec *codec)
{
    if (codec == DCP_NULL)
    {
        return;
    }
    dcpGraphFreeOwnedNodes(codec->allocator, codec->nodes, codec->nodeCount);
    DCP_AllocatorDeallocate(codec->allocator, codec);
}

DCP_Status DCP_TransformGraphCodecNodeCount(const DCP_TransformGraphCodec *codec, dcpSize *count)
{
    if (codec == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *count = codec->nodeCount;
    return DCP_OK;
}

static DCP_Status dcpGraphWriteHeader(const DCP_TransformGraphCodec *codec, DCP_BitOutput *output)
{
    static const dcpU8 magic[4] = {0x44, 0x47, 0x50, 0x48};
    dcpSize index;
    dcpU32 edgeCount;
    DCP_Status status;

    status = DCP_BitOutputWriteBytes(output, magic, (dcpSize)4);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteByte(output, (dcpU8)1);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpGraphWriteU16(output, (dcpU32)codec->nodeCount);
    if (status != DCP_OK)
    {
        return status;
    }
    edgeCount = codec->nodeCount == 0 ? (dcpU32)0 : (dcpU32)(codec->nodeCount - 1);
    status = dcpGraphWriteU16(output, edgeCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < codec->nodeCount; index++)
    {
        status = dcpGraphWriteU16(output, (dcpU32)codec->nodes[index].idLength);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteBytes(output, (const dcpU8 *)codec->nodes[index].id,
                                         codec->nodes[index].idLength);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    for (index = 0; index + 1 < codec->nodeCount; index++)
    {
        status = dcpGraphWriteU16(output, (dcpU32)index);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpGraphWriteU16(output, (dcpU32)(index + 1));
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_TransformGraphCodecEncode(DCP_TransformGraphCodec *codec, DCP_BitOutput *output,
                                         DCP_BitInput *input, const void *hint)
{
    DCP_ChainedCodec *chain;
    DCP_Transform *stages;
    dcpSize index;
    DCP_Status status;

    if (codec == DCP_NULL || output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    stages = DCP_NULL;
    if (codec->nodeCount != 0)
    {
        if (codec->nodeCount > ((dcpSize)-1) / sizeof(DCP_Transform))
        {
            return DCP_ERROR_OVERFLOW;
        }
        stages = (DCP_Transform *)DCP_AllocatorAllocate(codec->allocator,
                                                        codec->nodeCount * sizeof(DCP_Transform));
        if (stages == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (index = 0; index < codec->nodeCount; index++)
        {
            stages[index] = codec->nodes[index].transform;
        }
    }
    status = DCP_ChainedCodecCreate(&chain, &codec->terminal, stages, codec->nodeCount,
                                    codec->allocator);
    if (stages != DCP_NULL)
    {
        DCP_AllocatorDeallocate(codec->allocator, stages);
    }
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpGraphWriteHeader(codec, output);
    if (status != DCP_OK)
    {
        DCP_ChainedCodecDestroy(chain);
        return status;
    }
    status = DCP_ChainedCodecEncode(chain, output, input, hint);
    DCP_ChainedCodecDestroy(chain);
    return status;
}

static DCP_Status dcpGraphReadHeader(const DCP_TransformGraphCodec *codec, DCP_BitInput *input,
                                     DCP_Transform **outOrdered, dcpSize *outCount)
{
    dcpU8 magic[4];
    dcpU8 versionByte;
    dcpU32 nodeCount;
    dcpU32 edgeCount;
    dcpU32 expectedEdges;
    dcpGraphDecodedId *ids;
    dcpU32 *next;
    dcpU32 *inDegree;
    dcpU8 *visited;
    DCP_Transform *ordered;
    char *idBuffer;
    dcpSize index;
    dcpSize other;
    dcpSize totalSize;
    dcpU32 iteration;
    dcpU32 idLength;
    dcpU32 from;
    dcpU32 to;
    dcpU32 start;
    dcpU32 current;
    dcpBool duplicate;
    dcpBool resolved;
    DCP_Status status;

    magic[0] = 0;
    magic[1] = 0;
    magic[2] = 0;
    magic[3] = 0;
    versionByte = 0;
    nodeCount = 0;
    edgeCount = 0;
    expectedEdges = 0;
    ids = DCP_NULL;
    next = DCP_NULL;
    inDegree = DCP_NULL;
    visited = DCP_NULL;
    ordered = DCP_NULL;
    idBuffer = DCP_NULL;
    status = DCP_OK;

    status = DCP_BitInputReadBytes(input, magic, (dcpSize)4);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    if (magic[0] != 0x44 || magic[1] != 0x47 || magic[2] != 0x50 || magic[3] != 0x48)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    status = DCP_BitInputReadByte(input, &versionByte);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    if (versionByte != 1)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    status = dcpGraphReadU16(input, &nodeCount);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    if (nodeCount > (dcpU32)DCP_GRAPH_MAX_NODES)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    status = dcpGraphReadU16(input, &edgeCount);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    expectedEdges = nodeCount == 0 ? (dcpU32)0 : (dcpU32)(nodeCount - 1);
    if (edgeCount != expectedEdges)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    if (nodeCount == 0)
    {
        *outOrdered = DCP_NULL;
        *outCount = 0;
        status = DCP_OK;
        goto cleanup;
    }
    ids = (dcpGraphDecodedId *)DCP_AllocatorAllocate(
        codec->allocator, (dcpSize)nodeCount * sizeof(dcpGraphDecodedId));
    if (ids == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (iteration = 0; iteration < nodeCount; iteration++)
    {
        ids[iteration].id = DCP_NULL;
        ids[iteration].length = 0;
    }
    for (iteration = 0; iteration < nodeCount; iteration++)
    {
        status = dcpGraphReadU16(input, &idLength);
        if (status != DCP_OK)
        {
            goto cleanup;
        }
        if (idLength == 0)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            goto cleanup;
        }
        idBuffer = (char *)DCP_AllocatorAllocate(codec->allocator, (dcpSize)idLength + 1);
        if (idBuffer == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
            goto cleanup;
        }
        status = DCP_BitInputReadBytes(input, (dcpU8 *)idBuffer, (dcpSize)idLength);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(codec->allocator, idBuffer);
            idBuffer = DCP_NULL;
            goto cleanup;
        }
        idBuffer[idLength] = '\0';
        duplicate = DCP_FALSE;
        for (index = 0; index < (dcpSize)iteration; index++)
        {
            if (ids[index].length == (dcpSize)idLength &&
                memcmp(ids[index].id, idBuffer, (dcpSize)idLength) == 0)
            {
                duplicate = DCP_TRUE;
                break;
            }
        }
        if (duplicate)
        {
            DCP_AllocatorDeallocate(codec->allocator, idBuffer);
            idBuffer = DCP_NULL;
            status = DCP_ERROR_MALFORMED_INPUT;
            goto cleanup;
        }
        ids[iteration].id = idBuffer;
        ids[iteration].length = (dcpSize)idLength;
        idBuffer = DCP_NULL;
    }
    next = (dcpU32 *)DCP_AllocatorAllocate(codec->allocator, (dcpSize)nodeCount * sizeof(dcpU32));
    inDegree =
        (dcpU32 *)DCP_AllocatorAllocate(codec->allocator, (dcpSize)nodeCount * sizeof(dcpU32));
    visited = (dcpU8 *)DCP_AllocatorAllocate(codec->allocator, (dcpSize)nodeCount);
    if (next == DCP_NULL || inDegree == DCP_NULL || visited == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (iteration = 0; iteration < nodeCount; iteration++)
    {
        next[iteration] = DCP_GRAPH_NO_NODE;
        inDegree[iteration] = 0;
        visited[iteration] = 0;
    }
    for (iteration = 0; iteration < edgeCount; iteration++)
    {
        status = dcpGraphReadU16(input, &from);
        if (status != DCP_OK)
        {
            goto cleanup;
        }
        status = dcpGraphReadU16(input, &to);
        if (status != DCP_OK)
        {
            goto cleanup;
        }
        if (from >= nodeCount || to >= nodeCount || from == to)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            goto cleanup;
        }
        if (next[from] != DCP_GRAPH_NO_NODE)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            goto cleanup;
        }
        next[from] = to;
        inDegree[to]++;
        if (inDegree[to] > 1)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            goto cleanup;
        }
    }
    start = DCP_GRAPH_NO_NODE;
    for (iteration = 0; iteration < nodeCount; iteration++)
    {
        if (inDegree[iteration] == 0)
        {
            if (start != DCP_GRAPH_NO_NODE)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                goto cleanup;
            }
            start = iteration;
        }
    }
    if (start == DCP_GRAPH_NO_NODE)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    totalSize = (dcpSize)nodeCount * sizeof(DCP_Transform);
    ordered = (DCP_Transform *)DCP_AllocatorAllocate(codec->allocator, totalSize);
    if (ordered == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    current = start;
    for (index = 0; index < (dcpSize)nodeCount; index++)
    {
        if (current == DCP_GRAPH_NO_NODE || current >= nodeCount || visited[current] != 0)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            goto cleanup;
        }
        visited[current] = 1;
        resolved = DCP_FALSE;
        for (other = 0; other < codec->nodeCount; other++)
        {
            if (codec->nodes[other].idLength == ids[current].length &&
                memcmp(codec->nodes[other].id, ids[current].id, ids[current].length) == 0)
            {
                ordered[index] = codec->nodes[other].transform;
                resolved = DCP_TRUE;
                break;
            }
        }
        if (!resolved)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            goto cleanup;
        }
        current = next[current];
    }
    if (current != DCP_GRAPH_NO_NODE)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    *outOrdered = ordered;
    *outCount = (dcpSize)nodeCount;
    ordered = DCP_NULL;
    status = DCP_OK;

cleanup:
    if (idBuffer != DCP_NULL)
    {
        DCP_AllocatorDeallocate(codec->allocator, idBuffer);
    }
    if (ordered != DCP_NULL)
    {
        DCP_AllocatorDeallocate(codec->allocator, ordered);
    }
    if (visited != DCP_NULL)
    {
        DCP_AllocatorDeallocate(codec->allocator, visited);
    }
    if (inDegree != DCP_NULL)
    {
        DCP_AllocatorDeallocate(codec->allocator, inDegree);
    }
    if (next != DCP_NULL)
    {
        DCP_AllocatorDeallocate(codec->allocator, next);
    }
    if (ids != DCP_NULL)
    {
        for (index = 0; index < (dcpSize)nodeCount; index++)
        {
            if (ids[index].id != DCP_NULL)
            {
                DCP_AllocatorDeallocate(codec->allocator, ids[index].id);
            }
        }
        DCP_AllocatorDeallocate(codec->allocator, ids);
    }
    return status;
}

DCP_Status DCP_TransformGraphCodecDecode(DCP_TransformGraphCodec *codec, DCP_BitInput *input,
                                         DCP_BitOutput *output, const void *hint)
{
    DCP_ChainedCodec *chain;
    DCP_Transform *ordered;
    dcpSize orderedCount;
    DCP_Status status;

    if (codec == DCP_NULL || input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    ordered = DCP_NULL;
    orderedCount = 0;
    status = dcpGraphReadHeader(codec, input, &ordered, &orderedCount);
    if (status != DCP_OK)
    {
        return status;
    }
    status =
        DCP_ChainedCodecCreate(&chain, &codec->terminal, ordered, orderedCount, codec->allocator);
    if (ordered != DCP_NULL)
    {
        DCP_AllocatorDeallocate(codec->allocator, ordered);
    }
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_ChainedCodecDecode(chain, input, output, hint);
    DCP_ChainedCodecDestroy(chain);
    return status;
}
