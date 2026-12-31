#include "dcp/codes/ngram.h"

#include "internal/ctxarith.h"

#include <string.h>

#define DCP_NGRAM_MAX_ORDER 6U
#define DCP_NGRAM_SYMBOL_COUNT 256U
#define DCP_NGRAM_RESCALE_THRESHOLD 16384U
#define DCP_NGRAM_HISTORY_MASK ((((dcpU64)1) << 48) - 1)
#define DCP_NGRAM_EMPTY_KEY DCP_U64_MAX

typedef struct DCP_NgramContext
{
    dcpU32 counts[DCP_NGRAM_SYMBOL_COUNT];
    dcpU32 total;
} DCP_NgramContext;

typedef struct DCP_NgramMap
{
    const DCP_Allocator *allocator;
    dcpU64 *keys;
    DCP_NgramContext *contexts;
    dcpSize capacity;
    dcpSize count;
} DCP_NgramMap;

static dcpSize dcpNgramHashKey(dcpU64 key, dcpSize capacity)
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

static void dcpNgramMapInit(DCP_NgramMap *map, const DCP_Allocator *allocator)
{
    map->allocator = allocator;
    map->keys = DCP_NULL;
    map->contexts = DCP_NULL;
    map->capacity = 0;
    map->count = 0;
}

static void dcpNgramMapFree(DCP_NgramMap *map)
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

static DCP_Status dcpNgramMapGrow(DCP_NgramMap *map)
{
    dcpSize newCapacity;
    dcpU64 *newKeys;
    DCP_NgramContext *newContexts;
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
        newCapacity > ((dcpSize)-1) / sizeof(DCP_NgramContext))
    {
        return DCP_ERROR_OVERFLOW;
    }
    newKeys = (dcpU64 *)DCP_AllocatorAllocate(map->allocator, newCapacity * sizeof(dcpU64));
    if (newKeys == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    newContexts = (DCP_NgramContext *)DCP_AllocatorAllocate(map->allocator,
                                                            newCapacity * sizeof(DCP_NgramContext));
    if (newContexts == DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, newKeys);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < newCapacity; index++)
    {
        newKeys[index] = DCP_NGRAM_EMPTY_KEY;
    }
    if (map->keys != DCP_NULL)
    {
        for (index = 0; index < map->capacity; index++)
        {
            if (map->keys[index] != DCP_NGRAM_EMPTY_KEY)
            {
                slot = dcpNgramHashKey(map->keys[index], newCapacity);
                while (newKeys[slot] != DCP_NGRAM_EMPTY_KEY)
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

static DCP_Status dcpNgramMapGet(DCP_NgramMap *map, dcpU64 key, DCP_NgramContext **result)
{
    dcpSize slot;
    DCP_Status status;

    *result = DCP_NULL;
    if (map->capacity == 0)
    {
        status = dcpNgramMapGrow(map);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    if (map->count + 1 > map->capacity - map->capacity / 4)
    {
        status = dcpNgramMapGrow(map);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    slot = dcpNgramHashKey(key, map->capacity);
    for (;;)
    {
        if (map->keys[slot] == DCP_NGRAM_EMPTY_KEY)
        {
            map->keys[slot] = key;
            memset(&map->contexts[slot], 0, sizeof(DCP_NgramContext));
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

static dcpU64 dcpNgramContextKey(dcpU64 history, dcpU32 historyLength, dcpU32 order)
{
    dcpU32 boundedLength;
    dcpU64 mask;

    boundedLength = order < historyLength ? order : historyLength;
    if (boundedLength == 0)
    {
        return 0;
    }
    mask = (((dcpU64)1) << (boundedLength * 8U)) - 1;
    return (((dcpU64)boundedLength) << 56) | (history & mask);
}

static void dcpNgramContextIncrement(DCP_NgramContext *context, dcpU32 symbol)
{
    dcpU32 index;

    context->counts[symbol]++;
    context->total++;
    if (context->total >= DCP_NGRAM_RESCALE_THRESHOLD)
    {
        context->total = 0;
        for (index = 0; index < DCP_NGRAM_SYMBOL_COUNT; index++)
        {
            context->counts[index] = (context->counts[index] + 1U) >> 1;
            context->total += context->counts[index];
        }
    }
}

DCP_Status DCP_NgramEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                dcpU32 order, const DCP_Allocator *allocator)
{
    DCP_NgramMap map;
    DCP_CtxArithEncoder encoder;
    dcpU64 history;
    dcpU32 historyLength;
    dcpU32 symbol;
    dcpU32 candidate;
    dcpU64 key;
    dcpU64 cumulative;
    dcpU64 weight;
    dcpU64 totalWeight;
    dcpU8 byte;
    dcpSize index;
    DCP_NgramContext *context;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (order < 1U || order > DCP_NGRAM_MAX_ORDER)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)order);
    if (status != DCP_OK)
    {
        return status;
    }
    dcpNgramMapInit(&map, allocator);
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
            dcpNgramMapFree(&map);
            return status;
        }
        symbol = (dcpU32)byte;
        key = dcpNgramContextKey(history, historyLength, order);
        status = dcpNgramMapGet(&map, key, &context);
        if (status != DCP_OK)
        {
            dcpNgramMapFree(&map);
            return status;
        }
        totalWeight = (dcpU64)context->total + (dcpU64)DCP_NGRAM_SYMBOL_COUNT;
        cumulative = 0;
        for (candidate = 0; candidate < symbol; candidate++)
        {
            cumulative += (dcpU64)context->counts[candidate] + 1;
        }
        weight = (dcpU64)context->counts[symbol] + 1;
        status = dcpCtxArithEncode(&encoder, cumulative, cumulative + weight, totalWeight);
        if (status != DCP_OK)
        {
            dcpNgramMapFree(&map);
            return status;
        }
        dcpNgramContextIncrement(context, symbol);
        history = ((history << 8) | (dcpU64)symbol) & DCP_NGRAM_HISTORY_MASK;
        if (historyLength < DCP_NGRAM_MAX_ORDER)
        {
            historyLength++;
        }
    }
    status = dcpCtxArithFinish(&encoder);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBits64(output, 32, 0);
    }
    dcpNgramMapFree(&map);
    return status;
}

DCP_Status DCP_NgramEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                           dcpU32 order)
{
    return DCP_NgramEncodeAlloc(output, input, inputLength, order, DCP_DefaultAllocator());
}

DCP_Status DCP_NgramDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                                const DCP_Allocator *allocator)
{
    DCP_NgramMap map;
    DCP_CtxArithDecoder decoder;
    dcpU64 readValue;
    dcpU64 history;
    dcpU32 historyLength;
    dcpU32 decodedOrder;
    dcpU32 candidate;
    dcpU64 key;
    dcpU64 cumulative;
    dcpU64 next;
    dcpU64 weight;
    dcpU64 value;
    dcpU64 totalWeight;
    dcpI32 decodedSymbol;
    dcpSize index;
    DCP_NgramContext *context;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL || allocator == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBits64(input, 8, &readValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (readValue < 1U || readValue > DCP_NGRAM_MAX_ORDER)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    decodedOrder = (dcpU32)readValue;
    dcpNgramMapInit(&map, allocator);
    status = dcpCtxArithDecoderInit(&decoder, input);
    if (status != DCP_OK)
    {
        dcpNgramMapFree(&map);
        return status;
    }
    history = 0;
    historyLength = 0;
    for (index = 0; index < outputLength; index++)
    {
        key = dcpNgramContextKey(history, historyLength, decodedOrder);
        status = dcpNgramMapGet(&map, key, &context);
        if (status != DCP_OK)
        {
            dcpNgramMapFree(&map);
            return status;
        }
        totalWeight = (dcpU64)context->total + (dcpU64)DCP_NGRAM_SYMBOL_COUNT;
        if (!dcpCtxArithDecoderValue(&decoder, totalWeight, &value) || value >= totalWeight)
        {
            dcpNgramMapFree(&map);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        decodedSymbol = -1;
        cumulative = 0;
        for (candidate = 0; candidate < DCP_NGRAM_SYMBOL_COUNT; candidate++)
        {
            weight = (dcpU64)context->counts[candidate] + 1;
            next = cumulative + weight;
            if (value < next)
            {
                decodedSymbol = (dcpI32)candidate;
                status = dcpCtxArithDecoderUpdate(&decoder, cumulative, next, totalWeight);
                if (status != DCP_OK)
                {
                    dcpNgramMapFree(&map);
                    return status;
                }
                break;
            }
            cumulative = next;
        }
        if (decodedSymbol < 0)
        {
            dcpNgramMapFree(&map);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        dcpNgramContextIncrement(context, (dcpU32)decodedSymbol);
        status = DCP_BitOutputWriteByte(output, (dcpU8)decodedSymbol);
        if (status != DCP_OK)
        {
            dcpNgramMapFree(&map);
            return status;
        }
        history = ((history << 8) | (dcpU64)decodedSymbol) & DCP_NGRAM_HISTORY_MASK;
        if (historyLength < DCP_NGRAM_MAX_ORDER)
        {
            historyLength++;
        }
    }
    dcpNgramMapFree(&map);
    return DCP_OK;
}

DCP_Status DCP_NgramDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    return DCP_NgramDecodeAlloc(input, output, outputLength, DCP_DefaultAllocator());
}
