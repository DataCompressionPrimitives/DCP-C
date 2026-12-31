#include "dcp/codes/fsst.h"

#include <stdlib.h>

#define DCP_FSST_MAX_SYMBOL_LENGTH 4
#define DCP_FSST_MAX_DICTIONARY_SIZE 255
#define DCP_FSST_ESCAPE_CODE 255
#define DCP_FSST_MAX_COUNT ((dcpSize)0x7FFFFFFF)

typedef struct DcpFsstMapEntry
{
    dcpU64 key;
    dcpU32 count;
} DcpFsstMapEntry;

typedef struct DcpFsstMap
{
    const DCP_Allocator *allocator;
    DcpFsstMapEntry *entries;
    dcpSize capacity;
    dcpSize count;
} DcpFsstMap;

typedef struct DcpFsstCandidate
{
    dcpU64 key;
    dcpU32 count;
} DcpFsstCandidate;

typedef struct DcpFsstSymbol
{
    dcpU8 length;
    dcpU8 bytes[4];
} DcpFsstSymbol;

static dcpU64 dcpFsstHash(dcpU64 key)
{
    dcpU64 value;

    value = key ^ (key >> 32);
    value = value * (dcpU64)2654435761U;
    value ^= value >> 16;
    return value;
}

static void dcpFsstMapInit(DcpFsstMap *map, const DCP_Allocator *allocator)
{
    map->allocator = allocator;
    map->entries = DCP_NULL;
    map->capacity = 0;
    map->count = 0;
}

static void dcpFsstMapFree(DcpFsstMap *map)
{
    if (map->entries != DCP_NULL)
    {
        DCP_AllocatorDeallocate(map->allocator, map->entries);
    }
    map->entries = DCP_NULL;
    map->capacity = 0;
    map->count = 0;
}

static DCP_Status dcpFsstMapReserve(DcpFsstMap *map, dcpSize capacity)
{
    DcpFsstMapEntry *entries;
    DcpFsstMapEntry *oldEntries;
    dcpSize oldCapacity;
    dcpSize index;
    dcpSize slot;
    dcpU64 key;

    if (capacity <= map->capacity)
    {
        return DCP_OK;
    }
    if (capacity > ((dcpSize)-1) / sizeof(DcpFsstMapEntry))
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    entries = (DcpFsstMapEntry *)DCP_AllocatorAllocate(map->allocator,
                                                       capacity * sizeof(DcpFsstMapEntry));
    if (entries == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < capacity; index++)
    {
        entries[index].key = 0;
        entries[index].count = 0;
    }
    oldEntries = map->entries;
    oldCapacity = map->capacity;
    if (oldEntries != DCP_NULL)
    {
        for (index = 0; index < oldCapacity; index++)
        {
            key = oldEntries[index].key;
            if (key != 0)
            {
                slot = (dcpSize)(dcpFsstHash(key) & (dcpU64)(capacity - 1));
                while (entries[slot].key != 0)
                {
                    slot = (slot + 1) & (capacity - 1);
                }
                entries[slot].key = key;
                entries[slot].count = oldEntries[index].count;
            }
        }
        DCP_AllocatorDeallocate(map->allocator, oldEntries);
    }
    map->entries = entries;
    map->capacity = capacity;
    return DCP_OK;
}

static DCP_Status dcpFsstMapAdd(DcpFsstMap *map, dcpU64 key)
{
    dcpSize slot;
    dcpSize nextCapacity;
    DCP_Status status;

    if (map->capacity == 0)
    {
        status = dcpFsstMapReserve(map, 64);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    if ((map->count + 1) * 4 >= map->capacity * 3)
    {
        nextCapacity = map->capacity * 2;
        if (nextCapacity < map->capacity)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        status = dcpFsstMapReserve(map, nextCapacity);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    slot = (dcpSize)(dcpFsstHash(key) & (dcpU64)(map->capacity - 1));
    while (map->entries[slot].key != 0 && map->entries[slot].key != key)
    {
        slot = (slot + 1) & (map->capacity - 1);
    }
    if (map->entries[slot].key == key)
    {
        map->entries[slot].count++;
    }
    else
    {
        map->entries[slot].key = key;
        map->entries[slot].count = 1;
        map->count++;
    }
    return DCP_OK;
}

static int dcpFsstCompare(const void *leftPointer, const void *rightPointer)
{
    const DcpFsstCandidate *left;
    const DcpFsstCandidate *right;
    dcpI64 leftLength;
    dcpI64 rightLength;
    dcpI64 leftPrimary;
    dcpI64 rightPrimary;

    left = (const DcpFsstCandidate *)leftPointer;
    right = (const DcpFsstCandidate *)rightPointer;
    leftLength = (dcpI64)(left->key >> 32);
    rightLength = (dcpI64)(right->key >> 32);
    leftPrimary = -((dcpI64)left->count * leftLength);
    rightPrimary = -((dcpI64)right->count * rightLength);
    if (leftPrimary < rightPrimary)
    {
        return -1;
    }
    if (leftPrimary > rightPrimary)
    {
        return 1;
    }
    if (left->key > right->key)
    {
        return -1;
    }
    if (left->key < right->key)
    {
        return 1;
    }
    return 0;
}

static dcpU64 dcpFsstSymbolKey(const DcpFsstSymbol *symbol)
{
    dcpU64 value;
    dcpU32 index;

    value = 0;
    for (index = 0; index < (dcpU32)symbol->length; index++)
    {
        value = (value << 8) | (dcpU64)symbol->bytes[index];
    }
    return ((dcpU64)symbol->length << 32) | value;
}

static dcpU64 dcpFsstBytesKey(const dcpU8 *bytes, dcpSize position, dcpSize length)
{
    dcpU64 value;
    dcpSize index;

    value = 0;
    for (index = 0; index < length; index++)
    {
        value = (value << 8) | (dcpU64)bytes[position + index];
    }
    return ((dcpU64)length << 32) | value;
}

static void dcpFsstSymbolFromKey(DcpFsstSymbol *symbol, dcpU64 key)
{
    dcpU32 length;
    dcpU64 value;
    dcpU32 index;

    length = (dcpU32)(key >> 32);
    value = key & (dcpU64)0xFFFFFFFFU;
    symbol->length = (dcpU8)length;
    for (index = 0; index < length; index++)
    {
        symbol->bytes[index] = (dcpU8)((value >> (8 * (length - 1 - index))) & (dcpU64)0xFF);
    }
}

DCP_Status DCP_FsstEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                          const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_Status status;
    dcpU8 *bytes;
    DcpFsstMap map;
    DcpFsstCandidate *candidates;
    DcpFsstSymbol *dictionary;
    dcpSize candidateCount;
    dcpSize dictSize;
    dcpSize index;
    dcpSize position;
    dcpSize positionInTable;
    dcpSize maximumLength;
    dcpSize lengthTry;
    dcpSize symbolLength;
    dcpSize bestLength;
    dcpSize bestCode;
    dcpBool found;
    dcpU64 value;
    dcpU64 key;
    dcpU8 codeByte;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length > DCP_FSST_MAX_COUNT)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    bytes = DCP_NULL;
    candidates = DCP_NULL;
    dictionary = DCP_NULL;
    dcpFsstMapInit(&map, selected);
    status = DCP_OK;
    bytes = (dcpU8 *)DCP_AllocatorAllocate(selected, length);
    if (bytes == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    status = DCP_BitInputReadBytes(input, bytes, length);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    position = 0;
    while (position < length)
    {
        maximumLength = length - position;
        if (maximumLength > DCP_FSST_MAX_SYMBOL_LENGTH)
        {
            maximumLength = DCP_FSST_MAX_SYMBOL_LENGTH;
        }
        value = 0;
        for (lengthTry = 1; lengthTry <= maximumLength; lengthTry++)
        {
            value = (value << 8) | (dcpU64)bytes[position + lengthTry - 1];
            key = ((dcpU64)lengthTry << 32) | value;
            status = dcpFsstMapAdd(&map, key);
            if (status != DCP_OK)
            {
                goto cleanup;
            }
        }
        position++;
    }
    candidateCount = map.count;
    if (candidateCount == 0)
    {
        status = DCP_ERROR_INTERNAL;
        goto cleanup;
    }
    if (candidateCount > ((dcpSize)-1) / sizeof(DcpFsstCandidate))
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    candidates = (DcpFsstCandidate *)DCP_AllocatorAllocate(selected, candidateCount *
                                                                         sizeof(DcpFsstCandidate));
    if (candidates == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    positionInTable = 0;
    for (index = 0; index < map.capacity; index++)
    {
        if (map.entries[index].key != 0)
        {
            candidates[positionInTable].key = map.entries[index].key;
            candidates[positionInTable].count = map.entries[index].count;
            positionInTable++;
        }
    }
    qsort(candidates, candidateCount, sizeof(DcpFsstCandidate), dcpFsstCompare);
    dictSize = candidateCount;
    if (dictSize > DCP_FSST_MAX_DICTIONARY_SIZE)
    {
        dictSize = DCP_FSST_MAX_DICTIONARY_SIZE;
    }
    dictionary = (DcpFsstSymbol *)DCP_AllocatorAllocate(selected, dictSize * sizeof(DcpFsstSymbol));
    if (dictionary == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (index = 0; index < dictSize; index++)
    {
        dcpFsstSymbolFromKey(&dictionary[index], candidates[index].key);
    }
    status = DCP_BitOutputWriteByte(output, (dcpU8)dictSize);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    for (index = 0; index < dictSize; index++)
    {
        status = DCP_BitOutputWriteByte(output, dictionary[index].length);
        if (status != DCP_OK)
        {
            goto cleanup;
        }
        status = DCP_BitOutputWriteBytes(output, dictionary[index].bytes,
                                         (dcpSize)dictionary[index].length);
        if (status != DCP_OK)
        {
            goto cleanup;
        }
    }
    position = 0;
    while (position < length)
    {
        maximumLength = length - position;
        if (maximumLength > DCP_FSST_MAX_SYMBOL_LENGTH)
        {
            maximumLength = DCP_FSST_MAX_SYMBOL_LENGTH;
        }
        bestCode = 0;
        bestLength = 0;
        found = DCP_FALSE;
        for (lengthTry = maximumLength; lengthTry > 0 && found == DCP_FALSE; lengthTry--)
        {
            key = dcpFsstBytesKey(bytes, position, lengthTry);
            for (index = 0; index < dictSize; index++)
            {
                symbolLength = (dcpSize)dictionary[index].length;
                if (symbolLength == lengthTry && dcpFsstSymbolKey(&dictionary[index]) == key)
                {
                    bestCode = index;
                    bestLength = lengthTry;
                    found = DCP_TRUE;
                    break;
                }
            }
        }
        if (found != DCP_FALSE)
        {
            codeByte = (dcpU8)bestCode;
            status = DCP_BitOutputWriteByte(output, codeByte);
            if (status != DCP_OK)
            {
                goto cleanup;
            }
            position += bestLength;
        }
        else
        {
            status = DCP_BitOutputWriteByte(output, (dcpU8)DCP_FSST_ESCAPE_CODE);
            if (status != DCP_OK)
            {
                goto cleanup;
            }
            status = DCP_BitOutputWriteByte(output, bytes[position]);
            if (status != DCP_OK)
            {
                goto cleanup;
            }
            position++;
        }
    }
cleanup:
    dcpFsstMapFree(&map);
    if (candidates != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, candidates);
    }
    if (dictionary != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, dictionary);
    }
    if (bytes != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, bytes);
    }
    return status;
}

DCP_Status DCP_FsstDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                          const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_Status status;
    DcpFsstSymbol *dictionary;
    dcpU8 dictionarySize;
    dcpU8 code;
    dcpU8 literal;
    dcpSize codeIndex;
    dcpSize produced;
    dcpSize symbolLength;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dictionary = DCP_NULL;
    status = DCP_OK;
    status = DCP_BitInputReadByte(input, &dictionarySize);
    if (status != DCP_OK)
    {
        return status;
    }
    dictionary = (DcpFsstSymbol *)DCP_AllocatorAllocate(selected, DCP_FSST_MAX_DICTIONARY_SIZE *
                                                                      sizeof(DcpFsstSymbol));
    if (dictionary == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (codeIndex = 0; codeIndex < (dcpSize)dictionarySize; codeIndex++)
    {
        status = DCP_BitInputReadByte(input, &dictionary[codeIndex].length);
        if (status != DCP_OK)
        {
            goto cleanup;
        }
        if (dictionary[codeIndex].length < 1 ||
            dictionary[codeIndex].length > DCP_FSST_MAX_SYMBOL_LENGTH)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            goto cleanup;
        }
        status = DCP_BitInputReadBytes(input, dictionary[codeIndex].bytes,
                                       (dcpSize)dictionary[codeIndex].length);
        if (status != DCP_OK)
        {
            goto cleanup;
        }
    }
    produced = 0;
    while (produced < length)
    {
        status = DCP_BitInputReadByte(input, &code);
        if (status != DCP_OK)
        {
            goto cleanup;
        }
        if (code == DCP_FSST_ESCAPE_CODE)
        {
            status = DCP_BitInputReadByte(input, &literal);
            if (status != DCP_OK)
            {
                goto cleanup;
            }
            status = DCP_BitOutputWriteByte(output, literal);
            if (status != DCP_OK)
            {
                goto cleanup;
            }
            produced++;
        }
        else if ((dcpSize)code < (dcpSize)dictionarySize)
        {
            symbolLength = (dcpSize)dictionary[code].length;
            if (symbolLength > length - produced)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                goto cleanup;
            }
            status = DCP_BitOutputWriteBytes(output, dictionary[code].bytes, symbolLength);
            if (status != DCP_OK)
            {
                goto cleanup;
            }
            produced += symbolLength;
        }
        else
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            goto cleanup;
        }
    }
cleanup:
    if (dictionary != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, dictionary);
    }
    return status;
}
