#include "dcp/spec/cdchunk.h"

#include "dcp/spec/rollhash.h"

static DCP_Status dcpChunkerSelectAllocator(const DCP_Allocator *requested,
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

DCP_Status DCP_ContentDefinedChunkerChunk(const dcpU8 *data, dcpSize length,
                                          dcpSize minimumChunkSize, dcpSize maximumChunkSize,
                                          dcpSize averageChunkSize, dcpI64 base,
                                          const DCP_Allocator *allocator,
                                          DCP_ContentChunk **chunksOut, dcpSize *chunkCountOut)
{
    const DCP_Allocator *selected;
    DCP_ContentChunk *chunks;
    dcpSize capacity;
    dcpSize count;
    dcpSize start;
    dcpSize remaining;
    dcpSize limit;
    dcpSize position;
    dcpSize windowSize;
    dcpSize end;
    dcpSize chunkLength;
    dcpSize offsetInChunk;
    dcpU64 mask;
    dcpU64 hashValue;
    dcpI64 signedHash;
    DCP_RollingHash *rolling;
    DCP_ContentChunk *grown;
    dcpSize index;
    DCP_Status status;

    if (chunksOut == DCP_NULL || chunkCountOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *chunksOut = DCP_NULL;
    *chunkCountOut = 0;
    if (data == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (minimumChunkSize < 1 || maximumChunkSize < minimumChunkSize)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (averageChunkSize < 1 || (averageChunkSize & (averageChunkSize - 1)) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    status = dcpChunkerSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    mask = (dcpU64)(averageChunkSize - 1);
    windowSize = minimumChunkSize < 32 ? minimumChunkSize : 32;
    rolling = DCP_NULL;
    status = DCP_RollingHashCreate(&rolling, windowSize, base, selected);
    if (status != DCP_OK)
    {
        return status;
    }
    capacity = 8;
    chunks =
        (DCP_ContentChunk *)DCP_AllocatorAllocate(selected, capacity * sizeof(DCP_ContentChunk));
    if (chunks == DCP_NULL)
    {
        DCP_RollingHashDestroy(rolling);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    count = 0;
    start = 0;
    while (start < length)
    {
        remaining = length - start;
        if (maximumChunkSize < remaining)
        {
            limit = start + maximumChunkSize;
        }
        else
        {
            limit = length;
        }
        DCP_RollingHashReset(rolling);
        end = limit;
        hashValue = 0;
        for (position = start; position < limit; position++)
        {
            offsetInChunk = position - start;
            if (offsetInChunk < windowSize)
            {
                status = DCP_RollingHashAppend(rolling, data[position], &signedHash);
            }
            else
            {
                status = DCP_RollingHashSlide(rolling, data[position - windowSize], data[position],
                                              &signedHash);
            }
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(selected, chunks);
                DCP_RollingHashDestroy(rolling);
                return status;
            }
            hashValue = (dcpU64)signedHash;
            chunkLength = position - start + 1;
            if (chunkLength >= minimumChunkSize &&
                ((hashValue & mask) == 0 || chunkLength == maximumChunkSize))
            {
                end = position + 1;
                break;
            }
        }
        if (count == capacity)
        {
            if (capacity > ((dcpSize)-1) / 2 / sizeof(DCP_ContentChunk))
            {
                DCP_AllocatorDeallocate(selected, chunks);
                DCP_RollingHashDestroy(rolling);
                return DCP_ERROR_OVERFLOW;
            }
            grown = (DCP_ContentChunk *)DCP_AllocatorAllocate(
                selected, capacity * 2 * sizeof(DCP_ContentChunk));
            if (grown == DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, chunks);
                DCP_RollingHashDestroy(rolling);
                return DCP_ERROR_OUT_OF_MEMORY;
            }
            for (index = 0; index < count; index++)
            {
                grown[index] = chunks[index];
            }
            DCP_AllocatorDeallocate(selected, chunks);
            chunks = grown;
            capacity *= 2;
        }
        chunks[count].offset = start;
        chunks[count].length = end - start;
        count++;
        start = end;
    }
    DCP_RollingHashDestroy(rolling);
    *chunksOut = chunks;
    *chunkCountOut = count;
    return DCP_OK;
}
