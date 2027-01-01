#include "dcp/codes/varname.h"

#define DCP_VARNAME_MAX_LENGTH ((dcpU64)2147483647)

typedef struct DcpVarNameSlot
{
    dcpSize offset;
    dcpSize length;
    dcpU32 code;
    dcpBool used;
} DcpVarNameSlot;

typedef struct DcpVarNameMap
{
    DcpVarNameSlot *slots;
    dcpSize capacity;
    dcpSize count;
    const DCP_Allocator *allocator;
} DcpVarNameMap;

typedef struct DcpVarNameRef
{
    dcpSize offset;
    dcpSize length;
} DcpVarNameRef;

typedef struct DcpVarNameStore
{
    dcpU8 *data;
    dcpSize dataLength;
    dcpSize dataCapacity;
    DcpVarNameRef *refs;
    dcpSize count;
    dcpSize refCapacity;
    const DCP_Allocator *allocator;
} DcpVarNameStore;

dcpBool DCP_VariableNameIsNameCharacter(dcpU8 value)
{
    return (value >= (dcpU8)'a' && value <= (dcpU8)'z') ||
           (value >= (dcpU8)'A' && value <= (dcpU8)'Z') ||
           (value >= (dcpU8)'0' && value <= (dcpU8)'9') || value == (dcpU8)'_';
}

static dcpU32 dcpVarNameHashBytes(const dcpU8 *bytes, dcpSize length)
{
    dcpU32 hash;
    dcpSize index;

    hash = (dcpU32)2166136261UL;
    for (index = 0; index < length; index++)
    {
        hash ^= (dcpU32)bytes[index];
        hash *= (dcpU32)16777619UL;
    }
    return hash;
}

static dcpBool dcpVarNameBytesEqual(const dcpU8 *left, const dcpU8 *right, dcpSize length)
{
    dcpSize index;

    for (index = 0; index < length; index++)
    {
        if (left[index] != right[index])
        {
            return DCP_FALSE;
        }
    }
    return DCP_TRUE;
}

static void dcpVarNameMapInit(DcpVarNameMap *map, const DCP_Allocator *allocator)
{
    map->slots = DCP_NULL;
    map->capacity = 0;
    map->count = 0;
    map->allocator = allocator;
}

static void dcpVarNameMapRelease(DcpVarNameMap *map)
{
    if (map->slots != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, map->slots);
    }
    map->slots = DCP_NULL;
    map->capacity = 0;
    map->count = 0;
}

static DCP_Status dcpVarNameMapReserve(DcpVarNameMap *map, const dcpU8 *input,
                                       dcpSize targetCapacity)
{
    DcpVarNameSlot *newSlots;
    dcpSize index;
    dcpSize mask;
    dcpSize destination;
    dcpU32 hash;

    if (targetCapacity <= map->capacity)
    {
        return DCP_OK;
    }
    if (targetCapacity > ((dcpSize)-1) / sizeof(DcpVarNameSlot))
    {
        return DCP_ERROR_OVERFLOW;
    }
    newSlots = (DcpVarNameSlot *)DCP_AllocatorAllocate(map->allocator,
                                                       targetCapacity * sizeof(DcpVarNameSlot));
    if (newSlots == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < targetCapacity; index++)
    {
        newSlots[index].offset = 0;
        newSlots[index].length = 0;
        newSlots[index].code = 0;
        newSlots[index].used = DCP_FALSE;
    }
    if (map->slots != DCP_NULL)
    {
        mask = targetCapacity - 1u;
        for (index = 0; index < map->capacity; index++)
        {
            if (!map->slots[index].used)
            {
                continue;
            }
            hash = dcpVarNameHashBytes(input + map->slots[index].offset, map->slots[index].length);
            destination = (dcpSize)hash & mask;
            while (newSlots[destination].used)
            {
                destination = (destination + 1u) & mask;
            }
            newSlots[destination].offset = map->slots[index].offset;
            newSlots[destination].length = map->slots[index].length;
            newSlots[destination].code = map->slots[index].code;
            newSlots[destination].used = DCP_TRUE;
        }
        DCP_AllocatorDeallocate(map->allocator, map->slots);
    }
    map->slots = newSlots;
    map->capacity = targetCapacity;
    return DCP_OK;
}

static dcpBool dcpVarNameMapFind(const DcpVarNameMap *map, const dcpU8 *input, dcpSize offset,
                                 dcpSize length, dcpU32 *code)
{
    dcpSize mask;
    dcpSize index;
    dcpU32 hash;

    if (map->capacity == 0 || map->slots == DCP_NULL)
    {
        return DCP_FALSE;
    }
    mask = map->capacity - 1u;
    hash = dcpVarNameHashBytes(input + offset, length);
    index = (dcpSize)hash & mask;
    while (map->slots[index].used)
    {
        if (map->slots[index].length == length &&
            dcpVarNameBytesEqual(input + map->slots[index].offset, input + offset, length))
        {
            *code = map->slots[index].code;
            return DCP_TRUE;
        }
        index = (index + 1u) & mask;
    }
    return DCP_FALSE;
}

static void dcpVarNameMapInsert(DcpVarNameMap *map, const dcpU8 *input, dcpSize offset,
                                dcpSize length, dcpU32 code)
{
    dcpSize mask;
    dcpSize index;
    dcpU32 hash;

    mask = map->capacity - 1u;
    hash = dcpVarNameHashBytes(input + offset, length);
    index = (dcpSize)hash & mask;
    while (map->slots[index].used)
    {
        index = (index + 1u) & mask;
    }
    map->slots[index].offset = offset;
    map->slots[index].length = length;
    map->slots[index].code = code;
    map->slots[index].used = DCP_TRUE;
    map->count++;
}

DCP_Status DCP_VariableNameEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                       dcpSize inputLength, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpU8 *source;
    DcpVarNameMap map;
    dcpSize position;
    dcpSize end;
    dcpSize nameLength;
    dcpSize target;
    dcpU32 code;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)inputLength > DCP_VARNAME_MAX_LENGTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected == DCP_NULL || selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    source = (dcpU8 *)DCP_AllocatorAllocate(selected, inputLength);
    if (source == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_BitInputReadBytes(input, source, inputLength);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, source);
        return status;
    }
    dcpVarNameMapInit(&map, selected);
    position = 0;
    status = DCP_OK;
    while (position < inputLength && status == DCP_OK)
    {
        if (DCP_VariableNameIsNameCharacter(source[position]))
        {
            end = position + 1u;
            while (end < inputLength && DCP_VariableNameIsNameCharacter(source[end]))
            {
                end++;
            }
            nameLength = end - position;
            if (dcpVarNameMapFind(&map, source, position, nameLength, &code))
            {
                status = DCP_BitOutputWriteByte(output, (dcpU8)DCP_VARNAME_RECORD_NAME_REFERENCE);
                if (status == DCP_OK)
                {
                    status = DCP_BitOutputWriteBits64(output, 16u, (dcpU64)code);
                }
            }
            else
            {
                if (map.count > 0xFFFFu || nameLength > 0xFFFFu)
                {
                    status = DCP_ERROR_INVALID_ARGUMENT;
                    break;
                }
                if (map.capacity == 0 || map.count + 1u > (map.capacity / 4u) * 3u)
                {
                    target = map.capacity == 0 ? 64u : map.capacity;
                    while (map.count + 1u > (target / 4u) * 3u)
                    {
                        if (target > ((dcpSize)-1) / 2u)
                        {
                            status = DCP_ERROR_OVERFLOW;
                            break;
                        }
                        target *= 2u;
                    }
                    if (status != DCP_OK)
                    {
                        break;
                    }
                    status = dcpVarNameMapReserve(&map, source, target);
                    if (status != DCP_OK)
                    {
                        break;
                    }
                }
                code = (dcpU32)map.count;
                status = DCP_BitOutputWriteByte(output, (dcpU8)DCP_VARNAME_RECORD_NAME_DEFINITION);
                if (status == DCP_OK)
                {
                    status = DCP_BitOutputWriteBits64(output, 16u, (dcpU64)nameLength);
                }
                if (status == DCP_OK)
                {
                    status = DCP_BitOutputWriteBytes(output, source + position, nameLength);
                }
                if (status == DCP_OK)
                {
                    dcpVarNameMapInsert(&map, source, position, nameLength, code);
                }
            }
            position = end;
        }
        else
        {
            status = DCP_BitOutputWriteByte(output, (dcpU8)DCP_VARNAME_RECORD_LITERAL);
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteByte(output, source[position]);
            }
            position++;
        }
    }
    dcpVarNameMapRelease(&map);
    DCP_AllocatorDeallocate(selected, source);
    return status;
}

DCP_Status DCP_VariableNameEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    return DCP_VariableNameEncodeAlloc(output, input, inputLength, DCP_DefaultAllocator());
}

static void dcpVarNameStoreInit(DcpVarNameStore *store, const DCP_Allocator *allocator)
{
    store->data = DCP_NULL;
    store->dataLength = 0;
    store->dataCapacity = 0;
    store->refs = DCP_NULL;
    store->count = 0;
    store->refCapacity = 0;
    store->allocator = allocator;
}

static void dcpVarNameStoreRelease(DcpVarNameStore *store)
{
    if (store->refs != DCP_NULL)
    {
        DCP_AllocatorDeallocate(store->allocator, store->refs);
    }
    if (store->data != DCP_NULL)
    {
        DCP_AllocatorDeallocate(store->allocator, store->data);
    }
    store->data = DCP_NULL;
    store->dataLength = 0;
    store->dataCapacity = 0;
    store->refs = DCP_NULL;
    store->count = 0;
    store->refCapacity = 0;
}

static DCP_Status dcpVarNameStoreEnsureRefs(DcpVarNameStore *store)
{
    DcpVarNameRef *refs;
    dcpSize index;
    dcpSize newCapacity;

    if (store->count < store->refCapacity)
    {
        return DCP_OK;
    }
    newCapacity = store->refCapacity == 0 ? 16u : store->refCapacity * 2u;
    if (newCapacity > ((dcpSize)-1) / sizeof(DcpVarNameRef))
    {
        return DCP_ERROR_OVERFLOW;
    }
    refs = (DcpVarNameRef *)DCP_AllocatorAllocate(store->allocator,
                                                  newCapacity * sizeof(DcpVarNameRef));
    if (refs == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < store->count; index++)
    {
        refs[index].offset = store->refs[index].offset;
        refs[index].length = store->refs[index].length;
    }
    if (store->refs != DCP_NULL)
    {
        DCP_AllocatorDeallocate(store->allocator, store->refs);
    }
    store->refs = refs;
    store->refCapacity = newCapacity;
    return DCP_OK;
}

static DCP_Status dcpVarNameStoreEnsureData(DcpVarNameStore *store, dcpSize additional)
{
    dcpU8 *data;
    dcpSize index;
    dcpSize needed;
    dcpSize newCapacity;

    if (additional == 0)
    {
        return DCP_OK;
    }
    if (additional > ((dcpSize)-1) - store->dataLength)
    {
        return DCP_ERROR_OVERFLOW;
    }
    needed = store->dataLength + additional;
    if (needed <= store->dataCapacity)
    {
        return DCP_OK;
    }
    newCapacity = store->dataCapacity == 0 ? 256u : store->dataCapacity;
    while (newCapacity < needed)
    {
        if (newCapacity > ((dcpSize)-1) / 2u)
        {
            newCapacity = needed;
            break;
        }
        newCapacity *= 2u;
    }
    data = (dcpU8 *)DCP_AllocatorAllocate(store->allocator, newCapacity);
    if (data == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < store->dataLength; index++)
    {
        data[index] = store->data[index];
    }
    if (store->data != DCP_NULL)
    {
        DCP_AllocatorDeallocate(store->allocator, store->data);
    }
    store->data = data;
    store->dataCapacity = newCapacity;
    return DCP_OK;
}

DCP_Status DCP_VariableNameDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output,
                                       dcpSize outputLength, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DcpVarNameStore store;
    DcpVarNameRef reference;
    dcpU8 record;
    dcpU8 literal;
    dcpU64 value;
    dcpSize index;
    dcpSize length;
    dcpSize produced;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected == DCP_NULL || selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpVarNameStoreInit(&store, selected);
    produced = 0;
    status = DCP_OK;
    while (produced < outputLength && status == DCP_OK)
    {
        status = DCP_BitInputReadByte(input, &record);
        if (status != DCP_OK)
        {
            break;
        }
        if (record == (dcpU8)DCP_VARNAME_RECORD_LITERAL)
        {
            status = DCP_BitInputReadByte(input, &literal);
            if (status != DCP_OK)
            {
                break;
            }
            status = DCP_BitOutputWriteByte(output, literal);
            if (status != DCP_OK)
            {
                break;
            }
            produced++;
        }
        else if (record == (dcpU8)DCP_VARNAME_RECORD_NAME_DEFINITION)
        {
            status = DCP_BitInputReadBits64(input, 16u, &value);
            if (status != DCP_OK)
            {
                break;
            }
            length = (dcpSize)value;
            if (length > outputLength - produced)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            status = dcpVarNameStoreEnsureRefs(&store);
            if (status != DCP_OK)
            {
                break;
            }
            status = dcpVarNameStoreEnsureData(&store, length);
            if (status != DCP_OK)
            {
                break;
            }
            if (length != 0)
            {
                status = DCP_BitInputReadBytes(input, store.data + store.dataLength, length);
                if (status != DCP_OK)
                {
                    break;
                }
            }
            index = store.count;
            store.refs[index].offset = store.dataLength;
            store.refs[index].length = length;
            store.count++;
            if (length != 0)
            {
                status = DCP_BitOutputWriteBytes(output, store.data + store.dataLength, length);
                if (status != DCP_OK)
                {
                    break;
                }
            }
            store.dataLength += length;
            produced += length;
        }
        else if (record == (dcpU8)DCP_VARNAME_RECORD_NAME_REFERENCE)
        {
            status = DCP_BitInputReadBits64(input, 16u, &value);
            if (status != DCP_OK)
            {
                break;
            }
            index = (dcpSize)value;
            if (index >= store.count)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            reference = store.refs[index];
            if (reference.length > outputLength - produced)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            if (reference.length != 0)
            {
                status = DCP_BitOutputWriteBytes(output, store.data + reference.offset,
                                                 reference.length);
                if (status != DCP_OK)
                {
                    break;
                }
            }
            produced += reference.length;
        }
        else
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            break;
        }
    }
    dcpVarNameStoreRelease(&store);
    return status;
}

DCP_Status DCP_VariableNameDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    return DCP_VariableNameDecodeAlloc(input, output, outputLength, DCP_DefaultAllocator());
}
