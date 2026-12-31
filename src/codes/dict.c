#include "dcp/codes/dict.h"

#include "dcp/io/bytearr.h"
#include "dcp/io/stream.h"
#include "internal/dict.h"

#include <stdlib.h>
#include <string.h>

#define DCP_DICT_BASE64_ALPHABET "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
#define DCP_DICT_WINDOW_SIZE 32u
#define DCP_DICT_ROLLING_BASE ((dcpU64)257)

typedef struct DcpDictionaryPrefix
{
    const dcpU8 *dictionary;
    dcpSize dictionaryLength;
    dcpSize dictionaryPosition;
    DCP_BitInput *remainingInput;
    dcpU64 consumed;
    dcpU64 totalLength;
    dcpBool failed;
} DcpDictionaryPrefix;

static DCP_Status dcpSharedHintTotalLength(const DCP_SharedDictionaryHint *hint,
                                           dcpU64 *totalLength)
{
    if (hint == DCP_NULL || hint->dictionary == DCP_NULL || totalLength == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)hint->dictionaryLength > DCP_U64_MAX - hint->contentLength)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *totalLength = (dcpU64)hint->dictionaryLength + hint->contentLength;
    if (*totalLength > (dcpU64)((dcpSize)-1))
    {
        return DCP_ERROR_OVERFLOW;
    }
    return DCP_OK;
}

DCP_Status DCP_SharedDictionaryHintInit(DCP_SharedDictionaryHint *hint, const dcpU8 *dictionary,
                                        dcpSize dictionaryLength, dcpU64 contentLength)
{
    DCP_Status status;

    if (hint == DCP_NULL || dictionary == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (contentLength > (dcpU64)DCP_I64_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)dictionaryLength > (dcpU64)DCP_I64_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_Sha256Digest(dictionary, dictionaryLength, hint->digest);
    if (status != DCP_OK)
    {
        return status;
    }
    hint->dictionary = dictionary;
    hint->dictionaryLength = dictionaryLength;
    hint->contentLength = contentLength;
    hint->ownsDictionary = DCP_FALSE;
    hint->allocator = DCP_NULL;
    return DCP_OK;
}

DCP_Status DCP_SharedDictionaryHintInitCopy(DCP_SharedDictionaryHint *hint, const dcpU8 *dictionary,
                                            dcpSize dictionaryLength, dcpU64 contentLength,
                                            const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpU8 *copy;
    dcpSize index;
    DCP_Status status;

    if (hint == DCP_NULL || dictionary == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)dictionaryLength > (dcpU64)DCP_I64_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (dictionaryLength == 0)
    {
        return DCP_SharedDictionaryHintInit(hint, dictionary, 0, contentLength);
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
    copy = (dcpU8 *)DCP_AllocatorAllocate(selected, dictionaryLength);
    if (copy == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < dictionaryLength; index++)
    {
        copy[index] = dictionary[index];
    }
    status = DCP_SharedDictionaryHintInit(hint, copy, dictionaryLength, contentLength);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, copy);
        return status;
    }
    hint->ownsDictionary = DCP_TRUE;
    hint->allocator = selected;
    return DCP_OK;
}

void DCP_SharedDictionaryHintDestroy(DCP_SharedDictionaryHint *hint)
{
    dcpSize index;

    if (hint == DCP_NULL)
    {
        return;
    }
    if (hint->ownsDictionary && hint->dictionary != DCP_NULL && hint->allocator != DCP_NULL)
    {
        DCP_AllocatorDeallocate(hint->allocator, (void *)hint->dictionary);
    }
    hint->dictionary = DCP_NULL;
    hint->dictionaryLength = 0;
    hint->contentLength = 0;
    hint->ownsDictionary = DCP_FALSE;
    hint->allocator = DCP_NULL;
    for (index = 0; index < (dcpSize)DCP_SHA256_DIGEST_SIZE; index++)
    {
        hint->digest[index] = 0;
    }
}

static dcpSize dcpDictionaryPrefixRead(void *userData, dcpU8 *destination, dcpSize capacity)
{
    DcpDictionaryPrefix *state;
    dcpSize produced;
    dcpU8 value;

    state = (DcpDictionaryPrefix *)userData;
    produced = 0;
    if (state->failed)
    {
        return 0;
    }
    while (produced < capacity && state->consumed < state->totalLength)
    {
        if (state->dictionaryPosition < state->dictionaryLength)
        {
            destination[produced] = state->dictionary[state->dictionaryPosition];
            state->dictionaryPosition++;
            state->consumed++;
            produced++;
        }
        else
        {
            if (DCP_BitInputReadByte(state->remainingInput, &value) != DCP_OK)
            {
                state->failed = DCP_TRUE;
                break;
            }
            destination[produced] = value;
            produced++;
            state->consumed++;
        }
    }
    return produced;
}

DCP_Status dcpDictionaryEncode(DCP_BitOutput *output, DCP_BitInput *input,
                               const DCP_SharedDictionaryHint *hint, DCP_DictionaryEncodeFn encode,
                               const dcpU8 *magic, dcpSize magicLength)
{
    dcpU64 totalLength;
    DcpDictionaryPrefix prefix;
    DCP_BitInput *composed;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || encode == DCP_NULL || magic == DCP_NULL ||
        hint == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpSharedHintTotalLength(hint, &totalLength);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBytes(output, magic, magicLength);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, hint->digest, (dcpSize)DCP_SHA256_DIGEST_SIZE);
    }
    if (status != DCP_OK)
    {
        return status;
    }
    prefix.dictionary = hint->dictionary;
    prefix.dictionaryLength = hint->dictionaryLength;
    prefix.dictionaryPosition = 0;
    prefix.remainingInput = input;
    prefix.consumed = 0;
    prefix.totalLength = totalLength;
    prefix.failed = DCP_FALSE;
    composed = DCP_NULL;
    status = DCP_CreateCallbackBitInput(&composed, dcpDictionaryPrefixRead, &prefix);
    if (status != DCP_OK)
    {
        return status;
    }
    status = encode(output, composed, (dcpSize)totalLength);
    DCP_DestroyBitInput(composed);
    return status;
}

DCP_Status dcpDictionaryDecode(DCP_BitInput *input, DCP_BitOutput *output,
                               const DCP_SharedDictionaryHint *hint, DCP_DictionaryDecodeFn decode,
                               const dcpU8 *magic, dcpSize magicLength)
{
    dcpU8 actualMagic[8];
    dcpU8 digest[DCP_SHA256_DIGEST_SIZE];
    dcpU64 totalLength;
    dcpSize index;
    dcpSize dataLength;
    dcpSize contentLength;
    const dcpU8 *data;
    const dcpU8 *contentData;
    dcpBool matches;
    DCP_BitOutput *decoded;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL || decode == DCP_NULL || magic == DCP_NULL ||
        hint == DCP_NULL || magicLength > 8)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpSharedHintTotalLength(hint, &totalLength);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBytes(input, actualMagic, magicLength);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < magicLength; index++)
    {
        if (actualMagic[index] != magic[index])
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    status = DCP_BitInputReadBytes(input, digest, (dcpSize)DCP_SHA256_DIGEST_SIZE);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_Sha256Matches(hint->digest, digest, (dcpSize)DCP_SHA256_DIGEST_SIZE, &matches);
    if (status != DCP_OK)
    {
        return status;
    }
    if (!matches)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    decoded = DCP_NULL;
    status = DCP_CreateByteArrayBitOutput(&decoded, DCP_DefaultAllocator());
    if (status != DCP_OK)
    {
        return status;
    }
    status = decode(input, decoded, (dcpSize)totalLength);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(decoded);
        return status;
    }
    data = DCP_BitOutputData(decoded);
    dataLength = DCP_BitOutputSize(decoded);
    if ((dcpU64)dataLength < (dcpU64)hint->dictionaryLength)
    {
        DCP_DestroyBitOutput(decoded);
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (index = 0; index < hint->dictionaryLength; index++)
    {
        if (data[index] != hint->dictionary[index])
        {
            DCP_DestroyBitOutput(decoded);
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    contentLength = dataLength - hint->dictionaryLength;
    if ((dcpU64)contentLength != hint->contentLength)
    {
        DCP_DestroyBitOutput(decoded);
        return DCP_ERROR_MALFORMED_INPUT;
    }
    contentData = DCP_NULL;
    if (contentLength != 0)
    {
        contentData = data + hint->dictionaryLength;
    }
    status = DCP_BitOutputWriteBytes(output, contentData, contentLength);
    DCP_DestroyBitOutput(decoded);
    return status;
}

static dcpSize dcpBase64Encode(const dcpU8 *data, dcpSize length, char *output)
{
    static const char alphabet[] = DCP_DICT_BASE64_ALPHABET;
    dcpSize index;
    dcpSize produced;
    dcpU32 value;
    dcpSize remaining;

    index = 0;
    produced = 0;
    while (index + 3 <= length)
    {
        value =
            ((dcpU32)data[index] << 16) | ((dcpU32)data[index + 1] << 8) | (dcpU32)data[index + 2];
        output[produced] = alphabet[(value >> 18) & 0x3Fu];
        output[produced + 1] = alphabet[(value >> 12) & 0x3Fu];
        output[produced + 2] = alphabet[(value >> 6) & 0x3Fu];
        output[produced + 3] = alphabet[value & 0x3Fu];
        produced += 4;
        index += 3;
    }
    remaining = length - index;
    if (remaining == 1)
    {
        value = (dcpU32)data[index] << 16;
        output[produced] = alphabet[(value >> 18) & 0x3Fu];
        output[produced + 1] = alphabet[(value >> 12) & 0x3Fu];
        output[produced + 2] = '=';
        output[produced + 3] = '=';
        produced += 4;
    }
    else if (remaining == 2)
    {
        value = ((dcpU32)data[index] << 16) | ((dcpU32)data[index + 1] << 8);
        output[produced] = alphabet[(value >> 18) & 0x3Fu];
        output[produced + 1] = alphabet[(value >> 12) & 0x3Fu];
        output[produced + 2] = alphabet[(value >> 6) & 0x3Fu];
        output[produced + 3] = '=';
        produced += 4;
    }
    return produced;
}

static dcpBool dcpBase64Decode(const char *text, dcpSize length, dcpU8 *output, dcpSize capacity,
                               dcpSize *outputLength)
{
    dcpSize padding;
    dcpSize bodyLength;
    dcpSize index;
    dcpSize produced;
    dcpU32 value;
    dcpU32 bits;
    dcpU32 symbol;
    char current;

    if (length == 0)
    {
        *outputLength = 0;
        return DCP_TRUE;
    }
    if ((length % 4u) == 1u)
    {
        return DCP_FALSE;
    }
    padding = 0;
    while (padding < length && text[length - 1 - padding] == '=')
    {
        padding++;
    }
    if (padding > 2u)
    {
        return DCP_FALSE;
    }
    if (padding > 0u && (length % 4u) != 0u)
    {
        return DCP_FALSE;
    }
    bodyLength = length - padding;
    value = 0;
    bits = 0;
    produced = 0;
    for (index = 0; index < bodyLength; index++)
    {
        current = text[index];
        if (current >= 'A' && current <= 'Z')
        {
            symbol = (dcpU32)(current - 'A');
        }
        else if (current >= 'a' && current <= 'z')
        {
            symbol = (dcpU32)(current - 'a') + 26u;
        }
        else if (current >= '0' && current <= '9')
        {
            symbol = (dcpU32)(current - '0') + 52u;
        }
        else if (current == '+')
        {
            symbol = 62u;
        }
        else if (current == '/')
        {
            symbol = 63u;
        }
        else
        {
            return DCP_FALSE;
        }
        value = (value << 6) | symbol;
        bits += 6u;
        if (bits >= 8u)
        {
            bits -= 8u;
            if (produced >= capacity)
            {
                return DCP_FALSE;
            }
            output[produced] = (dcpU8)((value >> bits) & 0xFFu);
            produced++;
            if (bits == 0u)
            {
                value = 0;
            }
            else
            {
                value &= ((1u << bits) - 1u);
            }
        }
    }
    *outputLength = produced;
    return DCP_TRUE;
}

DCP_Status DCP_AvailableDictionaryHeader(const dcpU8 *dictionary, dcpSize dictionaryLength,
                                         char *header, dcpSize headerCapacity)
{
    dcpU8 digest[DCP_SHA256_DIGEST_SIZE];
    dcpSize encodedLength;
    DCP_Status status;

    if (dictionary == DCP_NULL || header == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (headerCapacity < 47u)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    status = DCP_Sha256Digest(dictionary, dictionaryLength, digest);
    if (status != DCP_OK)
    {
        return status;
    }
    header[0] = ':';
    encodedLength = dcpBase64Encode(digest, (dcpSize)DCP_SHA256_DIGEST_SIZE, header + 1);
    header[1 + encodedLength] = ':';
    header[2 + encodedLength] = '\0';
    return DCP_OK;
}

DCP_Status DCP_MatchesAvailableDictionary(const char *header, const dcpU8 *dictionary,
                                          dcpSize dictionaryLength, dcpBool *matches)
{
    const char *start;
    const char *end;
    dcpSize length;
    dcpU8 digest[DCP_SHA256_DIGEST_SIZE];
    dcpU8 advertised[64];
    dcpSize advertisedLength;
    dcpSize index;
    DCP_Status status;

    if (header == DCP_NULL || dictionary == DCP_NULL || matches == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *matches = DCP_FALSE;
    status = DCP_Sha256Digest(dictionary, dictionaryLength, digest);
    if (status != DCP_OK)
    {
        return status;
    }
    start = header;
    end = header + strlen(header);
    while (start < end && (dcpU8)(*start) <= 0x20u)
    {
        start++;
    }
    while (end > start && (dcpU8)(*(end - 1)) <= 0x20u)
    {
        end--;
    }
    length = (dcpSize)(end - start);
    if (length < 2u || *start != ':' || *(end - 1) != ':')
    {
        return DCP_OK;
    }
    if (!dcpBase64Decode(start + 1, length - 2u, advertised, (dcpSize)sizeof(advertised),
                         &advertisedLength))
    {
        return DCP_OK;
    }
    if (advertisedLength != (dcpSize)DCP_SHA256_DIGEST_SIZE)
    {
        return DCP_OK;
    }
    for (index = 0; index < (dcpSize)DCP_SHA256_DIGEST_SIZE; index++)
    {
        if (advertised[index] != digest[index])
        {
            return DCP_OK;
        }
    }
    *matches = DCP_TRUE;
    return DCP_OK;
}

DCP_Status DCP_UseAsDictionaryHeader(const char *matchPattern, char *header, dcpSize headerCapacity)
{
    dcpSize patternLength;
    dcpSize index;
    dcpSize required;

    if (matchPattern == DCP_NULL || header == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    patternLength = (dcpSize)strlen(matchPattern);
    if (patternLength == 0u)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < patternLength; index++)
    {
        if (matchPattern[index] == '"')
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    if (patternLength > (dcpSize)-1 - 9u)
    {
        return DCP_ERROR_OVERFLOW;
    }
    required = patternLength + 9u;
    if (headerCapacity < required)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    header[0] = 'm';
    header[1] = 'a';
    header[2] = 't';
    header[3] = 'c';
    header[4] = 'h';
    header[5] = '=';
    header[6] = '"';
    for (index = 0; index < patternLength; index++)
    {
        header[7 + index] = matchPattern[index];
    }
    header[7 + patternLength] = '"';
    header[8 + patternLength] = '\0';
    return DCP_OK;
}

DCP_Status DCP_UseAsDictionaryMatches(const char *header, const char *requestPath, dcpBool *matches)
{
    const char *position;
    const char *valueStart;
    const char *valueEnd;
    dcpSize patternLength;
    dcpSize requestLength;
    dcpSize compareLength;

    if (header == DCP_NULL || requestPath == DCP_NULL || matches == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *matches = DCP_FALSE;
    position = header;
    while (*position != '\0')
    {
        if (position[0] == 'm' && position[1] == 'a' && position[2] == 't' && position[3] == 'c' &&
            position[4] == 'h' && position[5] == '=' && position[6] == '"')
        {
            break;
        }
        position++;
    }
    if (*position == '\0')
    {
        return DCP_OK;
    }
    valueStart = position + 7;
    valueEnd = valueStart;
    while (*valueEnd != '\0' && *valueEnd != '"')
    {
        valueEnd++;
    }
    if (*valueEnd == '\0')
    {
        return DCP_OK;
    }
    patternLength = (dcpSize)(valueEnd - valueStart);
    requestLength = (dcpSize)strlen(requestPath);
    if (patternLength > 0u && valueStart[patternLength - 1] == '*')
    {
        compareLength = patternLength - 1u;
        if (requestLength >= compareLength &&
            (compareLength == 0u || strncmp(requestPath, valueStart, compareLength) == 0))
        {
            *matches = DCP_TRUE;
        }
        return DCP_OK;
    }
    if (requestLength == patternLength &&
        (patternLength == 0u || strncmp(requestPath, valueStart, patternLength) == 0))
    {
        *matches = DCP_TRUE;
    }
    return DCP_OK;
}

static int dcpCompareHashes(const void *left, const void *right)
{
    dcpU64 leftValue;
    dcpU64 rightValue;

    leftValue = *(const dcpU64 *)left;
    rightValue = *(const dcpU64 *)right;
    if (leftValue < rightValue)
    {
        return -1;
    }
    if (leftValue > rightValue)
    {
        return 1;
    }
    return 0;
}

static dcpBool dcpSortedContains(const dcpU64 *values, dcpSize count, dcpU64 value)
{
    dcpSize low;
    dcpSize high;
    dcpSize middle;

    low = 0;
    high = count;
    while (low < high)
    {
        middle = low + (high - low) / 2u;
        if (values[middle] < value)
        {
            low = middle + 1u;
        }
        else if (values[middle] > value)
        {
            high = middle;
        }
        else
        {
            return DCP_TRUE;
        }
    }
    return DCP_FALSE;
}

DCP_Status DCP_DictionaryMatchRatio(const dcpU8 *dictionary, dcpSize dictionaryLength,
                                    const dcpU8 *content, dcpSize contentLength, double *ratio)
{
    const DCP_Allocator *allocator;
    dcpU64 *hashes;
    dcpU64 base;
    dcpU64 power;
    dcpU64 hash;
    dcpU64 matchedWindows;
    dcpU64 totalWindows;
    dcpSize windowCount;
    dcpSize index;

    if (dictionary == DCP_NULL || content == DCP_NULL || ratio == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (dictionaryLength < (dcpSize)DCP_DICT_WINDOW_SIZE ||
        contentLength < (dcpSize)DCP_DICT_WINDOW_SIZE)
    {
        *ratio = 0.0;
        return DCP_OK;
    }
    windowCount = dictionaryLength - (dcpSize)DCP_DICT_WINDOW_SIZE + 1u;
    if (windowCount > ((dcpSize)-1) / sizeof(dcpU64))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    hashes = (dcpU64 *)DCP_AllocatorAllocate(allocator, windowCount * sizeof(dcpU64));
    if (hashes == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    base = DCP_DICT_ROLLING_BASE;
    power = 1;
    for (index = 0; index < (dcpSize)DCP_DICT_WINDOW_SIZE - 1u; index++)
    {
        power *= base;
    }
    hash = 0;
    for (index = 0; index < (dcpSize)DCP_DICT_WINDOW_SIZE; index++)
    {
        hash = hash * base + (dcpU64)dictionary[index];
    }
    hashes[0] = hash;
    for (index = (dcpSize)DCP_DICT_WINDOW_SIZE; index < dictionaryLength; index++)
    {
        hash = (hash - ((dcpU64)dictionary[index - (dcpSize)DCP_DICT_WINDOW_SIZE] * power)) * base +
               (dcpU64)dictionary[index];
        hashes[index - (dcpSize)DCP_DICT_WINDOW_SIZE + 1u] = hash;
    }
    qsort(hashes, windowCount, sizeof(dcpU64), dcpCompareHashes);
    hash = 0;
    for (index = 0; index < (dcpSize)DCP_DICT_WINDOW_SIZE; index++)
    {
        hash = hash * base + (dcpU64)content[index];
    }
    matchedWindows = dcpSortedContains(hashes, windowCount, hash) ? 1u : 0u;
    totalWindows = 1u;
    for (index = (dcpSize)DCP_DICT_WINDOW_SIZE; index < contentLength; index++)
    {
        hash = (hash - ((dcpU64)content[index - (dcpSize)DCP_DICT_WINDOW_SIZE] * power)) * base +
               (dcpU64)content[index];
        if (dcpSortedContains(hashes, windowCount, hash))
        {
            matchedWindows++;
        }
        totalWindows++;
    }
    *ratio = (double)matchedWindows / (double)totalWindows;
    DCP_AllocatorDeallocate(allocator, hashes);
    return DCP_OK;
}
