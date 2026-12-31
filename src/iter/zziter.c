#include "dcp/iter/zziter.h"

#include "dcp/util/zigzag.h"

struct DCP_ZigZagIterator
{
    const DCP_Allocator *allocator;
    dcpU64 index;
    dcpU64 limit;
};

static DCP_Status dcpZigZagSelectAllocator(const DCP_Allocator *requested,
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

DCP_Status DCP_ZigZagIteratorCreate(DCP_ZigZagIterator **out, dcpI64 limit,
                                    const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_ZigZagIterator *iterator;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (limit < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpZigZagSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    iterator = (DCP_ZigZagIterator *)DCP_AllocatorAllocate(selected, sizeof(DCP_ZigZagIterator));
    if (iterator == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    iterator->allocator = selected;
    iterator->index = 0;
    iterator->limit = (dcpU64)limit;
    *out = iterator;
    return DCP_OK;
}

DCP_Status DCP_ZigZagIteratorCreateDefault(DCP_ZigZagIterator **out, const DCP_Allocator *allocator)
{
    return DCP_ZigZagIteratorCreate(out, DCP_I64_MAX, allocator);
}

void DCP_ZigZagIteratorDestroy(DCP_ZigZagIterator *iterator)
{
    if (iterator == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(iterator->allocator, iterator);
}

DCP_Status DCP_ZigZagIteratorHasNext(const DCP_ZigZagIterator *iterator, dcpBool *hasNext)
{
    if (iterator == DCP_NULL || hasNext == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *hasNext = iterator->index < iterator->limit ? DCP_TRUE : DCP_FALSE;
    return DCP_OK;
}

DCP_Status DCP_ZigZagIteratorNext(DCP_ZigZagIterator *iterator, dcpI64 *value)
{
    dcpU64 encoded;

    if (iterator == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (iterator->index >= iterator->limit)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    encoded = iterator->index;
    iterator->index++;
    *value = DCP_ZigZagDecode64(encoded);
    return DCP_OK;
}
