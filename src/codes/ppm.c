#include "dcp/codes/ppm.h"

#include "internal/ctxarith.h"

#include <string.h>

#define DCP_PPM_MAX_ORDER 5U
#define DCP_PPM_SYMBOL_COUNT 256U
#define DCP_PPM_RESCALE_THRESHOLD 16384U
#define DCP_PPM_HISTORY_MASK ((((dcpU64)1) << 40) - 1)
#define DCP_PPM_EMPTY_KEY DCP_U64_MAX

typedef struct DCP_PpmContext
{
    dcpU32 counts[DCP_PPM_SYMBOL_COUNT];
    dcpU32 total;
    dcpU32 distinct;
} DCP_PpmContext;

typedef struct DCP_PpmMap
{
    const DCP_Allocator *allocator;
    dcpU64 *keys;
    DCP_PpmContext *contexts;
    dcpSize capacity;
    dcpSize count;
} DCP_PpmMap;

static dcpSize dcpPpmHashKey(dcpU64 key, dcpSize capacity)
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

static void dcpPpmMapInit(DCP_PpmMap *map, const DCP_Allocator *allocator)
{
    map->allocator = allocator;
    map->keys = DCP_NULL;
    map->contexts = DCP_NULL;
    map->capacity = 0;
    map->count = 0;
}

static void dcpPpmMapFree(DCP_PpmMap *map)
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

static DCP_Status dcpPpmMapGrow(DCP_PpmMap *map)
{
    dcpSize newCapacity;
    dcpU64 *newKeys;
    DCP_PpmContext *newContexts;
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
        newCapacity > ((dcpSize)-1) / sizeof(DCP_PpmContext))
    {
        return DCP_ERROR_OVERFLOW;
    }
    newKeys = (dcpU64 *)DCP_AllocatorAllocate(map->allocator, newCapacity * sizeof(dcpU64));
    if (newKeys == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    newContexts = (DCP_PpmContext *)DCP_AllocatorAllocate(map->allocator,
                                                          newCapacity * sizeof(DCP_PpmContext));
    if (newContexts == DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, newKeys);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < newCapacity; index++)
    {
        newKeys[index] = DCP_PPM_EMPTY_KEY;
    }
    if (map->keys != DCP_NULL)
    {
        for (index = 0; index < map->capacity; index++)
        {
            if (map->keys[index] != DCP_PPM_EMPTY_KEY)
            {
                slot = dcpPpmHashKey(map->keys[index], newCapacity);
                while (newKeys[slot] != DCP_PPM_EMPTY_KEY)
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

static DCP_Status dcpPpmMapGet(DCP_PpmMap *map, dcpU64 key, dcpBool create, DCP_PpmContext **result)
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
        status = dcpPpmMapGrow(map);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    if (create && map->count + 1 > map->capacity - map->capacity / 4)
    {
        status = dcpPpmMapGrow(map);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    slot = dcpPpmHashKey(key, map->capacity);
    for (;;)
    {
        if (map->keys[slot] == DCP_PPM_EMPTY_KEY)
        {
            if (!create)
            {
                return DCP_OK;
            }
            map->keys[slot] = key;
            memset(&map->contexts[slot], 0, sizeof(DCP_PpmContext));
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

static dcpU64 dcpPpmContextKey(dcpU64 history, dcpU32 order)
{
    dcpU64 mask;

    if (order == 0)
    {
        return 0;
    }
    mask = (((dcpU64)1) << (order * 8U)) - 1;
    return (((dcpU64)order) << 56) | (history & mask);
}

static void dcpPpmContextIncrement(DCP_PpmContext *context, dcpU32 symbol)
{
    dcpU32 index;

    if (context->counts[symbol] == 0)
    {
        context->distinct++;
    }
    context->counts[symbol]++;
    context->total++;
    if (context->total >= DCP_PPM_RESCALE_THRESHOLD)
    {
        context->total = 0;
        context->distinct = 0;
        for (index = 0; index < DCP_PPM_SYMBOL_COUNT; index++)
        {
            if (context->counts[index] > 0)
            {
                context->counts[index] = (context->counts[index] + 1U) >> 1;
                context->total += context->counts[index];
                context->distinct++;
            }
        }
    }
}

static DCP_Status dcpPpmUpdateContexts(DCP_PpmMap *map, dcpU64 history, dcpU32 historyLength,
                                       dcpU32 symbol)
{
    dcpU32 limit;
    dcpU32 order;
    dcpU64 key;
    DCP_PpmContext *context;
    DCP_Status status;

    limit = historyLength < DCP_PPM_MAX_ORDER ? historyLength : DCP_PPM_MAX_ORDER;
    for (order = 0; order <= limit; order++)
    {
        key = dcpPpmContextKey(history, order);
        status = dcpPpmMapGet(map, key, DCP_TRUE, &context);
        if (status != DCP_OK)
        {
            return status;
        }
        dcpPpmContextIncrement(context, symbol);
    }
    return DCP_OK;
}

DCP_Status DCP_PpmEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                              const DCP_Allocator *allocator)
{
    DCP_PpmMap map;
    DCP_CtxArithEncoder encoder;
    dcpU64 history;
    dcpU32 historyLength;
    dcpU32 limit;
    dcpU32 order;
    dcpU32 symbol;
    dcpU32 candidate;
    dcpU64 key;
    dcpU64 cumulative;
    dcpU64 symbolCount;
    dcpU64 escapeWeight;
    dcpU64 totalWeight;
    dcpU8 byte;
    dcpSize index;
    dcpBool found;
    DCP_PpmContext *context;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpPpmMapInit(&map, allocator);
    encoder.output = output;
    encoder.low = 0;
    encoder.high = DCP_CTX_ARITH_MASK;
    encoder.pendingBits = 0;
    history = 0;
    historyLength = 0;
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            dcpPpmMapFree(&map);
            return status;
        }
        symbol = (dcpU32)byte;
        found = DCP_FALSE;
        limit = historyLength < DCP_PPM_MAX_ORDER ? historyLength : DCP_PPM_MAX_ORDER;
        order = limit;
        for (;;)
        {
            key = dcpPpmContextKey(history, order);
            status = dcpPpmMapGet(&map, key, DCP_FALSE, &context);
            if (status != DCP_OK)
            {
                dcpPpmMapFree(&map);
                return status;
            }
            if (context != DCP_NULL)
            {
                escapeWeight = (dcpU64)context->distinct;
                totalWeight = (dcpU64)context->total + escapeWeight;
                symbolCount = (dcpU64)context->counts[symbol];
                if (symbolCount > 0)
                {
                    cumulative = 0;
                    for (candidate = 0; candidate < symbol; candidate++)
                    {
                        cumulative += (dcpU64)context->counts[candidate];
                    }
                    status = dcpCtxArithEncode(&encoder, cumulative, cumulative + symbolCount,
                                               totalWeight);
                    if (status != DCP_OK)
                    {
                        dcpPpmMapFree(&map);
                        return status;
                    }
                    found = DCP_TRUE;
                    break;
                }
                status =
                    dcpCtxArithEncode(&encoder, (dcpU64)context->total, totalWeight, totalWeight);
                if (status != DCP_OK)
                {
                    dcpPpmMapFree(&map);
                    return status;
                }
            }
            if (order == 0)
            {
                break;
            }
            order--;
        }
        if (!found)
        {
            status = dcpCtxArithEncode(&encoder, (dcpU64)symbol, (dcpU64)symbol + 1,
                                       (dcpU64)DCP_PPM_SYMBOL_COUNT);
            if (status != DCP_OK)
            {
                dcpPpmMapFree(&map);
                return status;
            }
        }
        status = dcpPpmUpdateContexts(&map, history, historyLength, symbol);
        if (status != DCP_OK)
        {
            dcpPpmMapFree(&map);
            return status;
        }
        history = ((history << 8) | (dcpU64)symbol) & DCP_PPM_HISTORY_MASK;
        if (historyLength < DCP_PPM_MAX_ORDER)
        {
            historyLength++;
        }
    }
    status = dcpCtxArithFinish(&encoder);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBits64(output, 32, 0);
    }
    dcpPpmMapFree(&map);
    return status;
}

DCP_Status DCP_PpmEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    return DCP_PpmEncodeAlloc(output, input, inputLength, DCP_DefaultAllocator());
}

DCP_Status DCP_PpmDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                              const DCP_Allocator *allocator)
{
    DCP_PpmMap map;
    DCP_CtxArithDecoder decoder;
    dcpU64 history;
    dcpU32 historyLength;
    dcpU32 limit;
    dcpU32 order;
    dcpU32 candidate;
    dcpU64 key;
    dcpU64 cumulative;
    dcpU64 next;
    dcpU64 value;
    dcpU64 escapeWeight;
    dcpU64 totalWeight;
    dcpI32 decodedSymbol;
    dcpSize index;
    DCP_PpmContext *context;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpPpmMapInit(&map, allocator);
    status = dcpCtxArithDecoderInit(&decoder, input);
    if (status != DCP_OK)
    {
        dcpPpmMapFree(&map);
        return status;
    }
    history = 0;
    historyLength = 0;
    for (index = 0; index < outputLength; index++)
    {
        decodedSymbol = -1;
        limit = historyLength < DCP_PPM_MAX_ORDER ? historyLength : DCP_PPM_MAX_ORDER;
        order = limit;
        for (;;)
        {
            key = dcpPpmContextKey(history, order);
            status = dcpPpmMapGet(&map, key, DCP_FALSE, &context);
            if (status != DCP_OK)
            {
                dcpPpmMapFree(&map);
                return status;
            }
            if (context != DCP_NULL)
            {
                escapeWeight = (dcpU64)context->distinct;
                totalWeight = (dcpU64)context->total + escapeWeight;
                if (!dcpCtxArithDecoderValue(&decoder, totalWeight, &value) || value >= totalWeight)
                {
                    dcpPpmMapFree(&map);
                    return DCP_ERROR_MALFORMED_INPUT;
                }
                if (value < (dcpU64)context->total)
                {
                    cumulative = 0;
                    for (candidate = 0; candidate < DCP_PPM_SYMBOL_COUNT; candidate++)
                    {
                        next = cumulative + (dcpU64)context->counts[candidate];
                        if (value < next)
                        {
                            decodedSymbol = (dcpI32)candidate;
                            status =
                                dcpCtxArithDecoderUpdate(&decoder, cumulative, next, totalWeight);
                            if (status != DCP_OK)
                            {
                                dcpPpmMapFree(&map);
                                return status;
                            }
                            break;
                        }
                        cumulative = next;
                    }
                    if (decodedSymbol < 0)
                    {
                        dcpPpmMapFree(&map);
                        return DCP_ERROR_MALFORMED_INPUT;
                    }
                    break;
                }
                status = dcpCtxArithDecoderUpdate(&decoder, (dcpU64)context->total, totalWeight,
                                                  totalWeight);
                if (status != DCP_OK)
                {
                    dcpPpmMapFree(&map);
                    return status;
                }
            }
            if (order == 0)
            {
                break;
            }
            order--;
        }
        if (decodedSymbol < 0)
        {
            if (!dcpCtxArithDecoderValue(&decoder, (dcpU64)DCP_PPM_SYMBOL_COUNT, &value) ||
                value >= (dcpU64)DCP_PPM_SYMBOL_COUNT)
            {
                dcpPpmMapFree(&map);
                return DCP_ERROR_MALFORMED_INPUT;
            }
            decodedSymbol = (dcpI32)value;
            status =
                dcpCtxArithDecoderUpdate(&decoder, value, value + 1, (dcpU64)DCP_PPM_SYMBOL_COUNT);
            if (status != DCP_OK)
            {
                dcpPpmMapFree(&map);
                return status;
            }
        }
        status = DCP_BitOutputWriteByte(output, (dcpU8)decodedSymbol);
        if (status != DCP_OK)
        {
            dcpPpmMapFree(&map);
            return status;
        }
        status = dcpPpmUpdateContexts(&map, history, historyLength, (dcpU32)decodedSymbol);
        if (status != DCP_OK)
        {
            dcpPpmMapFree(&map);
            return status;
        }
        history = ((history << 8) | (dcpU64)decodedSymbol) & DCP_PPM_HISTORY_MASK;
        if (historyLength < DCP_PPM_MAX_ORDER)
        {
            historyLength++;
        }
    }
    dcpPpmMapFree(&map);
    return DCP_OK;
}

DCP_Status DCP_PpmDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    return DCP_PpmDecodeAlloc(input, output, outputLength, DCP_DefaultAllocator());
}
