#include "vopsi.h"

#include <string.h>

DCP_Status dcpValueOpsValidate(const DCP_ValueOps *ops)
{
    if (ops == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (ops->read == DCP_NULL || ops->write == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (ops->valueSize == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (ops->valueSize > ((dcpSize)-1) - 7)
    {
        return DCP_ERROR_OVERFLOW;
    }
    return DCP_OK;
}

dcpSize dcpValueSlotSize(const DCP_ValueOps *ops)
{
    return ((ops->valueSize + 7) / 8) * 8;
}

DCP_Status dcpSelectAllocator(const DCP_Allocator *requested, const DCP_Allocator **selected)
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

DCP_Status dcpAllocateSlots(const DCP_Allocator *allocator, dcpSize slotSize, dcpSize count,
                            dcpU8 **out)
{
    dcpSize total;
    void *memory;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (count == 0)
    {
        return DCP_OK;
    }
    if (allocator == DCP_NULL || slotSize == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > ((dcpSize)-1) / slotSize)
    {
        return DCP_ERROR_OVERFLOW;
    }
    total = count * slotSize;
    memory = DCP_AllocatorAllocate(allocator, total);
    if (memory == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    *out = (dcpU8 *)memory;
    return DCP_OK;
}

DCP_Status dcpValueCopy(const DCP_ValueOps *ops, void *destination, const void *source)
{
    if (ops == DCP_NULL || destination == DCP_NULL || source == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (ops->copy != DCP_NULL)
    {
        return ops->copy(ops->userData, destination, source);
    }
    memcpy(destination, source, ops->valueSize);
    return DCP_OK;
}

dcpBool dcpValueEquals(const DCP_ValueOps *ops, const void *left, const void *right)
{
    if (ops == DCP_NULL || left == DCP_NULL || right == DCP_NULL)
    {
        return DCP_FALSE;
    }
    if (ops->equals != DCP_NULL)
    {
        return ops->equals(ops->userData, left, right);
    }
    return memcmp(left, right, ops->valueSize) == 0 ? DCP_TRUE : DCP_FALSE;
}
