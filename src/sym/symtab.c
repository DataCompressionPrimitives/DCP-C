#include "dcp/sym/symtab.h"

#include "dcp/obj/text.h"
#include "dcp/prim/unsigned.h"

#include <string.h>

typedef struct dcpSymbolTableEntry
{
    char *symbol;
    dcpSize length;
    dcpU64 occurrences;
} dcpSymbolTableEntry;

struct DCP_SymbolTable
{
    const DCP_Allocator *allocator;
    dcpSymbolTableEntry *entries;
    dcpSize count;
    dcpSize capacity;
};

static DCP_Status dcpSymbolTableSelectAllocator(const DCP_Allocator *requested,
                                                const DCP_Allocator **selected)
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

static dcpSize dcpSymbolTableFind(const DCP_SymbolTable *table, const char *symbol, dcpSize length,
                                  dcpBool *found)
{
    dcpSize index;

    for (index = 0; index < table->count; index++)
    {
        if (table->entries[index].length == length &&
            (length == 0 || memcmp(table->entries[index].symbol, symbol, length) == 0))
        {
            *found = DCP_TRUE;
            return index;
        }
    }
    *found = DCP_FALSE;
    return 0;
}

static DCP_Status dcpSymbolTableReserve(DCP_SymbolTable *table, dcpSize required)
{
    dcpSymbolTableEntry *entries;
    dcpSize newCapacity;
    dcpSize index;

    if (required <= table->capacity)
    {
        return DCP_OK;
    }
    if (required > ((dcpSize)-1) / sizeof(dcpSymbolTableEntry))
    {
        return DCP_ERROR_OVERFLOW;
    }
    newCapacity = table->capacity == 0 ? (dcpSize)8 : table->capacity;
    while (newCapacity < required)
    {
        if (newCapacity > ((dcpSize)-1) / 2)
        {
            newCapacity = required;
            break;
        }
        newCapacity *= 2;
    }
    entries = (dcpSymbolTableEntry *)DCP_AllocatorAllocate(
        table->allocator, newCapacity * sizeof(dcpSymbolTableEntry));
    if (entries == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < table->count; index++)
    {
        entries[index] = table->entries[index];
    }
    if (table->entries != DCP_NULL)
    {
        DCP_AllocatorDeallocate(table->allocator, table->entries);
    }
    table->entries = entries;
    table->capacity = newCapacity;
    return DCP_OK;
}

static DCP_Status dcpSymbolTableNormalize(const dcpU8 *raw, dcpSize rawLength,
                                          const DCP_Allocator *allocator, char **outText,
                                          dcpSize *outLength)
{
    static const dcpU8 empty = 0;
    const dcpU8 *source;
    dcpSize required;
    dcpSize written;
    char *buffer;
    DCP_Status status;

    source = raw == DCP_NULL ? &empty : raw;
    required = 0;
    status = DCP_TextDecodeUtf8(source, rawLength, DCP_NULL, 0, &required);
    if (status != DCP_ERROR_BUFFER_TOO_SMALL)
    {
        return status;
    }
    if (required == (dcpSize)-1)
    {
        return DCP_ERROR_OVERFLOW;
    }
    buffer = (char *)DCP_AllocatorAllocate(allocator, required + 1);
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    written = 0;
    status = DCP_TextDecodeUtf8(source, rawLength, buffer, required + 1, &written);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, buffer);
        return status;
    }
    *outText = buffer;
    *outLength = written;
    return DCP_OK;
}

DCP_Status DCP_SymbolTableCreate(DCP_SymbolTable **out, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_SymbolTable *table;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = dcpSymbolTableSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    table = (DCP_SymbolTable *)DCP_AllocatorAllocate(selected, sizeof(DCP_SymbolTable));
    if (table == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    table->allocator = selected;
    table->entries = DCP_NULL;
    table->count = 0;
    table->capacity = 0;
    *out = table;
    return DCP_OK;
}

void DCP_SymbolTableDestroy(DCP_SymbolTable *table)
{
    dcpSize index;

    if (table == DCP_NULL)
    {
        return;
    }
    for (index = 0; index < table->count; index++)
    {
        if (table->entries[index].symbol != DCP_NULL)
        {
            DCP_AllocatorDeallocate(table->allocator, table->entries[index].symbol);
        }
    }
    if (table->entries != DCP_NULL)
    {
        DCP_AllocatorDeallocate(table->allocator, table->entries);
    }
    DCP_AllocatorDeallocate(table->allocator, table);
}

DCP_Status DCP_SymbolTableAddN(DCP_SymbolTable *table, const char *symbol, dcpSize length,
                               dcpI32 *code)
{
    dcpBool found;
    dcpSize index;
    char *copy;
    DCP_Status status;

    if (table == DCP_NULL || symbol == DCP_NULL || code == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    index = dcpSymbolTableFind(table, symbol, length, &found);
    if (found != 0)
    {
        table->entries[index].occurrences++;
        *code = (dcpI32)index;
        return DCP_OK;
    }
    if (table->count > (dcpSize)0x7FFFFFFF)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == (dcpSize)-1)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpSymbolTableReserve(table, table->count + 1);
    if (status != DCP_OK)
    {
        return status;
    }
    copy = (char *)DCP_AllocatorAllocate(table->allocator, length + 1);
    if (copy == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    if (length != 0)
    {
        memcpy(copy, symbol, length);
    }
    copy[length] = '\0';
    index = table->count;
    table->entries[index].symbol = copy;
    table->entries[index].length = length;
    table->entries[index].occurrences = 1;
    table->count++;
    *code = (dcpI32)index;
    return DCP_OK;
}

DCP_Status DCP_SymbolTableAdd(DCP_SymbolTable *table, const char *symbol, dcpI32 *code)
{
    if (table == DCP_NULL || symbol == DCP_NULL || code == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_SymbolTableAddN(table, symbol, (dcpSize)strlen(symbol), code);
}

DCP_Status DCP_SymbolTableGetCodeN(const DCP_SymbolTable *table, const char *symbol, dcpSize length,
                                   dcpI32 *code, dcpBool *found)
{
    dcpBool present;
    dcpSize index;

    if (table == DCP_NULL || code == DCP_NULL || found == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (symbol == DCP_NULL)
    {
        *found = DCP_FALSE;
        return DCP_OK;
    }
    index = dcpSymbolTableFind(table, symbol, length, &present);
    if (present != 0)
    {
        *code = (dcpI32)index;
        *found = DCP_TRUE;
    }
    else
    {
        *found = DCP_FALSE;
    }
    return DCP_OK;
}

DCP_Status DCP_SymbolTableGetCode(const DCP_SymbolTable *table, const char *symbol, dcpI32 *code,
                                  dcpBool *found)
{
    if (table == DCP_NULL || code == DCP_NULL || found == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (symbol == DCP_NULL)
    {
        *found = DCP_FALSE;
        return DCP_OK;
    }
    return DCP_SymbolTableGetCodeN(table, symbol, (dcpSize)strlen(symbol), code, found);
}

DCP_Status DCP_SymbolTableGetSymbol(const DCP_SymbolTable *table, dcpI32 code, const char **symbol,
                                    dcpSize *length)
{
    if (table == DCP_NULL || symbol == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (code < 0 || (dcpSize)code >= table->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *symbol = table->entries[(dcpSize)code].symbol;
    if (length != DCP_NULL)
    {
        *length = table->entries[(dcpSize)code].length;
    }
    return DCP_OK;
}

DCP_Status DCP_SymbolTableGetOccurrences(const DCP_SymbolTable *table, dcpI32 code,
                                         dcpU64 *occurrences)
{
    if (table == DCP_NULL || occurrences == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (code < 0 || (dcpSize)code >= table->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *occurrences = table->entries[(dcpSize)code].occurrences;
    return DCP_OK;
}

DCP_Status DCP_SymbolTableSize(const DCP_SymbolTable *table, dcpSize *size)
{
    if (table == DCP_NULL || size == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *size = table->count;
    return DCP_OK;
}

DCP_Status DCP_SymbolTableWrite(const DCP_SymbolTable *table, DCP_BitOutput *output)
{
    dcpSize index;
    dcpSize byteIndex;
    DCP_Status status;

    if (table == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (table->count > (dcpSize)0x7FFFFFFF)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_UnsignedIntegerWrite(output, 32, (dcpU64)table->count);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < table->count; index++)
    {
        status = DCP_UnsignedIntegerWrite(output, 32, (dcpU64)table->entries[index].length);
        if (status != DCP_OK)
        {
            return status;
        }
        for (byteIndex = 0; byteIndex < table->entries[index].length; byteIndex++)
        {
            status = DCP_BitOutputWriteByte(output, (dcpU8)table->entries[index].symbol[byteIndex]);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        status = DCP_UnsignedIntegerWrite(output, 64, table->entries[index].occurrences);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_SymbolTableRead(DCP_SymbolTable **out, const DCP_Allocator *allocator,
                               DCP_BitInput *input)
{
    dcpU64 countValue;
    dcpU64 byteLengthValue;
    dcpU64 occurrenceValue;
    dcpSize count;
    dcpSize index;
    dcpSize byteLength;
    dcpSize byteIndex;
    dcpU8 *raw;
    dcpU8 byte;
    char *text;
    dcpSize textLength;
    dcpI32 code;
    DCP_SymbolTable *table;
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
    status = DCP_SymbolTableCreate(&table, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < count; index++)
    {
        status = DCP_UnsignedIntegerRead(input, 32, &byteLengthValue);
        if (status != DCP_OK)
        {
            DCP_SymbolTableDestroy(table);
            return status;
        }
        if (byteLengthValue > (dcpU64)0x7FFFFFFF)
        {
            DCP_SymbolTableDestroy(table);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        byteLength = (dcpSize)byteLengthValue;
        raw = DCP_NULL;
        if (byteLength != 0)
        {
            raw = (dcpU8 *)DCP_AllocatorAllocate(table->allocator, byteLength);
            if (raw == DCP_NULL)
            {
                DCP_SymbolTableDestroy(table);
                return DCP_ERROR_OUT_OF_MEMORY;
            }
        }
        for (byteIndex = 0; byteIndex < byteLength; byteIndex++)
        {
            status = DCP_BitInputReadByte(input, &byte);
            if (status != DCP_OK)
            {
                if (raw != DCP_NULL)
                {
                    DCP_AllocatorDeallocate(table->allocator, raw);
                }
                DCP_SymbolTableDestroy(table);
                return status;
            }
            raw[byteIndex] = byte;
        }
        status = DCP_UnsignedIntegerRead(input, 64, &occurrenceValue);
        if (status != DCP_OK)
        {
            if (raw != DCP_NULL)
            {
                DCP_AllocatorDeallocate(table->allocator, raw);
            }
            DCP_SymbolTableDestroy(table);
            return status;
        }
        text = DCP_NULL;
        textLength = 0;
        status = dcpSymbolTableNormalize(raw, byteLength, table->allocator, &text, &textLength);
        if (raw != DCP_NULL)
        {
            DCP_AllocatorDeallocate(table->allocator, raw);
        }
        if (status != DCP_OK)
        {
            DCP_SymbolTableDestroy(table);
            return status;
        }
        status = DCP_SymbolTableAddN(table, text, textLength, &code);
        DCP_AllocatorDeallocate(table->allocator, text);
        if (status != DCP_OK)
        {
            DCP_SymbolTableDestroy(table);
            return status;
        }
        table->entries[(dcpSize)code].occurrences = occurrenceValue;
    }
    *out = table;
    return DCP_OK;
}
