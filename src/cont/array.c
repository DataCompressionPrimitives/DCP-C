#include "dcp/cont/array.h"

#include "vopsi.h"

#include <string.h>

struct DCP_Array
{
    const DCP_Allocator *allocator;
    DCP_ValueOps ops;
    dcpSize slotSize;
    dcpU8 *values;
    dcpSize count;
    dcpSize capacity;
};

static DCP_Status dcpArrayReserve(DCP_Array *array, dcpSize required)
{
    dcpSize newCapacity;
    dcpU8 *next;
    dcpSize index;
    DCP_Status status;

    if (required <= array->capacity)
    {
        return DCP_OK;
    }
    newCapacity = array->capacity == 0 ? (dcpSize)4 : array->capacity;
    while (newCapacity < required)
    {
        if (newCapacity > ((dcpSize)-1) / 2)
        {
            newCapacity = required;
            break;
        }
        newCapacity *= 2;
    }
    status = dcpAllocateSlots(array->allocator, array->slotSize, newCapacity, &next);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < array->count; index++)
    {
        memcpy(next + index * array->slotSize, array->values + index * array->slotSize,
               array->ops.valueSize);
    }
    if (array->values != DCP_NULL)
    {
        DCP_AllocatorDeallocate(array->allocator, array->values);
    }
    array->values = next;
    array->capacity = newCapacity;
    return DCP_OK;
}

DCP_Status DCP_ArrayCreate(DCP_Array **out, const DCP_ValueOps *ops, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_Array *array;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = dcpValueOpsValidate(ops);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    array = (DCP_Array *)DCP_AllocatorAllocate(selected, sizeof(DCP_Array));
    if (array == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    array->allocator = selected;
    array->ops = *ops;
    array->slotSize = dcpValueSlotSize(ops);
    array->values = DCP_NULL;
    array->count = 0;
    array->capacity = 0;
    *out = array;
    return DCP_OK;
}

void DCP_ArrayDestroy(DCP_Array *array)
{
    if (array == DCP_NULL)
    {
        return;
    }
    if (array->values != DCP_NULL)
    {
        DCP_AllocatorDeallocate(array->allocator, array->values);
    }
    DCP_AllocatorDeallocate(array->allocator, array);
}

DCP_Status DCP_ArraySize(const DCP_Array *array, dcpSize *size)
{
    if (array == DCP_NULL || size == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *size = array->count;
    return DCP_OK;
}

DCP_Status DCP_ArrayGet(const DCP_Array *array, dcpSize index, void *value)
{
    if (array == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (index >= array->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpValueCopy(&array->ops, value, array->values + index * array->slotSize);
}

DCP_Status DCP_ArrayAdd(DCP_Array *array, const void *value)
{
    DCP_Status status;

    if (array == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (array->count == ((dcpSize)-1))
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpArrayReserve(array, array->count + 1);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpValueCopy(&array->ops, array->values + array->count * array->slotSize, value);
    if (status != DCP_OK)
    {
        return status;
    }
    array->count++;
    return DCP_OK;
}

DCP_Status DCP_ArrayRead(DCP_Array **out, const DCP_ValueOps *ops, const DCP_Allocator *allocator,
                         DCP_BitInput *input)
{
    dcpU64 rawCount;
    DCP_Array *array;
    dcpSize index;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpValueOpsValidate(ops);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits64(input, 32, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount > (dcpU64)0x7FFFFFFFU)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_ArrayCreate(&array, ops, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpArrayReserve(array, (dcpSize)rawCount);
    if (status != DCP_OK)
    {
        DCP_ArrayDestroy(array);
        return status;
    }
    for (index = 0; index < (dcpSize)rawCount; index++)
    {
        status =
            array->ops.read(array->ops.userData, input, array->values + index * array->slotSize);
        if (status != DCP_OK)
        {
            DCP_ArrayDestroy(array);
            return status;
        }
        array->count = index + 1;
    }
    *out = array;
    return DCP_OK;
}

DCP_Status DCP_ArrayWrite(const DCP_Array *array, DCP_BitOutput *output)
{
    dcpSize index;
    DCP_Status status;

    if (array == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((((dcpU64)array->count) >> 32) != 0)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)array->count);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < array->count; index++)
    {
        status =
            array->ops.write(array->ops.userData, output, array->values + index * array->slotSize);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
