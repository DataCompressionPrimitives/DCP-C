#include "dcp/spec/rollhash.h"

#include <limits.h>

struct DCP_RollingHash
{
    const DCP_Allocator *allocator;
    dcpSize windowSize;
    dcpU64 base;
    dcpU64 basePower;
    dcpU64 hash;
};

static DCP_Status dcpRollingSelectAllocator(const DCP_Allocator *requested,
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

DCP_Status DCP_RollingHashCreate(DCP_RollingHash **out, dcpSize windowSize, dcpI64 base,
                                 const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_RollingHash *result;
    dcpSize index;
    dcpU64 power;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (windowSize < 1 || base <= 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (windowSize > (dcpSize)0x7FFFFFFF)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpRollingSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    result = (DCP_RollingHash *)DCP_AllocatorAllocate(selected, sizeof(DCP_RollingHash));
    if (result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    power = 1;
    for (index = 0; index + 1 < windowSize; index++)
    {
        power *= (dcpU64)base;
    }
    result->allocator = selected;
    result->windowSize = windowSize;
    result->base = (dcpU64)base;
    result->basePower = power;
    result->hash = 0;
    *out = result;
    return DCP_OK;
}

void DCP_RollingHashDestroy(DCP_RollingHash *hash)
{
    if (hash == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(hash->allocator, hash);
}

DCP_Status DCP_RollingHashWindowSize(const DCP_RollingHash *hash, dcpSize *windowSize)
{
    if (hash == DCP_NULL || windowSize == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *windowSize = hash->windowSize;
    return DCP_OK;
}

DCP_Status DCP_RollingHashValue(const DCP_RollingHash *hash, dcpI64 *value)
{
    if (hash == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *value = (dcpI64)hash->hash;
    return DCP_OK;
}

void DCP_RollingHashReset(DCP_RollingHash *hash)
{
    if (hash == DCP_NULL)
    {
        return;
    }
    hash->hash = 0;
}

DCP_Status DCP_RollingHashAppend(DCP_RollingHash *hash, dcpU8 value, dcpI64 *result)
{
    if (hash == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    hash->hash = hash->hash * hash->base + (dcpU64)value;
    if (result != DCP_NULL)
    {
        *result = (dcpI64)hash->hash;
    }
    return DCP_OK;
}

DCP_Status DCP_RollingHashSlide(DCP_RollingHash *hash, dcpU8 outgoing, dcpU8 incoming,
                                dcpI64 *result)
{
    if (hash == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    hash->hash = (hash->hash - (dcpU64)outgoing * hash->basePower) * hash->base + (dcpU64)incoming;
    if (result != DCP_NULL)
    {
        *result = (dcpI64)hash->hash;
    }
    return DCP_OK;
}
