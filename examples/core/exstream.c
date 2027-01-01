#include "exstream.h"

#include <string.h>

#define EX_VARINT_MAX_BYTES 5U
#define EX_INT32_MIN_VALUE (((dcpI64)(-2147483647)) - (dcpI64)1)
#define EX_INT32_MAX_VALUE ((dcpI64)2147483647)

static DCP_Status exBufferCopyOutput(EX_Buffer *out, DCP_BitOutput *output)
{
    dcpSize length;
    dcpU8 *copy;

    length = DCP_BitOutputSize(output);
    if (length == 0)
    {
        out->data = DCP_NULL;
        out->length = 0;
        return DCP_OK;
    }
    copy = (dcpU8 *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), length);
    if (copy == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    memcpy(copy, DCP_BitOutputData(output), length);
    out->data = copy;
    out->length = length;
    return DCP_OK;
}

void EX_BufferFree(EX_Buffer *buffer)
{
    if (buffer == DCP_NULL)
    {
        return;
    }
    if (buffer->data != DCP_NULL)
    {
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), buffer->data);
    }
    buffer->data = DCP_NULL;
    buffer->length = 0;
}

DCP_Status EX_StreamEncode(EX_Buffer *out, EX_CodecEncodeFn encode, void *userData,
                           const dcpU8 *input, dcpSize inputLength)
{
    DCP_BitInput *inputStream;
    DCP_BitOutput *output;
    DCP_Status status;

    if (out == DCP_NULL || encode == DCP_NULL || (input == DCP_NULL && inputLength != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    out->data = DCP_NULL;
    out->length = 0;
    inputStream = DCP_NULL;
    output = DCP_NULL;
    status = DCP_CreateByteArrayBitInput(&inputStream, input, inputLength);
    if (status == DCP_OK)
    {
        status = DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator());
    }
    if (status == DCP_OK)
    {
        status = encode(output, inputStream, inputLength, userData);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status == DCP_OK)
    {
        status = exBufferCopyOutput(out, output);
    }
    if (output != DCP_NULL)
    {
        DCP_DestroyBitOutput(output);
    }
    if (inputStream != DCP_NULL)
    {
        DCP_DestroyBitInput(inputStream);
    }
    if (status != DCP_OK)
    {
        out->data = DCP_NULL;
        out->length = 0;
    }
    return status;
}

DCP_Status EX_StreamDecode(EX_Buffer *out, EX_CodecDecodeFn decode, void *userData,
                           const dcpU8 *encoded, dcpSize encodedLength, dcpSize outputLength)
{
    DCP_BitInput *inputStream;
    DCP_BitOutput *output;
    DCP_Status status;

    if (out == DCP_NULL || decode == DCP_NULL || (encoded == DCP_NULL && encodedLength != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    out->data = DCP_NULL;
    out->length = 0;
    inputStream = DCP_NULL;
    output = DCP_NULL;
    status = DCP_CreateByteArrayBitInput(&inputStream, encoded, encodedLength);
    if (status == DCP_OK)
    {
        status = DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator());
    }
    if (status == DCP_OK)
    {
        status = decode(inputStream, output, outputLength, userData);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status == DCP_OK)
    {
        status = exBufferCopyOutput(out, output);
    }
    if (output != DCP_NULL)
    {
        DCP_DestroyBitOutput(output);
    }
    if (inputStream != DCP_NULL)
    {
        DCP_DestroyBitInput(inputStream);
    }
    if (status != DCP_OK)
    {
        out->data = DCP_NULL;
        out->length = 0;
    }
    return status;
}

DCP_Status EX_WriteVarint(DCP_BitOutput *output, dcpI32 value)
{
    if (output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_Base128VarintWriteSigned(output, (dcpI64)value);
}

DCP_Status EX_ReadVarintAt(const dcpU8 *data, dcpSize dataLength, dcpSize *position, dcpI32 *value)
{
    DCP_BitInput *input;
    DCP_BitStreamMetrics before;
    DCP_BitStreamMetrics after;
    dcpI64 decoded;
    dcpU64 consumed;
    DCP_Status status;

    if (data == DCP_NULL || position == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (*position >= dataLength)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_CreateByteArrayBitInput(&input, data + *position, dataLength - *position);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputGetMetrics(input, &before);
    if (status == DCP_OK)
    {
        status = DCP_Base128VarintReadSigned(input, &decoded);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitInputGetMetrics(input, &after);
    }
    DCP_DestroyBitInput(input);
    if (status != DCP_OK)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    consumed = after.bytesRead - before.bytesRead;
    if (consumed > (dcpU64)EX_VARINT_MAX_BYTES)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (decoded < EX_INT32_MIN_VALUE || decoded > EX_INT32_MAX_VALUE)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    *position += (dcpSize)consumed;
    *value = (dcpI32)decoded;
    return DCP_OK;
}

DCP_Status EX_ToVarints(EX_Buffer *out, const dcpI32 *values, dcpSize count)
{
    DCP_BitOutput *output;
    dcpSize index;
    DCP_Status status;

    if (out == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    out->data = DCP_NULL;
    out->length = 0;
    output = DCP_NULL;
    status = DCP_CreateByteArrayBitOutput(&output, DCP_DefaultAllocator());
    if (status == DCP_OK)
    {
        for (index = 0; index < count; index++)
        {
            status = EX_WriteVarint(output, values[index]);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status == DCP_OK)
    {
        status = exBufferCopyOutput(out, output);
    }
    if (output != DCP_NULL)
    {
        DCP_DestroyBitOutput(output);
    }
    if (status != DCP_OK)
    {
        out->data = DCP_NULL;
        out->length = 0;
    }
    return status;
}

DCP_Status EX_FromVarints(const dcpU8 *data, dcpSize dataLength, dcpI32 *values, dcpSize count)
{
    dcpSize index;
    dcpSize position;
    DCP_Status status;

    if ((data == DCP_NULL && dataLength != 0) || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    position = 0;
    for (index = 0; index < count; index++)
    {
        status = EX_ReadVarintAt(data, dataLength, &position, &values[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}
