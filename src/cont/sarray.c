#include "dcp/cont/sarray.h"

#include "vopsi.h"

#include <string.h>

typedef struct dcpSparseEntry
{
    dcpU32 index;
    dcpU8 *value;
} dcpSparseEntry;

struct DCP_SparseArray
{
    const DCP_Allocator *allocator;
    DCP_ValueOps ops;
    dcpSize slotSize;
    dcpU32 length;
    dcpU8 *defaultValue;
    dcpSparseEntry *entries;
    dcpSize count;
    dcpSize capacity;
};

static dcpSize dcpSparseFind(const DCP_SparseArray *array, dcpU32 index, dcpBool *found)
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

static DCP_Status dcpSparseReserve(DCP_SparseArray *array, dcpSize required)
{
    dcpSize newCapacity;
    dcpU8 *nextBytes;
    dcpSparseEntry *next;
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
    status = dcpAllocateSlots(array->allocator, sizeof(dcpSparseEntry), newCapacity, &nextBytes);
    if (status != DCP_OK)
    {
        return status;
    }
    next = (dcpSparseEntry *)nextBytes;
    if (array->count != 0)
    {
        memcpy(next, array->entries, array->count * sizeof(dcpSparseEntry));
    }
    if (array->entries != DCP_NULL)
    {
        DCP_AllocatorDeallocate(array->allocator, array->entries);
    }
    array->entries = next;
    array->capacity = newCapacity;
    return DCP_OK;
}

DCP_Status DCP_SparseArrayCreate(DCP_SparseArray **out, const DCP_ValueOps *ops,
                                 const DCP_Allocator *allocator, dcpU32 length,
                                 const void *defaultValue)
{
    const DCP_Allocator *selected;
    DCP_SparseArray *array;
    dcpU8 *slot;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (defaultValue == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length > (dcpU32)0x7FFFFFFFU)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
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
    array = (DCP_SparseArray *)DCP_AllocatorAllocate(selected, sizeof(DCP_SparseArray));
    if (array == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    array->allocator = selected;
    array->ops = *ops;
    array->slotSize = dcpValueSlotSize(ops);
    array->length = length;
    array->defaultValue = DCP_NULL;
    array->entries = DCP_NULL;
    array->count = 0;
    array->capacity = 0;
    status = dcpAllocateSlots(selected, array->slotSize, 1, &slot);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, array);
        return status;
    }
    status = dcpValueCopy(&array->ops, slot, defaultValue);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, slot);
        DCP_AllocatorDeallocate(selected, array);
        return status;
    }
    array->defaultValue = slot;
    *out = array;
    return DCP_OK;
}

void DCP_SparseArrayDestroy(DCP_SparseArray *array)
{
    dcpSize index;

    if (array == DCP_NULL)
    {
        return;
    }
    if (array->defaultValue != DCP_NULL)
    {
        DCP_AllocatorDeallocate(array->allocator, array->defaultValue);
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

DCP_Status DCP_SparseArrayLength(const DCP_SparseArray *array, dcpU32 *length)
{
    if (array == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *length = array->length;
    return DCP_OK;
}

DCP_Status DCP_SparseArrayGet(const DCP_SparseArray *array, dcpU32 index, void *value)
{
    dcpBool found;
    dcpSize position;
    const dcpU8 *source;

    if (array == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (index >= array->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    position = dcpSparseFind(array, index, &found);
    if (found)
    {
        source = array->entries[position].value;
    }
    else
    {
        source = array->defaultValue;
    }
    return dcpValueCopy(&array->ops, value, source);
}

DCP_Status DCP_SparseArraySet(DCP_SparseArray *array, dcpU32 index, const void *value)
{
    dcpBool found;
    dcpBool isDefault;
    dcpSize position;
    dcpU8 *slot;
    dcpU8 *previous;
    dcpSize shift;
    DCP_Status status;

    if (array == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (index >= array->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    position = dcpSparseFind(array, index, &found);
    isDefault = dcpValueEquals(&array->ops, value, array->defaultValue);
    if (isDefault)
    {
        if (!found)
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
        return DCP_OK;
    }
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
    status = dcpSparseReserve(array, array->count + 1);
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

DCP_Status DCP_SparseArraySparseSize(const DCP_SparseArray *array, dcpSize *size)
{
    if (array == DCP_NULL || size == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *size = array->count;
    return DCP_OK;
}

DCP_Status DCP_SparseArrayEntryAt(const DCP_SparseArray *array, dcpSize ordinal, dcpU32 *index,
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

DCP_Status DCP_SparseArrayRead(DCP_SparseArray **out, const DCP_ValueOps *ops,
                               const DCP_Allocator *allocator, DCP_BitInput *input)
{
    dcpU64 rawLength;
    dcpU64 rawCount;
    dcpU64 rawIndex;
    const DCP_Allocator *selected;
    DCP_SparseArray *array;
    dcpU8 *slot;
    dcpSize iteration;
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
    status = dcpSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits64(input, 32, &rawLength);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawLength > (dcpU64)0x7FFFFFFFU)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    array = (DCP_SparseArray *)DCP_AllocatorAllocate(selected, sizeof(DCP_SparseArray));
    if (array == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    array->allocator = selected;
    array->ops = *ops;
    array->slotSize = dcpValueSlotSize(ops);
    array->length = (dcpU32)rawLength;
    array->defaultValue = DCP_NULL;
    array->entries = DCP_NULL;
    array->count = 0;
    array->capacity = 0;
    status = dcpAllocateSlots(selected, array->slotSize, 1, &slot);
    if (status != DCP_OK)
    {
        DCP_SparseArrayDestroy(array);
        return status;
    }
    status = array->ops.read(array->ops.userData, input, slot);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, slot);
        DCP_SparseArrayDestroy(array);
        return status;
    }
    array->defaultValue = slot;
    status = DCP_BitInputReadBits64(input, 32, &rawCount);
    if (status != DCP_OK)
    {
        DCP_SparseArrayDestroy(array);
        return status;
    }
    if (rawCount > (dcpU64)0x7FFFFFFFU)
    {
        DCP_SparseArrayDestroy(array);
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (iteration = 0; iteration < (dcpSize)rawCount; iteration++)
    {
        status = DCP_BitInputReadBits64(input, 32, &rawIndex);
        if (status != DCP_OK)
        {
            DCP_SparseArrayDestroy(array);
            return status;
        }
        if (rawIndex >= (dcpU64)array->length)
        {
            DCP_SparseArrayDestroy(array);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        status = dcpAllocateSlots(array->allocator, array->slotSize, 1, &slot);
        if (status != DCP_OK)
        {
            DCP_SparseArrayDestroy(array);
            return status;
        }
        status = array->ops.read(array->ops.userData, input, slot);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(array->allocator, slot);
            DCP_SparseArrayDestroy(array);
            return status;
        }
        position = dcpSparseFind(array, (dcpU32)rawIndex, &present);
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
                DCP_SparseArrayDestroy(array);
                return DCP_ERROR_OVERFLOW;
            }
            status = dcpSparseReserve(array, array->count + 1);
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(array->allocator, slot);
                DCP_SparseArrayDestroy(array);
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

DCP_Status DCP_SparseArrayWrite(const DCP_SparseArray *array, DCP_BitOutput *output)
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
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)array->length);
    if (status != DCP_OK)
    {
        return status;
    }
    status = array->ops.write(array->ops.userData, output, array->defaultValue);
    if (status != DCP_OK)
    {
        return status;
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
