#include "tpotobj.h"

#include "dcp/codes/range.h"
#include "dcp/gfx/morton3d.h"
#include "dcp/prim/varint.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GRAPH_VERSION 1
#define GRAPH_MORTON_BITS 10
#define GRAPH_MORTON_MAXIMUM ((1 << GRAPH_MORTON_BITS) - 1)

static const dcpU8 graphMagic[8] = {'D', 'C', 'P', 'G', 'R', 'A', 'P', 'H'};

typedef struct GraphIntList
{
    dcpI32 *data;
    dcpSize count;
    dcpSize capacity;
} GraphIntList;

static dcpI64 graphRoundI64(double value)
{
    double shifted;
    dcpI64 truncated;

    if (!(value == value))
    {
        return 0;
    }
    shifted = value + 0.5;
    if (shifted >= 9223372036854775808.0)
    {
        return DCP_I64_MAX;
    }
    if (shifted <= -9223372036854775808.0)
    {
        return DCP_I64_MIN;
    }
    truncated = (dcpI64)shifted;
    if (shifted >= 0.0)
    {
        return truncated;
    }
    if ((double)truncated == shifted)
    {
        return truncated;
    }
    return truncated - 1;
}

static int graphCompareInts(const void *left, const void *right)
{
    dcpI32 a;
    dcpI32 b;

    a = *(const dcpI32 *)left;
    b = *(const dcpI32 *)right;
    if (a < b)
    {
        return -1;
    }
    if (a > b)
    {
        return 1;
    }
    return 0;
}

static DCP_Status graphListAppendUnique(const DCP_Allocator *allocator, GraphIntList *list,
                                        dcpI32 value)
{
    dcpSize index;
    dcpSize newCapacity;
    dcpI32 *grown;

    for (index = 0; index < list->count; index++)
    {
        if (list->data[index] == value)
        {
            return DCP_OK;
        }
    }
    if (list->count == list->capacity)
    {
        newCapacity = list->capacity == 0 ? 8U : list->capacity * 2U;
        if (newCapacity > ((dcpSize)-1) / sizeof(dcpI32))
        {
            return DCP_ERROR_OVERFLOW;
        }
        grown = (dcpI32 *)DCP_AllocatorAllocate(allocator, newCapacity * sizeof(dcpI32));
        if (grown == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (index = 0; index < list->count; index++)
        {
            grown[index] = list->data[index];
        }
        DCP_AllocatorDeallocate(allocator, list->data);
        list->data = grown;
        list->capacity = newCapacity;
    }
    list->data[list->count] = value;
    list->count++;
    return DCP_OK;
}

static void graphListDestroy(const DCP_Allocator *allocator, GraphIntList *lists, dcpSize count)
{
    dcpSize index;

    if (lists == DCP_NULL)
    {
        return;
    }
    for (index = 0; index < count; index++)
    {
        DCP_AllocatorDeallocate(allocator, lists[index].data);
    }
    DCP_AllocatorDeallocate(allocator, lists);
}

static dcpI32 graphQuantize(double value, double minimum, double maximum)
{
    dcpI64 rounded;

    if (maximum <= minimum)
    {
        return 0;
    }
    rounded = graphRoundI64((value - minimum) / (maximum - minimum) * (double)GRAPH_MORTON_MAXIMUM);
    if (rounded < 0)
    {
        return 0;
    }
    if (rounded > (dcpI64)GRAPH_MORTON_MAXIMUM)
    {
        return GRAPH_MORTON_MAXIMUM;
    }
    return (dcpI32)rounded;
}

static DCP_Status graphAddEdge(const DCP_Allocator *allocator, GraphIntList *lists, dcpI32 first,
                               dcpI32 second)
{
    DCP_Status status;

    status = graphListAppendUnique(allocator, &lists[first], second);
    if (status != DCP_OK)
    {
        return status;
    }
    return graphListAppendUnique(allocator, &lists[second], first);
}

static DCP_Status graphEncode(const GraphIntList *adjacency, dcpSize vertexCount,
                              dcpSize directedCount, DCP_BitOutput **encodedOut)
{
    DCP_BitOutput *varints;
    DCP_BitOutput *compressed;
    DCP_BitInput *input;
    DCP_BitOutput *output;
    DCP_Status status;
    dcpSize index;
    dcpSize column;
    dcpI32 previous;
    const dcpU8 *varintData;
    dcpSize varintLength;
    const dcpU8 *compressedData;
    dcpSize compressedLength;
    dcpU64 vertexBits;
    dcpU64 directedBits;
    dcpU64 varintBits;
    dcpU64 compressedBits;

    varints = DCP_NULL;
    compressed = DCP_NULL;
    input = DCP_NULL;
    output = DCP_NULL;
    status = DCP_OK;
    status = DCP_CreateByteArrayBitOutput(&varints, DCP_NULL);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; status == DCP_OK && index < vertexCount; index++)
    {
        status = DCP_Base128VarintWriteUnsigned(varints, (dcpU64)adjacency[index].count);
    }
    for (index = 0; status == DCP_OK && index < vertexCount; index++)
    {
        previous = -1;
        for (column = 0; status == DCP_OK && column < adjacency[index].count; column++)
        {
            dcpI32 neighbor;

            neighbor = adjacency[index].data[column];
            if (neighbor <= previous || neighbor >= (dcpI32)vertexCount)
            {
                status = DCP_ERROR_INVALID_ARGUMENT;
                break;
            }
            status = DCP_Base128VarintWriteUnsigned(varints, (dcpU64)(neighbor - previous));
            previous = neighbor;
        }
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(varints);
    }
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(varints);
        return status;
    }
    varintData = DCP_BitOutputData(varints);
    varintLength = DCP_BitOutputSize(varints);
    status = DCP_CreateByteArrayBitOutput(&compressed, DCP_NULL);
    if (status == DCP_OK)
    {
        status = DCP_CreateByteArrayBitInput(&input, varintData, varintLength);
    }
    if (status == DCP_OK)
    {
        status = DCP_RangeEncode(compressed, input, varintLength);
    }
    DCP_DestroyBitInput(input);
    input = DCP_NULL;
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(compressed);
    }
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(compressed);
        DCP_DestroyBitOutput(varints);
        return status;
    }
    compressedData = DCP_BitOutputData(compressed);
    compressedLength = DCP_BitOutputSize(compressed);
    status = DCP_CreateByteArrayBitOutput(&output, DCP_NULL);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(compressed);
        DCP_DestroyBitOutput(varints);
        return status;
    }
    vertexBits = (dcpU64)vertexCount;
    directedBits = (dcpU64)directedCount;
    varintBits = (dcpU64)varintLength;
    compressedBits = (dcpU64)compressedLength;
    status = DCP_BitOutputWriteBytes(output, graphMagic, sizeof(graphMagic));
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 8U, (dcpU64)GRAPH_VERSION);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, vertexBits);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, directedBits);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, varintBits);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, compressedBits);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, compressedData, compressedLength);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    DCP_DestroyBitOutput(compressed);
    DCP_DestroyBitOutput(varints);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(output);
        return status;
    }
    *encodedOut = output;
    return DCP_OK;
}

static DCP_Status graphDecode(const dcpU8 *encoded, dcpSize encodedLength,
                              const DCP_Allocator *allocator, GraphIntList **adjacencyOut,
                              dcpSize *vertexCountOut, dcpSize *directedCountOut)
{
    DCP_BitInput *input;
    DCP_BitInput *varintInput;
    DCP_BitInput *compressedInput;
    DCP_BitOutput *varintOut;
    DCP_Status status;
    dcpU8 magic[8];
    dcpU64 versionValue;
    dcpU64 vertexValue;
    dcpU64 directedValue;
    dcpU64 varintLengthValue;
    dcpU64 compressedLengthValue;
    dcpSize vertexCount;
    dcpSize directedCount;
    dcpSize varintLength;
    dcpSize compressedLength;
    dcpU8 *compressed;
    const dcpU8 *varintData;
    dcpSize varintDataLength;
    dcpI32 *degrees;
    dcpSize total;
    GraphIntList *decoded;
    dcpSize vertex;
    dcpSize index;
    dcpU64 rawValue;
    dcpI64 previous;

    if (adjacencyOut == DCP_NULL || vertexCountOut == DCP_NULL || directedCountOut == DCP_NULL ||
        encoded == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *adjacencyOut = DCP_NULL;
    vertexCount = 0;
    directedCount = 0;
    *vertexCountOut = 0;
    *directedCountOut = 0;
    input = DCP_NULL;
    varintInput = DCP_NULL;
    compressedInput = DCP_NULL;
    varintOut = DCP_NULL;
    compressed = DCP_NULL;
    degrees = DCP_NULL;
    decoded = DCP_NULL;
    status = DCP_CreateByteArrayBitInput(&input, encoded, encodedLength);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBytes(input, magic, sizeof(magic));
    if (status == DCP_OK && memcmp(magic, graphMagic, sizeof(magic)) != 0)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 8U, &versionValue);
    }
    if (status == DCP_OK && versionValue != (dcpU64)GRAPH_VERSION)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 32U, &vertexValue);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 32U, &directedValue);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 32U, &varintLengthValue);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 32U, &compressedLengthValue);
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    if (vertexValue > 10000000U || directedValue > 100000000U || varintLengthValue == 0 ||
        varintLengthValue > 100000000U || compressedLengthValue == 0 ||
        compressedLengthValue > 100000000U || compressedLengthValue > (dcpU64)encodedLength)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    vertexCount = (dcpSize)vertexValue;
    directedCount = (dcpSize)directedValue;
    varintLength = (dcpSize)varintLengthValue;
    compressedLength = (dcpSize)compressedLengthValue;
    compressed = (dcpU8 *)DCP_AllocatorAllocate(allocator, compressedLength);
    if (compressed == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    status = DCP_BitInputReadBytes(input, compressed, compressedLength);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_CreateByteArrayBitInput(&compressedInput, compressed, compressedLength);
    if (status == DCP_OK)
    {
        status = DCP_CreateByteArrayBitOutput(&varintOut, allocator);
    }
    if (status == DCP_OK)
    {
        status = DCP_RangeDecode(compressedInput, varintOut, varintLength);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(varintOut);
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    varintData = DCP_BitOutputData(varintOut);
    varintDataLength = DCP_BitOutputSize(varintOut);
    if (varintDataLength != varintLength)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    status = DCP_CreateByteArrayBitInput(&varintInput, varintData, varintDataLength);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    degrees = (dcpI32 *)DCP_AllocatorAllocate(allocator, (vertexCount == 0 ? 1U : vertexCount) *
                                                             sizeof(dcpI32));
    if (degrees == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    total = 0;
    for (vertex = 0; status == DCP_OK && vertex < vertexCount; vertex++)
    {
        status = DCP_Base128VarintReadUnsigned(varintInput, &rawValue);
        if (status != DCP_OK)
        {
            break;
        }
        if (rawValue > (dcpU64)vertexCount || rawValue > (dcpU64)directedCount ||
            total + (dcpSize)rawValue > directedCount)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            break;
        }
        degrees[vertex] = (dcpI32)rawValue;
        total += (dcpSize)rawValue;
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    if (total != directedCount)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    decoded = (GraphIntList *)DCP_AllocatorAllocate(
        allocator, (vertexCount == 0 ? 1U : vertexCount) * sizeof(GraphIntList));
    if (decoded == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (vertex = 0; vertex < vertexCount; vertex++)
    {
        decoded[vertex].data = DCP_NULL;
        decoded[vertex].count = 0;
        decoded[vertex].capacity = 0;
    }
    for (vertex = 0; status == DCP_OK && vertex < vertexCount; vertex++)
    {
        dcpSize degree;

        degree = (dcpSize)degrees[vertex];
        decoded[vertex].count = degree;
        decoded[vertex].capacity = degree;
        if (degree != 0)
        {
            decoded[vertex].data =
                (dcpI32 *)DCP_AllocatorAllocate(allocator, degree * sizeof(dcpI32));
            if (decoded[vertex].data == DCP_NULL)
            {
                status = DCP_ERROR_OUT_OF_MEMORY;
                break;
            }
        }
        previous = -1;
        for (index = 0; status == DCP_OK && index < degree; index++)
        {
            status = DCP_Base128VarintReadUnsigned(varintInput, &rawValue);
            if (status != DCP_OK)
            {
                break;
            }
            if (rawValue < 1U || rawValue > (dcpU64)vertexCount ||
                previous + (dcpI64)rawValue >= (dcpI64)vertexCount)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            previous += (dcpI64)rawValue;
            decoded[vertex].data[index] = (dcpI32)previous;
        }
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    DCP_AllocatorDeallocate(allocator, degrees);
    degrees = DCP_NULL;
    DCP_DestroyBitInput(varintInput);
    varintInput = DCP_NULL;
    DCP_DestroyBitInput(compressedInput);
    compressedInput = DCP_NULL;
    DCP_DestroyBitInput(input);
    input = DCP_NULL;
    DCP_DestroyBitOutput(varintOut);
    varintOut = DCP_NULL;
    DCP_AllocatorDeallocate(allocator, compressed);
    compressed = DCP_NULL;
    *adjacencyOut = decoded;
    *vertexCountOut = vertexCount;
    *directedCountOut = directedCount;
    return DCP_OK;

cleanup:
    DCP_DestroyBitInput(varintInput);
    DCP_DestroyBitInput(compressedInput);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(varintOut);
    DCP_AllocatorDeallocate(allocator, compressed);
    DCP_AllocatorDeallocate(allocator, degrees);
    graphListDestroy(allocator, decoded, vertexCount);
    return status;
}

int main(int argc, char **argv)
{
    TeapotMesh mesh;
    const DCP_Allocator *allocator;
    dcpSize vertexCount;
    GraphIntList *lists;
    GraphIntList *adjacency;
    dcpI32 *x;
    dcpI32 *y;
    dcpI32 *z;
    dcpSize *order;
    dcpI32 *newIndex;
    double minimum[3];
    double maximum[3];
    dcpI32 axis;
    dcpSize index;
    dcpSize triangle;
    dcpI32 face[3];
    dcpI32 first;
    dcpI32 second;
    dcpSize directedCount;
    DCP_BitOutput *encoded;
    GraphIntList *decoded;
    dcpSize decodedVertexCount;
    dcpSize decodedDirectedCount;
    int exact;
    dcpSize rawBytes;
    dcpSize compressedBytes;
    double ratio;
    DCP_Status status;

    status = TeapotObjLoadDefault(&mesh, argc > 1 ? argv[1] : DCP_NULL);
    if (status != DCP_OK)
    {
        printf("Failed to load teapot.obj: %s\n", DCP_StatusString(status));
        return 1;
    }
    vertexCount = mesh.vertexCount;
    allocator = DCP_DefaultAllocator();
    lists = DCP_NULL;
    adjacency = DCP_NULL;
    x = DCP_NULL;
    y = DCP_NULL;
    z = DCP_NULL;
    order = DCP_NULL;
    newIndex = DCP_NULL;
    encoded = DCP_NULL;
    decoded = DCP_NULL;
    decodedVertexCount = 0;
    decodedDirectedCount = 0;
    exact = 0;
    status = DCP_OK;
    if (vertexCount == 0)
    {
        status = DCP_ERROR_INVALID_ARGUMENT;
        goto cleanup;
    }
    lists = (GraphIntList *)DCP_AllocatorAllocate(allocator, vertexCount * sizeof(GraphIntList));
    if (lists == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (index = 0; index < vertexCount; index++)
    {
        lists[index].data = DCP_NULL;
        lists[index].count = 0;
        lists[index].capacity = 0;
    }
    for (triangle = 0; status == DCP_OK && triangle < mesh.triangleCount; triangle++)
    {
        face[0] = mesh.faces[triangle * 3U];
        face[1] = mesh.faces[triangle * 3U + 1U];
        face[2] = mesh.faces[triangle * 3U + 2U];
        for (axis = 0; axis < 3; axis++)
        {
            first = face[axis];
            second = face[(axis + 1) % 3];
            if (first != second)
            {
                status = graphAddEdge(allocator, lists, first, second);
                if (status != DCP_OK)
                {
                    break;
                }
            }
        }
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    for (axis = 0; axis < 3; axis++)
    {
        minimum[axis] = mesh.vertices[axis];
        maximum[axis] = mesh.vertices[axis];
    }
    for (index = 0; index < vertexCount; index++)
    {
        for (axis = 0; axis < 3; axis++)
        {
            double value;

            value = mesh.vertices[index * 3U + (dcpSize)axis];
            if (value < minimum[axis])
            {
                minimum[axis] = value;
            }
            if (value > maximum[axis])
            {
                maximum[axis] = value;
            }
        }
    }
    x = (dcpI32 *)DCP_AllocatorAllocate(allocator, vertexCount * sizeof(dcpI32));
    y = (dcpI32 *)DCP_AllocatorAllocate(allocator, vertexCount * sizeof(dcpI32));
    z = (dcpI32 *)DCP_AllocatorAllocate(allocator, vertexCount * sizeof(dcpI32));
    order = (dcpSize *)DCP_AllocatorAllocate(allocator, vertexCount * sizeof(dcpSize));
    newIndex = (dcpI32 *)DCP_AllocatorAllocate(allocator, vertexCount * sizeof(dcpI32));
    if (x == DCP_NULL || y == DCP_NULL || z == DCP_NULL || order == DCP_NULL ||
        newIndex == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (index = 0; index < vertexCount; index++)
    {
        x[index] = graphQuantize(mesh.vertices[index * 3U], minimum[0], maximum[0]);
        y[index] = graphQuantize(mesh.vertices[index * 3U + 1U], minimum[1], maximum[1]);
        z[index] = graphQuantize(mesh.vertices[index * 3U + 2U], minimum[2], maximum[2]);
    }
    status = DCP_Morton3DSortOrder(x, y, z, vertexCount, order, DCP_NULL);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    for (index = 0; index < vertexCount; index++)
    {
        newIndex[order[index]] = (dcpI32)index;
    }
    adjacency =
        (GraphIntList *)DCP_AllocatorAllocate(allocator, vertexCount * sizeof(GraphIntList));
    if (adjacency == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (index = 0; index < vertexCount; index++)
    {
        adjacency[index].data = DCP_NULL;
        adjacency[index].count = 0;
        adjacency[index].capacity = 0;
    }
    directedCount = 0;
    for (index = 0; index < vertexCount; index++)
    {
        GraphIntList *source;
        GraphIntList *target;
        dcpSize neighborIndex;
        dcpSize uniqueCount;

        adjacency[index].data = DCP_NULL;
        adjacency[index].count = 0;
        adjacency[index].capacity = 0;
        source = &lists[order[index]];
        target = &adjacency[index];
        if (source->count == 0)
        {
            continue;
        }
        target->data = (dcpI32 *)DCP_AllocatorAllocate(allocator, source->count * sizeof(dcpI32));
        if (target->data == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
            goto cleanup;
        }
        target->capacity = source->count;
        target->count = source->count;
        for (neighborIndex = 0; neighborIndex < source->count; neighborIndex++)
        {
            target->data[neighborIndex] = newIndex[source->data[neighborIndex]];
        }
        qsort(target->data, target->count, sizeof(dcpI32), graphCompareInts);
        uniqueCount = 0;
        for (neighborIndex = 0; neighborIndex < target->count; neighborIndex++)
        {
            if (uniqueCount == 0 || target->data[neighborIndex] != target->data[uniqueCount - 1U])
            {
                target->data[uniqueCount] = target->data[neighborIndex];
                uniqueCount++;
            }
        }
        target->count = uniqueCount;
        directedCount += uniqueCount;
    }
    status = graphEncode(adjacency, vertexCount, directedCount, &encoded);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    compressedBytes = DCP_BitOutputSize(encoded);
    status = graphDecode(DCP_BitOutputData(encoded), compressedBytes, allocator, &decoded,
                         &decodedVertexCount, &decodedDirectedCount);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    exact = decodedVertexCount == vertexCount && decodedDirectedCount == directedCount;
    for (index = 0; exact != 0 && index < vertexCount; index++)
    {
        if (decoded[index].count != adjacency[index].count)
        {
            exact = 0;
            break;
        }
        if (adjacency[index].count != 0 && memcmp(decoded[index].data, adjacency[index].data,
                                                  adjacency[index].count * sizeof(dcpI32)) != 0)
        {
            exact = 0;
            break;
        }
    }
    rawBytes = vertexCount * (dcpSize)sizeof(dcpI32) + directedCount * (dcpSize)sizeof(dcpI32);
    ratio = rawBytes == 0 ? 0.0 : 100.0 * (double)compressedBytes / (double)rawBytes;
    printf("Teapot graph: vertices=%lu triangles=%lu edges=%lu directed=%lu raw=%lu bytes "
           "compressed=%lu bytes ratio=%.1f%% exact=%s\n",
           (unsigned long)vertexCount, (unsigned long)mesh.triangleCount,
           (unsigned long)(directedCount / 2U), (unsigned long)directedCount,
           (unsigned long)rawBytes, (unsigned long)compressedBytes, ratio,
           exact != 0 ? "true" : "false");

cleanup:
    DCP_DestroyBitOutput(encoded);
    graphListDestroy(allocator, decoded, decodedVertexCount);
    graphListDestroy(allocator, adjacency, vertexCount);
    graphListDestroy(allocator, lists, vertexCount);
    DCP_AllocatorDeallocate(allocator, x);
    DCP_AllocatorDeallocate(allocator, y);
    DCP_AllocatorDeallocate(allocator, z);
    DCP_AllocatorDeallocate(allocator, order);
    DCP_AllocatorDeallocate(allocator, newIndex);
    TeapotMeshDestroy(&mesh);
    return status == DCP_OK && exact != 0 ? 0 : 1;
}
