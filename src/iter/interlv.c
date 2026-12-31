#include "dcp/iter/interlv.h"

#include <string.h>

struct DCP_InterleavingIterator
{
    const DCP_Allocator *allocator;
    dcpSize chunkSize;
    dcpSize elementSize;
    DCP_InterleaveSource *sources;
    dcpSize *positions;
    dcpSize sourceCount;
    dcpSize currentSource;
    dcpSize remainingInChunk;
};

static DCP_Status dcpInterleaveSelectAllocator(const DCP_Allocator *requested,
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

static dcpBool dcpInterleaveAdvance(DCP_InterleavingIterator *iterator)
{
    dcpSize attempt;
    dcpSize candidate;

    if (iterator->sourceCount == 0)
    {
        return DCP_FALSE;
    }
    if (iterator->remainingInChunk > 0 && iterator->positions[iterator->currentSource] <
                                              iterator->sources[iterator->currentSource].count)
    {
        return DCP_TRUE;
    }
    attempt = 0;
    while (attempt < iterator->sourceCount)
    {
        candidate = iterator->currentSource + 1;
        if (candidate >= iterator->sourceCount)
        {
            candidate = 0;
        }
        iterator->currentSource = candidate;
        if (iterator->positions[candidate] < iterator->sources[candidate].count)
        {
            iterator->remainingInChunk = iterator->chunkSize;
            return DCP_TRUE;
        }
        attempt++;
    }
    return DCP_FALSE;
}

DCP_Status DCP_InterleavingIteratorCreate(DCP_InterleavingIterator **out, dcpSize chunkSize,
                                          dcpSize elementSize, const DCP_InterleaveSource *sources,
                                          dcpSize sourceCount, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_InterleavingIterator *iterator;
    dcpSize index;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (chunkSize < 1 || elementSize < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sources == DCP_NULL && sourceCount != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < sourceCount; index++)
    {
        if (sources[index].items == DCP_NULL && sources[index].count != 0)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        if (sources[index].count > ((dcpSize)-1) / elementSize)
        {
            return DCP_ERROR_OVERFLOW;
        }
    }
    status = dcpInterleaveSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    if (sourceCount > ((dcpSize)-1) / sizeof(DCP_InterleaveSource) ||
        sourceCount > ((dcpSize)-1) / sizeof(dcpSize))
    {
        return DCP_ERROR_OVERFLOW;
    }
    iterator = (DCP_InterleavingIterator *)DCP_AllocatorAllocate(selected,
                                                                 sizeof(DCP_InterleavingIterator));
    if (iterator == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    iterator->allocator = selected;
    iterator->chunkSize = chunkSize;
    iterator->elementSize = elementSize;
    iterator->sources = DCP_NULL;
    iterator->positions = DCP_NULL;
    iterator->sourceCount = sourceCount;
    iterator->currentSource = sourceCount == 0 ? 0 : sourceCount - 1;
    iterator->remainingInChunk = 0;
    if (sourceCount != 0)
    {
        iterator->sources = (DCP_InterleaveSource *)DCP_AllocatorAllocate(
            selected, sourceCount * sizeof(DCP_InterleaveSource));
        iterator->positions =
            (dcpSize *)DCP_AllocatorAllocate(selected, sourceCount * sizeof(dcpSize));
        if (iterator->sources == DCP_NULL || iterator->positions == DCP_NULL)
        {
            if (iterator->sources != DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, iterator->sources);
            }
            if (iterator->positions != DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, iterator->positions);
            }
            DCP_AllocatorDeallocate(selected, iterator);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (index = 0; index < sourceCount; index++)
        {
            iterator->sources[index] = sources[index];
            iterator->positions[index] = 0;
        }
    }
    *out = iterator;
    return DCP_OK;
}

void DCP_InterleavingIteratorDestroy(DCP_InterleavingIterator *iterator)
{
    if (iterator == DCP_NULL)
    {
        return;
    }
    if (iterator->sources != DCP_NULL)
    {
        DCP_AllocatorDeallocate(iterator->allocator, iterator->sources);
    }
    if (iterator->positions != DCP_NULL)
    {
        DCP_AllocatorDeallocate(iterator->allocator, iterator->positions);
    }
    DCP_AllocatorDeallocate(iterator->allocator, iterator);
}

DCP_Status DCP_InterleavingIteratorHasNext(DCP_InterleavingIterator *iterator, dcpBool *hasNext)
{
    if (iterator == DCP_NULL || hasNext == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *hasNext = dcpInterleaveAdvance(iterator) ? DCP_TRUE : DCP_FALSE;
    return DCP_OK;
}

DCP_Status DCP_InterleavingIteratorNext(DCP_InterleavingIterator *iterator, void *value)
{
    DCP_InterleaveSource *source;
    dcpSize position;
    const dcpU8 *bytes;

    if (iterator == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpInterleaveAdvance(iterator))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    iterator->remainingInChunk--;
    source = &iterator->sources[iterator->currentSource];
    position = iterator->positions[iterator->currentSource];
    bytes = (const dcpU8 *)source->items + position * iterator->elementSize;
    memcpy(value, bytes, iterator->elementSize);
    iterator->positions[iterator->currentSource] = position + 1;
    return DCP_OK;
}
