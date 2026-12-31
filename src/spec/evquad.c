#include "dcp/spec/evquad.h"

typedef struct DCP_EventBlock
{
    dcpI32 x;
    dcpI32 y;
    dcpI32 size;
} DCP_EventBlock;

typedef struct DCP_EventBlockBuilder
{
    const DCP_Allocator *allocator;
    DCP_EventBlock *blocks;
    dcpSize count;
    dcpSize capacity;
    const DCP_CameraEvent *events;
    dcpSize eventCount;
    dcpI32 minimumBlockSize;
} DCP_EventBlockBuilder;

struct DCP_EventQuadtreeResult
{
    const DCP_Allocator *allocator;
    dcpI32 width;
    dcpI32 height;
    dcpI32 minimumBlockSize;
    dcpI32 maximumBlockSize;
    dcpSize blockCount;
    dcpSize eventCount;
    dcpI32 *blockX;
    dcpI32 *blockY;
    dcpI32 *blockSize;
    dcpI32 *blockEventCounts;
    dcpI64 *blockFirstTimestamp;
    dcpI32 *eventX;
    dcpI32 *eventY;
    dcpI64 *timestampDeltas;
    dcpU8 *polarity;
};

static DCP_Status dcpEventSelectAllocator(const DCP_Allocator *requested,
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

static dcpBool dcpEventIsPowerOfTwo(dcpI32 value)
{
    return value > 0 && (value & (value - 1)) == 0 ? DCP_TRUE : DCP_FALSE;
}

static dcpBool dcpEventBlockContains(const DCP_CameraEvent *events, dcpSize eventCount, dcpI32 x,
                                     dcpI32 y, dcpI32 size)
{
    dcpSize index;
    const DCP_CameraEvent *event;

    for (index = 0; index < eventCount; index++)
    {
        event = &events[index];
        if (event->x >= x && event->x < x + size && event->y >= y && event->y < y + size)
        {
            return DCP_TRUE;
        }
    }
    return DCP_FALSE;
}

static DCP_Status dcpEventAppendBlock(DCP_EventBlockBuilder *builder, dcpI32 x, dcpI32 y,
                                      dcpI32 size)
{
    DCP_EventBlock *grown;
    dcpSize index;
    dcpSize newCapacity;

    if (builder->count == builder->capacity)
    {
        if (builder->capacity == 0)
        {
            newCapacity = 16;
        }
        else
        {
            if (builder->capacity > ((dcpSize)-1) / 2 / sizeof(DCP_EventBlock))
            {
                return DCP_ERROR_OVERFLOW;
            }
            newCapacity = builder->capacity * 2;
        }
        if (newCapacity > ((dcpSize)-1) / sizeof(DCP_EventBlock))
        {
            return DCP_ERROR_OVERFLOW;
        }
        grown = (DCP_EventBlock *)DCP_AllocatorAllocate(builder->allocator,
                                                        newCapacity * sizeof(DCP_EventBlock));
        if (grown == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (index = 0; index < builder->count; index++)
        {
            grown[index] = builder->blocks[index];
        }
        if (builder->blocks != DCP_NULL)
        {
            DCP_AllocatorDeallocate(builder->allocator, builder->blocks);
        }
        builder->blocks = grown;
        builder->capacity = newCapacity;
    }
    builder->blocks[builder->count].x = x;
    builder->blocks[builder->count].y = y;
    builder->blocks[builder->count].size = size;
    builder->count++;
    return DCP_OK;
}

static DCP_Status dcpEventSplitBlock(DCP_EventBlockBuilder *builder, dcpI32 x, dcpI32 y,
                                     dcpI32 size)
{
    dcpI32 half;
    DCP_Status status;

    if (size > builder->minimumBlockSize &&
        dcpEventBlockContains(builder->events, builder->eventCount, x, y, size))
    {
        half = size / 2;
        status = dcpEventSplitBlock(builder, x, y, half);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpEventSplitBlock(builder, x + half, y, half);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpEventSplitBlock(builder, x, y + half, half);
        if (status != DCP_OK)
        {
            return status;
        }
        return dcpEventSplitBlock(builder, x + half, y + half, half);
    }
    return dcpEventAppendBlock(builder, x, y, size);
}

static dcpSize dcpEventFindBlock(const DCP_EventBlock *blocks, dcpSize blockCount, dcpI32 x,
                                 dcpI32 y)
{
    dcpSize index;

    for (index = 0; index < blockCount; index++)
    {
        if (x >= blocks[index].x && x < blocks[index].x + blocks[index].size &&
            y >= blocks[index].y && y < blocks[index].y + blocks[index].size)
        {
            return index;
        }
    }
    return blockCount;
}

static void dcpEventMerge(dcpSize *items, dcpSize *scratch, dcpSize left, dcpSize middle,
                          dcpSize right, const DCP_CameraEvent *events)
{
    dcpSize first;
    dcpSize second;
    dcpSize write;

    first = left;
    second = middle;
    write = left;
    while (first < middle && second < right)
    {
        if (events[items[first]].timestamp <= events[items[second]].timestamp)
        {
            scratch[write] = items[first];
            first++;
        }
        else
        {
            scratch[write] = items[second];
            second++;
        }
        write++;
    }
    while (first < middle)
    {
        scratch[write] = items[first];
        first++;
        write++;
    }
    while (second < right)
    {
        scratch[write] = items[second];
        second++;
        write++;
    }
    for (write = left; write < right; write++)
    {
        items[write] = scratch[write];
    }
}

static void dcpEventStableSort(dcpSize *items, dcpSize *scratch, dcpSize count,
                               const DCP_CameraEvent *events)
{
    dcpSize width;
    dcpSize left;
    dcpSize middle;
    dcpSize right;

    if (count < 2)
    {
        return;
    }
    width = 1;
    while (width < count)
    {
        left = 0;
        while (left < count)
        {
            if (width > count - left)
            {
                middle = count;
            }
            else
            {
                middle = left + width;
            }
            if (width > count - middle)
            {
                right = count;
            }
            else
            {
                right = middle + width;
            }
            dcpEventMerge(items, scratch, left, middle, right, events);
            left = right;
        }
        if (width > count / 2)
        {
            width = count;
        }
        else
        {
            width *= 2;
        }
    }
}

static void dcpEventFreeResultArrays(DCP_EventQuadtreeResult *result)
{
    if (result == DCP_NULL)
    {
        return;
    }
    if (result->blockX != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->blockX);
    }
    if (result->blockY != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->blockY);
    }
    if (result->blockSize != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->blockSize);
    }
    if (result->blockEventCounts != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->blockEventCounts);
    }
    if (result->blockFirstTimestamp != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->blockFirstTimestamp);
    }
    if (result->eventX != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->eventX);
    }
    if (result->eventY != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->eventY);
    }
    if (result->timestampDeltas != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->timestampDeltas);
    }
    if (result->polarity != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->polarity);
    }
}

static dcpI64 dcpEventSub(dcpI64 left, dcpI64 right)
{
    return (dcpI64)((dcpU64)left - (dcpU64)right);
}

static dcpI64 dcpEventAdd(dcpI64 left, dcpI64 right)
{
    return (dcpI64)((dcpU64)left + (dcpU64)right);
}

DCP_Status DCP_EventCameraQuadtreeEncode(const DCP_CameraEvent *events, dcpSize eventCount,
                                         dcpI32 width, dcpI32 height, dcpI32 minimumBlockSize,
                                         dcpI32 maximumBlockSize, const DCP_Allocator *allocator,
                                         DCP_EventQuadtreeResult **resultOut)
{
    const DCP_Allocator *selected;
    DCP_EventQuadtreeResult *result;
    DCP_EventBlockBuilder builder;
    dcpSize index;
    dcpSize block;
    dcpSize blockIndex;
    dcpSize *order;
    dcpSize *offsets;
    dcpSize *scratch;
    dcpSize start;
    dcpSize write;
    dcpSize count;
    dcpSize position;
    dcpI64 previous;
    dcpI64 timestamp;
    dcpI32 blockEventCount;
    DCP_Status status;

    if (resultOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *resultOut = DCP_NULL;
    if (events == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < eventCount; index++)
    {
        if (events[index].x < 0 || events[index].x >= width || events[index].y < 0 ||
            events[index].y >= height)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    if (width <= 0 || height <= 0 || minimumBlockSize < 1 || maximumBlockSize < minimumBlockSize)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpEventIsPowerOfTwo(minimumBlockSize) || !dcpEventIsPowerOfTwo(maximumBlockSize))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (width % maximumBlockSize != 0 || height % maximumBlockSize != 0 ||
        maximumBlockSize % minimumBlockSize != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (eventCount > (dcpSize)0x7FFFFFFF)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpEventSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    builder.allocator = selected;
    builder.blocks = DCP_NULL;
    builder.count = 0;
    builder.capacity = 0;
    builder.events = events;
    builder.eventCount = eventCount;
    builder.minimumBlockSize = minimumBlockSize;
    for (block = 0; block < (dcpSize)(height / maximumBlockSize); block++)
    {
        dcpI32 y;
        y = (dcpI32)(block * (dcpSize)maximumBlockSize);
        for (position = 0; position < (dcpSize)(width / maximumBlockSize); position++)
        {
            status = dcpEventSplitBlock(&builder, (dcpI32)(position * (dcpSize)maximumBlockSize), y,
                                        maximumBlockSize);
            if (status != DCP_OK)
            {
                if (builder.blocks != DCP_NULL)
                {
                    DCP_AllocatorDeallocate(selected, builder.blocks);
                }
                return status;
            }
        }
    }
    if (builder.count > (dcpSize)0x7FFFFFFF ||
        builder.count > ((dcpSize)-1) / sizeof(DCP_EventBlock))
    {
        if (builder.blocks != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, builder.blocks);
        }
        return DCP_ERROR_OVERFLOW;
    }
    result =
        (DCP_EventQuadtreeResult *)DCP_AllocatorAllocate(selected, sizeof(DCP_EventQuadtreeResult));
    if (result == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, builder.blocks);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    result->allocator = selected;
    result->width = width;
    result->height = height;
    result->minimumBlockSize = minimumBlockSize;
    result->maximumBlockSize = maximumBlockSize;
    result->blockCount = builder.count;
    result->eventCount = eventCount;
    result->blockX = DCP_NULL;
    result->blockY = DCP_NULL;
    result->blockSize = DCP_NULL;
    result->blockEventCounts = DCP_NULL;
    result->blockFirstTimestamp = DCP_NULL;
    result->eventX = DCP_NULL;
    result->eventY = DCP_NULL;
    result->timestampDeltas = DCP_NULL;
    result->polarity = DCP_NULL;
    result->blockX = (dcpI32 *)DCP_AllocatorAllocate(selected, result->blockCount * sizeof(dcpI32));
    result->blockY = (dcpI32 *)DCP_AllocatorAllocate(selected, result->blockCount * sizeof(dcpI32));
    result->blockSize =
        (dcpI32 *)DCP_AllocatorAllocate(selected, result->blockCount * sizeof(dcpI32));
    result->blockEventCounts =
        (dcpI32 *)DCP_AllocatorAllocate(selected, result->blockCount * sizeof(dcpI32));
    result->blockFirstTimestamp =
        (dcpI64 *)DCP_AllocatorAllocate(selected, result->blockCount * sizeof(dcpI64));
    if (eventCount != 0)
    {
        result->eventX = (dcpI32 *)DCP_AllocatorAllocate(selected, eventCount * sizeof(dcpI32));
        result->eventY = (dcpI32 *)DCP_AllocatorAllocate(selected, eventCount * sizeof(dcpI32));
        result->timestampDeltas =
            (dcpI64 *)DCP_AllocatorAllocate(selected, eventCount * sizeof(dcpI64));
        result->polarity = (dcpU8 *)DCP_AllocatorAllocate(selected, eventCount * sizeof(dcpU8));
    }
    if (result->blockX == DCP_NULL || result->blockY == DCP_NULL || result->blockSize == DCP_NULL ||
        result->blockEventCounts == DCP_NULL || result->blockFirstTimestamp == DCP_NULL ||
        (eventCount != 0 && (result->eventX == DCP_NULL || result->eventY == DCP_NULL ||
                             result->timestampDeltas == DCP_NULL || result->polarity == DCP_NULL)))
    {
        dcpEventFreeResultArrays(result);
        DCP_AllocatorDeallocate(selected, result);
        DCP_AllocatorDeallocate(selected, builder.blocks);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (block = 0; block < result->blockCount; block++)
    {
        result->blockX[block] = builder.blocks[block].x;
        result->blockY[block] = builder.blocks[block].y;
        result->blockSize[block] = builder.blocks[block].size;
        result->blockEventCounts[block] = 0;
        result->blockFirstTimestamp[block] = 0;
    }
    for (index = 0; index < eventCount; index++)
    {
        blockIndex =
            dcpEventFindBlock(builder.blocks, result->blockCount, events[index].x, events[index].y);
        if (blockIndex >= result->blockCount)
        {
            dcpEventFreeResultArrays(result);
            DCP_AllocatorDeallocate(selected, result);
            DCP_AllocatorDeallocate(selected, builder.blocks);
            return DCP_ERROR_INTERNAL;
        }
        result->blockEventCounts[blockIndex]++;
    }
    order = DCP_NULL;
    offsets = DCP_NULL;
    scratch = DCP_NULL;
    if (eventCount != 0)
    {
        order = (dcpSize *)DCP_AllocatorAllocate(selected, eventCount * sizeof(dcpSize));
        offsets = (dcpSize *)DCP_AllocatorAllocate(selected, result->blockCount * sizeof(dcpSize));
        scratch = (dcpSize *)DCP_AllocatorAllocate(selected, eventCount * sizeof(dcpSize));
        if (order == DCP_NULL || offsets == DCP_NULL || scratch == DCP_NULL)
        {
            if (order != DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, order);
            }
            if (offsets != DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, offsets);
            }
            if (scratch != DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, scratch);
            }
            dcpEventFreeResultArrays(result);
            DCP_AllocatorDeallocate(selected, result);
            DCP_AllocatorDeallocate(selected, builder.blocks);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        start = 0;
        for (block = 0; block < result->blockCount; block++)
        {
            offsets[block] = start;
            start += (dcpSize)result->blockEventCounts[block];
        }
        for (index = 0; index < eventCount; index++)
        {
            blockIndex = dcpEventFindBlock(builder.blocks, result->blockCount, events[index].x,
                                           events[index].y);
            order[offsets[blockIndex]] = index;
            offsets[blockIndex]++;
        }
        start = 0;
        for (block = 0; block < result->blockCount; block++)
        {
            blockEventCount = result->blockEventCounts[block];
            dcpEventStableSort(order + start, scratch + start, (dcpSize)blockEventCount, events);
            start += (dcpSize)blockEventCount;
        }
        write = 0;
        start = 0;
        for (block = 0; block < result->blockCount; block++)
        {
            count = (dcpSize)result->blockEventCounts[block];
            if (count != 0)
            {
                result->blockFirstTimestamp[block] = events[order[start]].timestamp;
                previous = 0;
                for (position = 0; position < count; position++)
                {
                    blockIndex = order[start + position];
                    result->eventX[write] = events[blockIndex].x;
                    result->eventY[write] = events[blockIndex].y;
                    timestamp = events[blockIndex].timestamp;
                    result->timestampDeltas[write] = dcpEventSub(timestamp, previous);
                    result->polarity[write] =
                        events[blockIndex].polarity != 0 ? (dcpU8)1 : (dcpU8)0;
                    previous = timestamp;
                    write++;
                }
            }
            start += count;
        }
        DCP_AllocatorDeallocate(selected, order);
        DCP_AllocatorDeallocate(selected, offsets);
        DCP_AllocatorDeallocate(selected, scratch);
    }
    DCP_AllocatorDeallocate(selected, builder.blocks);
    *resultOut = result;
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeDecode(const DCP_EventQuadtreeResult *result,
                                         const DCP_Allocator *allocator,
                                         DCP_CameraEvent **eventsOut, dcpSize *eventCountOut)
{
    const DCP_Allocator *selected;
    DCP_CameraEvent *events;
    dcpSize block;
    dcpSize entry;
    dcpSize read;
    dcpSize count;
    dcpI64 timestamp;
    DCP_Status status;

    if (result == DCP_NULL || eventsOut == DCP_NULL || eventCountOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *eventsOut = DCP_NULL;
    *eventCountOut = 0;
    status = dcpEventSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    if (result->eventCount > ((dcpSize)-1) / sizeof(DCP_CameraEvent))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (result->eventCount == 0)
    {
        return DCP_OK;
    }
    events = (DCP_CameraEvent *)DCP_AllocatorAllocate(selected,
                                                      result->eventCount * sizeof(DCP_CameraEvent));
    if (events == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    read = 0;
    for (block = 0; block < result->blockCount; block++)
    {
        timestamp = 0;
        count = (dcpSize)result->blockEventCounts[block];
        for (entry = 0; entry < count; entry++)
        {
            if (read >= result->eventCount)
            {
                DCP_AllocatorDeallocate(selected, events);
                return DCP_ERROR_MALFORMED_INPUT;
            }
            timestamp = dcpEventAdd(timestamp, result->timestampDeltas[read]);
            events[read].x = result->eventX[read];
            events[read].y = result->eventY[read];
            events[read].timestamp = timestamp;
            events[read].polarity = result->polarity[read];
            read++;
        }
    }
    if (read != result->eventCount)
    {
        DCP_AllocatorDeallocate(selected, events);
        return DCP_ERROR_MALFORMED_INPUT;
    }
    *eventsOut = events;
    *eventCountOut = read;
    return DCP_OK;
}

void DCP_EventCameraQuadtreeResultDestroy(DCP_EventQuadtreeResult *result)
{
    if (result == DCP_NULL)
    {
        return;
    }
    dcpEventFreeResultArrays(result);
    DCP_AllocatorDeallocate(result->allocator, result);
}

DCP_Status DCP_EventCameraQuadtreeWidth(const DCP_EventQuadtreeResult *result, dcpI32 *width)
{
    if (result == DCP_NULL || width == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *width = result->width;
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeHeight(const DCP_EventQuadtreeResult *result, dcpI32 *height)
{
    if (result == DCP_NULL || height == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *height = result->height;
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeMinimumBlockSize(const DCP_EventQuadtreeResult *result,
                                                   dcpI32 *minimumBlockSize)
{
    if (result == DCP_NULL || minimumBlockSize == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *minimumBlockSize = result->minimumBlockSize;
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeMaximumBlockSize(const DCP_EventQuadtreeResult *result,
                                                   dcpI32 *maximumBlockSize)
{
    if (result == DCP_NULL || maximumBlockSize == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *maximumBlockSize = result->maximumBlockSize;
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeBlockCount(const DCP_EventQuadtreeResult *result,
                                             dcpSize *blockCount)
{
    if (result == DCP_NULL || blockCount == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *blockCount = result->blockCount;
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeEventCount(const DCP_EventQuadtreeResult *result,
                                             dcpSize *eventCount)
{
    if (result == DCP_NULL || eventCount == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *eventCount = result->eventCount;
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeBlockX(const DCP_EventQuadtreeResult *result, dcpI32 *blockX)
{
    dcpSize index;

    if (result == DCP_NULL || (blockX == DCP_NULL && result->blockCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->blockCount; index++)
    {
        blockX[index] = result->blockX[index];
    }
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeBlockY(const DCP_EventQuadtreeResult *result, dcpI32 *blockY)
{
    dcpSize index;

    if (result == DCP_NULL || (blockY == DCP_NULL && result->blockCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->blockCount; index++)
    {
        blockY[index] = result->blockY[index];
    }
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeBlockSize(const DCP_EventQuadtreeResult *result,
                                            dcpI32 *blockSize)
{
    dcpSize index;

    if (result == DCP_NULL || (blockSize == DCP_NULL && result->blockCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->blockCount; index++)
    {
        blockSize[index] = result->blockSize[index];
    }
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeBlockEventCounts(const DCP_EventQuadtreeResult *result,
                                                   dcpI32 *blockEventCounts)
{
    dcpSize index;

    if (result == DCP_NULL || (blockEventCounts == DCP_NULL && result->blockCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->blockCount; index++)
    {
        blockEventCounts[index] = result->blockEventCounts[index];
    }
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeBlockFirstTimestamp(const DCP_EventQuadtreeResult *result,
                                                      dcpI64 *blockFirstTimestamp)
{
    dcpSize index;

    if (result == DCP_NULL || (blockFirstTimestamp == DCP_NULL && result->blockCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->blockCount; index++)
    {
        blockFirstTimestamp[index] = result->blockFirstTimestamp[index];
    }
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeEventX(const DCP_EventQuadtreeResult *result, dcpI32 *eventX)
{
    dcpSize index;

    if (result == DCP_NULL || (eventX == DCP_NULL && result->eventCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->eventCount; index++)
    {
        eventX[index] = result->eventX[index];
    }
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeEventY(const DCP_EventQuadtreeResult *result, dcpI32 *eventY)
{
    dcpSize index;

    if (result == DCP_NULL || (eventY == DCP_NULL && result->eventCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->eventCount; index++)
    {
        eventY[index] = result->eventY[index];
    }
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreeTimestampDeltas(const DCP_EventQuadtreeResult *result,
                                                  dcpI64 *timestampDeltas)
{
    dcpSize index;

    if (result == DCP_NULL || (timestampDeltas == DCP_NULL && result->eventCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->eventCount; index++)
    {
        timestampDeltas[index] = result->timestampDeltas[index];
    }
    return DCP_OK;
}

DCP_Status DCP_EventCameraQuadtreePolarity(const DCP_EventQuadtreeResult *result, dcpU8 *polarity)
{
    dcpSize index;

    if (result == DCP_NULL || (polarity == DCP_NULL && result->eventCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->eventCount; index++)
    {
        polarity[index] = result->polarity[index];
    }
    return DCP_OK;
}
