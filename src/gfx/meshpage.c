#include "dcp/gfx/meshpage.h"

typedef struct DCP_MeshEntry
{
    dcpI32 key;
    dcpI32 value;
} DCP_MeshEntry;

struct DCP_MeshletClusterPage
{
    const DCP_Allocator *allocator;
    dcpI32 pageId;
    dcpI32 maxVertices;
    dcpI32 *localIndices;
    float *positions;
    dcpI32 *predictors;
    dcpSize indexCount;
    dcpSize vertexCount;
};

static dcpSize dcpMeshHash(dcpI32 key)
{
    return (dcpSize)((dcpU32)key * 2654435761U);
}

static DCP_Status dcpMeshMapGrowSize(dcpSize bound, dcpSize *capacity)
{
    dcpSize result;

    result = 1;
    while (result < bound)
    {
        if (result > ((dcpSize)-1) / 2)
        {
            return DCP_ERROR_OVERFLOW;
        }
        result *= 2;
    }
    if (result > ((dcpSize)-1) / sizeof(DCP_MeshEntry))
    {
        return DCP_ERROR_OVERFLOW;
    }
    *capacity = result;
    return DCP_OK;
}

static void dcpMeshPageFree(const DCP_Allocator *allocator, DCP_MeshletClusterPage *page)
{
    if (page == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(allocator, page->localIndices);
    DCP_AllocatorDeallocate(allocator, page->positions);
    DCP_AllocatorDeallocate(allocator, page->predictors);
    DCP_AllocatorDeallocate(allocator, page);
}

DCP_Status DCP_MeshletClusterPageBuild(dcpI32 pageId, dcpI32 maxVertices,
                                       const dcpI32 *globalIndices, dcpSize indexCount,
                                       const float *globalPositions, dcpSize positionValueCount,
                                       const DCP_Allocator *allocator, DCP_MeshletClusterPage **out)
{
    const DCP_Allocator *selected;
    DCP_MeshEntry *map;
    dcpSize mapCapacity;
    dcpSize bound;
    dcpSize mapIndex;
    dcpSize index;
    dcpSize globalVertexCount;
    dcpSize localCount;
    dcpSize slot;
    dcpSize mask;
    dcpSize first;
    dcpSize second;
    dcpSize third;
    dcpI32 globalIndex;
    dcpI32 local;
    dcpI32 found;
    dcpI32 predictorIndex;
    dcpI32 *localIndices;
    float *positions;
    dcpI32 *predictors;
    float predicted;
    dcpU32 axis;
    DCP_MeshletClusterPage *page;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (pageId < 0 || maxVertices <= 0 || globalIndices == DCP_NULL || globalPositions == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((positionValueCount % 3) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpSize)maxVertices > ((dcpSize)-1) / 3 ||
        ((dcpSize)maxVertices * 3) > ((dcpSize)-1) / sizeof(float))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (indexCount > ((dcpSize)-1) / sizeof(dcpI32))
    {
        return DCP_ERROR_OVERFLOW;
    }
    globalVertexCount = positionValueCount / 3;
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    localIndices = DCP_NULL;
    positions = DCP_NULL;
    predictors = DCP_NULL;
    map = DCP_NULL;

    if (indexCount > 0)
    {
        localIndices = (dcpI32 *)DCP_AllocatorAllocate(selected, indexCount * sizeof(dcpI32));
        predictors = (dcpI32 *)DCP_AllocatorAllocate(selected, indexCount * sizeof(dcpI32));
        positions =
            (float *)DCP_AllocatorAllocate(selected, (dcpSize)maxVertices * 3 * sizeof(float));
        if (localIndices == DCP_NULL || predictors == DCP_NULL || positions == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, localIndices);
            DCP_AllocatorDeallocate(selected, predictors);
            DCP_AllocatorDeallocate(selected, positions);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        bound = (dcpSize)maxVertices < indexCount ? (dcpSize)maxVertices : indexCount;
        if (bound > ((dcpSize)-1) / 2)
        {
            DCP_AllocatorDeallocate(selected, localIndices);
            DCP_AllocatorDeallocate(selected, predictors);
            DCP_AllocatorDeallocate(selected, positions);
            return DCP_ERROR_OVERFLOW;
        }
        status = dcpMeshMapGrowSize(bound * 2, &mapCapacity);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, localIndices);
            DCP_AllocatorDeallocate(selected, predictors);
            DCP_AllocatorDeallocate(selected, positions);
            return status;
        }
        map = (DCP_MeshEntry *)DCP_AllocatorAllocate(selected, mapCapacity * sizeof(DCP_MeshEntry));
        if (map == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, localIndices);
            DCP_AllocatorDeallocate(selected, predictors);
            DCP_AllocatorDeallocate(selected, positions);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (mapIndex = 0; mapIndex < mapCapacity; mapIndex++)
        {
            map[mapIndex].key = -1;
            map[mapIndex].value = -1;
        }
        mask = mapCapacity - 1;
        localCount = 0;
        for (index = 0; index < indexCount; index++)
        {
            globalIndex = globalIndices[index];
            if (globalIndex < 0 || (dcpSize)globalIndex >= globalVertexCount)
            {
                DCP_AllocatorDeallocate(selected, map);
                DCP_AllocatorDeallocate(selected, localIndices);
                DCP_AllocatorDeallocate(selected, predictors);
                DCP_AllocatorDeallocate(selected, positions);
                return DCP_ERROR_INVALID_ARGUMENT;
            }
            slot = dcpMeshHash(globalIndex) & mask;
            found = -1;
            while (map[slot].key != -1)
            {
                if (map[slot].key == globalIndex)
                {
                    found = map[slot].value;
                    break;
                }
                slot = (slot + 1) & mask;
            }
            if (found == -1)
            {
                if (localCount >= (dcpSize)maxVertices)
                {
                    DCP_AllocatorDeallocate(selected, map);
                    DCP_AllocatorDeallocate(selected, localIndices);
                    DCP_AllocatorDeallocate(selected, predictors);
                    DCP_AllocatorDeallocate(selected, positions);
                    return DCP_ERROR_INVALID_ARGUMENT;
                }
                local = (dcpI32)localCount;
                localCount++;
                map[slot].key = globalIndex;
                map[slot].value = local;
                for (axis = 0; axis < 3; axis++)
                {
                    predicted = 0.0f;
                    predictorIndex = -1;
                    if (localCount >= 3)
                    {
                        predictorIndex = local - 1;
                        first = (dcpSize)(local >= 2 ? local - 2 : 0);
                        second = (dcpSize)(local >= 1 ? local - 1 : 0);
                        third = (dcpSize)(local >= 3 ? local - 3 : 0);
                        if (globalVertexCount > 0)
                        {
                            predicted = globalPositions[first * 3 + axis] +
                                        globalPositions[second * 3 + axis];
                            predicted -= globalPositions[third * 3 + axis];
                        }
                    }
                    positions[(dcpSize)local * 3 + axis] =
                        predicted + (globalPositions[(dcpSize)globalIndex * 3 + axis] - predicted);
                    predictors[index] = predictorIndex;
                }
            }
            else
            {
                local = found;
            }
            localIndices[index] = local;
            predictors[index] = local;
        }
        DCP_AllocatorDeallocate(selected, map);
    }
    else
    {
        localCount = 0;
    }
    page = (DCP_MeshletClusterPage *)DCP_AllocatorAllocate(selected,
                                                           (dcpSize)sizeof(DCP_MeshletClusterPage));
    if (page == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, localIndices);
        DCP_AllocatorDeallocate(selected, predictors);
        DCP_AllocatorDeallocate(selected, positions);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    page->allocator = selected;
    page->pageId = pageId;
    page->maxVertices = maxVertices;
    page->localIndices = localIndices;
    page->positions = positions;
    page->predictors = predictors;
    page->indexCount = indexCount;
    page->vertexCount = localCount;
    *out = page;
    return DCP_OK;
}

DCP_Status DCP_MeshletClusterPageDestroy(DCP_MeshletClusterPage *page)
{
    if (page == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpMeshPageFree(page->allocator, page);
    return DCP_OK;
}

DCP_Status DCP_MeshletClusterPageGetPageId(const DCP_MeshletClusterPage *page, dcpI32 *pageId)
{
    if (page == DCP_NULL || pageId == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *pageId = page->pageId;
    return DCP_OK;
}

DCP_Status DCP_MeshletClusterPageGetMaxVertices(const DCP_MeshletClusterPage *page,
                                                dcpI32 *maxVertices)
{
    if (page == DCP_NULL || maxVertices == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *maxVertices = page->maxVertices;
    return DCP_OK;
}

dcpSize DCP_MeshletClusterPageVertexCount(const DCP_MeshletClusterPage *page)
{
    return page != DCP_NULL ? page->vertexCount : 0;
}

dcpSize DCP_MeshletClusterPageIndexCount(const DCP_MeshletClusterPage *page)
{
    return page != DCP_NULL ? page->indexCount : 0;
}

DCP_Status DCP_MeshletClusterPageGetLocalIndices(const DCP_MeshletClusterPage *page,
                                                 dcpI32 *localIndices, dcpSize capacity)
{
    dcpSize index;

    if (page == DCP_NULL || localIndices == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (capacity < page->indexCount)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < page->indexCount; index++)
    {
        localIndices[index] = page->localIndices[index];
    }
    return DCP_OK;
}

DCP_Status DCP_MeshletClusterPageGetLocalPositions(const DCP_MeshletClusterPage *page,
                                                   float *positions, dcpSize capacity)
{
    dcpSize count;
    dcpSize index;

    if (page == DCP_NULL || positions == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    count = page->vertexCount * 3;
    if (capacity < count)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < count; index++)
    {
        positions[index] = page->positions[index];
    }
    return DCP_OK;
}

DCP_Status DCP_MeshletClusterPageGetPredictors(const DCP_MeshletClusterPage *page,
                                               dcpI32 *predictors, dcpSize capacity)
{
    dcpSize index;

    if (page == DCP_NULL || predictors == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (capacity < page->indexCount)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < page->indexCount; index++)
    {
        predictors[index] = page->predictors[index];
    }
    return DCP_OK;
}

DCP_Status DCP_MeshletClusterPageGetPosition(const DCP_MeshletClusterPage *page, dcpSize localIndex,
                                             float position[3])
{
    if (page == DCP_NULL || position == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (localIndex >= page->vertexCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    position[0] = page->positions[localIndex * 3];
    position[1] = page->positions[localIndex * 3 + 1];
    position[2] = page->positions[localIndex * 3 + 2];
    return DCP_OK;
}
