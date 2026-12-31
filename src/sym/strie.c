#include "dcp/sym/strie.h"

#include "dcp/obj/text.h"
#include "dcp/prim/unsigned.h"

#include <string.h>

typedef struct dcpStringTrieWord
{
    char *text;
    dcpSize length;
} dcpStringTrieWord;

struct DCP_StringTrie
{
    const DCP_Allocator *allocator;
    DCP_Trie *trie;
    dcpStringTrieWord *words;
    dcpSize wordCount;
    dcpSize wordCapacity;
};

static DCP_Status dcpStringTrieSelectAllocator(const DCP_Allocator *requested,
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

static DCP_Status dcpStringTrieNormalize(const char *text, dcpSize length,
                                         const DCP_Allocator *allocator, char **outText,
                                         dcpSize *outLength)
{
    dcpSize required;
    dcpSize written;
    char *buffer;
    DCP_Status status;

    required = 0;
    status = DCP_TextDecodeUtf8((const dcpU8 *)text, length, DCP_NULL, 0, &required);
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
    status = DCP_TextDecodeUtf8((const dcpU8 *)text, length, buffer, required + 1, &written);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, buffer);
        return status;
    }
    *outText = buffer;
    *outLength = written;
    return DCP_OK;
}

static DCP_Status dcpStringTrieTokenize(const char *text, dcpSize length,
                                        const DCP_Allocator *allocator, dcpI32 **tokensOut,
                                        dcpSize *countOut)
{
    const dcpU8 *bytes;
    dcpI32 *tokens;
    dcpSize index;
    dcpSize count;
    dcpSize step;
    dcpU32 codePoint;
    dcpU8 first;

    bytes = (const dcpU8 *)text;
    tokens = DCP_NULL;
    if (length != 0)
    {
        if (length > ((dcpSize)-1) / sizeof(dcpI32))
        {
            return DCP_ERROR_OVERFLOW;
        }
        tokens = (dcpI32 *)DCP_AllocatorAllocate(allocator, length * sizeof(dcpI32));
        if (tokens == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    index = 0;
    count = 0;
    while (index < length)
    {
        first = bytes[index];
        if (first < 0x80U)
        {
            codePoint = (dcpU32)first;
            step = 1;
        }
        else if ((first & 0xE0U) == 0xC0U)
        {
            codePoint = ((dcpU32)(first & 0x1FU) << 6) | ((dcpU32)bytes[index + 1] & 0x3FU);
            step = 2;
        }
        else if ((first & 0xF0U) == 0xE0U)
        {
            codePoint = ((dcpU32)(first & 0x0FU) << 12) |
                        (((dcpU32)bytes[index + 1] & 0x3FU) << 6) |
                        ((dcpU32)bytes[index + 2] & 0x3FU);
            step = 3;
        }
        else
        {
            codePoint =
                ((dcpU32)(first & 0x07U) << 18) | (((dcpU32)bytes[index + 1] & 0x3FU) << 12) |
                (((dcpU32)bytes[index + 2] & 0x3FU) << 6) | ((dcpU32)bytes[index + 3] & 0x3FU);
            step = 4;
        }
        tokens[count] = (dcpI32)codePoint;
        count++;
        index += step;
    }
    *tokensOut = tokens;
    *countOut = count;
    return DCP_OK;
}

static DCP_Status dcpStringTrieReserve(DCP_StringTrie *trie, dcpSize required)
{
    dcpStringTrieWord *words;
    dcpSize newCapacity;
    dcpSize index;

    if (required <= trie->wordCapacity)
    {
        return DCP_OK;
    }
    if (required > ((dcpSize)-1) / sizeof(dcpStringTrieWord))
    {
        return DCP_ERROR_OVERFLOW;
    }
    newCapacity = trie->wordCapacity == 0 ? (dcpSize)8 : trie->wordCapacity;
    while (newCapacity < required)
    {
        if (newCapacity > ((dcpSize)-1) / 2)
        {
            newCapacity = required;
            break;
        }
        newCapacity *= 2;
    }
    words = (dcpStringTrieWord *)DCP_AllocatorAllocate(trie->allocator,
                                                       newCapacity * sizeof(dcpStringTrieWord));
    if (words == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < trie->wordCount; index++)
    {
        words[index] = trie->words[index];
    }
    if (trie->words != DCP_NULL)
    {
        DCP_AllocatorDeallocate(trie->allocator, trie->words);
    }
    trie->words = words;
    trie->wordCapacity = newCapacity;
    return DCP_OK;
}

static dcpBool dcpStringTrieHasWord(const DCP_StringTrie *trie, const char *text, dcpSize length)
{
    dcpSize index;

    for (index = 0; index < trie->wordCount; index++)
    {
        if (trie->words[index].length == length &&
            (length == 0 || memcmp(trie->words[index].text, text, length) == 0))
        {
            return DCP_TRUE;
        }
    }
    return DCP_FALSE;
}

DCP_Status DCP_StringTrieCreate(DCP_StringTrie **out, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_StringTrie *trie;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = dcpStringTrieSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    trie = (DCP_StringTrie *)DCP_AllocatorAllocate(selected, sizeof(DCP_StringTrie));
    if (trie == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    trie->allocator = selected;
    trie->trie = DCP_NULL;
    trie->words = DCP_NULL;
    trie->wordCount = 0;
    trie->wordCapacity = 0;
    status = DCP_TrieCreate(&trie->trie, selected);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, trie);
        return status;
    }
    *out = trie;
    return DCP_OK;
}

void DCP_StringTrieDestroy(DCP_StringTrie *trie)
{
    dcpSize index;

    if (trie == DCP_NULL)
    {
        return;
    }
    if (trie->trie != DCP_NULL)
    {
        DCP_TrieDestroy(trie->trie);
    }
    for (index = 0; index < trie->wordCount; index++)
    {
        if (trie->words[index].text != DCP_NULL)
        {
            DCP_AllocatorDeallocate(trie->allocator, trie->words[index].text);
        }
    }
    if (trie->words != DCP_NULL)
    {
        DCP_AllocatorDeallocate(trie->allocator, trie->words);
    }
    DCP_AllocatorDeallocate(trie->allocator, trie);
}

DCP_Status DCP_StringTrieInsertN(DCP_StringTrie *trie, const char *word, dcpSize length)
{
    static const dcpI32 dummy = 0;
    char *normalized = DCP_NULL;
    dcpSize normalizedLength = 0;
    dcpI32 *tokens;
    dcpSize tokenCount;
    const dcpI32 *tokenPointer;
    dcpBool existing;
    char *copy;
    DCP_Status status;

    if (trie == DCP_NULL || word == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpStringTrieNormalize(word, length, trie->allocator, &normalized, &normalizedLength);
    if (status != DCP_OK)
    {
        return status;
    }
    status =
        dcpStringTrieTokenize(normalized, normalizedLength, trie->allocator, &tokens, &tokenCount);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(trie->allocator, normalized);
        return status;
    }
    existing = dcpStringTrieHasWord(trie, normalized, normalizedLength);
    copy = DCP_NULL;
    if (existing == 0)
    {
        if (trie->wordCount > (dcpSize)0x7FFFFFFF)
        {
            if (tokens != DCP_NULL)
            {
                DCP_AllocatorDeallocate(trie->allocator, tokens);
            }
            DCP_AllocatorDeallocate(trie->allocator, normalized);
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        status = dcpStringTrieReserve(trie, trie->wordCount + 1);
        if (status != DCP_OK)
        {
            if (tokens != DCP_NULL)
            {
                DCP_AllocatorDeallocate(trie->allocator, tokens);
            }
            DCP_AllocatorDeallocate(trie->allocator, normalized);
            return status;
        }
        if (normalizedLength == (dcpSize)-1)
        {
            if (tokens != DCP_NULL)
            {
                DCP_AllocatorDeallocate(trie->allocator, tokens);
            }
            DCP_AllocatorDeallocate(trie->allocator, normalized);
            return DCP_ERROR_OVERFLOW;
        }
        copy = (char *)DCP_AllocatorAllocate(trie->allocator, normalizedLength + 1);
        if (copy == DCP_NULL)
        {
            if (tokens != DCP_NULL)
            {
                DCP_AllocatorDeallocate(trie->allocator, tokens);
            }
            DCP_AllocatorDeallocate(trie->allocator, normalized);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        if (normalizedLength != 0)
        {
            memcpy(copy, normalized, normalizedLength);
        }
        copy[normalizedLength] = '\0';
    }
    tokenPointer = tokenCount == 0 ? &dummy : tokens;
    status = DCP_TrieInsert(trie->trie, tokenPointer, tokenCount, -1);
    if (tokens != DCP_NULL)
    {
        DCP_AllocatorDeallocate(trie->allocator, tokens);
    }
    DCP_AllocatorDeallocate(trie->allocator, normalized);
    if (status != DCP_OK)
    {
        if (copy != DCP_NULL)
        {
            DCP_AllocatorDeallocate(trie->allocator, copy);
        }
        return status;
    }
    if (existing == 0)
    {
        trie->words[trie->wordCount].text = copy;
        trie->words[trie->wordCount].length = normalizedLength;
        trie->wordCount++;
    }
    return DCP_OK;
}

DCP_Status DCP_StringTrieInsert(DCP_StringTrie *trie, const char *word)
{
    if (trie == DCP_NULL || word == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_StringTrieInsertN(trie, word, (dcpSize)strlen(word));
}

DCP_Status DCP_StringTrieContains(const DCP_StringTrie *trie, const char *word, dcpBool *contains)
{
    static const dcpI32 dummy = 0;
    char *normalized = DCP_NULL;
    dcpSize normalizedLength = 0;
    dcpI32 *tokens;
    dcpSize tokenCount;
    const dcpI32 *tokenPointer;
    DCP_Status status;

    if (trie == DCP_NULL || contains == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (word == DCP_NULL)
    {
        *contains = DCP_FALSE;
        return DCP_OK;
    }
    status = dcpStringTrieNormalize(word, (dcpSize)strlen(word), trie->allocator, &normalized,
                                    &normalizedLength);
    if (status != DCP_OK)
    {
        return status;
    }
    status =
        dcpStringTrieTokenize(normalized, normalizedLength, trie->allocator, &tokens, &tokenCount);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(trie->allocator, normalized);
        return status;
    }
    DCP_AllocatorDeallocate(trie->allocator, normalized);
    tokenPointer = tokenCount == 0 ? &dummy : tokens;
    status = DCP_TrieContains(trie->trie, tokenPointer, tokenCount, contains);
    if (tokens != DCP_NULL)
    {
        DCP_AllocatorDeallocate(trie->allocator, tokens);
    }
    return status;
}

DCP_Status DCP_StringTrieStartsWith(const DCP_StringTrie *trie, const char *prefix,
                                    dcpBool *startsWith)
{
    static const dcpI32 dummy = 0;
    char *normalized = DCP_NULL;
    dcpSize normalizedLength = 0;
    dcpI32 *tokens;
    dcpSize tokenCount;
    const dcpI32 *tokenPointer;
    DCP_Status status;

    if (trie == DCP_NULL || startsWith == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (prefix == DCP_NULL)
    {
        *startsWith = DCP_FALSE;
        return DCP_OK;
    }
    status = dcpStringTrieNormalize(prefix, (dcpSize)strlen(prefix), trie->allocator, &normalized,
                                    &normalizedLength);
    if (status != DCP_OK)
    {
        return status;
    }
    status =
        dcpStringTrieTokenize(normalized, normalizedLength, trie->allocator, &tokens, &tokenCount);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(trie->allocator, normalized);
        return status;
    }
    DCP_AllocatorDeallocate(trie->allocator, normalized);
    tokenPointer = tokenCount == 0 ? &dummy : tokens;
    status = DCP_TrieStartsWith(trie->trie, tokenPointer, tokenCount, startsWith);
    if (tokens != DCP_NULL)
    {
        DCP_AllocatorDeallocate(trie->allocator, tokens);
    }
    return status;
}

DCP_Status DCP_StringTrieCodeFor(const DCP_StringTrie *trie, const char *word, dcpI32 *code)
{
    static const dcpI32 dummy = 0;
    char *normalized = DCP_NULL;
    dcpSize normalizedLength = 0;
    dcpI32 *tokens;
    dcpSize tokenCount;
    const dcpI32 *tokenPointer;
    DCP_Status status;

    if (trie == DCP_NULL || code == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (word == DCP_NULL)
    {
        *code = -1;
        return DCP_OK;
    }
    status = dcpStringTrieNormalize(word, (dcpSize)strlen(word), trie->allocator, &normalized,
                                    &normalizedLength);
    if (status != DCP_OK)
    {
        return status;
    }
    status =
        dcpStringTrieTokenize(normalized, normalizedLength, trie->allocator, &tokens, &tokenCount);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(trie->allocator, normalized);
        return status;
    }
    DCP_AllocatorDeallocate(trie->allocator, normalized);
    tokenPointer = tokenCount == 0 ? &dummy : tokens;
    status = DCP_TrieCodeFor(trie->trie, tokenPointer, tokenCount, code);
    if (tokens != DCP_NULL)
    {
        DCP_AllocatorDeallocate(trie->allocator, tokens);
    }
    return status;
}

DCP_Status DCP_StringTrieClear(DCP_StringTrie *trie)
{
    dcpSize index;
    DCP_Status status;

    if (trie == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_TrieClear(trie->trie);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < trie->wordCount; index++)
    {
        if (trie->words[index].text != DCP_NULL)
        {
            DCP_AllocatorDeallocate(trie->allocator, trie->words[index].text);
        }
    }
    trie->wordCount = 0;
    return DCP_OK;
}

DCP_Status DCP_StringTrieSize(const DCP_StringTrie *trie, dcpSize *size)
{
    if (trie == DCP_NULL || size == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_TrieSize(trie->trie, size);
}

DCP_Status DCP_StringTrieWordAt(const DCP_StringTrie *trie, dcpSize ordinal, const char **word,
                                dcpSize *length)
{
    if (trie == DCP_NULL || word == DCP_NULL || ordinal >= trie->wordCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *word = trie->words[ordinal].text;
    if (length != DCP_NULL)
    {
        *length = trie->words[ordinal].length;
    }
    return DCP_OK;
}

DCP_Status DCP_StringTrieWrite(const DCP_StringTrie *trie, DCP_BitOutput *output)
{
    dcpSize index;
    DCP_Status status;

    if (trie == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (trie->wordCount > (dcpSize)0x7FFFFFFF)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_UnsignedIntegerWrite(output, 32, (dcpU64)trie->wordCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < trie->wordCount; index++)
    {
        status = DCP_UnsignedIntegerWrite(output, 32, (dcpU64)trie->words[index].length);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteBytes(output, (const dcpU8 *)trie->words[index].text,
                                         trie->words[index].length);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_StringTrieRead(DCP_StringTrie **out, const DCP_Allocator *allocator,
                              DCP_BitInput *input)
{
    static const char empty = '\0';
    dcpU64 countValue;
    dcpU64 byteLengthValue;
    dcpSize count;
    dcpSize index;
    dcpSize byteLength;
    dcpSize byteIndex;
    dcpU8 *raw;
    dcpU8 byte;
    DCP_StringTrie *trie;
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
    status = DCP_StringTrieCreate(&trie, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < count; index++)
    {
        status = DCP_UnsignedIntegerRead(input, 32, &byteLengthValue);
        if (status != DCP_OK)
        {
            DCP_StringTrieDestroy(trie);
            return status;
        }
        if (byteLengthValue > (dcpU64)0x7FFFFFFF)
        {
            DCP_StringTrieDestroy(trie);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        byteLength = (dcpSize)byteLengthValue;
        raw = DCP_NULL;
        if (byteLength != 0)
        {
            raw = (dcpU8 *)DCP_AllocatorAllocate(trie->allocator, byteLength);
            if (raw == DCP_NULL)
            {
                DCP_StringTrieDestroy(trie);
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
                    DCP_AllocatorDeallocate(trie->allocator, raw);
                }
                DCP_StringTrieDestroy(trie);
                return status;
            }
            raw[byteIndex] = byte;
        }
        status =
            DCP_StringTrieInsertN(trie, raw == DCP_NULL ? &empty : (const char *)raw, byteLength);
        if (raw != DCP_NULL)
        {
            DCP_AllocatorDeallocate(trie->allocator, raw);
        }
        if (status != DCP_OK)
        {
            DCP_StringTrieDestroy(trie);
            return status;
        }
    }
    *out = trie;
    return DCP_OK;
}
