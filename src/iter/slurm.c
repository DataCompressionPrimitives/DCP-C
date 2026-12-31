#include "dcp/iter/slurm.h"

struct DCP_SlurmIterator
{
    const DCP_Allocator *allocator;
    dcpI32 size;
    dcpI32 stride;
    dcpI32 count;
    dcpI32 current;
};

static DCP_Status dcpSlurmSelectAllocator(const DCP_Allocator *requested,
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

static dcpI64 dcpSlurmGcd(dcpI32 first, dcpI32 second)
{
    dcpI64 a;
    dcpI64 b;
    dcpI64 remainder;

    a = (dcpI64)first;
    b = (dcpI64)second;
    if (a < 0)
    {
        a = -a;
    }
    if (b < 0)
    {
        b = -b;
    }
    while (b != 0)
    {
        remainder = a % b;
        a = b;
        b = remainder;
    }
    return a;
}

static dcpI32 dcpSlurmDefaultStride(dcpI32 size)
{
    dcpI64 candidate;

    if (size <= 1)
    {
        return 1;
    }
    candidate = (dcpI64)(size / 2);
    if (candidate < 1)
    {
        candidate = 1;
    }
    while (dcpSlurmGcd(size, (dcpI32)candidate) != 1)
    {
        candidate++;
    }
    return (dcpI32)candidate;
}

DCP_Status DCP_SlurmIteratorCreate(DCP_SlurmIterator **out, dcpI32 size,
                                   const DCP_Allocator *allocator)
{
    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (size < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_SlurmIteratorCreateWithStride(out, size, dcpSlurmDefaultStride(size), allocator);
}

DCP_Status DCP_SlurmIteratorCreateWithStride(DCP_SlurmIterator **out, dcpI32 size, dcpI32 stride,
                                             const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_SlurmIterator *iterator;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (size < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (size > 0 && (stride < 1 || dcpSlurmGcd(size, stride) != 1))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpSlurmSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    iterator = (DCP_SlurmIterator *)DCP_AllocatorAllocate(selected, sizeof(DCP_SlurmIterator));
    if (iterator == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    iterator->allocator = selected;
    iterator->size = size;
    iterator->stride = stride;
    iterator->count = 0;
    iterator->current = 0;
    *out = iterator;
    return DCP_OK;
}

void DCP_SlurmIteratorDestroy(DCP_SlurmIterator *iterator)
{
    if (iterator == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(iterator->allocator, iterator);
}

DCP_Status DCP_SlurmIteratorHasNext(const DCP_SlurmIterator *iterator, dcpBool *hasNext)
{
    if (iterator == DCP_NULL || hasNext == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *hasNext = iterator->count < iterator->size ? DCP_TRUE : DCP_FALSE;
    return DCP_OK;
}

DCP_Status DCP_SlurmIteratorNext(DCP_SlurmIterator *iterator, dcpI32 *value)
{
    dcpI64 next;

    if (iterator == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (iterator->count >= iterator->size)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *value = iterator->current;
    next = (dcpI64)iterator->current + (dcpI64)iterator->stride;
    next = next % (dcpI64)iterator->size;
    if (next < 0)
    {
        next += (dcpI64)iterator->size;
    }
    iterator->current = (dcpI32)next;
    iterator->count++;
    return DCP_OK;
}
