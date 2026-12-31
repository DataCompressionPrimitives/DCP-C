#include "dcp/obj/map.h"

#include "../cont/vopsi.h"
#include "dcp/prim/unsigned.h"

#include <string.h>

struct DCP_MapSerDe
{
    const DCP_Allocator *allocator;
    DCP_ValueOps keyOps;
    DCP_ValueOps valueOps;
    dcpSize keySlotSize;
    dcpSize valueSlotSize;
    dcpU8 *keys;
    dcpU8 *values;
    dcpSize count;
    dcpSize capacity;
};

static dcpSize dcpMapFind(const DCP_MapSerDe *map, const void *key, dcpBool *found)
{
    dcpSize index;
    const dcpU8 *slot;

    for (index = 0; index < map->count; index++)
    {
        slot = map->keys + index * map->keySlotSize;
        if (dcpValueEquals(&map->keyOps, key, slot) != 0)
        {
            *found = DCP_TRUE;
            return index;
        }
    }
    *found = DCP_FALSE;
    return 0;
}

static DCP_Status dcpMapReserve(DCP_MapSerDe *map, dcpSize required)
{
    dcpSize newCapacity;
    dcpU8 *keys;
    dcpU8 *values;
    dcpSize index;
    DCP_Status status;

    if (required <= map->capacity)
    {
        return DCP_OK;
    }
    newCapacity = map->capacity == 0 ? (dcpSize)4 : map->capacity;
    while (newCapacity < required)
    {
        if (newCapacity > ((dcpSize)-1) / 2)
        {
            newCapacity = required;
            break;
        }
        newCapacity *= 2;
    }
    keys = DCP_NULL;
    values = DCP_NULL;
    status = dcpAllocateSlots(map->allocator, map->keySlotSize, newCapacity, &keys);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpAllocateSlots(map->allocator, map->valueSlotSize, newCapacity, &values);
    if (status != DCP_OK)
    {
        if (keys != DCP_NULL)
        {
            DCP_AllocatorDeallocate(map->allocator, keys);
        }
        return status;
    }
    for (index = 0; index < map->count; index++)
    {
        memcpy(keys + index * map->keySlotSize, map->keys + index * map->keySlotSize,
               map->keySlotSize);
        memcpy(values + index * map->valueSlotSize, map->values + index * map->valueSlotSize,
               map->valueSlotSize);
    }
    if (map->keys != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, map->keys);
    }
    if (map->values != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, map->values);
    }
    map->keys = keys;
    map->values = values;
    map->capacity = newCapacity;
    return DCP_OK;
}

DCP_Status DCP_MapSerDeCreate(DCP_MapSerDe **out, const DCP_ValueOps *keyOps,
                              const DCP_ValueOps *valueOps, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_MapSerDe *map;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = dcpValueOpsValidate(keyOps);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpValueOpsValidate(valueOps);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    map = (DCP_MapSerDe *)DCP_AllocatorAllocate(selected, sizeof(DCP_MapSerDe));
    if (map == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    map->allocator = selected;
    map->keyOps = *keyOps;
    map->valueOps = *valueOps;
    map->keySlotSize = dcpValueSlotSize(keyOps);
    map->valueSlotSize = dcpValueSlotSize(valueOps);
    map->keys = DCP_NULL;
    map->values = DCP_NULL;
    map->count = 0;
    map->capacity = 0;
    *out = map;
    return DCP_OK;
}

void DCP_MapSerDeDestroy(DCP_MapSerDe *map)
{
    if (map == DCP_NULL)
    {
        return;
    }
    if (map->keys != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, map->keys);
    }
    if (map->values != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, map->values);
    }
    DCP_AllocatorDeallocate(map->allocator, map);
}

DCP_Status DCP_MapSerDePut(DCP_MapSerDe *map, const void *key, const void *value,
                           void *previousValue, dcpBool *replaced)
{
    dcpBool found;
    dcpSize index;
    dcpU8 *keySlot;
    dcpU8 *valueSlot;
    DCP_Status status;

    if (map == DCP_NULL || key == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    index = dcpMapFind(map, key, &found);
    if (found != 0)
    {
        valueSlot = map->values + index * map->valueSlotSize;
        if (previousValue != DCP_NULL)
        {
            status = dcpValueCopy(&map->valueOps, previousValue, valueSlot);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        status = dcpValueCopy(&map->valueOps, valueSlot, value);
        if (status != DCP_OK)
        {
            return status;
        }
        if (replaced != DCP_NULL)
        {
            *replaced = DCP_TRUE;
        }
        return DCP_OK;
    }
    if (map->count == (dcpSize)-1)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpMapReserve(map, map->count + 1);
    if (status != DCP_OK)
    {
        return status;
    }
    keySlot = map->keys + map->count * map->keySlotSize;
    valueSlot = map->values + map->count * map->valueSlotSize;
    status = dcpValueCopy(&map->keyOps, keySlot, key);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpValueCopy(&map->valueOps, valueSlot, value);
    if (status != DCP_OK)
    {
        return status;
    }
    map->count++;
    if (replaced != DCP_NULL)
    {
        *replaced = DCP_FALSE;
    }
    return DCP_OK;
}

DCP_Status DCP_MapSerDeGet(const DCP_MapSerDe *map, const void *key, void *value, dcpBool *found)
{
    dcpBool present;
    dcpSize index;

    if (map == DCP_NULL || value == DCP_NULL || found == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (key == DCP_NULL)
    {
        *found = DCP_FALSE;
        return DCP_OK;
    }
    index = dcpMapFind(map, key, &present);
    if (present != 0)
    {
        if (dcpValueCopy(&map->valueOps, value, map->values + index * map->valueSlotSize) != DCP_OK)
        {
            return DCP_ERROR_INTERNAL;
        }
        *found = DCP_TRUE;
    }
    else
    {
        *found = DCP_FALSE;
    }
    return DCP_OK;
}

DCP_Status DCP_MapSerDeSize(const DCP_MapSerDe *map, dcpSize *size)
{
    if (map == DCP_NULL || size == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *size = map->count;
    return DCP_OK;
}

DCP_Status DCP_MapSerDeEntryAt(const DCP_MapSerDe *map, dcpSize ordinal, void *key, void *value)
{
    DCP_Status status;

    if (map == DCP_NULL || key == DCP_NULL || value == DCP_NULL || ordinal >= map->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpValueCopy(&map->keyOps, key, map->keys + ordinal * map->keySlotSize);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpValueCopy(&map->valueOps, value, map->values + ordinal * map->valueSlotSize);
}

DCP_Status DCP_MapSerDeRead(DCP_MapSerDe **out, const DCP_ValueOps *keyOps,
                            const DCP_ValueOps *valueOps, const DCP_Allocator *allocator,
                            DCP_BitInput *input)
{
    dcpU64 countValue;
    dcpSize count;
    dcpSize index;
    dcpU8 *keyBuffer;
    dcpU8 *valueBuffer;
    DCP_MapSerDe *map;
    DCP_Status status;

    if (out == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = DCP_UnsignedIntegerRead(input, 32, &countValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (countValue > (dcpU64)0x7FFFFFFF)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    count = (dcpSize)countValue;
    status = DCP_MapSerDeCreate(&map, keyOps, valueOps, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    keyBuffer = DCP_NULL;
    valueBuffer = DCP_NULL;
    if (count != 0)
    {
        keyBuffer = (dcpU8 *)DCP_AllocatorAllocate(map->allocator, map->keySlotSize);
        if (keyBuffer == DCP_NULL)
        {
            DCP_MapSerDeDestroy(map);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        valueBuffer = (dcpU8 *)DCP_AllocatorAllocate(map->allocator, map->valueSlotSize);
        if (valueBuffer == DCP_NULL)
        {
            DCP_AllocatorDeallocate(map->allocator, keyBuffer);
            DCP_MapSerDeDestroy(map);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    for (index = 0; index < count; index++)
    {
        status = map->keyOps.read(map->keyOps.userData, input, keyBuffer);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(map->allocator, keyBuffer);
            DCP_AllocatorDeallocate(map->allocator, valueBuffer);
            DCP_MapSerDeDestroy(map);
            return status;
        }
        status = map->valueOps.read(map->valueOps.userData, input, valueBuffer);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(map->allocator, keyBuffer);
            DCP_AllocatorDeallocate(map->allocator, valueBuffer);
            DCP_MapSerDeDestroy(map);
            return status;
        }
        status = DCP_MapSerDePut(map, keyBuffer, valueBuffer, DCP_NULL, DCP_NULL);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(map->allocator, keyBuffer);
            DCP_AllocatorDeallocate(map->allocator, valueBuffer);
            DCP_MapSerDeDestroy(map);
            return status;
        }
    }
    if (keyBuffer != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, keyBuffer);
    }
    if (valueBuffer != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, valueBuffer);
    }
    *out = map;
    return DCP_OK;
}

DCP_Status DCP_MapSerDeWrite(const DCP_MapSerDe *map, DCP_BitOutput *output)
{
    dcpSize index;
    DCP_Status status;

    if (map == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (map->count > (dcpSize)0x7FFFFFFF)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_UnsignedIntegerWrite(output, 32, (dcpU64)map->count);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < map->count; index++)
    {
        status =
            map->keyOps.write(map->keyOps.userData, output, map->keys + index * map->keySlotSize);
        if (status != DCP_OK)
        {
            return status;
        }
        status = map->valueOps.write(map->valueOps.userData, output,
                                     map->values + index * map->valueSlotSize);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
