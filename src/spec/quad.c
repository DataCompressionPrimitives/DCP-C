#include "dcp/spec/quad.h"

typedef struct DcpQuadBuilder
{
    const DCP_Allocator *allocator;
    DCP_QuadBlock *blocks;
    dcpSize count;
    dcpSize capacity;
} DcpQuadBuilder;

static int dcpQuadtreeIsPowerOfTwo(dcpI32 value)
{
    return value > 0 && (value & (value - 1)) == 0;
}

static DCP_Status dcpQuadAppend(DcpQuadBuilder *builder, dcpI32 x, dcpI32 y, dcpI32 size)
{
    DCP_QuadBlock *next;
    dcpSize newCapacity;
    dcpSize index;

    if (builder->count == builder->capacity)
    {
        newCapacity = builder->capacity == 0 ? 16 : builder->capacity * 2;
        next = (DCP_QuadBlock *)DCP_AllocatorAllocate(builder->allocator,
                                                      newCapacity * sizeof(DCP_QuadBlock));
        if (next == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (index = 0; index < builder->count; index++)
        {
            next[index] = builder->blocks[index];
        }
        if (builder->blocks != DCP_NULL)
        {
            DCP_AllocatorDeallocate(builder->allocator, builder->blocks);
        }
        builder->blocks = next;
        builder->capacity = newCapacity;
    }
    builder->blocks[builder->count].x = x;
    builder->blocks[builder->count].y = y;
    builder->blocks[builder->count].size = size;
    builder->count++;
    return DCP_OK;
}

static DCP_Status dcpQuadSplit(DcpQuadBuilder *builder, dcpI32 x, dcpI32 y, dcpI32 size,
                               dcpI32 minimumBlockSize, DCP_QuadSplitFn splitFn, void *userData)
{
    DCP_QuadBlock block;
    dcpI32 half;
    DCP_Status status;

    block.x = x;
    block.y = y;
    block.size = size;
    if (size > minimumBlockSize && splitFn(userData, &block) != DCP_FALSE)
    {
        half = size / 2;
        status = dcpQuadSplit(builder, x, y, half, minimumBlockSize, splitFn, userData);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpQuadSplit(builder, x + half, y, half, minimumBlockSize, splitFn, userData);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpQuadSplit(builder, x, y + half, half, minimumBlockSize, splitFn, userData);
        if (status != DCP_OK)
        {
            return status;
        }
        return dcpQuadSplit(builder, x + half, y + half, half, minimumBlockSize, splitFn, userData);
    }
    return dcpQuadAppend(builder, x, y, size);
}

DCP_Status DCP_QuadtreePartition(dcpI32 width, dcpI32 height, dcpI32 minimumBlockSize,
                                 dcpI32 maximumBlockSize, DCP_QuadSplitFn splitFn, void *userData,
                                 const DCP_Allocator *allocator, DCP_QuadBlock **blocks,
                                 dcpSize *blockCount)
{
    const DCP_Allocator *selected;
    DcpQuadBuilder builder;
    dcpI32 x;
    dcpI32 y;
    DCP_Status status;

    if (blocks == DCP_NULL || blockCount == DCP_NULL || splitFn == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *blocks = DCP_NULL;
    *blockCount = 0;
    if (width <= 0 || height <= 0 || minimumBlockSize < 1 || maximumBlockSize < minimumBlockSize)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpQuadtreeIsPowerOfTwo(minimumBlockSize) || !dcpQuadtreeIsPowerOfTwo(maximumBlockSize))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (width % maximumBlockSize != 0 || height % maximumBlockSize != 0 ||
        maximumBlockSize % minimumBlockSize != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    builder.allocator = selected;
    builder.blocks = DCP_NULL;
    builder.count = 0;
    builder.capacity = 0;
    for (y = 0; y < height; y += maximumBlockSize)
    {
        for (x = 0; x < width; x += maximumBlockSize)
        {
            status =
                dcpQuadSplit(&builder, x, y, maximumBlockSize, minimumBlockSize, splitFn, userData);
            if (status != DCP_OK)
            {
                DCP_QuadtreeBlocksDestroy(builder.blocks, builder.count, selected);
                return status;
            }
        }
    }
    *blocks = builder.blocks;
    *blockCount = builder.count;
    return DCP_OK;
}

void DCP_QuadtreeBlocksDestroy(DCP_QuadBlock *blocks, dcpSize blockCount,
                               const DCP_Allocator *allocator)
{
    (void)blockCount;
    if (blocks != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator, blocks);
    }
}
