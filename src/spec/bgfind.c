#include "dcp/spec/bgfind.h"

static DCP_Status dcpBackgroundSelectAllocator(const DCP_Allocator *requested,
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

DCP_Status DCP_BackgroundValueFinderFind(const dcpU8 *data, dcpSize length, dcpU8 *background)
{
    dcpSize counts[256];
    dcpSize index;
    dcpSize symbol;
    dcpSize bestValue;

    if (background == DCP_NULL || data == DCP_NULL || length == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < 256; index++)
    {
        counts[index] = 0;
    }
    for (index = 0; index < length; index++)
    {
        counts[data[index]]++;
    }
    bestValue = 0;
    for (symbol = 1; symbol < 256; symbol++)
    {
        if (counts[symbol] > counts[bestValue])
        {
            bestValue = symbol;
        }
    }
    *background = (dcpU8)bestValue;
    return DCP_OK;
}

DCP_Status DCP_BackgroundValueFinderCount(const dcpU8 *data, dcpSize length, dcpU8 background,
                                          dcpSize *count)
{
    dcpSize index;
    dcpSize total;

    if (data == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    total = 0;
    for (index = 0; index < length; index++)
    {
        if (data[index] == background)
        {
            total++;
        }
    }
    *count = total;
    return DCP_OK;
}

DCP_Status DCP_BackgroundValueFinderForeground(const dcpU8 *data, dcpSize length, dcpU8 background,
                                               const DCP_Allocator *allocator, dcpSize **indices,
                                               dcpSize *indexCount)
{
    const DCP_Allocator *selected;
    dcpSize foregroundCount;
    dcpSize index;
    dcpSize write;
    dcpSize *result;
    DCP_Status status;

    if (data == DCP_NULL || indices == DCP_NULL || indexCount == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *indices = DCP_NULL;
    *indexCount = 0;
    foregroundCount = 0;
    for (index = 0; index < length; index++)
    {
        if (data[index] != background)
        {
            foregroundCount++;
        }
    }
    if (foregroundCount == 0)
    {
        return DCP_OK;
    }
    status = dcpBackgroundSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    if (foregroundCount > ((dcpSize)-1) / sizeof(dcpSize))
    {
        return DCP_ERROR_OVERFLOW;
    }
    result = (dcpSize *)DCP_AllocatorAllocate(selected, foregroundCount * sizeof(dcpSize));
    if (result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    write = 0;
    for (index = 0; index < length; index++)
    {
        if (data[index] != background)
        {
            result[write] = index;
            write++;
        }
    }
    *indices = result;
    *indexCount = foregroundCount;
    return DCP_OK;
}
