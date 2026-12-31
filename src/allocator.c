#include "dcp/dcp_allocator.h"

#include <stdlib.h>

static void *dcpDefaultAllocate(void *userData, dcpSize size)
{
    (void)userData;
    if (size == 0)
    {
        return DCP_NULL;
    }
    return malloc(size);
}

static void dcpDefaultDeallocate(void *userData, void *memory)
{
    (void)userData;
    free(memory);
}

static const DCP_Allocator dcpDefaultAllocator = {dcpDefaultAllocate, dcpDefaultDeallocate,
                                                  DCP_NULL};

const DCP_Allocator *DCP_DefaultAllocator(void)
{
    return &dcpDefaultAllocator;
}

void *DCP_AllocatorAllocate(const DCP_Allocator *allocator, dcpSize size)
{
    if (allocator == DCP_NULL || allocator->allocate == DCP_NULL || size == 0)
    {
        return DCP_NULL;
    }
    return allocator->allocate(allocator->userData, size);
}

void DCP_AllocatorDeallocate(const DCP_Allocator *allocator, void *memory)
{
    if (memory == DCP_NULL)
    {
        return;
    }
    if (allocator == DCP_NULL || allocator->deallocate == DCP_NULL)
    {
        return;
    }
    allocator->deallocate(allocator->userData, memory);
}
