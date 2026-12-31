#include "dcp/cont/iarray.h"

#include "vopsi.h"

#include <string.h>

typedef struct dcpIndexedEntry
{
    dcpU32 index;
    dcpU8 *value;
} dcpIndexedEntry;

struct DCP_IndexedArray
{
    const DCP_Allocator *allocator;
    DCP_ValueOps ops;
    dcpSize slotSize;
    dcpIndexedEntry *entries;
    dcpSize count;
    dcpSize capacity;
};

static dcpSize dcpIndexedFind(const DCP_IndexedArray *array, dcpU32 index, dcpBool *found)
{
    dcpSize low;
    dcpSize high;
    dcpSize mid;

    low = 0;
    high = array->count;
    while (low < high)
    {
        mid = low + (high - low) / 2;
        if (array->entries[mid].index < index)
        {
            low = mid + 1;
        }
        else
        {
            high = mid;
        }
    }
    *found = (low < array->count && array->entries[low].index == index) ? DCP_TRUE : DCP_FALSE;
    return low;
}

static DCP_Status dcpIndexedReserve(DCP_IndexedArray *array, dcpSize required)
{
    dcpSize newCapacity;
    dcpU8 *nextBytes;
    dcpIndexedEntry *next;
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
    status = dcpAllocateSlots(array->allocator, sizeof(dcpIndexedEntry), newCapacity, &nextBytes);
    if (status != DCP_OK)
    {
        return status;
    }
    next = (dcpIndexedEntry *)nextBytes;
    if (array->count != 0)
    {
        memcpy(next, array->entries, array->count * sizeof(dcpIndexedEntry));
    }
    if (array->entries != DCP_NULL)
    {
        DCP_AllocatorDeallocate(array->allocator, array->entries);
    }
    array->entries = next;
    array->capacity = newCapacity;
    return DCP_OK;
}

DCP_Status DCP_IndexedArrayCreate(DCP_IndexedArray **out, const DCP_ValueOps *ops,
                                  const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_IndexedArray *array;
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
    array = (DCP_IndexedArray *)DCP_AllocatorAllocate(selected, sizeof(DCP_IndexedArray));
    if (array == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    array->allocator = selected;
    array->ops = *ops;
    array->slotSize = dcpValueSlotSize(ops);
    array->entries = DCP_NULL;
    array->count = 0;
    array->capacity = 0;
    *out = array;
    return DCP_OK;
}

void DCP_IndexedArrayDestroy(DCP_IndexedArray *array)
{
    dcpSize index;

    if (array == DCP_NULL)
    {
        return;
    }
    for (index = 0; index < array->count; index++)
    {
        if (array->entries[index].value != DCP_NULL)
        {
            DCP_AllocatorDeallocate(array->allocator, array->entries[index].value);
        }
    }
    if (array->entries != DCP_NULL)
    {
        DCP_AllocatorDeallocate(array->allocator, array->entries);
    }
    DCP_AllocatorDeallocate(array->allocator, array);
}

DCP_Status DCP_IndexedArrayPut(DCP_IndexedArray *array, dcpU32 index, const void *value)
{
    dcpBool found;
    dcpSize position;
    dcpU8 *slot;
    dcpU8 *previous;
    dcpSize shift;
    DCP_Status status;

    if (array == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (index > (dcpU32)0x7FFFFFFFU)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    position = dcpIndexedFind(array, index, &found);
    status = dcpAllocateSlots(array->allocator, array->slotSize, 1, &slot);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpValueCopy(&array->ops, slot, value);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(array->allocator, slot);
        return status;
    }
    if (found)
    {
        previous = array->entries[position].value;
        array->entries[position].value = slot;
        DCP_AllocatorDeallocate(array->allocator, previous);
        return DCP_OK;
    }
    if (array->count == ((dcpSize)-1))
    {
        DCP_AllocatorDeallocate(array->allocator, slot);
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpIndexedReserve(array, array->count + 1);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(array->allocator, slot);
        return status;
    }
    shift = array->count;
    while (shift > position)
    {
        array->entries[shift] = array->entries[shift - 1];
        shift--;
    }
    array->entries[position].index = index;
    array->entries[position].value = slot;
    array->count++;
    return DCP_OK;
}

DCP_Status DCP_IndexedArrayGet(const DCP_IndexedArray *array, dcpU32 index, void *value,
                               dcpBool *found)
{
    dcpBool present;
    dcpSize position;
    DCP_Status status;

    if (array == DCP_NULL || value == DCP_NULL || found == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *found = DCP_FALSE;
    position = dcpIndexedFind(array, index, &present);
    if (!present)
    {
        return DCP_OK;
    }
    status = dcpValueCopy(&array->ops, value, array->entries[position].value);
    if (status != DCP_OK)
    {
        return status;
    }
    *found = DCP_TRUE;
    return DCP_OK;
}

DCP_Status DCP_IndexedArrayRemove(DCP_IndexedArray *array, dcpU32 index, dcpBool *removed)
{
    dcpBool present;
    dcpSize position;
    dcpSize shift;

    if (array == DCP_NULL || removed == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *removed = DCP_FALSE;
    position = dcpIndexedFind(array, index, &present);
    if (!present)
    {
        return DCP_OK;
    }
    if (array->entries[position].value != DCP_NULL)
    {
        DCP_AllocatorDeallocate(array->allocator, array->entries[position].value);
    }
    shift = position;
    while (shift + 1 < array->count)
    {
        array->entries[shift] = array->entries[shift + 1];
        shift++;
    }
    array->count--;
    *removed = DCP_TRUE;
    return DCP_OK;
}

DCP_Status DCP_IndexedArrayContainsIndex(const DCP_IndexedArray *array, dcpU32 index,
                                         dcpBool *contains)
{
    dcpBool present;

    if (array == DCP_NULL || contains == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpIndexedFind(array, index, &present);
    *contains = present;
    return DCP_OK;
}

DCP_Status DCP_IndexedArraySize(const DCP_IndexedArray *array, dcpSize *size)
{
    if (array == DCP_NULL || size == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *size = array->count;
    return DCP_OK;
}

DCP_Status DCP_IndexedArrayEntryAt(const DCP_IndexedArray *array, dcpSize ordinal, dcpU32 *index,
                                   void *value, dcpBool *found)
{
    DCP_Status status;

    if (array == DCP_NULL || index == DCP_NULL || value == DCP_NULL || found == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *found = DCP_FALSE;
    if (ordinal >= array->count)
    {
        return DCP_OK;
    }
    status = dcpValueCopy(&array->ops, value, array->entries[ordinal].value);
    if (status != DCP_OK)
    {
        return status;
    }
    *index = array->entries[ordinal].index;
    *found = DCP_TRUE;
    return DCP_OK;
}

DCP_Status DCP_IndexedArrayRead(DCP_IndexedArray **out, const DCP_ValueOps *ops,
                                const DCP_Allocator *allocator, DCP_BitInput *input)
{
    dcpU64 rawCount;
    dcpU64 rawIndex;
    DCP_IndexedArray *array;
    dcpSize iteration;
    dcpU8 *slot;
    dcpBool present;
    dcpSize position;
    dcpU8 *previous;
    dcpSize shift;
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
    status = DCP_IndexedArrayCreate(&array, ops, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    for (iteration = 0; iteration < (dcpSize)rawCount; iteration++)
    {
        status = DCP_BitInputReadBits64(input, 32, &rawIndex);
        if (status != DCP_OK)
        {
            DCP_IndexedArrayDestroy(array);
            return status;
        }
        if (rawIndex > (dcpU64)0x7FFFFFFFU)
        {
            DCP_IndexedArrayDestroy(array);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        status = dcpAllocateSlots(array->allocator, array->slotSize, 1, &slot);
        if (status != DCP_OK)
        {
            DCP_IndexedArrayDestroy(array);
            return status;
        }
        status = array->ops.read(array->ops.userData, input, slot);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(array->allocator, slot);
            DCP_IndexedArrayDestroy(array);
            return status;
        }
        position = dcpIndexedFind(array, (dcpU32)rawIndex, &present);
        if (present)
        {
            previous = array->entries[position].value;
            array->entries[position].value = slot;
            DCP_AllocatorDeallocate(array->allocator, previous);
        }
        else
        {
            if (array->count == ((dcpSize)-1))
            {
                DCP_AllocatorDeallocate(array->allocator, slot);
                DCP_IndexedArrayDestroy(array);
                return DCP_ERROR_OVERFLOW;
            }
            status = dcpIndexedReserve(array, array->count + 1);
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(array->allocator, slot);
                DCP_IndexedArrayDestroy(array);
                return status;
            }
            shift = array->count;
            while (shift > position)
            {
                array->entries[shift] = array->entries[shift - 1];
                shift--;
            }
            array->entries[position].index = (dcpU32)rawIndex;
            array->entries[position].value = slot;
            array->count++;
        }
    }
    *out = array;
    return DCP_OK;
}

DCP_Status DCP_IndexedArrayWrite(const DCP_IndexedArray *array, DCP_BitOutput *output)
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
        status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)array->entries[index].index);
        if (status != DCP_OK)
        {
            return status;
        }
        status = array->ops.write(array->ops.userData, output, array->entries[index].value);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
