#include "dcp/codes/acb.h"

#include <string.h>

#define DCP_ACB_CONTEXT_ORDER 4U
#define DCP_ACB_SYMBOL_COUNT 256U
#define DCP_ACB_HISTORY_MASK ((dcpU64)0xFFFFFFFFUL)
#define DCP_ACB_EMPTY_KEY DCP_U64_MAX
#define DCP_ACB_UNARY_LIMIT 1048576U

typedef struct DCP_AcbContext
{
    dcpU32 length;
    dcpU8 symbols[DCP_ACB_SYMBOL_COUNT];
} DCP_AcbContext;

typedef struct DCP_AcbMap
{
    const DCP_Allocator *allocator;
    dcpU64 *keys;
    DCP_AcbContext *contexts;
    dcpSize capacity;
    dcpSize count;
} DCP_AcbMap;

static dcpSize dcpAcbHashKey(dcpU64 key, dcpSize capacity)
{
    dcpU64 hash;

    hash = key ^ (key >> 32);
    hash ^= hash >> 16;
    hash *= (dcpU64)0x7feb352dUL;
    hash ^= hash >> 15;
    hash *= (dcpU64)0x846ca68bUL;
    hash ^= hash >> 16;
    return (dcpSize)(hash & (dcpU64)(capacity - 1));
}

static void dcpAcbMapInit(DCP_AcbMap *map, const DCP_Allocator *allocator)
{
    map->allocator = allocator;
    map->keys = DCP_NULL;
    map->contexts = DCP_NULL;
    map->capacity = 0;
    map->count = 0;
}

static void dcpAcbMapFree(DCP_AcbMap *map)
{
    if (map->keys != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, map->keys);
    }
    if (map->contexts != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, map->contexts);
    }
    map->keys = DCP_NULL;
    map->contexts = DCP_NULL;
    map->capacity = 0;
    map->count = 0;
}

static DCP_Status dcpAcbMapGrow(DCP_AcbMap *map)
{
    dcpSize newCapacity;
    dcpU64 *newKeys;
    DCP_AcbContext *newContexts;
    dcpSize index;
    dcpSize slot;

    if (map->capacity == 0)
    {
        newCapacity = 64;
    }
    else
    {
        if (map->capacity > ((dcpSize)-1) / 2)
        {
            return DCP_ERROR_OVERFLOW;
        }
        newCapacity = map->capacity * 2;
    }
    if (newCapacity > ((dcpSize)-1) / sizeof(dcpU64) ||
        newCapacity > ((dcpSize)-1) / sizeof(DCP_AcbContext))
    {
        return DCP_ERROR_OVERFLOW;
    }
    newKeys = (dcpU64 *)DCP_AllocatorAllocate(map->allocator, newCapacity * sizeof(dcpU64));
    if (newKeys == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    newContexts = (DCP_AcbContext *)DCP_AllocatorAllocate(map->allocator,
                                                          newCapacity * sizeof(DCP_AcbContext));
    if (newContexts == DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, newKeys);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < newCapacity; index++)
    {
        newKeys[index] = DCP_ACB_EMPTY_KEY;
    }
    if (map->keys != DCP_NULL)
    {
        for (index = 0; index < map->capacity; index++)
        {
            if (map->keys[index] != DCP_ACB_EMPTY_KEY)
            {
                slot = dcpAcbHashKey(map->keys[index], newCapacity);
                while (newKeys[slot] != DCP_ACB_EMPTY_KEY)
                {
                    slot = (slot + 1) & (newCapacity - 1);
                }
                newKeys[slot] = map->keys[index];
                newContexts[slot] = map->contexts[index];
            }
        }
    }
    if (map->keys != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, map->keys);
    }
    if (map->contexts != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, map->contexts);
    }
    map->keys = newKeys;
    map->contexts = newContexts;
    map->capacity = newCapacity;
    return DCP_OK;
}

static DCP_Status dcpAcbMapGet(DCP_AcbMap *map, dcpU64 key, dcpBool create, DCP_AcbContext **result)
{
    dcpSize slot;
    DCP_Status status;

    *result = DCP_NULL;
    if (map->capacity == 0)
    {
        if (!create)
        {
            return DCP_OK;
        }
        status = dcpAcbMapGrow(map);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    if (create && map->count + 1 > map->capacity - map->capacity / 4)
    {
        status = dcpAcbMapGrow(map);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    slot = dcpAcbHashKey(key, map->capacity);
    for (;;)
    {
        if (map->keys[slot] == DCP_ACB_EMPTY_KEY)
        {
            if (!create)
            {
                return DCP_OK;
            }
            map->keys[slot] = key;
            memset(&map->contexts[slot], 0, sizeof(DCP_AcbContext));
            map->count++;
            *result = &map->contexts[slot];
            return DCP_OK;
        }
        if (map->keys[slot] == key)
        {
            *result = &map->contexts[slot];
            return DCP_OK;
        }
        slot = (slot + 1) & (map->capacity - 1);
    }
}

static dcpU64 dcpAcbContextKey(dcpU64 history, dcpU32 historyLength)
{
    dcpU32 boundedLength;

    boundedLength = historyLength < DCP_ACB_CONTEXT_ORDER ? historyLength : DCP_ACB_CONTEXT_ORDER;
    return (((dcpU64)boundedLength) << 32) | (history & DCP_ACB_HISTORY_MASK);
}

static dcpBool dcpAcbFind(const DCP_AcbContext *context, dcpU8 symbol, dcpU32 *position)
{
    dcpU32 index;

    for (index = 0; index < context->length; index++)
    {
        if (context->symbols[index] == symbol)
        {
            *position = index;
            return DCP_TRUE;
        }
    }
    return DCP_FALSE;
}

static void dcpAcbPushFront(DCP_AcbContext *context, dcpU8 symbol)
{
    dcpU32 index;

    if (context->length >= DCP_ACB_SYMBOL_COUNT)
    {
        return;
    }
    for (index = context->length; index > 0; index--)
    {
        context->symbols[index] = context->symbols[index - 1];
    }
    context->symbols[0] = symbol;
    context->length++;
}

static void dcpAcbMoveFront(DCP_AcbContext *context, dcpU32 position)
{
    dcpU8 symbol;
    dcpU32 index;

    symbol = context->symbols[position];
    for (index = position; index > 0; index--)
    {
        context->symbols[index] = context->symbols[index - 1];
    }
    context->symbols[0] = symbol;
}

static DCP_Status dcpAcbWriteUnary(DCP_BitOutput *output, dcpU32 value)
{
    dcpU32 index;
    DCP_Status status;

    for (index = 0; index < value; index++)
    {
        status = DCP_BitOutputWriteBit(output, 1);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_BitOutputWriteBit(output, 0);
}

static DCP_Status dcpAcbReadUnary(DCP_BitInput *input, dcpU32 *value)
{
    dcpU32 count;
    dcpU8 bit;
    DCP_Status status;

    count = 0;
    for (;;)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        if (bit == 0)
        {
            break;
        }
        count++;
        if (count > DCP_ACB_UNARY_LIMIT)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    *value = count;
    return DCP_OK;
}

DCP_Status DCP_AcbEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              const DCP_Allocator *allocator)
{
    DCP_AcbMap map;
    dcpU64 history;
    dcpU32 historyLength;
    dcpU32 symbol;
    dcpU32 position;
    dcpU64 key;
    dcpU8 byte;
    dcpSize index;
    dcpBool found;
    DCP_AcbContext *context;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpAcbMapInit(&map, allocator);
    history = 0;
    historyLength = 0;
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            dcpAcbMapFree(&map);
            return status;
        }
        symbol = (dcpU32)byte;
        key = dcpAcbContextKey(history, historyLength);
        status = dcpAcbMapGet(&map, key, DCP_FALSE, &context);
        if (status != DCP_OK)
        {
            dcpAcbMapFree(&map);
            return status;
        }
        position = 0;
        found = DCP_FALSE;
        if (context != DCP_NULL)
        {
            found = dcpAcbFind(context, byte, &position);
        }
        if (found)
        {
            status = DCP_BitOutputWriteBit(output, 1);
            if (status == DCP_OK)
            {
                status = dcpAcbWriteUnary(output, position);
            }
            if (status != DCP_OK)
            {
                dcpAcbMapFree(&map);
                return status;
            }
            dcpAcbMoveFront(context, position);
        }
        else
        {
            status = DCP_BitOutputWriteBit(output, 0);
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)symbol);
            }
            if (status != DCP_OK)
            {
                dcpAcbMapFree(&map);
                return status;
            }
            if (context == DCP_NULL)
            {
                status = dcpAcbMapGet(&map, key, DCP_TRUE, &context);
                if (status != DCP_OK)
                {
                    dcpAcbMapFree(&map);
                    return status;
                }
            }
            if (!dcpAcbFind(context, byte, &position))
            {
                dcpAcbPushFront(context, byte);
            }
        }
        history = ((history << 8) | (dcpU64)symbol) & DCP_ACB_HISTORY_MASK;
        if (historyLength < DCP_ACB_CONTEXT_ORDER)
        {
            historyLength++;
        }
    }
    dcpAcbMapFree(&map);
    return DCP_OK;
}

DCP_Status DCP_AcbEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    return DCP_AcbEncodeAlloc(output, input, inputLength, DCP_DefaultAllocator());
}

DCP_Status DCP_AcbDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                              const DCP_Allocator *allocator)
{
    DCP_AcbMap map;
    dcpU64 history;
    dcpU32 historyLength;
    dcpU32 symbol;
    dcpU32 position;
    dcpU64 key;
    dcpU64 readValue;
    dcpU8 hitBit;
    dcpSize index;
    dcpBool found;
    DCP_AcbContext *context;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpAcbMapInit(&map, allocator);
    history = 0;
    historyLength = 0;
    for (index = 0; index < outputLength; index++)
    {
        key = dcpAcbContextKey(history, historyLength);
        status = dcpAcbMapGet(&map, key, DCP_FALSE, &context);
        if (status != DCP_OK)
        {
            dcpAcbMapFree(&map);
            return status;
        }
        status = DCP_BitInputReadBit(input, &hitBit);
        if (status != DCP_OK)
        {
            dcpAcbMapFree(&map);
            return status;
        }
        if (hitBit != 0)
        {
            if (context == DCP_NULL || context->length == 0)
            {
                dcpAcbMapFree(&map);
                return DCP_ERROR_MALFORMED_INPUT;
            }
            status = dcpAcbReadUnary(input, &position);
            if (status != DCP_OK)
            {
                dcpAcbMapFree(&map);
                return status;
            }
            if (position >= context->length)
            {
                dcpAcbMapFree(&map);
                return DCP_ERROR_MALFORMED_INPUT;
            }
            symbol = (dcpU32)context->symbols[position];
            dcpAcbMoveFront(context, position);
        }
        else
        {
            status = DCP_BitInputReadBits64(input, 8, &readValue);
            if (status != DCP_OK)
            {
                dcpAcbMapFree(&map);
                return status;
            }
            symbol = (dcpU32)readValue;
            if (context == DCP_NULL)
            {
                status = dcpAcbMapGet(&map, key, DCP_TRUE, &context);
                if (status != DCP_OK)
                {
                    dcpAcbMapFree(&map);
                    return status;
                }
            }
            position = 0;
            found = dcpAcbFind(context, (dcpU8)symbol, &position);
            if (!found)
            {
                dcpAcbPushFront(context, (dcpU8)symbol);
            }
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)symbol);
        if (status != DCP_OK)
        {
            dcpAcbMapFree(&map);
            return status;
        }
        history = ((history << 8) | (dcpU64)symbol) & DCP_ACB_HISTORY_MASK;
        if (historyLength < DCP_ACB_CONTEXT_ORDER)
        {
            historyLength++;
        }
    }
    dcpAcbMapFree(&map);
    return DCP_OK;
}

DCP_Status DCP_AcbDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    return DCP_AcbDecodeAlloc(input, output, outputLength, DCP_DefaultAllocator());
}
