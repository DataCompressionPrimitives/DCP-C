#include "dcp/codes/lzw.h"

#include "dcp/alloc.h"

#define DCP_LZW_MAX_LENGTH ((dcpU64)2147483647)
#define DCP_LZW_CODE_BITS 12u
#define DCP_LZW_CLEAR_CODE 256u
#define DCP_LZW_END_CODE 257u
#define DCP_LZW_FIRST_CODE 258u
#define DCP_LZW_MAXIMUM_CODE 4096u
#define DCP_LZW_HASH_BITS 13u
#define DCP_LZW_HASH_SIZE 8192u
#define DCP_LZW_HASH_MASK 8191u
#define DCP_LZW_EMPTY_PREFIX 0xFFFFu

typedef struct DCP_LzwEncodeTable
{
    dcpU16 keyPrefix[DCP_LZW_HASH_SIZE];
    dcpU8 keyByte[DCP_LZW_HASH_SIZE];
    dcpU16 code[DCP_LZW_HASH_SIZE];
} DCP_LzwEncodeTable;

typedef struct DCP_LzwDecodeTable
{
    dcpU16 prefix[DCP_LZW_MAXIMUM_CODE];
    dcpU8 suffix[DCP_LZW_MAXIMUM_CODE];
    dcpU8 firstByte[DCP_LZW_MAXIMUM_CODE];
    dcpU16 length[DCP_LZW_MAXIMUM_CODE];
    dcpU8 stack[DCP_LZW_MAXIMUM_CODE];
} DCP_LzwDecodeTable;

static dcpU32 dcpLzwHashKey(dcpU16 prefix, dcpU8 byte)
{
    dcpU32 key;

    key = ((dcpU32)prefix << 8) | (dcpU32)byte;
    key = key * (dcpU32)2654435761UL;
    return (key >> (32u - DCP_LZW_HASH_BITS)) & DCP_LZW_HASH_MASK;
}

static void dcpLzwEncodeReset(DCP_LzwEncodeTable *table)
{
    dcpU32 index;

    for (index = 0; index < DCP_LZW_HASH_SIZE; index++)
    {
        table->keyPrefix[index] = DCP_LZW_EMPTY_PREFIX;
    }
}

static dcpBool dcpLzwEncodeLookup(const DCP_LzwEncodeTable *table, dcpU16 prefix, dcpU8 byte,
                                  dcpU16 *code)
{
    dcpU32 slot;

    slot = dcpLzwHashKey(prefix, byte);
    while (table->keyPrefix[slot] != DCP_LZW_EMPTY_PREFIX)
    {
        if (table->keyPrefix[slot] == prefix && table->keyByte[slot] == byte)
        {
            *code = table->code[slot];
            return DCP_TRUE;
        }
        slot = (slot + 1u) & DCP_LZW_HASH_MASK;
    }
    return DCP_FALSE;
}

static void dcpLzwEncodeInsert(DCP_LzwEncodeTable *table, dcpU16 prefix, dcpU8 byte, dcpU16 code)
{
    dcpU32 slot;

    slot = dcpLzwHashKey(prefix, byte);
    while (table->keyPrefix[slot] != DCP_LZW_EMPTY_PREFIX)
    {
        slot = (slot + 1u) & DCP_LZW_HASH_MASK;
    }
    table->keyPrefix[slot] = prefix;
    table->keyByte[slot] = byte;
    table->code[slot] = code;
}

DCP_Status DCP_LzwEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    const DCP_Allocator *allocator;
    DCP_LzwEncodeTable *table;
    dcpU8 byte;
    dcpU16 currentCode;
    dcpU16 foundCode;
    dcpU16 nextCode;
    dcpSize index;
    dcpBool hasPhrase;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)inputLength > DCP_LZW_MAX_LENGTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    allocator = DCP_DefaultAllocator();
    table = (DCP_LzwEncodeTable *)DCP_AllocatorAllocate(allocator, sizeof(DCP_LzwEncodeTable));
    if (table == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    dcpLzwEncodeReset(table);
    nextCode = DCP_LZW_FIRST_CODE;
    currentCode = 0;
    hasPhrase = DCP_FALSE;
    status = DCP_OK;
    for (index = 0; index < inputLength; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, table);
            return status;
        }
        if (!hasPhrase)
        {
            currentCode = (dcpU16)byte;
            hasPhrase = DCP_TRUE;
            continue;
        }
        if (dcpLzwEncodeLookup(table, currentCode, byte, &foundCode))
        {
            currentCode = foundCode;
            continue;
        }
        status = DCP_BitOutputWriteBits64(output, DCP_LZW_CODE_BITS, (dcpU64)currentCode);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, table);
            return status;
        }
        if (nextCode < DCP_LZW_MAXIMUM_CODE)
        {
            dcpLzwEncodeInsert(table, currentCode, byte, nextCode);
            nextCode++;
        }
        else
        {
            status =
                DCP_BitOutputWriteBits64(output, DCP_LZW_CODE_BITS, (dcpU64)DCP_LZW_CLEAR_CODE);
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(allocator, table);
                return status;
            }
            dcpLzwEncodeReset(table);
            nextCode = DCP_LZW_FIRST_CODE;
        }
        currentCode = (dcpU16)byte;
    }
    if (hasPhrase)
    {
        status = DCP_BitOutputWriteBits64(output, DCP_LZW_CODE_BITS, (dcpU64)currentCode);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, table);
            return status;
        }
    }
    status = DCP_BitOutputWriteBits64(output, DCP_LZW_CODE_BITS, (dcpU64)DCP_LZW_END_CODE);
    DCP_AllocatorDeallocate(allocator, table);
    return status;
}

DCP_Status DCP_LzwDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    const DCP_Allocator *allocator;
    DCP_LzwDecodeTable *table;
    dcpU64 codeValue;
    dcpU16 code;
    dcpI32 previousCode;
    dcpU16 nextCode;
    dcpU16 addedCode;
    dcpU16 current;
    dcpU16 entryLength;
    dcpU8 entryFirst;
    dcpSize stackPosition;
    dcpSize produced;
    dcpSize index;
    dcpBool isSpecial;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (outputLength == 0)
    {
        return DCP_OK;
    }
    allocator = DCP_DefaultAllocator();
    table = (DCP_LzwDecodeTable *)DCP_AllocatorAllocate(allocator, sizeof(DCP_LzwDecodeTable));
    if (table == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < 256; index++)
    {
        table->prefix[index] = DCP_LZW_EMPTY_PREFIX;
        table->suffix[index] = (dcpU8)index;
        table->firstByte[index] = (dcpU8)index;
        table->length[index] = 1;
    }
    nextCode = DCP_LZW_FIRST_CODE;
    previousCode = -1;
    produced = 0;
    status = DCP_OK;
    for (;;)
    {
        status = DCP_BitInputReadBits64(input, DCP_LZW_CODE_BITS, &codeValue);
        if (status != DCP_OK)
        {
            break;
        }
        code = (dcpU16)codeValue;
        if (code == DCP_LZW_CLEAR_CODE)
        {
            nextCode = DCP_LZW_FIRST_CODE;
            previousCode = -1;
            continue;
        }
        if (code == DCP_LZW_END_CODE)
        {
            break;
        }
        if ((dcpU32)code > (dcpU32)nextCode)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            break;
        }
        isSpecial = (code == nextCode) ? DCP_TRUE : DCP_FALSE;
        if (isSpecial)
        {
            if (previousCode < 0)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            entryLength = (dcpU16)(table->length[(dcpU16)previousCode] + 1u);
            entryFirst = table->firstByte[(dcpU16)previousCode];
        }
        else if (code < 256)
        {
            entryLength = 1;
            entryFirst = (dcpU8)code;
        }
        else
        {
            entryLength = table->length[code];
            entryFirst = table->firstByte[code];
        }
        if (entryLength == 0 || entryLength > DCP_LZW_MAXIMUM_CODE)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            break;
        }
        if ((dcpSize)entryLength > outputLength - produced)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            break;
        }
        stackPosition = (dcpSize)entryLength;
        if (isSpecial)
        {
            stackPosition--;
            table->stack[stackPosition] = table->firstByte[(dcpU16)previousCode];
            current = (dcpU16)previousCode;
        }
        else
        {
            current = code;
        }
        while (current >= DCP_LZW_FIRST_CODE)
        {
            stackPosition--;
            table->stack[stackPosition] = table->suffix[current];
            current = table->prefix[current];
        }
        stackPosition--;
        table->stack[stackPosition] = (dcpU8)current;
        status = DCP_BitOutputWriteBytes(output, table->stack, (dcpSize)entryLength);
        if (status != DCP_OK)
        {
            break;
        }
        produced += (dcpSize)entryLength;
        if (previousCode >= 0 && nextCode < DCP_LZW_MAXIMUM_CODE)
        {
            addedCode = nextCode;
            table->prefix[addedCode] = (dcpU16)previousCode;
            table->suffix[addedCode] = entryFirst;
            table->firstByte[addedCode] = table->firstByte[(dcpU16)previousCode];
            table->length[addedCode] = (dcpU16)(table->length[(dcpU16)previousCode] + 1u);
            nextCode++;
        }
        previousCode = (dcpI32)code;
    }
    if (status == DCP_OK && produced != outputLength)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    DCP_AllocatorDeallocate(allocator, table);
    return status;
}
