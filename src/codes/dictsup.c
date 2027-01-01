#include "dcp/codes/dictsup.h"

#include "dcp/io/bytearr.h"
#include "internal/bitio.h"

typedef struct DcpDictPrefixState
{
    const dcpU8 *prefix;
    dcpSize prefixLength;
    dcpSize prefixPosition;
    DCP_BitInput *remainder;
    dcpU64 consumed;
    dcpU64 totalLength;
    dcpBool failed;
} DcpDictPrefixState;

static dcpSize dcpDictPrefixRead(void *userData, dcpU8 *destination, dcpSize capacity)
{
    DcpDictPrefixState *state;
    dcpSize produced;
    dcpU8 value;

    state = (DcpDictPrefixState *)userData;
    produced = 0;
    if (state->failed)
    {
        return 0;
    }
    while (produced < capacity && state->consumed < state->totalLength)
    {
        if (state->prefixPosition < state->prefixLength)
        {
            destination[produced] = state->prefix[state->prefixPosition];
            state->prefixPosition++;
            state->consumed++;
            produced++;
        }
        else
        {
            if (DCP_BitInputReadByte(state->remainder, &value) != DCP_OK)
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

static DCP_Status dcpDictCreatePrefixedInput(DCP_BitInput **out, DcpDictPrefixState *state,
                                             const DCP_Allocator *allocator)
{
    DCP_BitInput *input;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    input = (DCP_BitInput *)DCP_AllocatorAllocate(allocator, sizeof(DCP_BitInput));
    if (input == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    input->allocator = allocator;
    input->kind = DCP_BIT_INPUT_CALLBACK;
    input->data = DCP_NULL;
    input->position = 0;
    input->end = 0;
    input->readFn = dcpDictPrefixRead;
    input->userData = state;
    input->bufferPosition = 0;
    input->bufferLength = 0;
    input->current = 0;
    input->mask = 0;
    input->bitsRead = 0;
    input->bytesRead = 0;
    *out = input;
    return DCP_OK;
}

DCP_Status DCP_DictionaryTotalLength(const DCP_SharedDictionaryHint *hint, dcpU64 *totalLength)
{
    if (hint == DCP_NULL || totalLength == DCP_NULL || hint->dictionary == DCP_NULL)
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

DCP_Status DCP_DictionaryEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                     const DCP_SharedDictionaryHint *hint,
                                     DCP_DictionaryCodecEncodeFn encode, const dcpU8 *magic,
                                     dcpSize magicLength, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpU64 totalLength;
    DcpDictPrefixState state;
    DCP_BitInput *composed;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL || hint == DCP_NULL || encode == DCP_NULL ||
        magic == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_DictionaryTotalLength(hint, &totalLength);
    if (status != DCP_OK)
    {
        return status;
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
    status = DCP_BitOutputWriteBytes(output, magic, magicLength);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, hint->digest, (dcpSize)DCP_SHA256_DIGEST_SIZE);
    }
    if (status != DCP_OK)
    {
        return status;
    }
    state.prefix = hint->dictionary;
    state.prefixLength = hint->dictionaryLength;
    state.prefixPosition = 0;
    state.remainder = input;
    state.consumed = 0;
    state.totalLength = totalLength;
    state.failed = DCP_FALSE;
    composed = DCP_NULL;
    status = dcpDictCreatePrefixedInput(&composed, &state, selected);
    if (status != DCP_OK)
    {
        return status;
    }
    status = encode(output, composed, (dcpSize)totalLength);
    DCP_DestroyBitInput(composed);
    return status;
}

DCP_Status DCP_DictionaryEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                const DCP_SharedDictionaryHint *hint,
                                DCP_DictionaryCodecEncodeFn encode, const dcpU8 *magic,
                                dcpSize magicLength)
{
    return DCP_DictionaryEncodeAlloc(output, input, hint, encode, magic, magicLength,
                                     DCP_DefaultAllocator());
}

DCP_Status DCP_DictionaryDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output,
                                     const DCP_SharedDictionaryHint *hint,
                                     DCP_DictionaryCodecDecodeFn decode, const dcpU8 *magic,
                                     dcpSize magicLength, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpU64 totalLength;
    dcpU8 actualMagic;
    dcpU8 digest[DCP_SHA256_DIGEST_SIZE];
    dcpSize index;
    dcpSize dataLength;
    dcpSize contentLength;
    const dcpU8 *data;
    const dcpU8 *contentData;
    dcpBool magicMatches;
    dcpBool matches;
    DCP_BitOutput *decoded;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL || hint == DCP_NULL || decode == DCP_NULL ||
        magic == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_DictionaryTotalLength(hint, &totalLength);
    if (status != DCP_OK)
    {
        return status;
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
    magicMatches = DCP_TRUE;
    for (index = 0; index < magicLength; index++)
    {
        status = DCP_BitInputReadByte(input, &actualMagic);
        if (status != DCP_OK)
        {
            return status;
        }
        if (actualMagic != magic[index])
        {
            magicMatches = DCP_FALSE;
        }
    }
    if (!magicMatches)
    {
        return DCP_ERROR_MALFORMED_INPUT;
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
    status = DCP_CreateByteArrayBitOutput(&decoded, selected);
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

DCP_Status DCP_DictionaryDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                const DCP_SharedDictionaryHint *hint,
                                DCP_DictionaryCodecDecodeFn decode, const dcpU8 *magic,
                                dcpSize magicLength)
{
    return DCP_DictionaryDecodeAlloc(input, output, hint, decode, magic, magicLength,
                                     DCP_DefaultAllocator());
}
